// gmopen.c -- the menus of the opening: the mode of the game, a new or a loaded tour, and the options

#include "opening.h"

enum {
    SP_LINE, SP_GOLF, SP_MOD1, SP_DSK1, SP_DSK2, SP_MN01, SP_MN02, SP_DSK3, SP_DSK4, SP_MTAL, SP_MTA0,
    SP_OPT1, SP_SW01
};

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
        Controller[0] = PRIM_ITEM_CON1;
        for (ii = 1; ii < 4; ii++) {
            Controller[ii] = PRIM_ITEM_NON;
        }

        ObjNo[SP_LINE] = Line2Set();
        ObjNo[SP_GOLF] = TextureSetAll(ObjData, 1);
        ObjNo[SP_MOD1] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[SP_MOD1], 1, 0);
        ObjNo[SP_DSK1] = RoundSet(0, file, 2);
        ObjNo[SP_DSK2] = RoundSet(2, &file[4], 2);
        ObjNo[SP_MN01] = TextureSetAll(ObjMenu, 8);
        ObjNo[SP_MN02] = TextureSetAll(ObjMode, 4);
        ObjNo[SP_DSK3] = RoundSet(0, &file[8], 2);
        ObjNo[SP_DSK4] = RoundSet(2, &file[12], 2);
        ObjNo[SP_MTAL] = ReadTexture("same/metalb");
        ObjNo[SP_MTA0] = CopyTexture(ObjNo[SP_MTAL], 2, 0);
        MetalSet(ObjNo[SP_MTA0], 0);
        MetalSet(ObjNo[SP_MTA0] + 1, 2);
        ObjNo[SP_OPT1] = TextureSetAll(OptData, 2);
        ObjNo[SP_SW01] = TextureSetAll(&OptData[2], 4);
        opModeSw2++;
        break;
    case 1:
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- ゲームセレクト                               ---\n");
        printf("----------------------------------------------------\n");
        GSND_PlaySe(SHUHEN_MODSEL_IN);
        obj[ObjNo[SP_DSK1]].sound = SHUHEN_MODSEL_APEAR;
        opNextStep = 0;
        opModeSw2++;
        break;
    case 2:
    skip2:
        Line2Mov(ObjNo[SP_LINE], 1, 30);
        Fade_Inn(ObjNo[SP_GOLF], 1, 30);
        Fade_Inn(ObjNo[SP_MOD1], 30, 30);
        MoveLinn(ObjNo[SP_MOD1], 30, 30);
        Fade_Inn(ObjNo[SP_MOD1] + 1, 30, 30);
        MoveRinn(ObjNo[SP_MOD1] + 1, 30, 30);
        RoundMov(ObjNo[SP_DSK1], 0, 30, 1);
        RoundMov(ObjNo[SP_DSK2], 2, 30, 1);
        MetalMov(ObjNo[SP_MTA0], 0, 30, 1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 30, 1);
        MoveLinn(ObjNo[SP_MN01] + 4, 30, 20);
        MoveLinn(ObjNo[SP_MN01] + 5, 40, 15);
        MoveLinn(ObjNo[SP_MN01] + 6, 50, 10);
        MoveLinn(ObjNo[SP_MN01] + 7, 60, 5);

        if (obj[ObjNo[SP_MN01] + 7].flags) {
            TexCntReset(ObjNo[SP_MTA0]);
            TexCntReset(ObjNo[SP_MTA0] + 1);

            obj[ObjNo[SP_MOD1] + 1].viewf = -1;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:    // the menu. opNextStep: 0 a tour, 1 a match, 2 stroke play, 3 the options
        ZoomCursor(ObjNo[SP_MN01], opNextStep, 4, 0.01f, 1.2f);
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
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            opModeSw2 = 6;
            break;
        }
        break;
    case 4:
        GSND_PlaySe(SHUHEN_MODSEL_SENTAKU);
        opModeSw2++;
        // fall through
    case 5:
        ZoomCursor(ObjNo[SP_MN01], opNextStep, 4, 0.01f, 1.2f);
        rflag = DiskRotate(ObjNo[SP_DSK1], 15, 6, vec) & DiskRotate(ObjNo[SP_DSK2], 15, 6, vec);
        MetalRot(ObjNo[SP_MTA0], 15, 6, vec);
        MetalRot(ObjNo[SP_MTA0] + 1, 15, 6, vec);
        if (rflag) {
            opModeSw2 = 3;
        }
        break;
    case 6:
        GSND_PlaySe(SHUHEN_CHASEL_APEAR);
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 7:
    skip7:
        RoundMov(ObjNo[SP_DSK1], 0, 10, -1);
        RoundMov(ObjNo[SP_DSK2], 2, 10, -1);
        MetalMov(ObjNo[SP_MTA0], 0, 10, -1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 10, -1);
        MoveRout(ObjNo[SP_MN01], 4, 16);
        MoveRout(ObjNo[SP_MN01] + 4, 4, 16);
        MoveRout(ObjNo[SP_MN01] + 1, 8, 14);
        MoveRout(ObjNo[SP_MN01] + 5, 8, 14);
        MoveRout(ObjNo[SP_MN01] + 2, 12, 12);
        MoveRout(ObjNo[SP_MN01] + 6, 12, 12);
        MoveRout(ObjNo[SP_MN01] + 3, 16, 10);
        MoveRout(ObjNo[SP_MN01] + 7, 16, 10);
        if (obj[ObjNo[SP_DSK1]].flags) {
            TexCntReset(ObjNo[SP_MTA0]);
            TexCntReset(ObjNo[SP_MTA0] + 1);
            opModeSw2 = (opNextStep + 1) * 10;
        } else if (ViewSkip) {
            goto skip7;
        }
        break;
    case 10:
    skip10:
        Line2Mov(ObjNo[SP_LINE], 1, 30);
        RoundMov(ObjNo[SP_DSK3], 0, 1, 1);
        RoundMov(ObjNo[SP_DSK4], 2, 1, 1);
        MetalMov(ObjNo[SP_MTA0], 0, 1, 1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 1, 1);
        MoveLinn(ObjNo[SP_MN02] + 2, 5, 15);
        MoveLinn(ObjNo[SP_MN02] + 3, 15, 5);
        if (obj[ObjNo[SP_LINE]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- ロード選択                                   ---\n");
            printf("----------------------------------------------------\n");
            TexCntReset(ObjNo[SP_MTA0]);
            TexCntReset(ObjNo[SP_MTA0] + 1);
            opNextStep = 0;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip10;
        }
        break;
    case 11:    // opNextStep: 0 a new tour, 1 a saved one, 2 back
        ZoomCursor(ObjNo[SP_MN02], opNextStep, 2, 0.01f, 1.2f);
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
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            opModeSw2 = 14;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(SHUHEN_RANK_RANK);
            opNextStep = 2;
            opModeSw2 = 14;
            break;
        }
        break;
    case 12:
        GSND_PlaySe(SHUHEN_MODSEL_SENTAKU);
        opNextStep ^= 1;
        opModeSw2++;
        // fall through
    case 13:
        ZoomCursor(ObjNo[SP_MN02], opNextStep, 2, 0.01f, 1.2f);
        rflag = DiskRotate(ObjNo[SP_DSK3], 15, 6, vec) & DiskRotate(ObjNo[SP_DSK4], 15, 6, vec);
        MetalRot(ObjNo[SP_MTA0], 15, 6, vec);
        MetalRot(ObjNo[SP_MTA0] + 1, 15, 6, vec);
        if (rflag) {
            opModeSw2 = 11;
        }
        break;
    case 14:
        obj[ObjNo[SP_LINE]].viewf = -1;
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 15:
    skip15:
        if (opNextStep == 1) {
            Fade_Out(0, 1, 30);
        }
        Fade_Out(ObjNo[SP_GOLF], 1, 30);
        Fade_Out(ObjNo[SP_MOD1], 1, 30);
        RoundMov(ObjNo[SP_DSK3], 0, 10, -1);
        RoundMov(ObjNo[SP_DSK4], 2, 10, -1);
        MetalMov(ObjNo[SP_MTA0], 0, 10, -1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 10, -1);
        MoveRout(ObjNo[SP_MN02], 4, 16);
        MoveRout(ObjNo[SP_MN02] + 2, 4, 16);
        MoveRout(ObjNo[SP_MN02] + 1, 8, 14);
        MoveRout(ObjNo[SP_MN02] + 3, 8, 14);
        if (obj[ObjNo[SP_DSK4]].flags) {
            TexCntReset(ObjNo[SP_MTA0]);
            TexCntReset(ObjNo[SP_MTA0] + 1);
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
            common.gameMode = GAMEV_TOUR;
            opModeSw1 = OPMODESW_CS;
            break;
        case 1:
            mflag = 4;
            if (TexBufMode) {
                TextureLock = 0;
                TexBufReset(0);
                TextureInit(0);
                Mas_FinishTexture();
            }
            common.gameMode = GAMEV_TOUR;
            opModeSw1 = OPMODESW_LO;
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
        opModeSw1 = OPMODESW_NS;
        common.gameMode = GAMEV_MACTH;
        break;
    case 30:
        FinishTexture();
        opModeSwInit();
        opModeSw1 = OPMODESW_NS;
        common.gameMode = GAMEV_STO;
        break;
    case 40:
        opModeSw2++;
        // fall through
    case 41:
    skip41:
        Line2Mov(ObjNo[SP_LINE], 1, 30);
        MoveLinn(ObjNo[SP_OPT1], 5, 15);
        MoveLinn(ObjNo[SP_SW01] + 2, 5, 15);
        MoveLinn(ObjNo[SP_SW01] + 3, 15, 5);
        if (obj[ObjNo[SP_LINE]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- オプション                                   ---\n");
            printf("----------------------------------------------------\n");
            PutSelCont(ObjNo[SP_OPT1] + 1, 1, -1);
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip41;
        }
        break;
    case 42:    // the options: whether the pad shakes
        ZoomCursor(ObjNo[SP_SW01], common.Option_Inf.Dualshock_flag, 2, 0.01f, 1.2f);
        if ((opPadTrg & 0x2000) || (opPadTrg & 0x8000)) {
            GSND_PlaySe(SHUHEN_RANK_PLAYER);
            common.Option_Inf.Dualshock_flag ^= 1;
            break;
        }
        if (opPadTrg & 0x20) {
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            opModeSw2 = 43;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(SHUHEN_RANK_RANK);
            opModeSw2 = 43;
            break;
        }
        break;
    case 43:
        obj[ObjNo[SP_LINE]].viewf = -1;
        TexCntReset(-1);
        opModeSw2++;
        // fall through
    case 44:
        Fade_Out(ObjNo[SP_GOLF], 1, 30);
        Fade_Out(ObjNo[SP_MOD1], 1, 30);
        MoveRout(ObjNo[SP_OPT1], 4, 16);
        MoveRout(ObjNo[SP_OPT1] + 1, 4, 16);
        MoveRout(ObjNo[SP_SW01], 4, 16);
        MoveRout(ObjNo[SP_SW01] + 1, 4, 16);
        MoveRout(ObjNo[SP_SW01] + 2, 4, 16);
        MoveRout(ObjNo[SP_SW01] + 3, 4, 16);
        if (obj[ObjNo[SP_GOLF]].flags) {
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
