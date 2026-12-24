// coursesopen.c -- the choice of a course: three pictures that turn like on a turntable, with the chosen one in front

#include "opening.h"

enum { SP_DAI0, SP_RAS0, SP_SEL0, SP_SEL1, SP_CONM, SP_CONS, SP_COND };

static ObjIni ObjData[] = {
    { "cose/c01_lgt", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "cose/c03_wes", 0.5f, 0.25f, 1.0f, 1.0f, 0, -1 },
    { "cose/c02_mou", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "cose/kaz", 0.5f, 0.25f, 1.0f, 1.0f, 0, -1 },
    { "cose/ti01_co", 0.1f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "cose/ti02_se", 0.275f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "cose/g01_lgt", 0.7f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "cose/g03_wes", 0.7f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "cose/g02_mou", 0.7f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "cose/t01_lgt", 0.7f, 0.3f, 1.0f, 1.0f, 0, -1 },
    { "cose/t03_wes", 0.7f, 0.3f, 1.0f, 1.0f, 0, -1 },
    { "cose/t02_mou", 0.7f, 0.3f, 1.0f, 1.0f, 0, -1 },
    { "cose/m01_lgt", 0.5f, 0.15f, 1.0f, 1.0f, 0, -1 },
    { "cose/m03_wes", 0.5f, 0.15f, 1.0f, 1.0f, 0, -1 },
    { "cose/m02_mou", 0.5f, 0.15f, 1.0f, 1.0f, 0, -1 }
};
static RwChar *CourseName[] = { "ライトヒルＧＣ", "マウンテンストーンＧＣ", "ウエストコーストＧＣ" };
static RwInt32 lp;    // steps since the turn began
static RwInt32 bk;    // the course that was chosen before
static RwInt32 posWk[3];    // where the three pictures are on the ellipse of storeXY
static float zx[68];
static float zy[68];
static float zz[68];

/*
================
DaiSet3

Puts the three pictures in their places and shows copies of them, the one furthest back first. pp is the viewf of the copies
================
*/
void DaiSet3(RwInt32 pp)
{
    ObjSet *ost;
    RwInt32 ii;
    RwInt32 jj;
    RwInt32 sp;
    RwInt32 st[3];

    for (ii = 0; ii < 3; ii++) {
        ost = &obj[ObjNo[SP_DAI0] + ii];
        ost->scrPx = zx[posWk[ii]];
        ost->scrPy = zy[posWk[ii]];
        ost->scrSw = ost->scrSh = zz[posWk[ii]];
        st[ii] = ii;
    }
    for (ii = 0; ii < 2; ii++) {
        for (jj = 1; jj < 3; jj++) {
            if (zy[posWk[st[ii]]] < zy[posWk[st[jj]]]) {
                sp = st[ii];
                st[ii] = st[jj];
                st[jj] = sp;
            }
        }
    }
    for (ii = 0; ii < 3; ii++) {
        MoveTexture(ObjNo[SP_DAI0] + 3 + ii, ObjNo[SP_DAI0] + st[ii]);
        obj[ObjNo[SP_DAI0] + 3 + ii].viewf = pp;
    }
}

/*
================
storeXY

Computes 60 places on an ellipse, from the front on, and the size there: 1 in front, a half at the back
================
*/
void storeXY(void)
{
    float ad;
    float rr;
    float zp;
    RwInt32 ii;

    rr = 270.0f;
    zp = 0.0f;
    ii = 0;

    ad = DEG2RAD(1.0f);
    for (ii = 0; ii < 60; ii++) {
        if (rr >= 360.0f) {
            rr = 0.0f;
        }
        if (zp >= 360.0f) {
            zp = 0.0f;
        }
        zx[ii] = cos(rr * ad) / 4.0 + 0.5;
        zy[ii] = sin(rr * ad) / 8.0 + 0.5;
        zz[ii] = (cos(zp * ad) + 1.0) / 2.0 * 0.5 + 0.5;
        rr += 6.0f;
        zp += 6.0f;
    }
    zx[ii] = zy[ii] = zz[ii] = -1.0f;
}

/*
================
opgCourseSelect

Goes on to opgGameIntroduction (opNextStep 0), or back to the choice of the characters
================
*/
void opgCourseSelect(void)
{
    static RwInt32 ii;
    static RwInt32 cours;

    switch (opModeSw2) {
    case 0:
        storeXY();
        lp = 0;
        for (ii = 0; ii < 3; ii++) {
            posWk[ii] = ii * 20;
        }
        ObjNo[SP_DAI0] = TextureSetAll(ObjData, 3);
        CopyTexture(ObjNo[SP_DAI0], 3, 1);
        DaiSet3(-1);
        ObjNo[SP_RAS0] = TextureSetAll(&ObjData[3], 1);
        obj[ObjNo[SP_RAS0]].scr_t = 0.0f;
        obj[ObjNo[SP_RAS0]].scrPy = 0.0f;
        obj[ObjNo[SP_RAS0]].color.alpha = 64;
        ObjNo[SP_SEL0] = TextureSetAll(&ObjData[4], 1);
        obj[ObjNo[SP_SEL0]].color.alpha = 128;
        ObjNo[SP_SEL1] = TextureSetAll(&ObjData[5], 1);
        obj[ObjNo[SP_SEL1]].color.alpha = 128;
        ObjNo[SP_CONM] = TextureSetAll(&ObjData[6], 3);
        ObjNo[SP_CONS] = TextureSetAll(&ObjData[9], 3);
        ObjNo[SP_COND] = TextureSetAll(&ObjData[12], 3);
        GSND_PlaySe(SHUHEN_CRSSEL_IN);
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- コース選択                                   ---\n");
        printf("----------------------------------------------------\n");
        opModeSw2++;
        break;
    case 1:
    skip1:
        Fade_Inn(ObjNo[SP_DAI0] + 3, 20, 30);
        Fade_Inn(ObjNo[SP_DAI0] + 4, 20, 30);
        Fade_Inn(ObjNo[SP_DAI0] + 5, 20, 30);
        Zoom_Inn(ObjNo[SP_RAS0], 40, 30);
        MoveUinn(ObjNo[SP_SEL0], 1, 30);
        MoveLinn(ObjNo[SP_SEL1], 1, 30);
        MoveRinn(ObjNo[SP_CONM], 20, 30);
        Fade_Inn(ObjNo[SP_CONS], 20, 30);
        Fade_Inn(ObjNo[SP_COND], 20, 30);
        if (obj[ObjNo[SP_RAS0]].flags) {
            GSND_PlaySe(SHUHEN_CRSSEL_IN);
            cours = 0;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip1;
        }
        break;
    case 2:
        if (opPadTrg & 0x20) {
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            opModeSw2 = 90;
            opNextStep = 0;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(SHUHEN_RANK_RANK);
            opModeSw2 = 90;
            opNextStep = 1;
            break;
        }
        if (opPadTrg & 0x8000) {
            GSND_PlaySe(SHUHEN_RANK_PLAYER);
            lp = 0;
            bk = cours;
            if (cours == 2) {
                cours = 0;
            } else {
                cours++;
            }
            TexCntReset(ObjNo[SP_CONM] + bk);
            TexCntReset(ObjNo[SP_CONM] + cours);
            TexCntReset(ObjNo[SP_CONS] + bk);
            TexCntReset(ObjNo[SP_CONS] + cours);
            TexCntReset(ObjNo[SP_COND] + bk);
            TexCntReset(ObjNo[SP_COND] + cours);
            opModeSw2 = 3;
            break;
        }
        if (opPadTrg & 0x2000) {
            GSND_PlaySe(SHUHEN_RANK_PLAYER);
            lp = 0;
            bk = cours;
            if (cours == 0) {
                cours = 2;
            } else {
                cours--;
            }
            TexCntReset(ObjNo[SP_CONM] + bk);
            TexCntReset(ObjNo[SP_CONM] + cours);
            TexCntReset(ObjNo[SP_CONS] + bk);
            TexCntReset(ObjNo[SP_CONS] + cours);
            TexCntReset(ObjNo[SP_COND] + bk);
            TexCntReset(ObjNo[SP_COND] + cours);
            opModeSw2 = 4;
            break;
        }
        break;
    case 3:    // turns to the next course
        Fade_Out(ObjNo[SP_CONM] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_CONM] + cours, 1, 15);
        Fade_Out(ObjNo[SP_CONS] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_CONS] + cours, 1, 15);
        Fade_Out(ObjNo[SP_COND] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_COND] + cours, 1, 15);
        for (ii = 0; ii < 3; ii++) {
            if (posWk[ii] == 0) {
                posWk[ii] = 59;
            } else {
                posWk[ii]--;
            }
        }
        DaiSet3(2);
        if (++lp == 20) {
            GSND_PlaySe(SHUHEN_CRSSEL_COURSENAME);
            opModeSw2 = 2;
        }
        break;
    case 4:    // turns to the one before
        Fade_Out(ObjNo[SP_CONM] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_CONM] + cours, 1, 15);
        Fade_Out(ObjNo[SP_CONS] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_CONS] + cours, 1, 15);
        Fade_Out(ObjNo[SP_COND] + bk, 1, 15);
        Fade_Inn(ObjNo[SP_COND] + cours, 1, 15);
        for (ii = 0; ii < 3; ii++) {
            if (posWk[ii] == 59) {
                posWk[ii] = 0;
            } else {
                posWk[ii]++;
            }
        }
        DaiSet3(2);
        if (++lp == 20) {
            GSND_PlaySe(SHUHEN_CRSSEL_COURSENAME);
            opModeSw2 = 2;
        }
        break;
    case 90:    // everything leaves
        for (ii = 1; ii < 128; ii++) {
            if (obj[ii].viewf > 0) {
                TexCntReset(ii);
            }
        }
        opModeSw2++;
        break;
    case 91:
    skip91:
        for (ii = 1; ii < 128; ii++) {
            if (obj[ii].viewf > 0) {
                Fade_Out(ii, 1, 30);
            }
        }
        if (obj[ObjNo[SP_RAS0]].flags) {
            opModeSw2 = 99;
        } else if (ViewSkip) {
            goto skip91;
        }
        break;
    case 99:
        FinishTexture();
        opModeSwInit();
        switch (opNextStep) {
        case 0:
            mflag = 4;
            TextureLock = 0;
            TexBufReset(0);
            TextureInit(0);
            Mas_FinishTexture();
            common.nYear = 2000;
            common.nMonth = 1;
            common.PlayerCourse = cours + 1;
            strcpy(common.strName, CourseName[cours]);
            opModeSw1 = OPMODESW_GI;
            break;
        case 1:
            opModeSw1 = OPMODESW_CS;
            break;
        }
    }

    RenderFrame();
}
