// gmopen.c -- the menus of the opening: the mode of the game, a new or a loaded tour, and the options

#include "opening.h"

static ObjIni ObjData[] = {
    { "same/gt_logo", 0.8f, 0.12f, 1.0f, 1.0f, 0, -1 },
    { "mode/ti01_md", 0.3f, 0.92f, 1.0f, 1.0f, 0, -1 }
};
static ObjIni ObjMenu[] = {
    { "mode/f01_tu2", 0.2f, 0.725f, 1.0f, 1.0f, 0, -1 },
    { "mode/f02_mh2", 0.4f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "mode/f03_st2", 0.6f, 0.475f, 1.0f, 1.0f, 0, -1 },
    { "mode/f04_op2", 0.7f, 0.325f, 1.0f, 1.0f, 0, -1 },
    { "mode/f01_tu1", 0.2f, 0.725f, 1.0f, 1.0f, 0, -1 },
    { "mode/f02_mh1", 0.4f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "mode/f03_st1", 0.6f, 0.475f, 1.0f, 1.0f, 0, -1 },
    { "mode/f04_op1", 0.7f, 0.325f, 1.0f, 1.0f, 0, -1 }
};
static ObjIni ObjMode[] = {
    { "mode/t01_c2", 0.4f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "mode/t02_c2", 0.6f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "mode/t01_c1", 0.4f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "mode/t02_c1", 0.6f, 0.4f, 1.0f, 1.0f, 0, -1 }
};
static ObjIni OptData[] = {
    { "mode/f05_du1", 0.32f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mode/f05_du2", 0.32f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mode/f07_of2", 0.6f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mode/f06_on2", 0.75f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mode/f07_of1", 0.6f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mode/f06_on1", 0.75f, 0.5f, 1.0f, 1.0f, 0, -1 }
};
static RwChar *file[] = {
    "mode/en/en10_tr", "mode/en/en11_mh", "mode/en/en12_sk", "mode/en/en13_op", "mode/en/en10_tr2",
    "mode/en/en11_mh2", "mode/en/en12_sk2", "mode/en/en13_op2", "mode/en/en01_nw", "mode/en/en02_cn",
    "mode/en/en01_nw", "mode/en/en02_cn", "mode/en/en01_nw2", "mode/en/en02_cn2", "mode/en/en01_nw2",
    "mode/en/en02_cn2"
};

/*
================
opgGameMode

The steps 10 to 16 are the tour, 20 and 30 the two other modes, and 40 to 45 the options, which are only whether the pad shakes
================
*/
void opgGameMode(void)
{
    RwInt32 ii;
    static RwInt32 vec;

    switch (opModeSw2) {
    case 0:
        Controller[0] = 0;
        for (ii = 1; ii < 4; ii++) {
            Controller[ii] = 5;
        }

        ObjNo[0] = Line2Set();
        ObjNo[1] = TextureSetAll(ObjData, 1);
        ObjNo[2] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[2], 1, 0);
        ObjNo[3] = RoundSet(0, file, 2);
        ObjNo[4] = RoundSet(2, &file[4], 2);
        ObjNo[5] = TextureSetAll(ObjMenu, 8);
        ObjNo[6] = TextureSetAll(ObjMode, 4);
        ObjNo[7] = RoundSet(0, &file[8], 2);
        ObjNo[8] = RoundSet(2, &file[12], 2);
        ObjNo[9] = ReadTexture("same/metalb");
        ObjNo[10] = CopyTexture(ObjNo[9], 2, 0);
        MetalSet(ObjNo[10], 0);
        MetalSet(ObjNo[10] + 1, 2);
        ObjNo[11] = TextureSetAll(OptData, 2);
        ObjNo[12] = TextureSetAll(&OptData[2], 4);
        opModeSw2++;
        break;
    case 1:
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- ゲームセレクト                               ---\n");
        printf("----------------------------------------------------\n");
        GSND_PlaySe(3);
        obj[ObjNo[3]].sound = 4;
        opNextStep = 0;
        opModeSw2++;
        break;
    case 2:
    skip2:
        Line2Mov(ObjNo[0], 1, 30);
        Fade_Inn(ObjNo[1], 1, 30);
        Fade_Inn(ObjNo[2], 30, 30);
        MoveLinn(ObjNo[2], 30, 30);
        Fade_Inn(ObjNo[2] + 1, 30, 30);
        MoveRinn(ObjNo[2] + 1, 30, 30);
        RoundMov(ObjNo[3], 0, 30, 1);
        RoundMov(ObjNo[4], 2, 30, 1);
        MetalMov(ObjNo[10], 0, 30, 1);
        MetalMov(ObjNo[10] + 1, 2, 30, 1);
        MoveLinn(ObjNo[5] + 4, 30, 20);
        MoveLinn(ObjNo[5] + 5, 40, 15);
        MoveLinn(ObjNo[5] + 6, 50, 10);
        MoveLinn(ObjNo[5] + 7, 60, 5);

        if (obj[ObjNo[5] + 7].flags) {
            TexCntReset(ObjNo[10]);
            TexCntReset(ObjNo[10] + 1);

            obj[ObjNo[2] + 1].viewf = -1;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:    // the menu. opNextStep: 0 a tour, 1 a match, 2 stroke play, 3 the options
        ZoomCursor(ObjNo[5], opNextStep, 4, 0.01f, 1.2f);
        if (opPadTrg & 0x4000) {
            opNextStep++;
            opNextStep &= 3;
            vec = -1;
            opModeSw2 = 4;
            break;
        }
        if (opPadTrg & 0x1000) {
            opNextStep--;
            opNextStep &= 3;
            vec = 1;
            opModeSw2 = 4;
            break;
        }
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2 = 6;
            break;
        }
        break;
    case 4:
        GSND_PlaySe(5);
        opModeSw2++;
        // fall through
    case 5:
        ZoomCursor(ObjNo[5], opNextStep, 4, 0.01f, 1.2f);
        rflag = DiskRotate(ObjNo[3], 15, 6, vec) & DiskRotate(ObjNo[4], 15, 6, vec);
        MetalRot(ObjNo[10], 15, 6, vec);
        MetalRot(ObjNo[10] + 1, 15, 6, vec);
        if (rflag) {
            opModeSw2 = 3;
        }
        break;
    case 6:
        GSND_PlaySe(1);
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 7:
    skip7:
        RoundMov(ObjNo[3], 0, 10, -1);
        RoundMov(ObjNo[4], 2, 10, -1);
        MetalMov(ObjNo[10], 0, 10, -1);
        MetalMov(ObjNo[10] + 1, 2, 10, -1);
        MoveRout(ObjNo[5], 4, 16);
        MoveRout(ObjNo[5] + 4, 4, 16);
        MoveRout(ObjNo[5] + 1, 8, 14);
        MoveRout(ObjNo[5] + 5, 8, 14);
        MoveRout(ObjNo[5] + 2, 12, 12);
        MoveRout(ObjNo[5] + 6, 12, 12);
        MoveRout(ObjNo[5] + 3, 16, 10);
        MoveRout(ObjNo[5] + 7, 16, 10);
        if (obj[ObjNo[3]].flags) {
            TexCntReset(ObjNo[10]);
            TexCntReset(ObjNo[10] + 1);
            opModeSw2 = (opNextStep + 1) * 10;
        } else if (ViewSkip) {
            goto skip7;
        }
        break;
    case 10:
    skip10:
        Line2Mov(ObjNo[0], 1, 30);
        RoundMov(ObjNo[7], 0, 1, 1);
        RoundMov(ObjNo[8], 2, 1, 1);
        MetalMov(ObjNo[10], 0, 1, 1);
        MetalMov(ObjNo[10] + 1, 2, 1, 1);
        MoveLinn(ObjNo[6] + 2, 5, 15);
        MoveLinn(ObjNo[6] + 3, 15, 5);
        if (obj[ObjNo[0]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- ロード選択                                   ---\n");
            printf("----------------------------------------------------\n");
            TexCntReset(ObjNo[10]);
            TexCntReset(ObjNo[10] + 1);
            opNextStep = 0;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip10;
        }
        break;
    case 11:    // opNextStep: 0 a new tour, 1 a saved one, 2 back
        ZoomCursor(ObjNo[6], opNextStep, 2, 0.01f, 1.2f);
        if (opPadTrg & 0x4000) {
            vec = -1;
            opModeSw2 = 12;
            break;
        }
        if (opPadTrg & 0x1000) {
            vec = 1;
            opModeSw2 = 12;
            break;
        }
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2 = 14;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(9);
            opNextStep = 2;
            opModeSw2 = 14;
            break;
        }
        break;
    case 12:
        GSND_PlaySe(5);
        opNextStep ^= 1;
        opModeSw2++;
        // fall through
    case 13:
        ZoomCursor(ObjNo[6], opNextStep, 2, 0.01f, 1.2f);
        rflag = DiskRotate(ObjNo[7], 15, 6, vec) & DiskRotate(ObjNo[8], 15, 6, vec);
        MetalRot(ObjNo[10], 15, 6, vec);
        MetalRot(ObjNo[10] + 1, 15, 6, vec);
        if (rflag) {
            opModeSw2 = 11;
        }
        break;
    case 14:
        obj[ObjNo[0]].viewf = -1;
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 15:
    skip15:
        if (opNextStep == 1) {
            Fade_Out(0, 1, 30);
        }
        Fade_Out(ObjNo[1], 1, 30);
        Fade_Out(ObjNo[2], 1, 30);
        RoundMov(ObjNo[7], 0, 10, -1);
        RoundMov(ObjNo[8], 2, 10, -1);
        MetalMov(ObjNo[10], 0, 10, -1);
        MetalMov(ObjNo[10] + 1, 2, 10, -1);
        MoveRout(ObjNo[6], 4, 16);
        MoveRout(ObjNo[6] + 2, 4, 16);
        MoveRout(ObjNo[6] + 1, 8, 14);
        MoveRout(ObjNo[6] + 3, 8, 14);
        if (obj[ObjNo[8]].flags) {
            TexCntReset(ObjNo[10]);
            TexCntReset(ObjNo[10] + 1);
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip15;
        }
        break;
    case 16:
        FinishTexture();
        opModeSwInit();
        switch (opNextStep) {
        case 0:
            common.gameMode = 0;
            opModeSw1 = 2;
            break;
        case 1:
            mflag = 4;
            if (TexBufMode) {
                TextureLock = 0;
                TexBufReset(0);
                TextureInit(0);
                Mas_FinishTexture();
            }
            common.gameMode = 0;
            opModeSw1 = 1;
            break;
        case 2:
            FinishTexture();
            opModeSwInit();
            break;
        }
        break;
    case 20:
        FinishTexture();
        opModeSwInit();
        opModeSw1 = 5;
        common.gameMode = 1;
        break;
    case 30:
        FinishTexture();
        opModeSwInit();
        opModeSw1 = 5;
        common.gameMode = 2;
        break;
    case 40:
        opModeSw2++;
        // fall through
    case 41:
    skip41:
        Line2Mov(ObjNo[0], 1, 30);
        MoveLinn(ObjNo[11], 5, 15);
        MoveLinn(ObjNo[12] + 2, 5, 15);
        MoveLinn(ObjNo[12] + 3, 15, 5);
        if (obj[ObjNo[0]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- オプション                                   ---\n");
            printf("----------------------------------------------------\n");
            PutSelCont(ObjNo[11] + 1, 1, -1);
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip41;
        }
        break;
    case 42:    // the options: whether the pad shakes
        ZoomCursor(ObjNo[12], common.Option_Inf.Dualshock_flag, 2, 0.01f, 1.2f);
        if ((opPadTrg & 0x2000) || (opPadTrg & 0x8000)) {
            GSND_PlaySe(8);
            common.Option_Inf.Dualshock_flag ^= 1;
            break;
        }
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2 = 43;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(9);
            opModeSw2 = 43;
            break;
        }
        break;
    case 43:
        obj[ObjNo[0]].viewf = -1;
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 44:
        Fade_Out(ObjNo[1], 1, 30);
        Fade_Out(ObjNo[2], 1, 30);
        MoveRout(ObjNo[11], 4, 16);
        MoveRout(ObjNo[11] + 1, 4, 16);
        MoveRout(ObjNo[12], 4, 16);
        MoveRout(ObjNo[12] + 1, 4, 16);
        MoveRout(ObjNo[12] + 2, 4, 16);
        MoveRout(ObjNo[12] + 3, 4, 16);
        if (obj[ObjNo[1]].flags) {
            opModeSw2++;
        }
        break;
    case 45:
        FinishTexture();
        opModeSwInit();
        break;
    default:
        break;
    }

    RenderFrame();
}
