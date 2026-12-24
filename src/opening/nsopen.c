// nsopen.c -- the choice of how many play (ninzu: number of people), and with which controller

#include "opening.h"

enum {
    SP_BACK, SP_LINE, SP_GOLF, SP_MOD1, SP_DSK1, SP_DSK2, SP_MTAL, SP_MTA0, SP_MN01, SP_WK01, SP_WK11,
    SP_PL01, SP_PL02
};

static ObjIni ObjData[] = {
    { "same/gt_logo", 0.8f, 0.12f, 1.0f, 1.0f, 0, -1 },
    { "cont/t_consel", 0.38f, 0.92f, 1.0f, 1.0f, 0, -1 },
    { "cont/ring_1", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 },
    { "cont/ring_2", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 },
    { "cont/co_01", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 },
    { "cont/co_02", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 },
    { "cont/co_05", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 },
    { "cont/co_06", 0.0f, 0.0f, 1.0f, 1.0f, 0, -1 }
};
static ObjIni ObjCont[] = {
    { "cont/i01_p1_2", 0.2f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "cont/i02_p2_2", 0.3f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "cont/i01_p1_1", 0.2f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "cont/i02_p2_1", 0.3f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "cont/i01_p1_2", 0.15f, 0.75f, 1.0f, 1.0f, 0, -1 },
    { "cont/i02_p2_2", 0.2f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "cont/i03_p3_2", 0.25f, 0.45f, 1.0f, 1.0f, 0, -1 },
    { "cont/i04_p4_2", 0.3f, 0.3f, 1.0f, 1.0f, 0, -1 },
    { "cont/i01_p1_1", 0.15f, 0.75f, 1.0f, 1.0f, 0, -1 },
    { "cont/i02_p2_1", 0.2f, 0.6f, 1.0f, 1.0f, 0, -1 },
    { "cont/i03_p3_1", 0.25f, 0.45f, 1.0f, 1.0f, 0, -1 },
    { "cont/i04_p4_1", 0.3f, 0.3f, 1.0f, 1.0f, 0, -1 }
};
static RwChar *file0[] = { "cont/en07_p1", "cont/en08_p2", "cont/en09_p3", "cont/en10_p4" };
static RwChar *file2[] = { "cont/en01_c1", "cont/en02_c2", "cont/en05_c5", "cont/en06_c6" };
static RwInt32 PadNum[4] = { 0, 2, 3, 3 };
static RwInt32 Player[4];    // who plays: 0 and 1 the first and the second controller, 2 the computer, 3 nobody

/*
================
ZoomOut2

Lets a picture grow from the size z0 to z1 and shrink to z2; scrRc is the step. A button out of ks ends it at once: then the
buttons are returned, for the menu, and else 0
================
*/
RwInt32 ZoomOut2(RwInt32 no, RwInt32 wa, RwInt32 fr, float z0, float z1, float z2, RwInt32 ks)
{
    RwInt32 kyr = 0;
    ObjSet *ost = &obj[no];

    if (ost->move0 == 0.0f) {
        ost->move1 = z0;
    }
    if (opPadTrg & ks) {
        ost->move0 = wa;
        ost->scrRc = 2;
        ost->flags |= 2;
        ost->move1 = z2;
        ost->scrSw = ost->move1;
        ost->viewf = 2;
        kyr = opPadTrg;
    }
    if (++ost->move0 >= wa) {
        ost->move0 = wa;
        if (ost->sound != -1) {
            GSND_PlaySe(ost->sound);
            ost->sound = -1;
        }
        switch (ost->scrRc) {
        case 0:
            if ((ost->move1 += (z1 - z0) / fr) > z1) {
                ost->move1 = z1;
                ost->scrRc++;
            }
            ost->scrSw = ost->move1;
            ost->viewf = 2;
            break;
        case 1:
            if ((ost->move1 -= (z1 - z2) / fr) < z2) {
                ost->flags |= 2;
                ost->move1 = z2;
                ost->scrRc++;
            }
            ost->scrSw = ost->move1;
            ost->viewf = 2;
            break;
        case 2:
            break;
        }
    }

    return kyr;
}

/*
================
SetPlay

Shows what is chosen for player dt: ms, as in Player
================
*/
void SetPlay(RwInt32 dt, RwInt32 ms, RwInt32 fg)
{
    MoveTexture(ObjNo[SP_PL02] + dt, ObjNo[SP_PL01] + ms);
    obj[ObjNo[SP_PL02] + dt].scrPx = obj[ObjNo[SP_MN01] + dt].scrPx + 0.23f;
    obj[ObjNo[SP_PL02] + dt].scrPy = obj[ObjNo[SP_MN01] + dt].scrPy + 0.025f;
    obj[ObjNo[SP_PL02] + dt].scr_l = -obj[ObjNo[SP_PL02] + dt].scr_w / 4.0f;
    obj[ObjNo[SP_PL02] + dt].viewf = fg;
}

/*
================
opgNinzuSelect

Goes on to the choice of the characters (opNextStep 0), or back to the mode menu. In between, opNextStep is the player and
opSideStep what is chosen for him
================
*/
void opgNinzuSelect(void)
{
    RwInt32 ii;
    RwInt32 jj;
    ObjSet *osm;
    ObjSet *osd;
    static RwInt32 opBackStep;
    static RwInt32 vect;
    static RwInt32 keybf;
    static RwInt32 selmax;

    switch (opModeSw2) {
    case 0:
        keybf = 0;
        opSideStep = 0;
        opBackStep = 0;
        opNextStep = 0;
        selmax = common.gameMode == GAMEV_MACTH ? 2 : 4;
        for (ii = 0; ii < 4; ii++) {
            Player[ii] = PadNum[ii];
        }
        ObjNo[SP_LINE] = Line2Set();
        ObjNo[SP_GOLF] = TextureSetAll(ObjData, 1);
        ObjNo[SP_MOD1] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[SP_MOD1], 1, 0);
        ObjNo[SP_DSK1] = CharaReadDisk(file0, 4);
        ObjNo[SP_DSK2] = CharaReadDisk(file2, 4);
        ObjNo[SP_MTAL] = ReadTexture("same/metalb");
        ObjNo[SP_MTA0] = CopyTexture(ObjNo[SP_MTAL], 2, 0);
        MetalSet(ObjNo[SP_MTA0], 0);
        MetalSet(ObjNo[SP_MTA0] + 1, 2);

        if (common.gameMode == GAMEV_MACTH) {
            ObjNo[SP_MN01] = TextureSetAll(ObjCont, 4);
        } else {
            ObjNo[SP_MN01] = TextureSetAll(&ObjCont[4], 8);
        }

        ObjNo[SP_WK01] = TextureSetAll(&ObjData[2], 1);
        CopyTexture(ObjNo[SP_WK01], 3, 0);
        ObjNo[SP_WK11] = TextureSetAll(&ObjData[3], 1);
        CopyTexture(ObjNo[SP_WK11], 3, 0);
        ObjNo[SP_PL01] = TextureSetAll(&ObjData[4], 4);
        ObjNo[SP_PL02] = SearchTex();

        for (ii = 0; ii < selmax; ii++) {
            osm = &obj[ObjNo[SP_MN01] + ii];
            osd = &obj[ObjNo[SP_WK01] + ii];
            osd->scrPx = osm->scrPx + 0.2f;
            osd->scrPy = osm->scrPy - 0.015f;
            osd->scr_l = -osd->scr_w / 4.0f;
            osd = &obj[ObjNo[SP_WK11] + ii];
            osd->scrPx = osm->scrPx + 0.2f;
            osd->scrPy = osm->scrPy - 0.015f;
            osd->scr_l = -osd->scr_w / 4.0f;
            SetPlay(ii, Player[ii], -1);
        }
        opModeSw2++;
        break;
    case 1:
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- 人数選択画面                                 ---\n");
        printf("----------------------------------------------------\n");
        GSND_PlaySe(SHUHEN_MODSEL_IN);
        for (ii = 0; ii < selmax; ii++) {
            obj[ObjNo[SP_MN01] + ii].sound = SHUHEN_CONSEL_1PAPEAR;
        }
        obj[ObjNo[SP_DSK1]].sound = SHUHEN_MODSEL_APEAR;
        opModeSw2++;
        break;
    case 2:
    skip2:
        Line2Mov(ObjNo[SP_LINE], 1, 30);
        Fade_Inn(ObjNo[SP_GOLF], 1, 30);
        Fade_Inn(ObjNo[SP_MOD1], 30, 75);
        MoveLinn(ObjNo[SP_MOD1], 30, 30);
        Fade_Inn(ObjNo[SP_MOD1] + 1, 30, 75);
        MoveRinn(ObjNo[SP_MOD1] + 1, 30, 30);
        CharaDiskMov(ObjNo[SP_DSK1], 0, 0, 30, 1);
        CharaDiskMov(ObjNo[SP_DSK2], 2, 0, 30, 1);
        MetalMov(ObjNo[SP_MTA0], 0, 30, 1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 30, 1);
        for (ii = 0; ii < selmax; ii++) {
            jj = ii * 10 + 25;
            Zoom_Out(ObjNo[SP_MN01] + ii + selmax, jj, 10, 10.0f, 1.0f);
            if (ii & 1) {
                MoveLinn(ObjNo[SP_MN01] + ii, jj, 10);
            } else {
                MoveRinn(ObjNo[SP_MN01] + ii, jj, 10);
            }
            ZoomOut2(ObjNo[SP_WK01] + ii, ii * 15 + 30, 15, 0.5f, 1.5f, 1.0f, 0);
            ZoomOut2(ObjNo[SP_PL02] + ii, ii * 15 + 30, 15, 0.5f, 1.5f, 1.0f, 0);
        }
        if (obj[ObjNo[SP_WK01] + selmax - 1].flags) {
            obj[ObjNo[SP_MOD1] + 1].viewf = -1;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:
        TexCntReset(ObjNo[SP_WK01]);
        obj[ObjNo[SP_WK11] + opNextStep].sound = SHUHEN_CONSEL_1PLUMP;
        SetPlay(opNextStep, Player[opNextStep], -1);
        opModeSw2++;
        break;
    case 4:
    skip4:
        ZoomOut2(ObjNo[SP_WK01], 1, 15, 0.5f, 1.5f, 1.0f, 0);
        ZoomOut2(ObjNo[SP_WK11], 1, 15, 0.5f, 1.5f, 1.0f, 0);
        ZoomOut2(ObjNo[SP_PL02], 1, 15, 0.5f, 1.5f, 1.0f, 0);

        if (obj[ObjNo[SP_PL02] + opNextStep].flags) {
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip4;
        }
        break;
    case 5:    // the menu. A button that ended the zooming counts here
        opPadTrg |= keybf;
        keybf = 0;
        opModeSw2++;
        // fall through
    case 6:
        if (opPadTrg & 0x20) {
            if (common.gameMode != GAMEV_MACTH) {
                for (ii = 0; ii < selmax; ii++) {
                    if (Player[ii] != 3) {
                        break;
                    }
                }
                if (ii == 4) {    // nobody at all
                    GSND_PlaySe(SHUHEN_RANK_RANK);
                    break;
                }
            }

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
        if (opPadTrg & 0x4000) {
            GSND_PlaySe(SHUHEN_CONSEL_CON);
            opBackStep = opNextStep;
            opNextStep = (opNextStep + 1) & (selmax - 1);
            vect = 1;
            opModeSw2 = 10;
            break;
        }
        if (opPadTrg & 0x1000) {
            GSND_PlaySe(SHUHEN_CONSEL_CON);
            opBackStep = opNextStep;
            opNextStep = (opNextStep - 1) & (selmax - 1);
            vect = -1;
            opModeSw2 = 10;
            break;
        }
        if (opPadTrg & 0x2000) {
            GSND_PlaySe(SHUHEN_RANK_PLAYER);
            opSideStep = (opSideStep + 1) & 3;
            if (common.gameMode == GAMEV_MACTH && opSideStep == 3) {
                opSideStep = 0;
            }
            Player[opNextStep] = opSideStep;
            vect = 1;
            opModeSw2 = 12;
            break;
        }
        if (opPadTrg & 0x8000) {
            GSND_PlaySe(SHUHEN_RANK_PLAYER);
            opSideStep = (opSideStep - 1) & 3;
            if (common.gameMode == GAMEV_MACTH && opSideStep == 3) {
                opSideStep = 2;
            }
            Player[opNextStep] = opSideStep;
            vect = -1;
            opModeSw2 = 12;
            break;
        }
        break;
    case 10:    // to another player
        TexCntReset(ObjNo[SP_DSK1]);
        TexCntReset(ObjNo[SP_DSK2]);
        TexCntReset(ObjNo[SP_MTA0]);
        TexCntReset(ObjNo[SP_MN01]);
        TexCntReset(ObjNo[SP_WK01] + opBackStep);
        TexCntReset(ObjNo[SP_WK11] + opBackStep);
        TexCntReset(ObjNo[SP_WK01] + opNextStep);
        TexCntReset(ObjNo[SP_WK11] + opNextStep);
        SetPlay(opNextStep, Player[opNextStep], 2);
        opModeSw2++;
        // fall through
    case 11:
        keybf = ZoomOut2(ObjNo[SP_WK01] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);
        keybf = ZoomOut2(ObjNo[SP_WK11] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);
        keybf = ZoomOut2(ObjNo[SP_PL02] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);

        Fade_Out(ObjNo[SP_WK11] + opBackStep, 1, 6);
        Fade_Inn(ObjNo[SP_WK11] + opNextStep, 1, 6);

        if (obj[ObjNo[SP_DSK1]].flags == 0) {
            MetalRot(ObjNo[SP_MTA0], 15, 6, vect);
            CharaDiskRotate(ObjNo[SP_DSK1], 0, opNextStep, 15, 6, vect, 4);
        }
        if (Player[opNextStep] != opSideStep) {
            MetalRot(ObjNo[SP_MTA0] + 1, 15, 6, -1);
            CharaDiskRotate(ObjNo[SP_DSK2], 2, Player[opNextStep], 15, 6, -1, 4);
            if (obj[ObjNo[SP_DSK2]].flags) {
                opSideStep = Player[opNextStep];
            }
        }
        if (obj[ObjNo[SP_WK11] + opNextStep].flags == 3) {
            opModeSw2 = 5;
        }
        break;
    case 12:    // another choice for the player
        SetPlay(opNextStep, opSideStep, 2);
        TexCntReset(ObjNo[SP_MTAL] + 1);    // guess: ObjNo[7] + 1 was meant, the ring that turns now. This is ObjNo[7]
        TexCntReset(ObjNo[SP_DSK2]);
        opModeSw2++;
        // fall through
    case 13:
        MetalRot(ObjNo[SP_MTA0] + 1, 15, 6, vect);
        CharaDiskRotate(ObjNo[SP_DSK2], 2, opSideStep, 15, 6, vect, 4);
        if (obj[ObjNo[SP_DSK2]].flags) {
            opModeSw2 = 5;
        }
        break;
    case 90:    // everything leaves
        obj[ObjNo[SP_LINE]].viewf = -1;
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
        if (obj[ObjNo[SP_GOLF]].flags) {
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
            for (ii = 0; ii < 4; ii++) {
                switch (Player[ii]) {
                case 0:
                    Controller[ii] = PRIM_ITEM_CON1;
                    break;
                case 1:
                    Controller[ii] = PRIM_ITEM_CON2;
                    break;
                case 2:
                    Controller[ii] = PRIM_ITEM_COM;
                    break;
                case 3:
                    Controller[ii] = PRIM_ITEM_NON;
                    break;
                }
            }
            opModeSw1 = OPMODESW_CS;
            break;
        case 1:
            opModeSw1 = OPMODESW_GM;
            break;
        default:
            break;
        }
        // fall through
    default:
        break;
    }

    if (opModeSw2 >= 3 && opModeSw2 < 90) {
        ZoomCursor(ObjNo[SP_MN01], opNextStep, selmax, 0.01f, 1.2f);
    }
    RenderFrame();
}
