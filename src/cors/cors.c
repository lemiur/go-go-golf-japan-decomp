// cors.c -- the course: reads a hole, draws it, and prepares its ground and trees for the hit tests of cls.c
//
// A hole is one file, a .pak. After 16 bytes come chunks, each with its length in the first word of a header of 16 bytes:
// the world, one that is skipped, a list of names with 4 bytes each, and a model for each name. These models are the
// layers. The first letters of its name give a layer's kind of ground, attr: see cors_attr_name_tbl, and ATTR_... in
// library.h. A layer of trees is followed by another chunk, the places where they stand.
//
// The third letter of a tree's name is its type. 'z' and 'm' are added to the picture like light, 'z' only in every second
// frame, and 'm' is fire. Those of cors_IsTeiboku are shrubs ("teiboku"). The layers of one type come one after the other:
// the first is a flat picture that turns to the camera and is drawn from far away, the others are models, of which every
// tree gets one at random.
//
// "kusa" is grass: a few tufts for a close view.

#include "common.h"

static void cors_SetCupPosition(RwBBox *box);
static int cors_IsTeiboku(int type);

// not used
MagVec cors_tree_test_set_tbl[] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f }
};
static u_long128 *cors_data_addr = NULL;    // the hole's file
static int course_old = -1;    // the hole that is loaded
static int hole_old = -1;
static int cors_chkpoly_count = 0;    // the triangles of all layers together
// the first letters of a layer's name, and its kind of ground. The first entry that fits counts
static CorsAttrNameTbl cors_attr_name_tbl[] = {
    { "faw", ATTR_FAIRWAY },
    { "pnb", ATTR_PONDB },
    { "lrh", ATTR_FAIRWAYEDGE },
    { "hrh", ATTR_ROUGH },
    { "pns", ATTR_PONDS },
    { "waa", ATTR_WATERANM },
    { "wat", ATTR_WATER },
    { "for", ATTR_FOREST },
    { "bnk", ATTR_BUNKER },
    { "grn", ATTR_GREEN },
    { "tin", ATTR_TEE },
    { "ted", ATTR_TEE },
    { "flg", ATTR_FLAG },
    { "pin", ATTR_PIN },
    { "pnn", ATTR_PIN },
    { "pth", ATTR_ROAD },
    { "wd", ATTR_WOOD },
    { "w3", ATTR_WOOD3D },
    { "cup", ATTR_CUP },
    { "saa", ATTR_SEAANM },
    { "sea", ATTR_SEA },
    { "brg", ATTR_BRIDGE },
    { "fal", ATTR_FALL },
    { "roc", ATTR_ROCK },
    { "bed", ATTR_ROUGH },
    { "ged", ATTR_GREENEDGE },
    { "cld", ATTR_CLOUD },
    { "bg1", ATTR_BG1 },
    { "bg2", ATTR_BG2 },
    { "bg3", ATTR_BG3 },
    { "bg.", 29 },
    { "stm", ATTR_STORM },
    { "eth", ATTR_ETCHARD },
    { "etn", ATTR_ETCNORM },
    { "ets", ATTR_ETCSOFT },
    { "eto", ATTR_ETCOB },
    { "ob1", ATTR_OB },
    { "sky", -1 },
    { "", -1 }
};
// the names of the kinds of ground, from 0
char *cors_attr_str_tbl[] = {
    "OB", "FAIRWAY", "FAIRWAYEDGE", "ROUGH", "PONDS", "PONDB", "BUNKER", "GREEN", "GREENEDGE", "TEE", "FLAG",
    "TREE", "ROAD", "WOOD", "WOOD3D", "PIN", "DIPOT", "CUP", "WATER", "FOREST", "SEA", "BRIDGE", "FALL", "ROCK",
    "ETCHARD", "ETCNORM", "ETCSOFT", "ETCOB", "CLOUD", "BG1", "BG2", "BG3", "WATERANM", "SEAANM", "STORM",
    "ATTR_NUM"
};
int cloud_src_alpha = 5;
int cloud_dst_alpha = 2;
static LAYER_DATA cors_layerdata[80];    // attr is -1 behind the last one
static short cors_layernum;
static void *cors_chktri_buf;    // where the next layer's triangles go while the hole is read
static CorsClsVert *cors_chktri[80];    // the triangles of each layer there
static CKTRIANGLE *cors_cls_buf;    // where CORS_MoveClsBuf puts them
static Lgt *cors_lgt[30];    // not used
static MagVec cors_cup_pos;
static int chkpoly_count[80];    // the number of triangles of each layer
static float cors_max_y;
static int cors_pin_draw_sw;
static float cors_tree_h;    // the height of the tree that cors_MakeTreeClsData measures
static float cors_tree_r_max;
static float cors_tree_r[128];    // its radius at each half metre of the height, -1 where it has no point
static int cors_atomic_cnt;
static int cors_tree_drw_cnt;
static int cors_tree_cnt;
static int cors_tree_h_tbl[8];    // the greatest height and radius of each type of tree
static int cors_tree_w_tbl[8];
static MagVec kusa_p[9];
static float kusa_t[9];
static RpClump *kusa_clump;
static float kusa_anm_max_frame;
static char cors_tree_rnd_tbl[8][256];    // which model each tree has
static short cors_tree_anm_tbl[8][256];    // and where its animation is, in hundredths
static float cors_tree_anm_max_frame_tbl[8][5];
static char cors_tree_name_tbl[8];
static int cors_fog_disable;
static int cors_inv_tree;
static int cors_thunder_sw;
RwRaster *cors_raster;    // not used, and cors_tex neither
RwTexture *cors_tex;

/*
================
cors_DrwAnmAttrLayer

Draws the layers of one kind and moves their animation on by add_time
================
*/
void cors_DrwAnmAttrLayer(int attr, float add_time)
{
    MagMtx mtx;
    MagMtx *mtx_p;
    RwFrame *frame;
    LAYER_DATA *layer;
    int mt;

    mt = MEM_SetType2(MEM_TYPE_CLOUD_DISP);
    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    layer = cors_layerdata;
    while (layer->attr >= 0) {
        if (layer->attr == attr && layer->clump) {
            frame = RpClumpGetFrame(layer->clump);
            mtx_p = RwFrameGetMatrix(frame);
            *mtx_p = mtx;
            RwMatrixUpdate(mtx_p);
            RwFrameUpdateObjects(frame);

            if (!RpAnimClumpAddTime(layer->clump, add_time)) {
                printf("$$$$$$$$ cloud anim add time error $$$\n");
            }
            RwFrameUpdateObjects(frame);

            RpClumpRender(layer->clump);
        }
        layer++;
    }
    MEM_SetType2(mt);
}

/*
================
cors_TestCloudAlpha

For tests, and not called: two buttons of the debug pad choose how the clouds are blended
================
*/
void cors_TestCloudAlpha(void)
{
    if (IPT_dbg_pad->btn_e & 1) {
        if (++cloud_src_alpha >= 12) {
            cloud_src_alpha = 0;
        }
        printf("\nsrc_alpha = <%s>\ndst_alpha = <%s>\n", UTL_GetAlphaBlendStr(cloud_src_alpha),
                UTL_GetAlphaBlendStr(cloud_dst_alpha));
    }

    if (IPT_dbg_pad->btn_e & 2) {
        if (++cloud_dst_alpha >= 12) {
            cloud_dst_alpha = 0;
        }
        printf("\nsrc_alpha = <%s>\ndst_alpha = <%s>\n", UTL_GetAlphaBlendStr(cloud_src_alpha),
                UTL_GetAlphaBlendStr(cloud_dst_alpha));
    }

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) cloud_dst_alpha);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) cloud_src_alpha);
}

/*
================
cors_SetFog
================
*/
void cors_SetFog(void)
{
    if (cors_fog_disable) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
        return;
    }

    RwRenderStateSet(rwRENDERSTATEFOGTYPE, (void *) rwFOGTYPEEXPONENTIAL2);
    RwRenderStateSet(rwRENDERSTATEFOGCOLOR, (void *) 0x90A8D2);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) TRUE);
}

/*
================
CORS_DrwGreenFairway

Draws the green and the fairway. They come first, so that shadows can lie on them
================
*/
void CORS_DrwGreenFairway(void)
{
    int mt;

    LGT_DisableAll();

    mt = MEM_SetType(MEM_TYPE_WORLD_RENDER);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    cors_SetFog();
    CORS_DrwAttrLayer(ATTR_GREEN);
    CORS_DrwAttrLayer(ATTR_FAIRWAY);
    MEM_SetType(mt);
}

/*
================
CORS_Drw

Draws the rest of the course without the trees: the world, the pin, the sky, and the water
================
*/
void CORS_Drw(void)
{
    int mt;

    LGT_DisableAll();

    mt = MEM_SetType(MEM_TYPE_WORLD_RENDER);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    cors_SetFog();

    RpWorldRender(GLB_world);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    mt = MEM_SetType(mt);
    if (cors_pin_draw_sw) {
        CORS_DrwAttrLayer(ATTR_PIN);
    }
    CORS_DrwAttrLayer(ATTR_ETCHARD);
    CORS_DrwAttrLayer(ATTR_ETCNORM);
    CORS_DrwAttrLayer(ATTR_ETCSOFT);
    CORS_DrwAttrLayer(ATTR_ETCOB);

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);

    // with thunder, BG1 only flashes up now and then
    if (!cors_thunder_sw || RND_Generate(0) % 30 == 17) {
        CORS_DrwAttrLayer(ATTR_BG1);
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);

    cors_DrwAnmAttrLayer(ATTR_CLOUD, 0.01f);

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);

    CORS_DrwAttrLayer(ATTR_BG2);
    CORS_DrwAttrLayer(ATTR_BG3);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    cors_SetFog();
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);

    cors_DrwAnmAttrLayer(ATTR_WATERANM, 0.01f);
    cors_DrwAnmAttrLayer(ATTR_SEAANM, 0.01f);

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    CORS_DrwAttrLayer(ATTR_WATER);

    CORS_DrwAttrLayer(ATTR_SEA);

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
}

/*
================
CORS_DrwSandStorm
================
*/
void CORS_DrwSandStorm(void)
{
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    cors_DrwAnmAttrLayer(ATTR_STORM, 0.01f);
}

/*
================
CORS_DrwAttrLayer

Draws the layers of one kind.

BUG: takes the old type of MEM_SetType and gives it back to MEM_SetType2
================
*/
void CORS_DrwAttrLayer(int attr)
{
    MagMtx mtx;
    MagMtx *mtx_p;
    RwFrame *frame;
    LAYER_DATA *layer;
    int mt;

    mt = MEM_SetType(MEM_TYPE_WORLD_RENDER);
    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    layer = cors_layerdata;
    while (layer->attr >= 0) {
        if (layer->attr == attr && layer->clump) {
            frame = RpClumpGetFrame(layer->clump);
            mtx_p = RwFrameGetMatrix(frame);
            *mtx_p = mtx;
            RwMatrixUpdate(mtx_p);
            RwFrameUpdateObjects(frame);
            RpClumpRender(layer->clump);
        }
        layer++;
    }
    MEM_SetType2(mt);
}

/*
================
CORS_DrwDff

Not called. Draws all layers without the trees and those of skip_attr
================
*/
void CORS_DrwDff(int skip_attr)
{
    MagMtx mtx;
    MagMtx *mtx_p;
    RwFrame *frame;
    LAYER_DATA *layer;

    LGT_DisableAll();

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    cors_SetFog();
    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    for (layer = cors_layerdata; layer->attr >= 0; layer++) {
        if (layer->attr != ATTR_WOOD3D) {
            if (layer->attr == skip_attr) {
                continue;
            }
            if (layer->clump) {
                frame = RpClumpGetFrame(layer->clump);
                mtx_p = RwFrameGetMatrix(frame);
                *mtx_p = mtx;
                RwMatrixUpdate(mtx_p);
                RwFrameUpdateObjects(frame);
                RpClumpRender(layer->clump);
            }
        }
    }
}

/*
================
CORS_DrwTree

Draws the trees: with is_fire only the fires, else all others. Leaves out what is outside the screen, 640 by 448, and
trees right in front of the camera
================
*/
void CORS_DrwTree(int is_fire)
{
    int i;
    int j;
    int k;
    Cam *cam;
    RwFrame *frame;
    MagVec *worg;
    MagVec v;
    MagVec v2;
    MagVec v3;
    MagVec *tp;
    MagMtx *mtx;
    u_int *RvxAddr;
    LAYER_DATA *layer;
    LAYER_DATA *drw_layer;
    int num;
    int tree_name_idx;
    int type;
    int mt;
    float t;
    float max;
    float fk;
    float chk_base;
    float chk_w;
    float chk_h;
    float cs;
    float sn;
    float w;
    float h;
    RWSPRITE *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int time;
    static int blink_timer;

    // 0 and 1 in turn
    if (blink_timer && blink_timer != 1) {
        blink_timer = 0;
    } else {
        blink_timer ^= 1;
    }

    mt = MEM_SetType(MEM_TYPE_TREE_DISP);
    cors_SetFog();
    cam = CAM_GetCurrent();
    worg = RpWorldGetOrigin(RwCameraGetWorld(cam->rw_cam));
    tree_name_idx = 0;
    layer = cors_layerdata;
    chk_base = UTL_GetCamScale(1.0f);
    time = 0;
    cors_tree_drw_cnt = 0;
    for (i = 0; i < cors_layernum;) {
        if (layer->attr != ATTR_WOOD3D) {
            layer++;
            i++;
            continue;
        }

        if ((is_fire && layer->type == 'm') || (!is_fire && layer->type != 'm')) {
            if (layer->type == 'z' || layer->type == 'm') {
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
                if (layer->type == 'm') {
                    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
                    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
                }
            }

            w = cors_tree_w_tbl[tree_name_idx] + 2.0f;
            h = cors_tree_h_tbl[tree_name_idx];
            if (layer->type == 'm') {
                h += 2.0f;
            } else if (layer->type == 'z') {
                h += 10.0f;
            }
            RvxAddr = layer->RvxData;
            num = *RvxAddr;
            tp = (MagVec *) &RvxAddr[4];
            for (j = 0; j < num; j++, tp = (MagVec *) ((float *) tp + 4)) {
                if (layer->type != 'm' && layer->type != 'z' && layer->type != 'l' && !cors_IsTeiboku(layer->type)
                        && fabsf(cam->r.x) < 60.0f) {
                    if (UTL_GetDistanceXZ(tp, &cam->p) < 1.0f) {
                        continue;
                    }
                }

                RwV3dAdd(&v, tp, worg);
                v2 = v;
                RwV3dTransformPoints(&v2, &v2, 1, &cam->inv_mtx);
                if (v2.z > 0.1f) {
                    UTL_Trans2D(&v2, &v2);
                    if (layer->type == 'z' && blink_timer == 0) {
                        continue;
                    }
                    v3 = v;
                    v3.y += h / 2.0f;
                    RwV3dTransformPoints(&v3, &v3, 1, &cam->inv_mtx);
                    UTL_Trans2D(&v3, &v3);
                    cs = fabsf(cosf(DEG2RAD(cam->r.z)));
                    sn = fabsf(sinf(DEG2RAD(cam->r.z)));
                    fk = 1.0f;
                    chk_w = (w * chk_base * fk * cs + h * chk_base * sn) / v3.z;
                    chk_h = (w * chk_base * fk * sn + h * chk_base * cs) / v3.z;
                    // v3 is the middle of the tree on the screen, chk_w and chk_h say how far it reaches there
                    if (fabsf(v3.x) - chk_w < 320.0f && fabsf(v3.y) - chk_h < 224.0f) {
                        if (layer->type == 'z' || layer->type == 'm') {
                            k = 0;
                        } else if (v2.z * 480.0f / chk_base >= 150.0f) {    // far away: the picture
                            k = 0;
                        } else {
                            k = cors_tree_rnd_tbl[tree_name_idx][j] + 1;
                        }

                        DBG_TimeStart(14);
                        drw_layer = &cors_layerdata[i + k];
                        frame = RpClumpGetFrame(drw_layer->clump);
                        mtx = RwFrameGetMatrix(frame);
                        UTL_InitMatrix(mtx);
                        UTL_Translate(mtx, &v);
                        if (k == 0) {
                            UTL_RotateY(mtx, cam->r.y + 180.0f);
                        }
                        RwMatrixUpdate(mtx);
                        RwFrameUpdateObjects(frame);
                        DBG_TimeEnd(14);
                        time += DBG_TimeGet(14);

                        if (v2.z < 100.0f) {
                            max = cors_tree_anm_max_frame_tbl[tree_name_idx][k];
                            if (max > 0.0f) {
                                t = cors_tree_anm_tbl[tree_name_idx][j] / 100.0f;
                                if (layer->type == 'm') {
                                    t += RND_Generate(0) % 100 / 20000.0f + 0.025f;
                                } else {
                                    t += RND_Generate(0) % 100 / 10000.0f + 0.05f;
                                }
                                if (t >= cors_tree_anm_max_frame_tbl[tree_name_idx][k]) {
                                    t = 0.0f;
                                }
                                cors_tree_anm_tbl[tree_name_idx][j] = t * 100.0f;
                                if (t < 0.0f) {
                                    t = 0.0f;
                                }
                                RpAnimClumpStopSequence(drw_layer->clump, "default");
                                if (!RpAnimClumpStartSequence(drw_layer->clump, "default", 1, 0, t)) {
                                    printf("$$$$$$$$ anim start error $$$\n");
                                }
                                RwFrameUpdateObjects(frame);
                            }
                        }

                        RpClumpRender(drw_layer->clump);
                        if (k > 0) {
                            cors_tree_drw_cnt++;
                        }
                    }
                }
            }
            if (layer->type == 'z' || layer->type == 'm') {
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
                if (layer->type == 'm') {
                    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
                    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
                }
            }
        }

        // on to the next type of tree
        type = layer->type;
        while (layer->type == type) {
            layer++;
            i++;
        }
        tree_name_idx++;
    }
    MEM_SetType(mt);
}

/*
================
cors_AnimSequenceCB

Notes how long a tree's animation is. data has the type's number in its high byte and the model's in its low one
================
*/
static RpAnimClumpSequence *cors_AnimSequenceCB(RpAnimClumpSequence *sequence, RwBool active, void *data)
{
    int tree_name_idx;
    int tree_type;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    tree_type = (int) data;
    tree_name_idx = (tree_type >> 8) & 0x7F;
    tree_type &= 0x7F;
    cors_tree_anm_max_frame_tbl[tree_name_idx][tree_type] = sequence->duration;

    return sequence;
}

/*
================
cors_CheckSizeAtomicCB

Measures a part of a tree: its height, and the greatest radius at each half metre of it.

A tree with points below -1 counts as upside down and isn't used for hit tests. guess: a bug, the limit was meant to
depend on vert_num. mp_num is the number of morph targets
================
*/
RpAtomic *cors_CheckSizeAtomicCB(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    RpMorphTarget *mp;
    RwFrame *frame;
    MagMtx *mtx;
    int mp_num;
    int vert_num;
    RwV3d *v;
    RwV3d vv;
    float d;
    int i;
    int j;
    int k;
    int minus_cnt;

    geo = RpAtomicGetGeometry(atomic);
    frame = RpAtomicGetFrame(atomic);
    mtx = RwFrameGetMatrix(frame);
    RpGeometryLock(geo, rpGEOMETRYLOCKVERTICES);
    mp_num = RpGeometryGetNumMorphTargets(geo);
    vert_num = RpGeometryGetNumVertices(geo);
    minus_cnt = 0;
    for (i = 0; i < mp_num; i++) {
        mp = RpGeometryGetMorphTarget(geo, i);
        if (mp) {
            v = RpMorphTargetGetVertices(mp);
            for (j = 0; j < vert_num; j++) {
                UTL_Transform(mtx, &vv, &v[j]);
                if (vv.y < -1.0f) {
                    minus_cnt++;
                }
                cors_tree_h = MAX(cors_tree_h, vv.y);
                d = UTL_GetSizeVectorXZ(&vv);
                if (d > 3.0f) {
                    d -= 0.7f;
                }
                k = MIN(127, MAX(0, (int) (vv.y * 2.0f)));
                cors_tree_r[k] = MAX(cors_tree_r[k], d);
            }
        }
    }
    RpGeometryUnlock(geo);
    cors_atomic_cnt++;
    if (minus_cnt > mp_num * 3 / 4) {
        printf("逆さ笠関\n");    // something like "umbrella upside down"
        cors_inv_tree = 1;
    }

    return atomic;
}

/*
================
cors_MakeTreeClsData

Turns a tree into 5 cylinders for CLS_CheckTree: the trunk with its smallest radius, one from the height of the greatest
radius on, and three from where less than 3/4, 2/4 and 1/4 of it is left
================
*/
void cors_MakeTreeClsData(RpClump *clump, int tree_name_idx, int type, int kind_num)
{
    int j;
    float min_r;
    float h_tbl[5];
    float r_tbl[5];

    cors_tree_h = -1.0f;
    for (j = 0; j < 128; j++) {
        cors_tree_r[j] = -1.0f;
    }
    cors_atomic_cnt = 0;
    cors_inv_tree = 0;
    RpClumpForAllAtomics(clump, cors_CheckSizeAtomicCB, NULL);
    if (cors_inv_tree) {
        return;
    }

    cors_tree_r_max = -1.0f;
    for (j = 0; j < 128; j++) {
        cors_tree_r_max = MAX(cors_tree_r_max, cors_tree_r[j]);
    }

    min_r = cors_tree_r_max;
    for (j = 0; j < 127; j++) {
        if (cors_tree_r[j] > cors_tree_r_max / 2.0f) {
            break;
        }

        if (cors_tree_r[j] > 0.0f) {
            min_r = MIN(min_r, cors_tree_r[j]);
        }
    }
    r_tbl[0] = min_r;
    h_tbl[0] = j * 0.5f;

    for (; j < 127; j++) {
        if (cors_tree_r[j] == cors_tree_r_max) {
            break;
        }
    }

    r_tbl[1] = cors_tree_r[j];
    h_tbl[1] = j * 0.5f;

    for (; j < 127; j++) {
        if (cors_tree_r[j] > 0.0f && cors_tree_r[j] < cors_tree_r_max * 3.0f / 4.0f) {
            break;
        }
    }

    r_tbl[2] = cors_tree_r[j];
    h_tbl[2] = j * 0.5f;

    for (; j < 127; j++) {
        if (cors_tree_r[j] > 0.0f && cors_tree_r[j] < cors_tree_r_max * 2.0f / 4.0f) {
            break;
        }
    }

    r_tbl[3] = cors_tree_r[j];
    h_tbl[3] = j * 0.5f;

    for (; j < 127; j++) {
        if (cors_tree_r[j] > 0.0f && cors_tree_r[j] < cors_tree_r_max / 4.0f) {
            break;
        }
    }

    r_tbl[4] = cors_tree_r[j];
    h_tbl[4] = j * 0.5f;
    CLS_SetTreeSize(tree_name_idx, type, kind_num - 1, cors_tree_h, cors_tree_r_max, h_tbl, r_tbl);
    cors_tree_h_tbl[tree_name_idx] = MAX(cors_tree_h_tbl[tree_name_idx], cors_tree_h);
    cors_tree_w_tbl[tree_name_idx] = MAX(cors_tree_w_tbl[tree_name_idx], cors_tree_r_max);
}

/*
================
cors_RndTree

Prepares the trees: starts their animations, measures the models, and gives every tree one of them at random and its
height on the ground.

BUG: mt takes the old value of MEM_SetType2, too, and gives it to MEM_SetType at the end
================
*/
static void cors_RndTree(int layer_num)
{
    int i;
    int j;
    int k;
    int cls_idx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int mt;
    u_int *RvxAddr;
    LAYER_DATA *layer;
    RpClump *clump;
    int num;
    int tree_name_idx;
    int kind_num;
    int type;
    int cors_tree_set_flag;
    int cnt;
    MagVec *tp;
    MagMtx *mtx;    // unused as well
    RwFrame *frame;    // unused as well

    mt = MEM_SetType(MEM_TYPE_TREE_CLONE);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 256; j++) {
            cors_tree_rnd_tbl[i][j] = -1;
        }
        cors_tree_h_tbl[i] = 0;
        cors_tree_w_tbl[i] = 0;
    }
    cors_tree_set_flag = 0;
    tree_name_idx = 0;
    cnt = 0;
    for (i = 0; i < layer_num;) {
        layer = &cors_layerdata[i];
        if (layer->attr != ATTR_WOOD3D) {
            i++;
            continue;
        }

        kind_num = 0;
        type = cors_layerdata[i].type;
        while (cors_layerdata[i + kind_num].type == type) {
            cors_layerdata[i + kind_num].kind = kind_num;

            mt = MEM_SetType2(MEM_TYPE_TREE_ANIM);
            clump = cors_layerdata[i + kind_num].clump;
            if (!ANM_ClumpForAllFramesAddSequences(clump)) {
                // nothing under this test in the release
            }
            cors_tree_anm_max_frame_tbl[tree_name_idx][kind_num] = 0.0f;
            RpAnimClumpForAllSequences(clump, cors_AnimSequenceCB, (void *) ((tree_name_idx << 8) + kind_num));
            RpAnimClumpStartSequence(clump, "default", 1, 0, 0.0f);
            RwFrameUpdateObjects(RpClumpGetFrame(clump));

            if (kind_num > 0) {
                cors_MakeTreeClsData(clump, tree_name_idx, type, kind_num);
            }
            MEM_SetType2(mt);

            kind_num++;
            if (i + kind_num + 1 >= cors_layernum) {
                break;
            }
        }

        RvxAddr = layer->RvxData;
        num = *RvxAddr;
        tp = (MagVec *) &RvxAddr[4];
        for (j = 0; j < num; j++) {
            k = RND_Generate(0) % MAX(1, kind_num - 1);
            cors_tree_rnd_tbl[tree_name_idx][j] = k;
            cors_tree_anm_tbl[tree_name_idx][j] = RND_Generate(0) % 10 / -10.0f;    // always 0: it is a short

            tp->z *= -1.0f;    // the file has z the other way round
            tp->y = CLS_GetPlayerHeight(NULL, tp, 0.0f);
            tp = (MagVec *) ((float *) tp + 4);
            cnt++;
        }
        cors_tree_name_tbl[tree_name_idx] = layer->type;
        tree_name_idx++;
        i += kind_num;
    }
    MEM_SetType(mt);
    printf("######################### tree cnt = %d ####################\n", cnt);
    cors_tree_cnt = cnt;
}

/*
================
cors_DestroyAtomicCB

Not called
================
*/
RpAtomic *cors_DestroyAtomicCB(RpAtomic *atomic, void *data)
{
    RpAtomicDestroy(atomic);

    return atomic;
}

/*
================
cors_DestroyClump
================
*/
static void cors_DestroyClump(void)
{
    LAYER_DATA *layer;
    int i;

    layer = cors_layerdata;
    for (i = 0; i < cors_layernum; i++, layer++) {
        if (layer->clump) {
            RpClumpDestroy(layer->clump);
            layer->clump = NULL;
        }
    }
}

/*
================
CORS_Init

Forgets the hole that was loaded. The light directions that it works out aren't used
================
*/
void CORS_Init(void)
{
    MagVec light[3];
    static MagVec lgt_v[3] = {
        { -1.0f, 2.0f, -1.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.5f, 1.0f, 0.0f }
    };

    UTL_NormalVector(light, lgt_v);
    light[1] = light[0];
    light[2] = light[0];

    course_old = -1;
    hole_old = -1;
    cors_layernum = 0;
    cors_fog_disable = 0;
    cors_thunder_sw = 0;
}

/*
================
cors_RecalcBBox

Works out the box around a group of triangles, a hundredth larger on each side, and what cls.c needs of each triangle:
its normal, its extremes, and clearance, by which a hit may be 0.01 outside
================
*/
static void cors_RecalcBBox(DIV_BOX *box)
{
    MagVec chkvec[2];
    CKTRIANGLE *ptri;
    int i;
    int j;
    int num;
    RwBBox *bbox;
    float tmp;
    float min;
    float max;

    ptri = box->triarry;
    num = box->num;
    bbox = &box->bbox;

    bbox->sup.x = bbox->inf.x = ptri->vertex[0].x;
    bbox->sup.y = bbox->inf.y = ptri->vertex[0].y;
    bbox->sup.z = bbox->inf.z = ptri->vertex[0].z;
    for (i = 0; i < num; i++) {
        for (j = 0; j < 3; j++) {
            if (ptri->vertex[j].x < bbox->inf.x) {
                bbox->inf.x = ptri->vertex[j].x;
            }
            if (ptri->vertex[j].y < bbox->inf.y) {
                bbox->inf.y = ptri->vertex[j].y;
            }
            if (ptri->vertex[j].z < bbox->inf.z) {
                bbox->inf.z = ptri->vertex[j].z;
            }
            if (ptri->vertex[j].x > bbox->sup.x) {
                bbox->sup.x = ptri->vertex[j].x;
            }
            if (ptri->vertex[j].y > bbox->sup.y) {
                bbox->sup.y = ptri->vertex[j].y;
            }
            if (ptri->vertex[j].z > bbox->sup.z) {
                bbox->sup.z = ptri->vertex[j].z;
            }
        }
        RwV3dSub(&chkvec[0], &ptri->vertex[1], &ptri->vertex[0]);
        RwV3dSub(&chkvec[1], &ptri->vertex[2], &ptri->vertex[0]);
        ptri->kei = chkvec[0].x * chkvec[1].z - chkvec[1].x * chkvec[0].z;
        RwV3dCrossProduct(&ptri->normal, &chkvec[0], &chkvec[1]);
        UTL_NormalVector(&ptri->normal, &ptri->normal);

        ptri->clearance =
                -0.01f / MAX(0.01f, MAX(UTL_GetSizeVector(&chkvec[0]),
                MAX(UTL_GetSizeVector(&chkvec[1]), UTL_GetDistance(&ptri->vertex[1], &ptri->vertex[2]))));

        min = MIN(ptri->vertex[0].x, MIN(ptri->vertex[1].x, ptri->vertex[2].x));
        max = MAX(ptri->vertex[0].x, MAX(ptri->vertex[1].x, ptri->vertex[2].x));
        for (j = 0; j < 3; j++) {
            if (min == ptri->vertex[j].x) {
                ptri->x_min_idx = j;
            }
            if (max == ptri->vertex[j].x) {
                ptri->x_max_idx = j;
            }
        }
        min = MIN(ptri->vertex[0].y, MIN(ptri->vertex[1].y, ptri->vertex[2].y));
        max = MAX(ptri->vertex[0].y, MAX(ptri->vertex[1].y, ptri->vertex[2].y));
        for (j = 0; j < 3; j++) {
            if (min == ptri->vertex[j].y) {
                ptri->y_min_idx = j;
            }
            if (max == ptri->vertex[j].y) {
                ptri->y_max_idx = j;
            }
        }
        min = MIN(ptri->vertex[0].z, MIN(ptri->vertex[1].z, ptri->vertex[2].z));
        max = MAX(ptri->vertex[0].z, MAX(ptri->vertex[1].z, ptri->vertex[2].z));
        for (j = 0; j < 3; j++) {
            if (min == ptri->vertex[j].z) {
                ptri->z_min_idx = j;
            }
            if (max == ptri->vertex[j].z) {
                ptri->z_max_idx = j;
            }
        }
        ptri++;
    }

    tmp = (bbox->sup.x - bbox->inf.x) * 0.01f;
    bbox->sup.x += tmp;
    bbox->inf.x -= tmp;
    tmp = (bbox->sup.y - bbox->inf.y) * 0.01f;
    bbox->sup.y += tmp;
    bbox->inf.y -= tmp;
    tmp = (bbox->sup.z - bbox->inf.z) * 0.01f;
    bbox->sup.z += tmp;
    bbox->inf.z -= tmp;
}

/*
================
cors_CheckInnerVertex

Not called. Returns 1 if p is in the rectangle, seen from above
================
*/
static BOOL cors_CheckInnerVertex(MagVec *start, MagVec *range, MagVec *p)
{
    if (p->x >= start->x && p->x <= start->x + range->x && p->z >= start->z && p->z <= start->z + range->z) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
cors_CheckSquareTriangle

Returns 1 if a triangle and a rectangle touch each other, seen from above: neither may have a side with the other wholly
outside of it
================
*/
int cors_CheckSquareTriangle(MagVec *start, MagVec *len, MagVec *tp0, MagVec *tp1, MagVec *tp2)
{
    MagVec sp[4];
    MagVec tp[3];
    MagVec v1;
    MagVec v2;
    int i;
    int j;
    float min;
    float max;

    SET_VECTOR(&sp[0], start->x, 0.0f, start->z);
    SET_VECTOR(&sp[1], start->x + len->x, 0.0f, start->z);
    SET_VECTOR(&sp[2], start->x + len->x, 0.0f, start->z + len->z);
    SET_VECTOR(&sp[3], start->x, 0.0f, start->z + len->z);

    min = MIN(sp[0].x, sp[3].x);
    max = MAX(sp[1].x, sp[2].x);
    if ((tp0->x < min && tp1->x < min && tp2->x < min) || (tp0->x > max && tp1->x > max && tp2->x > max)) {
        return 0;
    }

    min = MIN(sp[0].z, sp[1].z);
    max = MAX(sp[2].z, sp[3].z);
    if ((tp0->z < min && tp1->z < min && tp2->z < min) || (tp0->z > max && tp1->z > max && tp2->z > max)) {
        return 0;
    }

    // the corners in the same direction as the rectangle's
    RwV3dSub(&v1, tp1, tp0);
    RwV3dSub(&v2, tp2, tp1);
    if (v1.x * v2.z - v1.z * v2.x < 0.0f) {
        tp[0] = *tp2;
        tp[1] = *tp1;
        tp[2] = *tp0;
    } else {
        tp[0] = *tp0;
        tp[1] = *tp1;
        tp[2] = *tp2;
    }

    for (i = 0; i < 4; i++) {
        RwV3dSub(&v1, &sp[(i + 1) & 3], &sp[i]);
        for (j = 0; j < 3; j++) {
            RwV3dSub(&v2, &tp[j], &sp[i]);
            if (!(v1.x * v2.z - v1.z * v2.x < 0.0f)) {
                break;
            }
        }
        if (j >= 3) {
            return 0;
        }
    }

    for (j = 0; j < 3; j++) {
        RwV3dSub(&v1, &tp[(j + 1) % 3], &tp[j]);
        for (i = 0; i < 4; i++) {
            RwV3dSub(&v2, &sp[i], &tp[j]);
            if (!(v1.x * v2.z - v1.z * v2.x < 0.0f)) {
                break;
            }
        }
        if (i >= 4) {
            return 0;
        }
    }
    return 1;
}

/*
================
cors_ReadCheckTriangleData

Copies a layer's triangles to cors_chktri_buf, sorted into the 8 x 8 boxes of its area. One that touches several boxes is
there several times. Fewer than 8 triangles all go into the first box.

triarry points to bare corners, CorsClsVert, until CORS_MoveClsBuf makes CKTRIANGLEs of them
================
*/
static void cors_ReadCheckTriangleData(int layer_idx)
{
    LAYER_DATA *layer;
    RpGeometry *geo;
    RpTriangle *rptri;
    RpTriangle *tmptri;    // unused in the original as well: the debug info and the stack frame have it
    RpMorphTarget *morph;
    RwV3d *verts;
    RwV3d *tmpv;    // unused as well
    int tri_num;
    int count;
    int i;
    int j;
    int p;
    int q;
    int x;
    int z;
    int pcnt;
    int s;
    MagVec *tvec;    // unused as well
    MagVec start_pos;
    int mt;

    layer = &cors_layerdata[layer_idx];
    geo = RpAtomicGetGeometry(layer->atomic);
    morph = RpGeometryGetMorphTarget(geo, 0);
    verts = RpMorphTargetGetVertices(morph);
    rptri = RpGeometryGetTriangles(geo);
    tri_num = RpGeometryGetNumTriangles(geo);

    mt = MEM_SetType(MEM_TYPE_CORS_CLS);
    MEM_SetType(mt);
    cors_chktri[layer_idx] = cors_chktri_buf;
    pcnt = 0;
    if (tri_num < 8) {
        for (z = 0; z < 8; z++) {
            for (x = 0; x < 8; x++) {
                layer->divb[x][z].triarry = NULL;
                layer->divb[x][z].num = 0;
            }
        }
        layer->divb[0][0].triarry = (CKTRIANGLE *) &cors_chktri[layer_idx][pcnt];
        layer->divb[0][0].num = tri_num;
        layer->divb[0][0].bbox = layer->bbox;
        layer->div_len.x = fabsf(layer->bbox.sup.x - layer->bbox.inf.x);
        layer->div_len.z = fabsf(layer->bbox.sup.z - layer->bbox.inf.z);
        for (i = 0; i < tri_num; i++) {
            for (j = 0; j < 3; j++) {
                memcpy(cors_chktri[layer_idx][pcnt].vertex[j], &verts[rptri[i].vertIndex[j]],
                        sizeof(cors_chktri[layer_idx][pcnt].vertex[j]));
            }
            pcnt++;
            if (cors_chkpoly_count + pcnt >= 29000) {
                // nothing under this test in the release
            }
        }
    } else {
        layer->div_len.x = fabsf(layer->bbox.sup.x - layer->bbox.inf.x) / 8.0f;
        layer->div_len.z = fabsf(layer->bbox.sup.z - layer->bbox.inf.z) / 8.0f;
        start_pos.z = layer->bbox.inf.z;
        for (z = 0; z < 8; z++) {
            start_pos.x = layer->bbox.inf.x;
            for (x = 0; x < 8; x++) {
                count = 0;
                layer->divb[x][z].triarry = (CKTRIANGLE *) &cors_chktri[layer_idx][pcnt];
                for (p = 0; p < tri_num; p++) {
                    if (cors_CheckSquareTriangle(&start_pos, &layer->div_len, &verts[rptri[p].vertIndex[0]],
                            &verts[rptri[p].vertIndex[1]], &verts[rptri[p].vertIndex[2]])) {
                        count++;
                        for (q = 0; q < 3; q++) {
                            memcpy(cors_chktri[layer_idx][pcnt].vertex[q], &verts[rptri[p].vertIndex[q]],
                                    sizeof(cors_chktri[layer_idx][pcnt].vertex[q]));
                        }
                        pcnt++;
                        if (cors_chkpoly_count + pcnt >= 29000) {
                            // nothing under this test in the release
                        }
                    }
                }

                if (count) {
                    layer->divb[x][z].num = count;
                } else {
                    layer->divb[x][z].num = 0;
                }
                start_pos.x += layer->div_len.x;
            }
            start_pos.z += layer->div_len.z;
        }
    }
    s = pcnt * sizeof(CorsClsVert);
    s = (s + 16) & ~0xF;
    if (s > 0x88000) {
        // nothing under this test in the release
    }

    cors_chkpoly_count += pcnt;
    chkpoly_count[layer_idx] = pcnt;
    cors_chktri_buf = (char *) cors_chktri_buf + s;
}

/*
================
cors_DestroyClumpCB
================
*/
static RpClump *cors_DestroyClumpCB(RpClump *clump, void *data)
{
    RpWorldRemoveClump(RpClumpGetWorld(clump), clump);
    RpClumpDestroy(clump);

    return clump;
}

/*
================
cors_RemoveClumpCB
================
*/
RpClump *cors_RemoveClumpCB(RpClump *clump, void *data)
{
    RpWorldRemoveClump(RpClumpGetWorld(clump), clump);

    return clump;
}

/*
================
cors_DestroyLightCB

Removes a light from its world and destroys it
================
*/
static RpLight *cors_DestroyLightCB(RpLight *light, void *data)
{
    RwFrame *frame;

    frame = RpLightGetFrame(light);
    if (frame) {
        RwFrameDestroy(frame);
    }
    RpWorldRemoveLight(RpLightGetWorld(light), light);
    RpLightDestroy(light);
    printf("--- light removed...\n");

    return light;
}

/*
================
cors_RemoveLightCB

Removes a light from its world, but doesn't destroy it
================
*/
RpLight *cors_RemoveLightCB(RpLight *light, void *data)
{
    RwFrame *frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    RpWorldRemoveLight(RpLightGetWorld(light), light);
    printf("--- light removed...\n");

    return light;
}

/*
================
cors_checkMaterialCB

Makes a material white, but keeps its alpha
================
*/
static RpMaterial *cors_checkMaterialCB(RpMaterial *mat, void *data)
{
    RwTexture *texture;
    RwChar *texname;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwRGBA *col;
    RwRGBA col2;

    texture = RpMaterialGetTexture(mat);
    if (texture) {
        col = RpMaterialGetColor(mat);

        col2.red = 255;
        col2.green = 255;
        col2.blue = 255;

        col2.alpha = col->alpha;
        RpMaterialSetColor(mat, &col2);
        RwTextureSetFilterMode(texture, rwFILTERLINEAR);
    } else {
        col = RpMaterialGetColor(mat);

        col2.red = 255;
        col2.green = 255;
        col2.blue = 255;
        col2.alpha = col->alpha;
        RpMaterialSetColor(mat, &col2);
    }

    return mat;
}

/*
================
cors_BspRead

Reads the world of a hole, without its lights
================
*/
static RpWorld *cors_BspRead(RwMemory *mem, int course, int hole)
{
    RwStream *stream;
    RpWorld *world;
    RwV3d *v;
    RwBBox *bbox;
    char tmpfile[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;    // unused as well

    printf(" -------------  Read World....  ---------------- \n");

    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, mem);
    world = GLB_world;
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
            world = RpWorldStreamRead(stream);
            TEX_ChangeBsp(world, cors_tex_conv_tbl[course][hole]);
        } else {
            // nothing under this test in the release
        }

        MAGSYS_RwStreamClose(stream, NULL);
        RpWorldForAllLights(world, cors_DestroyLightCB, NULL);
    }
    v = RpWorldGetOrigin(world);
    printf("World Clumps %d\n", RpWorldGetNumClumps(world));
    printf("World Materials %d\n", RpWorldGetNumMaterials(world));
    printf("World Origin (%f %f %f)\n", v->x, v->y, v->z);
    bbox = RpWorldGetBBox(world);
    printf("BBox inf (%f %f %f)\n", bbox->inf.x, bbox->inf.y, bbox->inf.z);
    printf("     sup (%f %f %f)\n", bbox->sup.x, bbox->sup.y, bbox->sup.z);
    printf("RpWorldColored %x\n", RpWorldGetFlags(world));
    RpWorldForAllMaterials(world, cors_checkMaterialCB, NULL);

    return world;
}

/*
================
cors_InitModel

Destroys the old hole and makes the new one of the file at startaddr. With mrg_flag 0 the file is read to there first.
Returns the world.

BUG: nothing stops count at the end of cors_layerdata, which has 80 places
================
*/
static RpWorld *cors_InitModel(char *filename, u_long128 *startaddr, int course, int hole, int mrg_flag)
{
    RpWorld *world;
    char *moji;
    char attr_char[8];
    u_long128 *addr;
    u_long128 *tmpaddr;
    RwStream *stream;
    int i;
    int count;
    int rvcount;
    int attr;
    int type;
    int len;
    int mt;
    int tree_type_cnt;
    int attr_array[100];
    int type_array[100];
    RwV3d org;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RpClump *clump;
    RwMemory Memory;
    char tmpfile[128];
    char tmppath[128];
    u_int size;

    stream = NULL;

    if (GLB_world) {
        printf(" -------------  Destroy World....<Start>  ---------------- \n");
        RpWorldForAllClumps(GLB_world, cors_RemoveClumpCB, NULL);
        RpWorldDestroy(GLB_world);
        cors_DestroyClump();
        LGT_DestroyAll();
        for (i = 0; i < 10; i++) {
            RwResourcesEmptyArena();
            UTL_WaitVSync(1);
        }

        MEM_FreeAll(-1, MEM_TYPE_CORS_BLOCK);
        printf(" -------------  Destroy World....<End>  ---------------- \n");
    }

    printf("\n< 1 >\n");
    TEX_ReInit();
    TEX_Read(cors_tex_conv_tbl[course][hole], rwFILTERLINEAR, 1.0f);
    UTL_InitDmyFileList(256);
    TEX_AddDmyFileList(cors_tex_conv_tbl[course][hole]);
    UTL_SetDmyFileList();
    addr = startaddr;
    strcpy(tmpfile, "cdrom0:/");
    strcat(tmpfile, filename);
    if (!mrg_flag) {
        size = MAGSYS_LoadFile(tmpfile, startaddr, 1);
        if (size > 0x258000) {
            printf("!!!!!!!!!!!!!Course Pak File Size Limit Over!!!!!!!!!!!!!!!!\n");
        }
    }
    printf("cors Model path %s \n", tmpfile);
    MAGSYS_SetTextureAndFilePath(tmppath, filename);

    cors_chkpoly_count = 0;

    // the world
    addr++;
    tmpaddr = addr + *(u_int *) addr / 16 + 1;
    Memory.start = (RwUInt8 *) (addr + 1);
    Memory.length = (int) tmpaddr - (int) (addr + 1);
    printf("\n< 2 >\n");
    world = cors_BspRead(&Memory, course, hole);
    printf("\n< 3 >\n");

    addr += *(u_int *) addr / 16 + 1;
    tmpaddr = addr + *(u_int *) addr / 16 + 1;
    addr += *(u_int *) addr / 16 + 1;

    // the names
    mt = MEM_SetType2(MEM_TYPE_CORS_PAK);
    moji = (char *) (addr + 1);
    addr += *(u_int *) addr / 16 + 1;
    count = 0;
    tree_type_cnt = 0;
    rvcount = 0;

    while (1) {
        sscanf(moji, "%s\n", attr_char);
        attr_char[3] = '\0';
        if (!strncmp(attr_char, "end", 3)) {
            break;
        }
        type = 0;
        attr = ATTR_OB;

        for (i = 0;; i++) {
            len = strlen(cors_attr_name_tbl[i].name);
            if (len == 0) {
                printf("- - - - '%s' not found - - - -\n", attr_char);
                break;
            }

            if (!strncmp(attr_char, cors_attr_name_tbl[i].name, len)) {
                attr = cors_attr_name_tbl[i].attr;
                break;
            }
        }

        if (attr == ATTR_WOOD3D) {    // the trees
            type = attr_char[2];
        }
        attr_array[count] = attr;
        type_array[count] = type;
        if (attr == ATTR_BG1 || attr == ATTR_BG2 || attr == ATTR_BG3 || attr == ATTR_WATERANM || attr == ATTR_SEAANM
                || attr == ATTR_STORM || attr == ATTR_ETCHARD || attr == ATTR_ETCNORM || attr == ATTR_ETCSOFT || attr == ATTR_ETCOB) {
            // nothing under this test in the release
        }

        printf("%d attr %s(%d)\n", count, attr_char, attr);
        moji += 4;
        count++;
    }
    for (; count < 100; count++) {
        attr_array[count] = -1;
    }

    // the models
    cors_max_y = 0.0f;
    count = 0;
    while (*(u_int *) addr != 0xFFFFFFFF) {
        attr = attr_array[count];

        tmpaddr = addr + *(u_int *) addr / 16 + 1;
        Memory.start = (RwUInt8 *) (addr + 1);
        Memory.length = (int) tmpaddr - (int) (addr + 1);
        stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &Memory);
        if (stream) {
            clump = NULL;
            if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
                clump = RpClumpStreamRead(stream);
            } else {
                // nothing under this test in the release
            }

            if (clump) {
                AutoPick(clump);
                if (attr == ATTR_CUP) {
                    cors_SetCupPosition(&PickBox);
                }
            } else {
                // nothing under this test in the release
            }

            MAGSYS_RwStreamClose(stream, NULL);
            cors_layerdata[count].clump = clump;
            cors_layerdata[count].atomic = PickedAtomic;
            cors_layerdata[count].bbox = PickBox;
            cors_layerdata[count].attr = attr_array[count];
            cors_layerdata[count].type = type_array[count];
            cors_chktri[count] = NULL;
            if (CLS_IsClsAttr(attr)) {
                cors_ReadCheckTriangleData(count);
            } else {
                cors_layerdata[count].div_len.x = cors_layerdata[count].div_len.z = -1.0f;
                cors_layerdata[count].divb[0][0].triarry = NULL;
                cors_layerdata[count].divb[0][0].num = 0;
            }
            if (attr == ATTR_WOOD || attr == ATTR_WOOD3D) {
                TEX_ChangeClump(clump, cors_tex_conv_tbl[course][hole]);
                TEX_ReleaseVirtual();

                addr += *(u_int *) addr / 16 + 1;
                // the places of the trees
                size = *(u_int *) addr;
                cors_layerdata[count].RvxData = UTL_MemAlloc(-1, MEM_TYPE_RVX, size);
                memcpy(cors_layerdata[count].RvxData, addr + 1, size);
            } else {
                // the model is only kept if it is drawn as a layer. guess: the others are in the world's picture
                if (attr != ATTR_FAIRWAY && attr != ATTR_GREEN && attr != ATTR_PIN && attr != ATTR_BG1 && attr != ATTR_BG2
                        && attr != ATTR_BG3 && attr != ATTR_CLOUD && attr != ATTR_WATER && attr != ATTR_WATERANM && attr != ATTR_SEA
                        && attr != ATTR_SEAANM && attr != ATTR_STORM && attr != ATTR_ETCHARD && attr != ATTR_ETCNORM
                        && attr != ATTR_ETCSOFT && attr != ATTR_ETCOB) {
                    RpClumpDestroy(clump);
                    cors_layerdata[count].clump = NULL;
                } else {
                    if (attr == ATTR_FAIRWAY || attr == ATTR_GREEN || attr == ATTR_WATERANM || attr == ATTR_STORM
                            || attr == ATTR_ETCHARD || attr == ATTR_ETCNORM || attr == ATTR_ETCSOFT || attr == ATTR_ETCOB) {
                        TEX_ChangeClump(clump, cors_tex_conv_tbl[course][hole]);
                        TEX_ReleaseVirtual();
                    }

                    if (attr == ATTR_CLOUD || attr == ATTR_WATERANM || attr == ATTR_SEAANM || attr == ATTR_STORM) {
                        if (!ANM_ClumpForAllFramesAddSequences(clump)) {
                            // nothing under this test in the release
                        } else if (!RpAnimClumpStartSequence(clump, "default", 1, 0, 0.0f)) {
                            printf("- - - - Cloud Anim Start Error!! - - - -\n");
                        }
                    }
                }

                cors_layerdata[count].RvxData = NULL;
            }
            count++;
            if (count >= 79) {
                // nothing under this test in the release
            }
        }

        addr += *(u_int *) addr / 16 + 1;
    }
    printf("\n< 4 >\n");
    MEM_SetType2(mt);

    cors_layernum = count;
    cors_layerdata[count].clump = NULL;
    cors_layerdata[count].atomic = NULL;
    cors_layerdata[count].RvxData = NULL;
    cors_layerdata[count].attr = -1;

    UTL_TermDmyFileList();

    printf("\n[[[[[[[[ object_count   %d ]]]]]]\n\n", count);
    printf("\n[[[[[[[[ chkpoly_count   %d ]]]]]]\n\n", cors_chkpoly_count);
    printf("\n< 5 >\n");

    return world;
}

// the files of the holes, by course
static char *pakfile[3][18] = {
    {
        "rwcourse/c1h1/crc1h1.pak", "rwcourse/c1h2/crc1h2.pak", "rwcourse/c1h3/crc1h3.pak",
        "rwcourse/c1h4/crc1h4.pak", "rwcourse/c1h5/crc1h5.pak", "rwcourse/c1h6/crc1h6.pak",
        "rwcourse/c1h7/crc1h7.pak", "rwcourse/c1h8/crc1h8.pak", "rwcourse/c1h9/crc1h9.pak",
        "rwcourse/c1ha/crc1ha.pak", "rwcourse/c1hb/crc1hb.pak", "rwcourse/c1hc/crc1hc.pak",
        "rwcourse/c1hd/crc1hd.pak", "rwcourse/c1he/crc1he.pak", "rwcourse/c1hf/crc1hf.pak",
        "rwcourse/c1hg/crc1hg.pak", "rwcourse/c1hh/crc1hh.pak", "rwcourse/c1hi/crc1hi.pak"
    },
    {
        "rwcourse/c2h1/crc2h1.pak", "rwcourse/c2h2/crc2h2.pak", "rwcourse/c2h3/crc2h3.pak",
        "rwcourse/c2h4/crc2h4.pak", "rwcourse/c2h5/crc2h5.pak", "rwcourse/c2h6/crc2h6.pak",
        "rwcourse/c2h7/crc2h7.pak", "rwcourse/c2h8/crc2h8.pak", "rwcourse/c2h9/crc2h9.pak",
        "rwcourse/c2ha/crc2ha.pak", "rwcourse/c2hb/crc2hb.pak", "rwcourse/c2hc/crc2hc.pak",
        "rwcourse/c2hd/crc2hd.pak", "rwcourse/c2he/crc2he.pak", "rwcourse/c2hf/crc2hf.pak",
        "rwcourse/c2hg/crc2hg.pak", "rwcourse/c2hh/crc2hh.pak", "rwcourse/c2hi/crc2hi.pak"
    },
    {
        "rwcourse/c3h1/crc3h1.pak", "rwcourse/c3h2/crc3h2.pak", "rwcourse/c3h3/crc3h3.pak",
        "rwcourse/c3h4/crc3h4.pak", "rwcourse/c3h5/crc3h5.pak", "rwcourse/c3h6/crc3h6.pak",
        "rwcourse/c3h7/crc3h7.pak", "rwcourse/c3h8/crc3h8.pak", "rwcourse/c3h9/crc3h9.pak",
        "rwcourse/c3ha/crc3ha.pak", "rwcourse/c3hb/crc3hb.pak", "rwcourse/c3hc/crc3hc.pak",
        "rwcourse/c3hd/crc3hd.pak", "rwcourse/c3he/crc3he.pak", "rwcourse/c3hf/crc3hf.pak",
        "rwcourse/c3hg/crc3hg.pak", "rwcourse/c3hh/crc3hh.pak", "rwcourse/c3hi/crc3hi.pak"
    }
};

/*
================
CORS_DataChange

Loads a hole and returns its world, or NULL if it is there already. With mrg_flag the file is in memory. The triangles for
hit tests go to tmp_cls_buf
================
*/
RpWorld *CORS_DataChange(int courseNo, int holeNo, int mrg_flag, void *tmp_cls_buf, int tmp_cls_buf_size)
{
    char fname[128];
    char fname2[128];
    int i;
    int mt;
    int mt2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float tmp;    // unused as well
    RpWorld *world;

    if (course_old == courseNo && hole_old == holeNo) {
        return NULL;
    }
    mt = MEM_SetType(MEM_TYPE_CORS_DATA);
    if (!mrg_flag) {
        cors_data_addr = UTL_MemAlloc(-1, MEM_TYPE_CORS_DATA, 0x258000);
    }
    if (hole_old != -1) {
        MEM_FreeAll(-1, MEM_TYPE_RVX);
    }
    course_old = courseNo;
    hole_old = holeNo;
    strcpy(fname, pakfile[courseNo][holeNo]);
    strcpy(fname2, "cdrom0:/");
    strcat(fname2, fname);

    // the folder alone
    i = strlen(fname2) - 1;
    for (; i > 0; i--) {
        if (fname2[i] == '/') {
            fname2[i + 1] = '\0';
            break;
        }
    }

    TEX_SetPath(fname2);
    if (mrg_flag) {
        cors_data_addr = MAGSYS_GetMrgFileAdr(fname);
    }

    printf("-- cors_InitModel Start\n");
    cors_chktri_buf = tmp_cls_buf;
    world = cors_InitModel(fname, cors_data_addr, courseNo, holeNo, mrg_flag);
    if ((char *) tmp_cls_buf + tmp_cls_buf_size < (char *) cors_chktri_buf) {
        // nothing under this test in the release
    }

    printf("-- cors_InitModel End\n");
    if (!mrg_flag) {
        MEM_Free(cors_data_addr);
    }

    MEM_SetType(mt);

    return world;
}

/*
================
cors_SetCupPosition

Takes the middle of the cup's model, at the height of its rim
================
*/
static void cors_SetCupPosition(RwBBox *box)
{
    int w;
    int h;
    int w1;

    w = box->sup.x - box->inf.x;
    w1 = box->sup.z - box->inf.z;
    h = box->sup.y - box->inf.y;

    cors_cup_pos.x = (box->inf.x + box->sup.x) / 2.0f;
    cors_cup_pos.y = box->sup.y;
    cors_cup_pos.z = (box->inf.z + box->sup.z) / 2.0f;
    printf("CupPosition X:%f  Y%f  Z:%f  Width:%d %d Height:%d\n", cors_cup_pos.x, cors_cup_pos.y, cors_cup_pos.z, w,
            w1, h);
}

/*
================
CORS_GetCupPosition
================
*/
void CORS_GetCupPosition(MagVec *dst)
{
    *dst = cors_cup_pos;
}

/*
================
CORS_GetLayerData
================
*/
LAYER_DATA *CORS_GetLayerData(int obj_no)
{
    return &cors_layerdata[obj_no];
}

/*
================
CORS_GetLayerNum
================
*/
int CORS_GetLayerNum(void)
{
    return cors_layernum;
}

/*
================
CORS_GetTeeXZ

Has no effect: dst is only a copy. guess: a bug, it was meant to give the place of the tee
================
*/
void CORS_GetTeeXZ(MagVec dst, int course)
{
    dst.x = 0.0f;
    dst.y = 0.0f;
    dst.z = 0.0f;
}

/*
================
CORS_Term
================
*/
void CORS_Term(void)
{
    cors_DestroyClump();
    RpWorldForAllLights(GLB_world, cors_RemoveLightCB, NULL);
    RpWorldForAllClumps(GLB_world, cors_DestroyClumpCB, NULL);
    RpWorldDestroy(GLB_world);
    RwResourcesEmptyArena();
}

/*
================
CORS_SetPinDrawSw
================
*/
void CORS_SetPinDrawSw(int sw)
{
    cors_pin_draw_sw = sw;
}

/*
================
CORS_GetTreeKind
================
*/
int CORS_GetTreeKind(int tree_name_idx, int idx)
{
    return cors_tree_rnd_tbl[tree_name_idx][idx];
}

/*
================
CORS_GetTreeDrwCnt

Not called
================
*/
int CORS_GetTreeDrwCnt(void)
{
    return cors_tree_drw_cnt;
}

/*
================
CORS_GetAttrNameStr
================
*/
char *CORS_GetAttrNameStr(int attr)
{
    return cors_attr_str_tbl[attr];
}

/*
================
CORS_SetClsBuf
================
*/
void CORS_SetClsBuf(void *buf)
{
    cors_cls_buf = buf;
}

/*
================
CORS_MoveClsBuf

Makes the CKTRIANGLEs of all layers in the buffer of CORS_SetClsBuf, and prepares the layers and trees for hit tests.

BUG: cors_max_y gets the greatest z, not y
================
*/
void CORS_MoveClsBuf(void)
{
    LAYER_DATA *layer;
    int i;
    int j;
    int n;
    int x;
    int z;
    int top;
    void *buf;
    CKTRIANGLE *tri;

    cors_max_y = 0.0f;
    buf = cors_cls_buf;
    for (i = 0; i < cors_layernum; i++) {
        if (cors_chktri[i]) {
            n = chkpoly_count[i];
            if (n > 0) {
                tri = buf;
                for (j = 0; j < n; j++, tri++) {
                    memcpy(tri, &cors_chktri[i][j], sizeof(CorsClsVert));
                }

                top = (int) cors_chktri[i];
                layer = &cors_layerdata[i];
                if (layer->div_len.x >= 0.0f) {
                    for (z = 0; z < 8; z++) {
                        for (x = 0; x < 8; x++) {
                            if (layer->divb[x][z].triarry) {
                                // the same place in the new buffer
                                j = ((int) layer->divb[x][z].triarry - top) / sizeof(CorsClsVert);
                                layer->divb[x][z].triarry = (CKTRIANGLE *) buf + j;
                                cors_RecalcBBox(&layer->divb[x][z]);
                                if (layer->divb[x][z].bbox.sup.z > cors_max_y) {
                                    cors_max_y = layer->divb[x][z].bbox.sup.z;
                                }
                            }
                        }
                    }
                }
                buf = tri;
            }
        }
    }
    CLS_SetMaxHeight(cors_max_y);
    CLS_SetLayer();
    cors_RndTree(cors_layernum);
}

/*
================
CORS_DrwKusa

Draws the 9 tufts of grass. Each moves at a speed of its own
================
*/
void CORS_DrwKusa(void)
{
    int j;
    MagVec *tp;
    float x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float z;    // unused as well
    float w;    // unused as well
    RwFrame *frame;
    MagMtx *mtx;

    tp = kusa_p;
    frame = RpClumpGetFrame(kusa_clump);
    mtx = RwFrameGetMatrix(frame);
    for (j = 0; j < 9; j++, tp++) {
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        UTL_Translate(mtx, tp);
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpAnimClumpStopSequence(kusa_clump, "default");
        if (!RpAnimClumpStartSequence(kusa_clump, "default", 1, 0, kusa_t[j])) {
            printf("$$$$$$$$ anim start error $$$\n");
        }
        RwFrameUpdateObjects(frame);
        RpBoneClumpSkinUpdate(kusa_clump);
        UTL_Scale(mtx, 0.04f);
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpClumpRender(kusa_clump);
        kusa_t[j] += j % 5 * 0.01f + 0.1f;
        while (kusa_t[j] >= kusa_anm_max_frame) {
            kusa_t[j] -= kusa_anm_max_frame;
        }
    }
}

/*
================
CORS_SetKusa

Puts the 9 tufts of grass around p in rows of about 3, some 0.15 apart
================
*/
void CORS_SetKusa(MagVec *p)
{
    int j;
    MagVec *tp;
    float x;
    float z;
    float w;

    tp = kusa_p;
    w = sqrtf(9.0f) * 0.15f;
    x = z = 0.0f;
    for (j = 0; j < 9; j++, tp++) {
        tp->x = x + p->x - w * 0.5f;
        tp->z = z + p->z - w * 0.5f;
        x += (RND_Generate(0) % 200 - 100) * 0.0001f + 0.15f;
        if (x > w) {
            x -= w;
            z += (RND_Generate(0) % 200 - 100) * 0.0001f + 0.15f;
        }
        tp->y = CLS_GetPlayerHeight(NULL, tp, 0.0f);
        printf("kusa(%3d) --- (%8.3f %8.3f %8.3f)\n", j, tp->x, tp->y, tp->z);
        kusa_t[j] = RND_Generate(0) % 100 / 100.0f;
    }
}

/*
================
cors_KusaAnimSequenceCB
================
*/
RpAnimClumpSequence *cors_KusaAnimSequenceCB(RpAnimClumpSequence *sequence, RwBool active, void *data)
{
    kusa_anm_max_frame = sequence->duration;
    return sequence;
}

/*
================
CORS_ReadKusa
================
*/
void CORS_ReadKusa(void)
{
    static char *kusa_fname = "kusa.dff";
    char tmpfile[128];
    RwStream *stream;
    int i;
    RwMemory memory;

    kusa_clump = NULL;
    MAGSYS_SetTextureAndFilePath(tmpfile, kusa_fname);
    memory.start = MAGSYS_GetMrgFileAdr(kusa_fname);
    memory.length = 0x20000;
    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
    if (!stream) {
        return;
    }
    printf("))) Kusa Stream Open (((\n");
    if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
        printf("))) Kusa Stream Read (((\n");
        kusa_clump = RpClumpStreamRead(stream);
    }
    if (kusa_clump) {
        if (!ANM_ClumpForAllFramesAddSequences(kusa_clump)) {
            // nothing under this test in the release
        }
        if (!RpBoneClumpInitialize(kusa_clump)) {
            printf("$$$$$$$$ kusa bone initialize error $$$\n");
        }
    }
    kusa_anm_max_frame = 0.0f;
    RpAnimClumpForAllSequences(kusa_clump, cors_KusaAnimSequenceCB, NULL);
    RpAnimClumpStartSequence(kusa_clump, "default", 1, 0, 0.0f);
    RwFrameUpdateObjects(RpClumpGetFrame(kusa_clump));
    RpBoneClumpSkinUpdate(kusa_clump);
    printf("@@@@@@@@ <%s> read ok...\n", tmpfile);
    MAGSYS_RwStreamClose(stream, tmpfile);
    for (i = 0; i < 9; i++) {
        SET_VECTOR(&kusa_p[i], 0.0f, -100.0f, 0.0f);
    }
}

/*
================
cors_IsTeiboku
================
*/
static int cors_IsTeiboku(int type)
{
    if (type == 't' || type == 'r' || type == 'u' || type == 'o' || type == 'v') {
        return 1;
    } else {
        return 0;
    }
}

/*
================
CORS_SetFogSw

0 switches the fog off
================
*/
void CORS_SetFogSw(int sw)
{
    cors_fog_disable = !sw;
}

/*
================
CORS_SetThunderSw
================
*/
void CORS_SetThunderSw(int sw)
{
    cors_thunder_sw = sw;
}
