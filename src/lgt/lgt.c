// lgt.c -- lights: a table of RenderWare lights with their directions and colours

#include "common.h"

Lgt lgt_ary[30];

/*
================
LGT_InitMdul
================
*/
void LGT_InitMdul(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        lgt_ary[i].use = 0;
    }
}

/*
================
LGT_CreateAmbient

Makes a white light. Returns NULL if there is no free slot or no light could be made
================
*/
Lgt *LGT_CreateAmbient(RpWorld *world)
{
    Lgt *lgt;
    int mt;

    mt = MEM_SetType2(MAGSYS_MEMTYPE_LGT);
    lgt = LGT_GetLightBuf();
    if (lgt) {
        lgt->rp_lgt = RpLightCreate(rpLIGHTAMBIENT);
        if (!lgt->rp_lgt) {
            MEM_SetType2(mt);
            return NULL;
        }
        lgt->frame = NULL;
        RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
        LGT_SetColor(lgt, 1.0f, 1.0f, 1.0f);
        if (world) {
            RpWorldAddLight(world, lgt->rp_lgt);
        }
        lgt->use = 1;
    }
    MEM_SetType2(mt);
    return lgt;
}

/*
================
LGT_CreateDirectional

Makes a white light with the direction (0, -1, 0). Returns NULL if something could not be made
================
*/
Lgt *LGT_CreateDirectional(RpWorld *world)
{
    Lgt *lgt;
    int mt;

    mt = MEM_SetType2(MAGSYS_MEMTYPE_LGT);
    lgt = LGT_GetLightBuf();
    if (!lgt) {
        MEM_SetType2(mt);
        return NULL;
    }
    lgt->rp_lgt = RpLightCreate(rpLIGHTDIRECTIONAL);
    if (!lgt->rp_lgt) {
        MEM_SetType2(mt);
        return NULL;
    }
    lgt->frame = RwFrameCreate();
    if (!lgt->frame) {
        RpLightDestroy(lgt->rp_lgt);
        MEM_SetType2(mt);
        return NULL;
    }
    RwFrameSetIdentity(lgt->frame);
    RpLightSetFrame(lgt->rp_lgt, lgt->frame);
    RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
    LGT_SetColor(lgt, 1.0f, 1.0f, 1.0f);
    SET_VECTOR(&lgt->v, 0.0f, -1.0f, 0.0f);
    LGT_SetDirPos(lgt, &lgt->v, NULL);
    if (world) {
        RpWorldAddLight(world, lgt->rp_lgt);
    }
    lgt->use = 1;
    MEM_SetType2(mt);

    return lgt;
}

/*
================
LGT_Destroy
================
*/
void LGT_Destroy(Lgt *lgt)
{
    if (lgt->use) {
        RpWorldRemoveLight(RpLightGetWorld(lgt->rp_lgt), lgt->rp_lgt);
        if (lgt->frame) {
            RwFrameDestroy(lgt->frame);
        }
        RpLightDestroy(lgt->rp_lgt);
        lgt->use = 0;
    }
}

/*
================
LGT_DestroyAll
================
*/
void LGT_DestroyAll(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        LGT_Destroy(&lgt_ary[i]);
    }
}

/*
================
LGT_TermMdul
================
*/
void LGT_TermMdul(void)
{
    LGT_DestroyAll();
}

/*
================
LGT_GetLightBuf

Returns the first free slot, or NULL. The caller marks it as used
================
*/
Lgt *LGT_GetLightBuf(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        if (!lgt_ary[i].use) {
            return &lgt_ary[i];
        }
    }
    return NULL;
}

/*
================
LGT_SetDirPos

Puts the light at pos, or at the origin if pos is NULL, and turns it to dir unless that is NULL
================
*/
void LGT_SetDirPos(Lgt *lgt, MagVec *dir, MagVec *pos)
{
    RwV3d v;
    RwMatrix *mtx;

    mtx = RwFrameGetMatrix(lgt->frame);
    if (mtx) {
        UTL_InitMatrix(mtx);
        if (pos) {
            v = *pos;
        } else {
            SET_VECTOR(&v, 0.0f, 0.0f, 0.0f);
        }
        UTL_Translate(mtx, &v);
        if (dir) {
            UTL_TurnVMatrix(mtx, dir);
        }
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(lgt->frame);
    }
}

/*
================
LGT_SetColor

The components go from 0 to 1. lgt->col keeps them as bytes
================
*/
void LGT_SetColor(Lgt *lgt, float r, float g, float b)
{
    RwRGBAReal col;

    col.red = r;
    col.green = g;
    col.blue = b;
    col.alpha = 1.0f;
    RpLightSetColor(lgt->rp_lgt, &col);
    lgt->col.alpha = 255;
    lgt->col.red = (int) (r * 255.0f);
    lgt->col.green = (int) (g * 255.0f);
    lgt->col.blue = (int) (b * 255.0f);
}

/*
================
LGT_Disable
================
*/
void LGT_Disable(Lgt *lgt)
{
    if (lgt->use) {
        if (lgt->rp_lgt) {
            RpLightSetFlags(lgt->rp_lgt, 0);
        }
    }
}

/*
================
LGT_Enable
================
*/
void LGT_Enable(Lgt *lgt)
{
    if (lgt->use) {
        if (lgt->rp_lgt) {
            RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
        }
    }
}

/*
================
LGT_DisableAll
================
*/
void LGT_DisableAll(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        LGT_Disable(&lgt_ary[i]);
    }
}
