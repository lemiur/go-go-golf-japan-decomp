// spr.c -- 2D sprites: parts of the images that STX files hold
//
// spr_info has a place for 200 images; the game calls their numbers file numbers. Each has img_num sprites, whose places in the
// image are in info, one image after the other. SPR_SetSprInfo looks a sprite up, and the others draw it: alpha goes from 0 to 128,
// kx and ky scale it, rot is in degrees, and bit 0 and 1 of flag turn it over sideways and upside down.

#include "common.h"

static void spr_TskDestroyRasterDelay(Tsk *tsk);

static Spr *spr_info;
static RwRaster **spr_raster;
static SPR_INFO *info;
static MagVec spr_center;
static void *spr_cmp_buf;

/*
================
SPR_InitMdul

NOTE: the call in main/main.c was compiled without a prototype and passes integers, so spr_center gets other numbers. Only its z
is used
================
*/
void SPR_InitMdul(float cent_x, float cent_y)
{
    int i;

    spr_info = MEM_Alloc(-1, MAGSYS_MEMTYPE_SPR_MDUL, sizeof(Spr) * 200);
    spr_raster = MEM_Alloc(-1, MAGSYS_MEMTYPE_SPR_MDUL, sizeof(RwRaster *) * 200);
    info = MEM_Alloc(-1, MAGSYS_MEMTYPE_SPR_MDUL, sizeof(SPR_INFO) * 200);
    for (i = 0; i < 200; i++) {
        spr_raster[i] = NULL;
    }
    memset(spr_info, 0, sizeof(Spr) * 200);
    memset(info, 0, sizeof(SPR_INFO) * 200);
    SET_VECTOR(&spr_center, cent_x, cent_y, 0.0f);
    spr_cmp_buf = NULL;
}

/*
================
SPR_TermMdul
================
*/
void SPR_TermMdul(void)
{
    SPR_ClrRasterData();
    MEM_Free(spr_info);
    MEM_Free(spr_raster);
    MEM_Free(info);
}

/*
================
SPR_ClrRasterData

Forgets all images. A task destroys each a few frames later, when nothing can be drawing it any more
================
*/
void SPR_ClrRasterData(void)
{
    Tsk *tsk;
    int i;

    for (i = 0; i < 200; i++) {
        if (spr_info[i].raster) {
            tsk = TSK_Set(-1, spr_TskDestroyRasterDelay);
            tsk->ptr = spr_info[i].raster;
            spr_info[i].raster = NULL;
            spr_raster[i] = NULL;
        }
    }

    memset(spr_info, 0, sizeof(Spr) * 200);
    memset(info, 0, sizeof(SPR_INFO) * 200);
}

/*
================
SPR_PreDelayedClrRasterData

Forgets all images but keeps their rasters for SPR_DelayedClrRasterData. Nothing calls the two
================
*/
void SPR_PreDelayedClrRasterData(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        spr_raster[i] = spr_info[i].raster;
    }
    memset(spr_info, 0, sizeof(Spr) * 200);
    memset(info, 0, sizeof(SPR_INFO) * 200);
}

/*
================
SPR_DelayedClrRasterData
================
*/
void SPR_DelayedClrRasterData(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (spr_raster[i]) {
            RwRasterDestroy(spr_raster[i]);
            spr_raster[i] = NULL;
        }
    }
}

/*
================
SPR_SetStx

Reads an STX file, from the first free place on: all its images, or only number no
================
*/
void SPR_SetStx(RwStreamType type, RwStreamAccessType accessType, void *data, int no)
{
    RwStream *stream;
    char tmpfile[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char spr_name[200][16];
    RwInt32 spr_num[200];
    SPR_INFO *s_info;
    int i = 0;
    int j = 0;
    int cnt;
    int s_cnt;
    void *tmp;

    stream = MAGSYS_RwStreamOpen(type, accessType, data);
    if (!stream) {
        printf("Stx File could not open.");
    }

    for (i = 0; i < 200; i++) {
        if (!spr_info[i].raster) {
            j = i;
            break;
        }
    }

    if (j == 0) {
        s_info = info;
    } else {
        s_info = &spr_info[j - 1].img_info[spr_info[j - 1].img_num];
    }
    if (no <= -1) {
        cnt = 200;
        s_cnt = 0;
    } else {
        cnt = 1;
        s_cnt = no;
    }

    memset(spr_name, 0, sizeof(spr_name));
    RasterReadFromSTX(spr_name, no, &spr_raster[j], spr_num, s_info, stream, spr_cmp_buf);
    for (i = 0; i < cnt; i++, j++, s_cnt++) {
        spr_info[j].raster = spr_raster[j];
        if (spr_raster[j]) {
            strncpy(spr_info[j].name, spr_name[s_cnt], 16);
            SET_COLOR(&spr_info[j].col, 255, 255, 255, 255);
            spr_info[j].u = 0.0f;
            spr_info[j].v = 0.0f;
            spr_info[j].w = RwRasterGetWidth(spr_info[j].raster);
            spr_info[j].h = RwRasterGetHeight(spr_info[j].raster);
            spr_info[j].img_num = spr_num[s_cnt];
            if (j == 0) {
                spr_info[j].img_info = s_info;
            } else {
                spr_info[j].img_info = &spr_info[j - 1].img_info[spr_info[j - 1].img_num];
            }
        } else {
            break;
        }
    }

    if (type != rwSTREAMMEMORY) {
        tmp = NULL;    // BUG: for a file in memory it has no value. No harm: RwStreamClose doesn't use it after reading
    }
    MAGSYS_RwStreamClose(stream, tmp);
}

/*
================
SPR_SetDefaultRenderState
================
*/
void SPR_SetDefaultRenderState(void)
{
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCCOLOR);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDDESTCOLOR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERNEAREST);
}

/*
================
spr_SetAlphaRate

Changes 0 to 128 into 0 to 255
================
*/
static float spr_SetAlphaRate(int alpha)
{
    alpha *= 2;
    if (alpha > 255) {
        alpha = 255;
    }
    if (alpha < 0) {
        alpha = 0;
    }
    return alpha;
}

/*
================
spr_SetScreen
================
*/
static inline void spr_SetScreen(RwSky2DVertex *v2d, float x, float y, float z)
{
    RwIm2DVertexSetScreenX(v2d, x);
    RwIm2DVertexSetScreenY(v2d, y);
    RwIm2DVertexSetScreenZ(v2d, z);
}

/*
================
spr_SetUV
================
*/
static inline void spr_SetUV(RwSky2DVertex *v2d, float u, float v)
{
    RwIm2DVertexSetU(v2d, u, 1.0f);
    RwIm2DVertexSetV(v2d, v, 1.0f);
    RwIm2DVertexSetRecipCameraZ(v2d, 1.0f);
}

/*
================
spr_FastSprite

Draws a sprite without scaling or turning it
================
*/
static void spr_FastSprite(LocalSpr *spr)
{
    RwSky2DVertex v2d[4];
    float uvbox[4];
    int i;
    int mt;

    mt = MEM_SetType(MAGSYS_MEMTYPE_VULD);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);
    spr_SetScreen(&v2d[0], spr->p0.x, spr->p0.y, spr->p0.z);
    spr_SetScreen(&v2d[1], spr->p1.x, spr->p0.y, spr->p0.z);
    spr_SetScreen(&v2d[2], spr->p0.x, spr->p1.y, spr->p0.z);
    spr_SetScreen(&v2d[3], spr->p1.x, spr->p1.y, spr->p0.z);
    uvbox[0] = spr->u / RwRasterGetWidth(spr->raster);
    uvbox[1] = spr->w / RwRasterGetWidth(spr->raster) + uvbox[0];
    uvbox[2] = spr->v / RwRasterGetHeight(spr->raster);
    uvbox[3] = spr->h / RwRasterGetHeight(spr->raster) + uvbox[2];
    spr_SetUV(&v2d[0], uvbox[0], uvbox[2]);
    spr_SetUV(&v2d[1], uvbox[1], uvbox[2]);
    spr_SetUV(&v2d[2], uvbox[0], uvbox[3]);
    spr_SetUV(&v2d[3], uvbox[1], uvbox[3]);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], spr->col.red, spr->col.green, spr->col.blue, spr->col.alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);

    MEM_SetType(mt);
}

/*
================
SPR_NormSpr

Draws a sprite with its upper left corner at x, y
================
*/
void SPR_NormSpr(LocalSpr *sp, int alpha, int flag, float x, float y)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    if (!(flag & 3)) {
        SET_VECTOR(&sp->p0, x, y, spr_center.z);
        SET_VECTOR(&sp->p1, x + sp->w - 1.0f, y + sp->h - 1.0f, spr_center.z);
        spr_FastSprite(sp);
    } else {
        gssp.raster = sp->raster;
        gssp.col = sp->col;
        SET_VECTOR(&gssp.p, x, y, spr_center.z);
        gssp.w = sp->w;
        gssp.h = sp->h;
        gssp.u = sp->u - 1.0f;
        gssp.v = sp->v;
        gssp.scalex = (flag & 1) ? -1.0f : 1.0f;
        gssp.scaley = (flag & 2) ? -1.0f : 1.0f;
        gssp.rotate = 0.0f;
        gssp.mx = gssp.my = 0.0f;
        RWSortSprite(&gssp);
    }
}

/*
================
SPR_NormSprUVOfst

The same, with the place in the image moved
================
*/
void SPR_NormSprUVOfst(LocalSpr *sp, int alpha, int flag, float x, float y, float u_ofst, float v_ofst)
{
    float tmpu;
    float tmpv;

    if (!sp->raster) {
        return;
    }

    tmpu = sp->u;
    tmpv = sp->v;
    sp->u += u_ofst;
    sp->v += v_ofst;
    SPR_NormSpr(sp, alpha, flag, x, y);
    sp->u = tmpu;
    sp->v = tmpv;
}

/*
================
SPR_NormSprRD

x, y is the lower right corner. Nothing calls it
================
*/
void SPR_NormSprRD(LocalSpr *sp, int alpha, int flag, float x, float y)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = (flag & 1) ? -1.0f : 1.0f;
    gssp.scaley = (flag & 2) ? -1.0f : 1.0f;
    gssp.rotate = 0.0f;
    gssp.mx = gssp.w;
    gssp.my = gssp.h;
    SET_VECTOR(&gssp.p, x, y, 0.0f);
    RWSortSprite(&gssp);
}

/*
================
SPR_NormSprCent

x, y is the centre
================
*/
void SPR_NormSprCent(LocalSpr *sp, int alpha, int flag, float x, float y)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = (flag & 1) ? -1.0f : 1.0f;
    gssp.scaley = (flag & 2) ? -1.0f : 1.0f;
    gssp.rotate = 0.0f;
    gssp.mx = gssp.w / 2.0f;
    gssp.my = gssp.h / 2.0f;
    SET_VECTOR(&gssp.p, x, y, 0.0f);
    RWSortSprite(&gssp);
}

/*
================
SPR_RotateSpr

Turns the sprite about its centre. x, y is the upper left corner before that. Nothing calls it
================
*/
void SPR_RotateSpr(LocalSpr *sp, int alpha, int flag, float x, float y, float rot)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = (flag & 1) ? -1.0f : 1.0f;
    gssp.scaley = (flag & 2) ? -1.0f : 1.0f;
    gssp.rotate = DEG2RAD(rot);
    gssp.mx = gssp.w / 2.0f;
    gssp.my = gssp.h / 2.0f;
    SET_VECTOR(&gssp.p, x + gssp.mx, y + gssp.my, 0.0f);
    RWSortSprite(&gssp);
}

/*
================
SPR_ScaleSpr

x, y is the upper left corner
================
*/
void SPR_ScaleSpr(LocalSpr *sp, int alpha, float x, float y, float kx, float ky)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    SET_VECTOR(&gssp.p, x, y, spr_center.z);
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = kx;
    gssp.scaley = ky;
    gssp.rotate = 0.0f;
    gssp.mx = gssp.my = 0.0f;
    RWSortSprite(&gssp);
}

/*
================
SPR_ScaleSprUVOfst

The same, with the place in the image moved
================
*/
void SPR_ScaleSprUVOfst(LocalSpr *sp, int alpha, float x, float y, float kx, float ky, float u_ofst, float v_ofst)
{
    float tmpu;
    float tmpv;

    if (!sp->raster) {
        return;
    }

    tmpu = sp->u;
    tmpv = sp->v;
    sp->u += u_ofst;
    sp->v += v_ofst;
    SPR_ScaleSpr(sp, alpha, x, y, kx, ky);
    sp->u = tmpu;
    sp->v = tmpv;
}

/*
================
SPR_RotScaleSpr

Turns and scales the sprite about its centre. x, y is the upper left corner before that. Nothing calls it
================
*/
void SPR_RotScaleSpr(LocalSpr *sp, int alpha, float x, float y, float kx, float ky, float rot)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = kx;
    gssp.scaley = ky;
    gssp.rotate = DEG2RAD(rot);
    gssp.mx = gssp.w / 2.0f;
    gssp.my = gssp.h / 2.0f;
    SET_VECTOR(&gssp.p, x + gssp.mx, y + gssp.my, 0.0f);
    RWSortSprite(&gssp);
}

/*
================
SPR_ScaleSprRD

x, y is the lower right corner
================
*/
void SPR_ScaleSprRD(LocalSpr *sp, int alpha, float x, float y, float kx, float ky)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = kx;
    gssp.scaley = ky;
    gssp.rotate = 0.0f;
    gssp.mx = gssp.w;
    gssp.my = gssp.h;
    SET_VECTOR(&gssp.p, x, y, spr_center.z);
    RWSortSprite(&gssp);
}

/*
================
SPR_ScaleSprCent

Scales the sprite about its centre. x, y is the upper left corner before that
================
*/
void SPR_ScaleSprCent(LocalSpr *sp, int alpha, float x, float y, float kx, float ky)
{
    RWSPRITE gssp;

    if (!sp->raster) {
        return;
    }

    sp->col.alpha = spr_SetAlphaRate(alpha);

    gssp.raster = sp->raster;
    gssp.col = sp->col;
    gssp.w = sp->w;
    gssp.h = sp->h;
    gssp.u = sp->u;
    gssp.v = sp->v;
    gssp.scalex = kx;
    gssp.scaley = ky;
    gssp.rotate = 0.0f;
    gssp.mx = gssp.w / 2.0f;
    gssp.my = gssp.h / 2.0f;
    SET_VECTOR(&gssp.p, x + gssp.mx, y + gssp.my, spr_center.z);
    RWSortSprite(&gssp);
}

/*
================
SPR_SetSprInfo

Fills lsp with sprite image_no of image file_no
================
*/
void SPR_SetSprInfo(int file_no, int image_no, LocalSpr *lsp)
{
    Spr *sp;
    SPR_INFO *info;

    sp = &spr_info[file_no];
    info = &sp->img_info[image_no];

    lsp->raster = sp->raster;
    lsp->col = sp->col;
    lsp->p0 = sp->p0;
    lsp->p1 = sp->p1;
    lsp->w = info->w;
    lsp->h = info->h;
    lsp->u = info->u;
    lsp->v = info->v;
}

/*
================
spr_TskDestroyRasterDelay

Destroys the raster in ptr after 10 frames, or when the task is deleted
================
*/
static void spr_TskDestroyRasterDelay(Tsk *tsk)
{
    if (tsk->stat == TSK_STAT_TERM || tsk->timer > 10) {
        if (!RwRasterDestroy(tsk->ptr)) {
            DBG_FatalErr("RasterDestroyError", NULL, NULL, NULL);
        }
        TSK_DelSelf(tsk);
    }
}

/*
================
SPR_SetCmpBuf

Sets the buffer that SPR_SetStx unpacks files with. With NULL it is allocated for each file
================
*/
void *SPR_SetCmpBuf(void *buf)
{
    spr_cmp_buf = buf;
    return buf;
}
