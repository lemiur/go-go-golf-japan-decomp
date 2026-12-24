// game_lnz.c -- the clump of lenz.dff, drawn between the camera and the sun
//
// A lens flare: the game's own name for this memory is LENZ_FLARE (mem_type_str of mem/mem.c, see game_DrwInit).

#include "common.h"

static RpClump *lnz_clump = NULL;
// not used
static MagVec lnz_offset = { 0.0f, -100.0f, 100.0f };
static MagVec lnz_pos = { 0.0f, -1000.0f, 1000.0f };
static MagVec lnz_angle = { 0.0f };

/*
================
game_LnzLoadData

Reads the clump. Without it the game stops here
================
*/
void game_LnzLoadData(GameInfo *game)
{
    char tmpfile[256];
    char pathname[256];
    char fname[256];
    RwMemory Memory;
    RwStream *stream;

    strcpy(pathname, "cdrom0:/");
    strcpy(fname, "");
    strcat(pathname, fname);
    MAGSYS_SetTextureAndFilePath(tmpfile, fname);
    strcpy(tmpfile, "cdrom0:/lenz.dff");

    Memory.start = MAGSYS_LoadFileHeapSize(tmpfile, 0x10000);
    Memory.length = 0x10000;
    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &Memory);
    if (stream) {
        printf("))) Lenz Stream Open (((\n");
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            printf("))) Lenz Stream Read (((\n");
            lnz_clump = RpClumpStreamRead(stream);
        }
        if (lnz_clump) {
            printf("@@@@@@@@ <%s> read ok...\n", tmpfile);
        }
        MAGSYS_RwStreamClose(stream, tmpfile);
    }
    MEM_Free(Memory.start);
    if (!lnz_clump) {
        for (;;) {
        }
    }
}

/*
================
game_LnzReleaseData
================
*/
void game_LnzReleaseData(GameInfo *game)
{
    if (lnz_clump) {
        RpClumpDestroy(lnz_clump);
    }
}

/*
================
game_LnzDrwData

Draws the clump when the camera looks towards the sun, the stronger the nearer the sun is to the middle of the picture.
It lies on the line that points to the sun through a place 50 m in front of the camera, from far_p to near_p. The 18th
holes of courses 1 and 2 don't have it
================
*/
void game_LnzDrwData(GameInfo *game)
{
    RwFrame *frame;
    MagMtx *mtx_p;
    MagMtx mtx;
    MagVec v;
    MagVec v2;
    MagVec r;
    MagVec sun_v = { -1.0f, -1.0f, 1.0f };
    MagVec sun_p = { 0.0f, 0.0f, 50.0f };
    MagVec far_p = { 0.0f, 0.0f, 100.0f };
    MagVec near_p = { 0.0f, 0.0f, 0.1f };
    float k;
    int alpha;

    if ((game->course == 1 && game->hole == 17) || (game->course == 2 && game->hole == 17)) {
        return;
    }

    LGT_DisableAll();

    UTL_InitMatrix(&mtx);
    UTL_RotateZ(&mtx, -game->cam.r.z);
    UTL_RotateX(&mtx, -game->cam.r.x);
    UTL_RotateY(&mtx, -game->cam.r.y);
    UTL_Transform(&mtx, &v, &sun_v);
    UTL_NormalVector(&v, &v);
    k = -0.6f;    // v.z is -1 when the camera looks straight into the sun
    if (v.z > k) {
        return;
    }

    k = (v.z - k) / (-1.0f - k);
    alpha = (int) (k * k * 255.0f);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);

    // the points of the line at both depths
    k = (near_p.z - sun_p.z) / v.z;
    RwV3dScale(&v2, &v, k);
    RwV3dAdd(&near_p, &sun_p, &v2);
    k = (far_p.z - sun_p.z) / v.z;
    RwV3dScale(&v2, &v, k);
    RwV3dAdd(&far_p, &sun_p, &v2);

    // from the camera's space to the world's
    UTL_InitMatrix(&mtx);
    UTL_Translate(&mtx, &game->cam.p);
    UTL_RotateZXY(&mtx, &game->cam.r);
    UTL_Transform(&mtx, &near_p, &near_p);
    UTL_Transform(&mtx, &far_p, &far_p);

    frame = RpClumpGetFrame(lnz_clump);
    mtx_p = RwFrameGetMatrix(frame);
    if (mtx_p) {
        UTL_ChangeAlpha(lnz_clump, alpha);
        UTL_InitMatrix(mtx_p);
        UTL_WorldTranslate(mtx_p);
        UTL_Translate(mtx_p, &far_p);
        RwV3dSub(&v2, &near_p, &far_p);

        UTL_InitMatrix(&mtx);
        UTL_TurnVMatrix(&mtx, &v2);
        UTL_GetMatrixAngle(&mtx, &r);
        UTL_RotateY(mtx_p, r.y);
        UTL_RotateX(mtx_p, r.x);

        UTL_RotateY(mtx_p, 180.0f);
        SET_VECTOR(&v, 1.0f, 1.0f, UTL_GetSizeVector(&v2) / 40.0f);
        UTL_ScaleV(mtx_p, &v);
        RwMatrixUpdate(mtx_p);
        RwFrameUpdateObjects(frame);
        RpClumpRender(lnz_clump);
    }
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
}
