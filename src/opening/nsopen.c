// nsopen.c -- the choice of how many play (ninzu: number of people), and with which controller

#include "opening.h"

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
    MoveTexture(ObjNo[12] + dt, ObjNo[11] + ms);
    obj[ObjNo[12] + dt].scrPx = obj[ObjNo[8] + dt].scrPx + 0.23f;
    obj[ObjNo[12] + dt].scrPy = obj[ObjNo[8] + dt].scrPy + 0.025f;
    obj[ObjNo[12] + dt].scr_l = -obj[ObjNo[12] + dt].scr_w / 4.0f;
    obj[ObjNo[12] + dt].viewf = fg;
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
        selmax = common.gameMode == 1 ? 2 : 4;
        for (ii = 0; ii < 4; ii++) {
            Player[ii] = PadNum[ii];
        }
        ObjNo[1] = Line2Set();
        ObjNo[2] = TextureSetAll(ObjData, 1);
        ObjNo[3] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[3], 1, 0);
        ObjNo[4] = CharaReadDisk(file0, 4);
        ObjNo[5] = CharaReadDisk(file2, 4);
        ObjNo[6] = ReadTexture("same/metalb");
        ObjNo[7] = CopyTexture(ObjNo[6], 2, 0);
        MetalSet(ObjNo[7], 0);
        MetalSet(ObjNo[7] + 1, 2);

        if (common.gameMode == 1) {
            ObjNo[8] = TextureSetAll(ObjCont, 4);
        } else {
            ObjNo[8] = TextureSetAll(&ObjCont[4], 8);
        }

        ObjNo[9] = TextureSetAll(&ObjData[2], 1);
        CopyTexture(ObjNo[9], 3, 0);
        ObjNo[10] = TextureSetAll(&ObjData[3], 1);
        CopyTexture(ObjNo[10], 3, 0);
        ObjNo[11] = TextureSetAll(&ObjData[4], 4);
        ObjNo[12] = SearchTex();

        for (ii = 0; ii < selmax; ii++) {
            osm = &obj[ObjNo[8] + ii];
            osd = &obj[ObjNo[9] + ii];
            osd->scrPx = osm->scrPx + 0.2f;
            osd->scrPy = osm->scrPy - 0.015f;
            osd->scr_l = -osd->scr_w / 4.0f;
            osd = &obj[ObjNo[10] + ii];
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
        GSND_PlaySe(3);
        for (ii = 0; ii < selmax; ii++) {
            obj[ObjNo[8] + ii].sound = 22;
        }
        obj[ObjNo[4]].sound = 4;
        opModeSw2++;
        break;
    case 2:
    skip2:
        Line2Mov(ObjNo[1], 1, 30);
        Fade_Inn(ObjNo[2], 1, 30);
        Fade_Inn(ObjNo[3], 30, 75);
        MoveLinn(ObjNo[3], 30, 30);
        Fade_Inn(ObjNo[3] + 1, 30, 75);
        MoveRinn(ObjNo[3] + 1, 30, 30);
        CharaDiskMov(ObjNo[4], 0, 0, 30, 1);
        CharaDiskMov(ObjNo[5], 2, 0, 30, 1);
        MetalMov(ObjNo[7], 0, 30, 1);
        MetalMov(ObjNo[7] + 1, 2, 30, 1);
        for (ii = 0; ii < selmax; ii++) {
            jj = ii * 10 + 25;
            Zoom_Out(ObjNo[8] + ii + selmax, jj, 10, 10.0f, 1.0f);
            if (ii & 1) {
                MoveLinn(ObjNo[8] + ii, jj, 10);
            } else {
                MoveRinn(ObjNo[8] + ii, jj, 10);
            }
            ZoomOut2(ObjNo[9] + ii, ii * 15 + 30, 15, 0.5f, 1.5f, 1.0f, 0);
            ZoomOut2(ObjNo[12] + ii, ii * 15 + 30, 15, 0.5f, 1.5f, 1.0f, 0);
        }
        if (obj[ObjNo[9] + selmax - 1].flags) {
            obj[ObjNo[3] + 1].viewf = -1;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:
        TexCntReset(ObjNo[9]);
        obj[ObjNo[10] + opNextStep].sound = 23;
        SetPlay(opNextStep, Player[opNextStep], -1);
        opModeSw2++;
        break;
    case 4:
    skip4:
        ZoomOut2(ObjNo[9], 1, 15, 0.5f, 1.5f, 1.0f, 0);
        ZoomOut2(ObjNo[10], 1, 15, 0.5f, 1.5f, 1.0f, 0);
        ZoomOut2(ObjNo[12], 1, 15, 0.5f, 1.5f, 1.0f, 0);

        if (obj[ObjNo[12] + opNextStep].flags) {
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
            if (common.gameMode != 1) {
                for (ii = 0; ii < selmax; ii++) {
                    if (Player[ii] != 3) {
                        break;
                    }
                }
                if (ii == 4) {    // nobody at all
                    GSND_PlaySe(9);
                    break;
                }
            }

            GSND_PlaySe(1);
            opModeSw2 = 90;
            opNextStep = 0;
            break;
        }
        if (opPadTrg & 0x40) {
            GSND_PlaySe(9);
            opModeSw2 = 90;
            opNextStep = 1;
            break;
        }
        if (opPadTrg & 0x4000) {
            GSND_PlaySe(24);
            opBackStep = opNextStep;
            opNextStep = (opNextStep + 1) & (selmax - 1);
            vect = 1;
            opModeSw2 = 10;
            break;
        }
        if (opPadTrg & 0x1000) {
            GSND_PlaySe(24);
            opBackStep = opNextStep;
            opNextStep = (opNextStep - 1) & (selmax - 1);
            vect = -1;
            opModeSw2 = 10;
            break;
        }
        if (opPadTrg & 0x2000) {
            GSND_PlaySe(8);
            opSideStep = (opSideStep + 1) & 3;
            if (common.gameMode == 1 && opSideStep == 3) {
                opSideStep = 0;
            }
            Player[opNextStep] = opSideStep;
            vect = 1;
            opModeSw2 = 12;
            break;
        }
        if (opPadTrg & 0x8000) {
            GSND_PlaySe(8);
            opSideStep = (opSideStep - 1) & 3;
            if (common.gameMode == 1 && opSideStep == 3) {
                opSideStep = 2;
            }
            Player[opNextStep] = opSideStep;
            vect = -1;
            opModeSw2 = 12;
            break;
        }
        break;
    case 10:    // to another player
        TexCntReset(ObjNo[4]);
        TexCntReset(ObjNo[5]);
        TexCntReset(ObjNo[7]);
        TexCntReset(ObjNo[8]);
        TexCntReset(ObjNo[9] + opBackStep);
        TexCntReset(ObjNo[10] + opBackStep);
        TexCntReset(ObjNo[9] + opNextStep);
        TexCntReset(ObjNo[10] + opNextStep);
        SetPlay(opNextStep, Player[opNextStep], 2);
        opModeSw2++;
        // fall through
    case 11:
        keybf = ZoomOut2(ObjNo[9] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);
        keybf = ZoomOut2(ObjNo[10] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);
        keybf = ZoomOut2(ObjNo[12] + opNextStep, 6, 15, 0.5f, 1.5f, 1.0f, 0xF000);

        Fade_Out(ObjNo[10] + opBackStep, 1, 6);
        Fade_Inn(ObjNo[10] + opNextStep, 1, 6);

        if (obj[ObjNo[4]].flags == 0) {
            MetalRot(ObjNo[7], 15, 6, vect);
            CharaDiskRotate(ObjNo[4], 0, opNextStep, 15, 6, vect, 4);
        }
        if (Player[opNextStep] != opSideStep) {
            MetalRot(ObjNo[7] + 1, 15, 6, -1);
            CharaDiskRotate(ObjNo[5], 2, Player[opNextStep], 15, 6, -1, 4);
            if (obj[ObjNo[5]].flags) {
                opSideStep = Player[opNextStep];
            }
        }
        if (obj[ObjNo[10] + opNextStep].flags == 3) {
            opModeSw2 = 5;
        }
        break;
    case 12:    // another choice for the player
        SetPlay(opNextStep, opSideStep, 2);
        TexCntReset(ObjNo[6] + 1);    // guess: ObjNo[7] + 1 was meant, the ring that turns now. This is ObjNo[7]
        TexCntReset(ObjNo[5]);
        opModeSw2++;
        // fall through
    case 13:
        MetalRot(ObjNo[7] + 1, 15, 6, vect);
        CharaDiskRotate(ObjNo[5], 2, opSideStep, 15, 6, vect, 4);
        if (obj[ObjNo[5]].flags) {
            opModeSw2 = 5;
        }
        break;
    case 90:    // everything leaves
        obj[ObjNo[1]].viewf = -1;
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
        if (obj[ObjNo[2]].flags) {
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
                    Controller[ii] = 0;
                    break;
                case 1:
                    Controller[ii] = 1;
                    break;
                case 2:
                    Controller[ii] = 4;
                    break;
                case 3:
                    Controller[ii] = 5;
                    break;
                }
            }
            opModeSw1 = 2;
            break;
        case 1:
            opModeSw1 = 0;
            break;
        default:
            break;
        }
        // fall through
    default:
        break;
    }

    if (opModeSw2 >= 3 && opModeSw2 < 90) {
        ZoomCursor(ObjNo[8], opNextStep, selmax, 0.01f, 1.2f);
    }
    RenderFrame();
}
