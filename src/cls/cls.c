// cls.c -- hit tests against the ground and the trees of a hole
//
// The course is made of layers, one for each kind of ground: LAYER_DATA.attr says which (ATTR_... in library.h). A layer's
// triangles are sorted into 8 x 8 boxes. cors.c reads all this; cls_layer has the layers in the order of cls_priority_tbl.

#include "common.h"

static BOOL cls_CheckTriangle(Cls *cls, CKTRIANGLE *ckt);
static BOOL cls_CalcHitPoint(Cls *cls, CKTRIANGLE *ckt, MagVec *cross);
static void cls_SetBallGroundAttr(Cls *cls, MagVec *P1);

// by kind of ground: 2 can be stood on, 1 only stops a line (CLS_HitCheck), 0 isn't tested
static int cls_attr_tbl[] = {
    2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 0, 0, 2, 0, 0, 0, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 2, 2, 0, 0,
    0, 0, 0, 0, 0
};
// by kind of ground: where layers lie over each other, the one with the smaller number counts
static int cls_priority_tbl[] = {
    99, 11, 12, 17, 13, 19, 10, 7, 8, 6, 99, 99, 9, 99, 99, 99, 99, 0, 14, 18, 15, 5, 16, 1, 2, 3, 4, 99, 99, 99,
    99, 99, 99, 99, 99
};
static MagVec cls_ball_vec0;
static MagVec cls_ball_vec1;
static Cls tmp_cls;
static float cls_max_y;
static float cls_max_height;    // the height of the highest ground, 0 if it isn't known
static int cls_vertical;    // the line goes straight down or up
static ClsTreeSize cls_tree_size[8][5];
static int cls_cnt;    // never counted up in this release
static LAYER_DATA *cls_layer[80];

/*
================
cls_CheckGround

Tests the line from cls_ball_vec0 to cls_ball_vec1 against a layer. Returns 1 if it hits, with the highest place it hits in
cls
================
*/
static int cls_CheckGround(Cls *cls, LAYER_DATA *layer)
{
    RwBBox *pbbox;
    int j;
    int trinum;
    CKTRIANGLE *ckt;
    int flag;
    int out;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int p0_idx_x;
    int p0_idx_z;
    int p1_idx_x;
    int p1_idx_z;
    int idx_dx;
    int idx_dz;
    int x;
    int z;
    MagVec p_max;
    MagVec p_min;
    MagVec *p0;
    MagVec *p1;

    p0 = &cls_ball_vec0;
    p1 = &cls_ball_vec1;

    p_max.x = MAX(p0->x, p1->x);
    p_min.x = MIN(p0->x, p1->x);
    p_max.y = MAX(p0->y, p1->y);
    p_min.y = MIN(p0->y, p1->y);
    p_max.z = MAX(p0->z, p1->z);
    p_min.z = MIN(p0->z, p1->z);

    pbbox = &layer->bbox;
    flag = 0;
    if (p_max.z < pbbox->inf.z || p_min.z > pbbox->sup.z || p_max.y < pbbox->inf.y || p_min.y > pbbox->sup.y
            || p_max.x < pbbox->inf.x || p_min.x > pbbox->sup.x) {
        return 0;
    }
    if (layer->div_len.x <= 0.0f || layer->div_len.z <= 0.0f) {
        printf("^^^^^^^^^^^^ Div Len Error!!\n");
        return 0;
    }

    p0_idx_x = MIN(7, MAX(0, (int) ((p0->x - layer->bbox.inf.x) / layer->div_len.x)));
    p0_idx_z = MIN(7, MAX(0, (int) ((p0->z - layer->bbox.inf.z) / layer->div_len.z)));
    p1_idx_x = MIN(7, MAX(0, (int) ((p1->x - layer->bbox.inf.x) / layer->div_len.x)));
    p1_idx_z = MIN(7, MAX(0, (int) ((p1->z - layer->bbox.inf.z) / layer->div_len.z)));
    idx_dx = p0_idx_x <= p1_idx_x ? 1 : -1;
    idx_dz = p0_idx_z <= p1_idx_z ? 1 : -1;
    if (layer->attr == ATTR_TEE) {
        x = 0;    // has no effect
    }

    for (x = p0_idx_x;; x += idx_dx) {
        for (z = p0_idx_z;; z += idx_dz) {
            if ((trinum = layer->divb[x][z].num) > 0) {
                pbbox = &layer->divb[x][z].bbox;
                if (p_max.z < pbbox->inf.z || p_min.z > pbbox->sup.z || p_max.y < pbbox->inf.y
                        || p_min.y > pbbox->sup.y || p_max.x < pbbox->inf.x || p_min.x > pbbox->sup.x) {
                    // nothing under this test in the release
                } else {
                    ckt = layer->divb[x][z].triarry;
                    for (j = 0; j < trinum; j++, ckt++) {
                        if (cls_vertical) {
                            if (p0->x < ckt->vertex[ckt->x_min_idx].x || p0->x > ckt->vertex[ckt->x_max_idx].x
                                    || p0->z < ckt->vertex[ckt->z_min_idx].z || p0->z > ckt->vertex[ckt->z_max_idx].z) {
                                continue;
                            }
                        } else {
                            if (p_min.y > ckt->vertex[ckt->y_max_idx].y || p_min.x > ckt->vertex[ckt->x_max_idx].x
                                    || p_max.x < ckt->vertex[ckt->x_min_idx].x
                                    || p_min.z > ckt->vertex[ckt->z_max_idx].z
                                    || p_max.z < ckt->vertex[ckt->z_min_idx].z
                                    || p_max.y < ckt->vertex[ckt->y_min_idx].y) {
                                continue;
                            }
                        }

                        if (cls_CheckTriangle(cls, ckt)) {
                            flag = 1;
                        }
                    }
                }
            }
            if (z == p1_idx_z) {
                break;
            }
        }
        if (x == p1_idx_x) {
            break;
        }
    }
    return flag;
}

/*
================
cls_CheckTriangle

Tests the line against one triangle, from the front only: it has to start on the side that the normal points to and to end on
the other. Returns 1 if it hits higher than what is in cls
================
*/
static BOOL cls_CheckTriangle(Cls *cls, CKTRIANGLE *ckt)
{
    sceVu0FVECTOR cross;
    sceVu0FVECTOR v1;
    sceVu0FVECTOR v2;
    float in1;
    float in2;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    sceVu0SubVector(v2, &cls_ball_vec1.x, &ckt->vertex[0].x);
    v2[3] = 0.0f;
    in2 = sceVu0InnerProduct(&ckt->normal.x, v2);
    if (in2 > 0.0f) {
        return 0;
    }
    sceVu0SubVector(v1, &cls_ball_vec0.x, &ckt->vertex[0].x);
    v1[3] = 0.0f;
    in1 = sceVu0InnerProduct(&ckt->normal.x, v1);
    if (in1 < 0.0f) {
        return 0;
    }
    // where the line goes through the plane
    sceVu0ScaleVector(v1, &cls_ball_vec0.x, -in2);
    sceVu0ScaleVector(v2, &cls_ball_vec1.x, in1);
    sceVu0AddVector(v1, v1, v2);
    sceVu0DivVector(cross, v1, in1 - in2);

    if (cls_CalcHitPoint(cls, ckt, (MagVec *) cross)) {
        cls->tri = ckt;
        return 1;
    } else {
        return 0;
    }
}

/*
================
cls_CalcHitPoint

Says whether cross, a point in the triangle's plane, is inside the triangle and higher than cls_max_y, and then stores it in cls.
k1 and k2 count the triangle's two sides from vertex[0] that lead to it. They come from x and z, or from x and y if the
triangle stands upright
================
*/
static BOOL cls_CalcHitPoint(Cls *cls, CKTRIANGLE *ckt, MagVec *cross)
{
    MagVec chkvec[2];
    MagVec v1;
    float kei;
    float k1;
    float k2;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    RwV3dSub(&chkvec[0], &ckt->vertex[1], &ckt->vertex[0]);
    RwV3dSub(&chkvec[1], &ckt->vertex[2], &ckt->vertex[0]);

    RwV3dSub(&v1, cross, &ckt->vertex[0]);
    if (ckt->kei == 0.0f) {
        kei = chkvec[0].x * chkvec[1].y - chkvec[1].x * chkvec[0].y;
        if (kei == 0.0f) {
            return 0;
        }
        k1 = (v1.x * chkvec[1].y - v1.y * chkvec[1].x) / kei;
        if (k1 < ckt->clearance) {
            return 0;
        }
        k2 = (v1.y * chkvec[0].x - v1.x * chkvec[0].y) / kei;
    } else {
        k1 = (v1.x * chkvec[1].z - v1.z * chkvec[1].x) / ckt->kei;
        if (k1 < ckt->clearance) {
            return 0;
        }
        k2 = (v1.z * chkvec[0].x - v1.x * chkvec[0].z) / ckt->kei;
    }

    if (k2 < ckt->clearance) {
        return 0;
    }
    if (fabsf(k1) + fabsf(k2) > 1.0f - ckt->clearance) {
        return 0;
    }
    if (cross->y > cls_max_y) {
        cls->APos = *cross;
        cls->Normal = ckt->normal;
        cls_max_y = cross->y;
        return 1;
    } else {
        return 0;
    }
}

/*
================
CLS_GetPlayerHeight

Returns the height of the ground under or over Pos, up to y_range away; anywhere, if y_range is 0. Returns -10 if there is
none. Of several layers, the first in the order of cls_priority_tbl counts. cls gets the place and may be NULL
================
*/
float CLS_GetPlayerHeight(Cls *cls, MagVec *Pos, float y_range)
{
    int i;
    BOOL flag = 0;    // set, but never read
    MagVec Pos0;
    MagVec Pos1;
    MagVec BestPos;
    int attr;
    int skip_attr;
    short layernum;
    LAYER_DATA *layer;

    if (!cls) {
        cls = &tmp_cls;
        tmp_cls.layer = NULL;
        tmp_cls.tri = NULL;
    }
    Pos0 = *Pos;
    Pos1 = *Pos;
    SET_VECTOR(&cls->APos, 0.0f, -10.0f, 0.0f);
    cls_max_y = BestPos.y = -10000.0f;
    if (y_range <= 0.0f) {
        Pos0.y = 500.0f;
        Pos1.y = -5.0f;
    } else {
        Pos0.y += y_range;
        Pos1.y -= y_range;
    }
    cls_ball_vec0 = Pos0;
    cls_ball_vec1 = Pos1;
    cls_vertical = 1;

    layernum = CORS_GetLayerNum();
    skip_attr = -1;
    for (i = layernum; i >= 0; i--) {
        if (i == layernum) {
            layer = NULL;    // one round without a layer, so skip_attr stays -1
        } else {
            layer = cls_layer[i];
        }
        if (!layer) {
            continue;
        }
        if (layer->div_len.x < 0.0f) {
            continue;
        }

        attr = layer->attr;
        if (attr < 0 || attr == skip_attr) {
            continue;
        } else if (cls_attr_tbl[attr] != 2) {
            continue;
        }
        if (i == layernum) {
            skip_attr = attr;
        }
        if (cls_CheckGround(cls, layer)) {
            if (BestPos.y < cls_max_y) {
                cls->attr = attr;
                BestPos = cls->APos;
                if (attr != ATTR_OB && attr != ATTR_ETCOB) {
                    cls->layer = layer;
                }
                cls->attr = attr;
                flag = 1;
                break;
            }
        }
    }
    return cls->APos.y;
}

/*
================
CLS_HitCheck

Returns 1 if the line from P0 to P1 hits the ground or a tree, with the place in cls, which may be NULL. It is a place of the
first layer that is hit, in the order of cls_priority_tbl, and not always the nearest to P0
================
*/
int CLS_HitCheck(Cls *cls, MagVec *P0, MagVec *P1)
{
    int i;
    int attr;
    int skip_attr;
    int layernum;
    LAYER_DATA *layer;

    if (!cls) {
        cls = &tmp_cls;
        tmp_cls.layer = NULL;
        tmp_cls.tri = NULL;
    }
    if (cls_max_height > 0.0f) {
        if (P0->y > cls_max_height && P1->y > cls_max_height) {
            return 0;
        }
    }
    cls_ball_vec0 = *P0;
    cls_ball_vec1 = *P1;
    cls_vertical = P0->x == P1->x && P0->z == P1->z;
    skip_attr = -1;
    if (P0->y > -10.0f || P1->y > -10.0f) {
        SET_VECTOR(&cls->APos, 0.0f, -10.0f, 0.0f);
        cls_max_y = -10000.0f;

        layernum = CORS_GetLayerNum();
        for (i = layernum; i >= 0; i--) {
            if (i == layernum) {
                layer = NULL;    // as in CLS_GetPlayerHeight
            } else {
                layer = cls_layer[i];
            }
            if (!layer) {
                continue;
            }
            if (layer->div_len.x < 0.0f) {
                continue;
            }

            attr = layer->attr;
            if (attr < 0 || attr == skip_attr) {
                continue;
            } else if (cls_attr_tbl[attr] == 0) {
                continue;
            }
            if (i == layernum) {
                skip_attr = attr;
            }
            if (cls_CheckGround(cls, layer)) {
                if (attr != ATTR_OB && attr != ATTR_ETCOB) {
                    cls->layer = layer;
                }
                cls->attr = attr;
                return 1;
            }
        }
    } else {
        cls_SetBallGroundAttr(cls, P1);
        return 1;
    }
    if (CLS_CheckTree(cls, P0, P1)) {
        return 1;
    }
    return 0;
}

/*
================
cls_SetBallGroundAttr

For a point below the whole course: puts it on a floor at -10. BALL_GetAttr makes an OB of the 100
================
*/
static void cls_SetBallGroundAttr(Cls *cls, MagVec *P1)
{
    SET_VECTOR(&cls->APos, P1->x, -10.0f, P1->z);
    SET_VECTOR(&cls->Normal, 0.0f, 1.0f, 0.0f);
    cls->attr = 100;
}

/*
================
CLS_GetPointAttrXZ

Returns the kind of ground at point. Its height doesn't matter. cls may be NULL
================
*/
char CLS_GetPointAttrXZ(Cls *cls, MagVec *point)
{
    if (!cls) {
        cls = &tmp_cls;
        tmp_cls.layer = NULL;
        tmp_cls.tri = NULL;
    }
    CLS_GetPlayerHeight(cls, point, 0.0f);

    return cls->attr;
}

/*
================
CLS_InitMdul
================
*/
void CLS_InitMdul(void)
{
    tmp_cls.layer = NULL;
    tmp_cls.tri = NULL;
    cls_max_height = 0.0f;
}

/*
================
CLS_SetMaxHeight

Sets the height above which CLS_HitCheck looks for nothing, not even trees. BUG: cors.c passes the ground's greatest z
================
*/
void CLS_SetMaxHeight(float max_height)
{
    cls_max_height = max_height;
}

/*
================
CLS_SetTreeSize

Stores the size of one of the up to 5 models of a kind of tree: its height, its greatest radius, and the heights from which
on it has the radii of r_tbl
================
*/
void CLS_SetTreeSize(int tree_name_idx, int type, int kind, float height, float max_r, float *h_tbl, float *r_tbl)
{
    ClsTreeSize *p;
    int i;

    p = &cls_tree_size[tree_name_idx][kind];
    p->type = type;
    p->height = height;
    p->max_r = max_r;
    for (i = 0; i < 5; i++) {
        p->h_tbl[i] = h_tbl[i];
        p->r_tbl[i] = r_tbl[i];
    }
}

/*
================
CLS_CheckTree

Returns 1 if the line from p0 to p1 goes into a tree, with the place and the direction outwards in cls. The attr is then
ATTR_WOOD3D for the lowest part, the trunk, and ATTR_WOOD above it. A line whose ends are both inside a tree hits nothing.

A tree is a stack of up to 5 upright cylinders. Their radius is picked by the height of p1
================
*/
int CLS_CheckTree(Cls *cls, MagVec *p0, MagVec *p1)
{
    int i;
    int j;
    int k;
    int t;
    int tree_name_idx;
    int layernum;
    int num;
    int type;
    int h_idx;
    float h;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float r;
    float y;
    float d;
    float d2;
    float ang;
    LAYER_DATA *layer;
    u_int *RvxAddr;
    MagVec *tp;
    MagVec p;
    MagVec v;
    MagVec v2;
    MagVec v3;
    MagVec v4;
    ClsTreeSize *sz;

    tree_name_idx = 0;
    layernum = CORS_GetLayerNum();
    d = UTL_GetDistance(p0, p1);
    for (i = 0; i < layernum;) {
        layer = CORS_GetLayerData(i);
        if (layer->attr != ATTR_WOOD3D || layer->type == 'z') {
            layer++;    // has no effect here and below: the next round gets it by its number
            i++;
            continue;
        }

        for (t = 0; t < 8; t++) {
            if (cls_tree_size[t][0].type == layer->type) {
                break;
            }
        }
        if (t == 8) {
            layer++;
            i++;
            continue;
        }

        RvxAddr = layer->RvxData;
        num = *RvxAddr;
        tp = (MagVec *) &RvxAddr[4];    // the places of the trees, 16 bytes each
        for (j = 0; j < num; j++) {
            k = CORS_GetTreeKind(tree_name_idx, j);
            sz = &cls_tree_size[t][k];
            y = p1->y - tp->y;
            if (y > 0.0f && y < sz->height) {
                if (UTL_GetDistanceXZ(p1, tp) < sz->max_r) {
                    for (h_idx = 1; h_idx < 5; h_idx++) {
                        if (y < sz->h_tbl[h_idx]) {
                            break;
                        }
                    }

                    h_idx--;
                    r = sz->r_tbl[h_idx];
                    if (UTL_GetDistanceXZ(p1, tp) < r + d && r > 0.0f) {
                        if (r > UTL_GetDistanceXZ(p0, tp) && r > UTL_GetDistanceXZ(p1, tp)) {
                            return 0;
                        } else {
                            // v3 goes from the middle of the tree to the nearest point of the line
                            p = *tp;
                            p.y = (p0->y + p1->y) * 0.5f;
                            UTL_GetPnt2LineVertical(&v3, &p, p0, p1);
                            RwV3dAdd(&v4, &v3, &p);
                            RwV3dSub(&v2, &v4, p0);
                            RwV3dSub(&v4, &v4, p1);
                            if (RwV3dDotProduct(&v2, &v4) <= 0.0f) {    // that point is between p0 and p1
                                p.y += v3.y;
                                v3.y = 0.0f;
                                d2 = UTL_GetSizeVector(&v3);
                                if (d2 <= r) {
                                    // turn v3 to where the line goes into the cylinder
                                    ang = RAD2DEG(acosf(d2 / r));
                                    RwV3dSub(&v2, p1, p0);
                                    RwV3dCrossProduct(&v4, &v3, &v2);
                                    if (v4.y > 0.0f) {
                                        ang *= -1.0f;
                                    }
                                    UTL_VectorRotateY(&v4, &v3, ang);
                                    UTL_ResizeVector(&v4, &v4, r);
                                    RwV3dAdd(&cls->APos, &v4, &p);
                                    UTL_NormalVector(&cls->Normal, &v4);
                                    RwV3dSub(&v, p1, p0);
                                    cls->Normal.y = 0.0f;
                                    if (RwV3dDotProduct(&cls->Normal, &v) < 0.0f) {
                                        UTL_NormalVector(&cls->Normal, &cls->Normal);
                                        cls->attr = h_idx == 0 ? ATTR_WOOD3D : ATTR_WOOD;
                                        return 1;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            tp = (MagVec *) ((float *) tp + 4);
        }

        // the layers of one kind of tree come one after the other, and the first has the places
        type = layer->type;
        while (layer->type == type) {
            layer++;
            i++;
        }
        tree_name_idx++;
    }
    return 0;
}

/*
================
CLS_IsClsAttr

Returns 0 for a kind of ground that isn't tested, else 1 or 2
================
*/
int CLS_IsClsAttr(int attr)
{
    return cls_attr_tbl[attr];
}

/*
================
CLS_ClrCnt
================
*/
void CLS_ClrCnt(void)
{
    cls_cnt = 0;
}

/*
================
CLS_GetCnt
================
*/
int CLS_GetCnt(void)
{
    return cls_cnt;
}

/*
================
CLS_SetLayer

Puts the layers into cls_layer, the greatest number of cls_priority_tbl first. The loops above go through it from the end, so
the smallest number is their first
================
*/
void CLS_SetLayer(void)
{
    LAYER_DATA *layer;
    int num;
    int i;
    int j;
    int k;
    int n;

    num = CORS_GetLayerNum();
    for (i = n = 0; i < num; i++) {
        layer = CORS_GetLayerData(i);
        if (layer) {
            for (j = 0; j < n; j++) {
                if (cls_priority_tbl[layer->attr] > cls_priority_tbl[cls_layer[j]->attr]) {
                    break;
                }
            }
            if (j < n) {
                for (k = n; k > j; k--) {
                    cls_layer[k] = cls_layer[k - 1];
                }
            }
            cls_layer[j] = layer;
            n++;
        }
    }
}
