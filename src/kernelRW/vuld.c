// vuld.c -- draws sprites, rectangles and triangles on the screen, through RenderWare's 2D functions
//
// The names with Gs and Sg, and the empty functions at the end, look like what is left of a library that built its own drawing
// packets (guess). Nothing uses PACKET_BUFFER, PACKET_START_ADR or SgScreen either.

#include "common.h"

qword *PACKET_BUFFER;
qword *PACKET_START_ADR;
SCREEN SgScreen;

/*
================
RWIM2DVERTEXSetScreen
================
*/
static inline void RWIM2DVERTEXSetScreen(RwSky2DVertex *v2d, float x, float y, float z)
{
    RwIm2DVertexSetScreenX(v2d, x);
    RwIm2DVertexSetScreenY(v2d, y);
    RwIm2DVertexSetScreenZ(v2d, z);
}

/*
================
RWIM2DVERTEXSetUV
================
*/
static inline void RWIM2DVERTEXSetUV(RwSky2DVertex *v2d, float u, float v)
{
    RwIm2DVertexSetU(v2d, u, 1.0f);
    RwIm2DVertexSetV(v2d, v, 1.0f);
    RwIm2DVertexSetRecipCameraZ(v2d, 1.0f);
}

/*
================
RWSortSprite

Draws a sprite so that its point (mx, my) comes to p, turned by rotate (radians) and scaled around that point. (u, v) and
(w, h) say which part of the raster it shows, in pixels
================
*/
void RWSortSprite(RWSPRITE *spr)
{
    MagVec points[4];
    MagVec trans;
    MagVec scale;
    MagVec tmpv;
    RwSky2DVertex v2d[4];
    float uvbox[4];
    float rs;
    float rc;
    int i;
    int mt;

    mt = MEM_SetType(MAGSYS_MEMTYPE_VULD);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);

    SET_VECTOR(&trans, spr->mx, spr->my, 0.0f);    // NOTE: not used
    SET_VECTOR(&points[0], -spr->mx, -spr->my, 0.0f);
    SET_VECTOR(&points[1], -spr->mx + spr->w, -spr->my, 0.0f);
    SET_VECTOR(&points[2], -spr->mx, -spr->my + spr->h, 0.0f);
    SET_VECTOR(&points[3], -spr->mx + spr->w, -spr->my + spr->h, 0.0f);

    rs = sinf(spr->rotate);
    rc = cosf(spr->rotate);
    SET_VECTOR(&scale, spr->scalex, spr->scaley, 1.0f);
    for (i = 0; i < 4; i++) {
        tmpv.x = points[i].x * rc - points[i].y * rs;
        tmpv.y = points[i].x * rs + points[i].y * rc;
        tmpv.z = points[i].z;
        SET_VECTOR(&points[i], tmpv.x * scale.x, tmpv.y * scale.y, tmpv.z * scale.z);

        RwV3dAdd(&points[i], &points[i], &spr->p);
    }

    for (i = 0; i < 4; i++) {
        RWIM2DVERTEXSetScreen(&v2d[i], points[i].x, points[i].y, points[i].z);
        RwIm2DVertexSetIntRGBA(&v2d[i], spr->col.red, spr->col.green, spr->col.blue, spr->col.alpha);
    }

    uvbox[0] = spr->u / RwRasterGetWidth(spr->raster);
    uvbox[1] = spr->w / RwRasterGetWidth(spr->raster) + uvbox[0];
    uvbox[2] = spr->v / RwRasterGetHeight(spr->raster);
    uvbox[3] = spr->h / RwRasterGetHeight(spr->raster) + uvbox[2];
    RWIM2DVERTEXSetUV(&v2d[0], uvbox[0], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[1], uvbox[1], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[2], uvbox[0], uvbox[3]);
    RWIM2DVERTEXSetUV(&v2d[3], uvbox[1], uvbox[3]);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);

    MEM_SetType(mt);
}

/*
================
RWSortFastSprite

Draws a sprite that isn't turned, from corner p0 to corner p1
================
*/
void RWSortFastSprite(RWFASTSPRITE *spr)
{
    RwSky2DVertex v2d[4];
    float uvbox[4];
    int i;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);

    RWIM2DVERTEXSetScreen(&v2d[0], spr->p0.x, spr->p0.y, spr->p0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], spr->p1.x, spr->p0.y, spr->p0.z);
    RWIM2DVERTEXSetScreen(&v2d[2], spr->p0.x, spr->p1.y, spr->p0.z);
    RWIM2DVERTEXSetScreen(&v2d[3], spr->p1.x, spr->p1.y, spr->p0.z);

    uvbox[0] = spr->u / RwRasterGetWidth(spr->raster);
    uvbox[1] = spr->w / RwRasterGetWidth(spr->raster) + uvbox[0];
    uvbox[2] = spr->v / RwRasterGetHeight(spr->raster);
    uvbox[3] = spr->h / RwRasterGetHeight(spr->raster) + uvbox[2];
    RWIM2DVERTEXSetUV(&v2d[0], uvbox[0], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[1], uvbox[1], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[2], uvbox[0], uvbox[3]);
    RWIM2DVERTEXSetUV(&v2d[3], uvbox[1], uvbox[3]);

    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], spr->col.red, spr->col.green, spr->col.blue, spr->col.alpha);
    }

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);
}

/*
================
RWSortSquare

Draws a rectangle of one colour from its four corners: two above, then two below. This and the next two leave the blend
functions changed
================
*/
void RWSortSquare(GsSQUARE *squ)
{
    int i;
    RwSky2DVertex v2d[4];

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCCOLOR);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDDESTCOLOR);

    RWIM2DVERTEXSetScreen(&v2d[0], squ->p0.x, squ->p0.y, squ->p0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], squ->p1.x, squ->p1.y, squ->p1.z);
    RWIM2DVERTEXSetScreen(&v2d[2], squ->p2.x, squ->p2.y, squ->p2.z);
    RWIM2DVERTEXSetScreen(&v2d[3], squ->p3.x, squ->p3.y, squ->p3.z);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], squ->col.red, squ->col.green, squ->col.blue, squ->col.alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);
}

/*
================
RWSortBoxFill

Draws an upright rectangle of one colour from its top left corner and its size
================
*/
void RWSortBoxFill(GsBOXF *box)
{
    int i;
    RwSky2DVertex v2d[4];

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCCOLOR);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDDESTCOLOR);

    RWIM2DVERTEXSetScreen(&v2d[0], box->p.x, box->p.y, box->p.z);
    RWIM2DVERTEXSetScreen(&v2d[1], box->p.x + box->w, box->p.y, box->p.z);
    RWIM2DVERTEXSetScreen(&v2d[2], box->p.x, box->p.y + box->h, box->p.z);
    RWIM2DVERTEXSetScreen(&v2d[3], box->p.x + box->w, box->p.y + box->h, box->p.z);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], box->col.red, box->col.green, box->col.blue, box->col.alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);
}

/*
================
RWSortGTriangle

Draws a triangle with a colour for each corner. Nobody calls it
================
*/
void RWSortGTriangle(GsGTRIANGLE *gtri)
{
    RwSky2DVertex v2d[3];

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCCOLOR);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDDESTCOLOR);

    RWIM2DVERTEXSetScreen(&v2d[0], gtri->p0.p.x, gtri->p0.p.y, gtri->p0.p.z);
    RWIM2DVERTEXSetScreen(&v2d[1], gtri->p1.p.x, gtri->p1.p.y, gtri->p1.p.z);
    RWIM2DVERTEXSetScreen(&v2d[2], gtri->p2.p.x, gtri->p2.p.y, gtri->p2.p.z);
    RwIm2DVertexSetIntRGBA(&v2d[0], gtri->p0.col.red, gtri->p0.col.green, gtri->p0.col.blue, gtri->p0.col.alpha);
    RwIm2DVertexSetIntRGBA(&v2d[1], gtri->p1.col.red, gtri->p1.col.green, gtri->p1.col.blue, gtri->p1.col.alpha);
    RwIm2DVertexSetIntRGBA(&v2d[2], gtri->p2.col.red, gtri->p2.col.green, gtri->p2.col.blue, gtri->p2.col.alpha);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 3);
}

/*
================
SgSetWorkBase

This and the rest of the file do nothing, and nobody calls them
================
*/
void SgSetWorkBase(qword *qw)
{
}

/*
================
SgGetWorkBase
================
*/
qword *SgGetWorkBase(void)
{
    return NULL;
}

/*
================
SgSetCommonVertexBuffer
================
*/
void SgSetCommonVertexBuffer(MagVec *vec)
{
}

/*
================
SgSetCommonNormalBuffer
================
*/
void SgSetCommonNormalBuffer(MagVec *vec)
{
}

/*
================
GsSortFastSprite
================
*/
void GsSortFastSprite(GsFASTSPRITE *sp)
{
}

/*
================
LoadSprite
================
*/
void LoadSprite(u_long128 *adr, u_int *adr2)
{
}
