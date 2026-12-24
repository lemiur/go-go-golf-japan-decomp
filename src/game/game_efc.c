// game_efc.c -- the sand or grass that a shot throws up: 100 small pictures that fly for 50 frames
//
// game_EfcInitEffect gets them ready before a shot from sand or rough, game_EfcStartEffect lets them go at the impact.

#include "common.h"

static int efc_disp_flag = 0;
static int efc_grd_flag = 0;
static RwRaster *raster = NULL;    // the one in use, r_raster or b_raster
static RwRaster *r_raster = NULL;    // rough
static RwRaster *b_raster = NULL;    // bunker
static EFC_PRIM efc_prim[100];

/*
================
transpose_matrix

Sets dst to src with its rotation turned over. pos stays as it is
================
*/
void transpose_matrix(MagMtx *dst, MagMtx *src)
{
    dst->right.x = src->right.x;
    dst->right.y = src->up.x;
    dst->right.z = src->at.x;
    dst->up.x = src->right.y;
    dst->up.y = src->up.y;
    dst->up.z = src->at.y;
    dst->at.x = src->right.z;
    dst->at.y = src->up.z;
    dst->at.z = src->at.z;
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
}

/*
================
move_poly

Works out where a picture is, on a straight line that leads three times as far as from src to dst in 50 frames.
BUG: from frame 26 on it is as far below src as it would be above it. It probably should have come down again
================
*/
void move_poly(GameInfo *game, EFC_PRIM *prim)
{
    float x;
    float y;
    float z;
    float speed;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec src;    // unused as well
    MagVec dst;    // unused as well

    x = (prim->dst.x - prim->src.x) / 50.0f * prim->timer * 3.0f;
    y = (prim->dst.y - prim->src.y) / 50.0f * prim->timer * 3.0f;
    z = (prim->dst.z - prim->src.z) / 50.0f * prim->timer * 3.0f;
    prim->vec.x = prim->src.x + x;
    prim->vec.z = prim->src.z + z;

    if (prim->timer < 26) {
        prim->vec.y = prim->src.y + y;
    } else {
        prim->vec.y = prim->src.y - y;
    }

    if (prim->timer >= 26) {
        prim->alpha -= 5;
        if (prim->alpha >= 256 || prim->alpha < 0) {
            prim->alpha = 0;
        }
    }

    if (prim->timer < 26) {
        prim->scale = (prim->timer + 25) * 0.01f;
    }
}

/*
================
draw_poly

guess: with mtx the picture was to face the camera. transpose_matrix leaves the flags of an identity matrix, and
RenderWare goes by them
================
*/
void draw_poly(GameInfo *game, EFC_PRIM *prim)
{
    MagMtx mtx;
    MagVec vec[4];
    RwV3d dst[4];    // not used for anything, nor is pt
    RwV3d *pt;
    Cam *cam;

    pt = dst;

    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    UTL_Transform(&mtx, &vec[0], &prim->vec);
    SET_VECTOR(&vec[1], vec[0].x, vec[0].y - prim->scale, vec[0].z);
    SET_VECTOR(&vec[2], vec[0].x + prim->scale, vec[0].y - prim->scale, vec[0].z);
    SET_VECTOR(&vec[3], vec[0].x + prim->scale, vec[0].y, vec[0].z);

    cam = CAM_GetCurrent();
    UTL_InitMatrix(&mtx);
    transpose_matrix(&mtx, &cam->inv_mtx);

    RwIm3DVertexSetPos(&prim->vert[0], vec[0].x, vec[0].y, vec[0].z);
    RwIm3DVertexSetPos(&prim->vert[1], vec[1].x, vec[1].y, vec[1].z);
    RwIm3DVertexSetPos(&prim->vert[2], vec[2].x, vec[2].y, vec[2].z);
    RwIm3DVertexSetPos(&prim->vert[3], vec[3].x, vec[3].y, vec[3].z);

    RwIm3DVertexSetRGBA(&prim->vert[0], 255, 255, 255, prim->alpha);
    RwIm3DVertexSetRGBA(&prim->vert[1], 255, 255, 255, prim->alpha);
    RwIm3DVertexSetRGBA(&prim->vert[2], 255, 255, 255, prim->alpha);
    RwIm3DVertexSetRGBA(&prim->vert[3], 255, 255, 255, prim->alpha);

    RwIm3DVertexSetU(&prim->vert[0], 0.0f);
    RwIm3DVertexSetV(&prim->vert[0], 0.0f);
    RwIm3DVertexSetU(&prim->vert[1], 0.0f);
    RwIm3DVertexSetV(&prim->vert[1], 1.0f);
    RwIm3DVertexSetU(&prim->vert[2], 1.0f);
    RwIm3DVertexSetV(&prim->vert[2], 1.0f);
    RwIm3DVertexSetU(&prim->vert[3], 1.0f);
    RwIm3DVertexSetV(&prim->vert[3], 0.0f);

    RwIm3DTransform(prim->vert, 4, &mtx, rwIM3D_VERTEXUV);

    RwIm3DRenderPrimitive(rwPRIMTYPETRIFAN);

    RwIm3DEnd();
}

/*
================
init_bunker_poly

Gives one picture of sand its start, the ball, and a random place to fly to.
BUG: mtx has no value before the rotation is combined with it, so the place is even more random than that
================
*/
void init_bunker_poly(GameInfo *game, EFC_PRIM *prim)
{
    float x;
    float y;
    float z;
    MagVec dst;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec src;    // unused as well
    MagVec tmp;
    MagVec tmp2;
    Ball *ball;
    MagMtx mtx;

    ball = &game->cur_plyr->ball;

    prim->alpha = RND_Generate(0) % 256;

    SET_VECTOR(&tmp, 0.0f, 0.0f, 0.0f);
    RwV3dAdd(&prim->src, &tmp, &ball->p);

    x = RND_Generate(0) % 256 / 255.0f - 0.2f;
    y = RND_Generate(0) % 256 / 255.0f + 0.2f;
    z = -(RND_Generate(0) % 256 * 5 / 255.0f);

    RwV3dSub(&tmp, &ball->drop_p, &ball->p);
    RwMatrixRotate(&mtx, &tmp, ball->theta, rwCOMBINEPRECONCAT);

    SET_VECTOR(&tmp2, x, y, z);
    RwV3dTransformPoints(&tmp2, &tmp2, 1, &mtx);
    RwV3dAdd(&prim->dst, &tmp2, &ball->p);

    prim->vec = prim->src;

    prim->scale = 0.0f;
    prim->timer = 0;
}

/*
================
init_rough_poly

Gives one picture of grass its start, the ball, and a random place to fly to.
BUG: mtx has no value before the rotation is combined with it, so the place is even more random than that
================
*/
void init_rough_poly(GameInfo *game, EFC_PRIM *prim)
{
    float x;
    float y;
    float z;
    MagVec dst;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec src;    // unused as well
    MagVec tmp;
    MagVec tmp2;
    Ball *ball;
    MagMtx mtx;

    ball = &game->cur_plyr->ball;

    prim->alpha = RND_Generate(0) % 256;

    SET_VECTOR(&tmp, 0.0f, 0.0f, 0.0f);
    RwV3dAdd(&prim->src, &tmp, &ball->p);

    x = RND_Generate(0) % 128 / 255.0f - 0.1f;
    y = RND_Generate(0) % 256 / 255.0f + 0.2f;
    z = -(RND_Generate(0) % 256 * 3 / 255.0f);

    RwV3dSub(&tmp, &ball->drop_p, &ball->p);
    RwMatrixRotate(&mtx, &tmp, ball->theta, rwCOMBINEPRECONCAT);

    SET_VECTOR(&tmp2, x, y, z);
    RwV3dTransformPoints(&tmp2, &tmp2, 1, &mtx);
    RwV3dAdd(&prim->dst, &tmp2, &ball->p);

    prim->vec = prim->src;

    prim->scale = 0.0f;
    prim->timer = 0;
}

/*
================
game_EfcInitEffect

Gets the pictures ready for the ground under the ball. On other ground there is no effect
================
*/
void game_EfcInitEffect(GameInfo *game)
{
    int i;

    efc_disp_flag = 0;
    memset(efc_prim, 0, sizeof(efc_prim));

    switch (game->cur_plyr->ball.shot_attr) {
    case ATTR_BUNKER:
        raster = b_raster;
        efc_grd_flag = 1;
        for (i = 0; i < 100; i++) {
            init_bunker_poly(game, &efc_prim[i]);
        }
        break;
    case ATTR_ROUGH:
    case ATTR_FOREST:
        raster = r_raster;
        efc_grd_flag = 1;
        for (i = 0; i < 100; i++) {
            init_rough_poly(game, &efc_prim[i]);
        }
        break;
    default:
        efc_grd_flag = 0;
        break;
    }
}

/*
================
game_EfcStartEffect
================
*/
void game_EfcStartEffect(void)
{
    efc_disp_flag = 1;
}

/*
================
game_EfcDrwEffect
================
*/
void game_EfcDrwEffect(GameInfo *game)
{
    int i;

    if (!(efc_disp_flag && efc_grd_flag)) {
        return;
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

    for (i = 0; i < 100; i++) {
        efc_prim[i].timer++;

        move_poly(game, &efc_prim[i]);
        draw_poly(game, &efc_prim[i]);
    }

    if (efc_prim[0].timer >= 50) {
        efc_disp_flag = 0;
    }
}

/*
================
game_EfcLoadData

Reads the course's picture of grass and the one of sand. Without them the game stops here
================
*/
void game_EfcLoadData(GameInfo *game)
{
    char path[128];
    char fname[16];
    char mfname[16];

    strcpy(path, "cdrom0:/");

    switch (game->course) {
    case 0:
        strcpy(fname, "ef_hrh1.bmp");
        strcpy(mfname, "ef_hrh1m.bmp");
        break;
    case 1:
        strcpy(fname, "ef_hrh2.bmp");
        strcpy(mfname, "ef_hrh2m.bmp");
        break;
    case 2:
        strcpy(fname, "ef_hrh3.bmp");
        strcpy(mfname, "ef_hrh3m.bmp");
        break;
    }
    UTL_ReadBmpTex(&r_raster, path, fname, mfname);
    if (!r_raster) {
        printf("EFFECT TEXTURE READ ERROR!!\n");
        for (;;) {
            ;
        }
    }
    strcpy(fname, "ef_bnk.bmp");
    strcpy(mfname, "ef_bnkm.bmp");
    UTL_ReadBmpTex(&b_raster, path, fname, mfname);
    if (!b_raster) {
        printf("EFFECT TEXTURE READ ERROR!!\n");
        for (;;) {
            ;
        }
    }
}

/*
================
game_EfcReleaseData
================
*/
void game_EfcReleaseData(void)
{
    if (r_raster) {
        RwRasterDestroy(r_raster);
        r_raster = NULL;
    }
    if (b_raster) {
        RwRasterDestroy(b_raster);
        b_raster = NULL;
    }
}
