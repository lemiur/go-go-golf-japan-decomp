// csopen.c -- the screen on which the players choose their characters, and the data that all characters and computer players
// start with
//
// The numbers of players, groups and tournaments: see the top of opensub.c. Controller has who plays at each of the four places:
// 0 and 1 the two pads, 4 the computer, 5 nobody

#include "opening.h"

static RwInt32 Set[4];    // the character shown at each place
static RwInt32 Use[4];    // the character taken there, or -1

/*
================
PlayerDataInit

The seven characters at the start of a career: ranks, tournaments and skill, and no results yet
================
*/
void PlayerDataInit(void)
{
    int i;
    short s;
    u_char rankbuf[7] = { 0, 0, 0, 1, 1, 3, 3 };
    u_char nowpbuf[7] = { 1, 1, 1, 2, 2, 5, 5 };

    for (i = 0; i < 7; i++) {
        common.Player[i].Status = HOLE_EXIST;

        common.Player[i].Ope_Method = PRIM_ITEM_CON1;

        strcpy(common.Player[i].strName, PlayerInitData0[i].strName);

        common.Player[i].PlayerType = i;

        common.Player[i].Straight.JyukuExp = 20.0f;
        common.Player[i].Straight.Soshitsu = PlayerInitData0[i].ball1_so;

        common.Player[i].Draw.JyukuExp = 20.0f;
        common.Player[i].Draw.Soshitsu = PlayerInitData0[i].ball2_so;

        common.Player[i].Fade.JyukuExp = 20.0f;
        common.Player[i].Fade.Soshitsu = PlayerInitData0[i].ball3_so;

        common.Player[i].High.JyukuExp = 20.0f;
        common.Player[i].High.Soshitsu = PlayerInitData0[i].ball4_so;

        common.Player[i].Low.JyukuExp = 20.0f;
        common.Player[i].Low.Soshitsu = PlayerInitData0[i].ball5_so;

        for (s = 0; s < CLUB_MAX; s++) {
            common.Player[i].HavingClub[s] = 1;
        }
        common.Player[i].HavingClub[APPROACH_W] = 0;

        common.Player[i].Points = 0;

        common.Player[i].Oner = 0;

        common.Player[i].PlayerHole = 0;

        common.Player[i].AllJapanPrize = 0;

        common.Player[i].AllWorldPrize = 0;

        common.Player[i].YearJapanPrize = 0;

        common.Player[i].YearWorldPrize = 0;

        common.Player[i].WinNum = 0;
        common.Player[i].AllWinNum = 0;

        common.Player[i].GameNum = 0;

        common.Player[i].AllGameNum = 0;

        common.Player[i].DriverDistance = 0;

        common.Player[i].NpcPoint.level = PlayerInitData0[i].level;
        common.Player[i].NpcPoint.biggame = PlayerInitData0[i].biggame;
        common.Player[i].NpcPoint.course[0] = PlayerInitData0[i].cur1;
        common.Player[i].NpcPoint.course[1] = PlayerInitData0[i].cur2;
        common.Player[i].NpcPoint.course[2] = PlayerInitData0[i].cur3;
        common.Player[i].NpcPoint.tokui_club = PlayerInitData0[i].tokui_club;

        common.Player[i].Rank = rankbuf[i];

        common.Player[i].RankUpCnt = 0;

        common.Player[i].NowPlay = nowpbuf[i];

        common.Player[i].PlayerST = 2;

        common.Player[i].BdNum = 0;

        common.Player[i].ShotPatnum = 0;

        common.Player[i].ParNum = 0;

        for (s = 0; s < 21; s++) {
            common.Player[i].Score[s] = -1;
        }
        for (s = 0; s < 18; s++) {
            common.Player[i].UpDown[s] = 0;
        }

        common.Player[i].Shotnum = 0;

        common.Player[i].PatNum = 0;

        common.Player[i].DriverNum = 0;

        common.Player[i].Holenum = 0;

        common.Player[i].ParOnNum = 0;

        common.Player[i].EagleNum = 0;

        common.Player[i].BogieNum = 0;

        common.Player[i].DBogieNum = 0;

        common.Player[i].GoodShotNum = 0;

        common.Player[i].BadShotNum = 0;
    }
}

/*
================
NpcDataInit

The same for the 60 computer players
================
*/
void NpcDataInit(void)
{
    int i;
    int i2;

    for (i = 0; i < 60; i++) {
        strcpy(common.NpcPlayer[i].strName, NpcInitData0[i].strName);

        for (i2 = 0; i2 < 21; i2++) {
            common.NpcPlayer[i].Score[i2] = -1;
        }
        common.NpcPlayer[i].group = -1;

        common.NpcPlayer[i].NpcPoint.level = NpcInitData0[i].level;

        common.NpcPlayer[i].NpcPoint.course[0] = NpcInitData0[i].cur1;

        common.NpcPlayer[i].NpcPoint.course[1] = NpcInitData0[i].cur2;

        common.NpcPlayer[i].NpcPoint.course[2] = NpcInitData0[i].cur3;

        common.NpcPlayer[i].NpcPoint.biggame = NpcInitData0[i].biggame;

        common.NpcPlayer[i].NpcPoint.tokui_club = NpcInitData0[i].tokui_club;

        common.NpcPlayer[i].AllJapanPrize = 0;

        common.NpcPlayer[i].AllWorldPrize = 0;

        common.NpcPlayer[i].YearJapanPrize = 0;

        common.NpcPlayer[i].YearWorldPrize = 0;

        common.NpcPlayer[i].WinNum = 0;
        common.NpcPlayer[i].AllWinNum = 0;

        common.NpcPlayer[i].GameNum = 0;

        common.NpcPlayer[i].AllGameNum = 0;

        common.NpcPlayer[i].ShotPatnum = 0;

        common.NpcPlayer[i].DriverDistance = 0;
        common.NpcPlayer[i].NowPlay = NOWPLAY_NOT;
        common.NpcPlayer[i].EagleNum = 0;
        common.NpcPlayer[i].BdNum = 0;
        common.NpcPlayer[i].ParNum = 0;
        common.NpcPlayer[i].DriverNum = 0;

        common.NpcPlayer[i].BogieNum = 0;

        common.NpcPlayer[i].DBogieNum = 0;

        common.NpcPlayer[i].GoodShotNum = 0;

        common.NpcPlayer[i].BadShotNum = 0;

        common.NpcPlayer[i].curHole = 0;
        common.NpcPlayer[i].newRank = 0;
        common.NpcPlayer[i].oldRank = 0;
        for (i2 = 0; i2 < 18; i2++) {
            common.NpcPlayer[i].totalScore[i2] = 0;
        }

        common.NpcPlayer[i].curScore = 0;
        common.NpcPlayer[i].rankInfo = 0;
    }
}

enum {
    SP_BACK, SP_GOLF, SP_SEL0, SP_SELW, SP_FCE0, SP_TOKU, SP_BALL, SP_CHR0, SP_CHR1, SP_CHR2, SP_CHR3,
    SP_MTAL, SP_MTA0, SP_MTA1, SP_MTA2, SP_MTA3, SP_PLL0, SP_NAM0, SP_NAM1
};

static ObjIni ObjData[] = {
    { "same/gt_logo", 0.5f, 0.1f, 1.0f, 1.0f, 0, -1 },
    { "char/chasel_1", 0.5f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "char/chasel_w", 0.5f, 0.875f, 1.0f, 1.0f, 0, -1 },
    { "char/p1", 0.1f, 0.575f, 1.0f, 1.0f, 0, -1 },
    { "char/p2", 0.9f, 0.575f, 1.0f, 1.0f, 0, -1 },
    { "char/p3", 0.1f, 0.425f, 1.0f, 1.0f, 0, -1 },
    { "char/p4", 0.9f, 0.425f, 1.0f, 1.0f, 0, -1 }
};

static RwChar *Cfile[] = {
    "same/cf01_ara", "same/cf02_sin", "same/cf03_rei", "same/cf04_rik", "same/cf05_kan", "same/cf06_lil",
    "same/cf07_war"
};

static RwChar *Dfile[] = {
    "char/ec01_ara", "char/ec02_sin", "char/ec03_rei", "char/ec04_rik", "char/ec05_kan", "char/ec06_lil",
    "char/ec07_war"
};

static RwChar *Nfile[] = {
    "char/n01_ara", "char/n02_sin", "char/n03_rei", "char/n04_rik", "char/n05_kan", "char/n06_lil", "char/n07_war"
};

static RwChar *Tfile[] = { "char/ic01_w", "char/ic02_i", "char/ic03_p" };

static RwChar *Bfile[] = { "char/it00_st", "char/it01_dr", "char/it02_fa", "char/it03_lo", "char/it04_hi" };

// where the face, the name and the two signs for club and ball stand: x and y for each place
static float FacePos[] = { 0.2f, 0.75f, 0.8f, 0.75f, 0.2f, 0.25f, 0.8f, 0.25f };

static float NamePos[] = { 0.35f, 0.55f, 0.65f, 0.55f, 0.35f, 0.4f, 0.65f, 0.4f };

static float TokuPos[] = { 0.35f, 0.675f, 0.65f, 0.675f, 0.35f, 0.275f, 0.65f, 0.275f };

static float BallPos[] = { 0.425f, 0.675f, 0.575f, 0.675f, 0.425f, 0.275f, 0.575f, 0.275f };

static RwInt32 Pos[4] = { 3, 2, 0, 1 };    // the corner of each place's disc

/*
================
FadeOutInn_Main

Changes the picture in a row of mx that starts at no: ch comes in, and the one shown until now fades out. That is the one behind
ch when vt is 1, else the one before it. n0 fades out and n1 comes in with them. Returns TRUE when all four are done
================
*/
RwBool FadeOutInn_Main(RwInt32 no, RwInt32 ch, RwInt32 vt, RwInt32 mx, RwInt32 n0, RwInt32 n1)
{
    RwInt32 c0;
    RwInt32 c1;
    RwInt32 jj;

    c1 = no + ch;
    if (vt == 1) {
        jj = ch == mx - 1 ? 0 : ch + 1;
    } else {
        jj = ch == 0 ? mx - 1 : ch - 1;
    }
    c0 = no + jj;
    Fade_Out(c0, 1, 6);
    Fade_Inn(c1, 1, 6);
    Fade_Out(n0, 1, 6);
    Fade_Inn(n1, 1, 6);
    return obj[c0].flags && obj[c1].flags && obj[n0].flags && obj[n1].flags;
}

/*
================
SetName

Puts character ms's name at place dt. fg is the viewf of the picture
================
*/
void SetName(RwInt32 dt, RwInt32 ms, RwInt32 fg)
{
    MoveTexture(ObjNo[SP_NAM1] + dt, ObjNo[SP_NAM0] + ms);
    TexCntReset(ObjNo[SP_NAM1] + dt);
    obj[ObjNo[SP_NAM1] + dt].scrPx = NamePos[dt * 2];
    obj[ObjNo[SP_NAM1] + dt].scrPy = NamePos[dt * 2 + 1];
    obj[ObjNo[SP_NAM1] + dt].viewf = fg;
}

/*
================
CheckCharMask

Darkens the character that is shown now when another place has taken it. Returns 1 then
================
*/
RwInt32 CheckCharMask(void)
{
    ObjSet *ost;
    RwInt32 ii;
    RwInt32 jj;
    RwInt32 lock;

    jj = 255;
    lock = 0;
    for (ii = 0; ii < 4; ii++) {
        if (ii != opNextStep) {
            if (Controller[ii] != PRIM_ITEM_NON) {
                if (Use[ii] == opSideStep) {
                    jj = 128;
                    lock = 1;
                }
            }
        }
    }
    ost = &obj[ObjNo[SP_FCE0] + opSideStep];
    ost->color.red = ost->color.green = ost->color.blue = jj;

    return lock;
}

/*
================
opgCharSelect

The character screen, one step at a time: each place that isn't empty chooses in turn. opNextStep is the place, opSideStep the
character shown there. At the end opNextStep is 0 to go on, and 1 to go back to the choice of the game mode.

While ViewSkip is set (L1 or L2 is down), a step is repeated within one frame until it is done
================
*/
void opgCharSelect(void)
{
    float ss;
    ObjSet *ost;
    static RwInt32 ii;
    static RwInt32 jj;
    static RwInt32 kk;
    static RwInt32 vc;
    static RwInt32 pl;
    static RwInt32 lock;

    switch (opModeSw2) {
    case 0:
        NpcDataInit();
        PlayerDataInit();
        douhanbufpt = douhanbuf;

        lock = 0;
        pl = 0;
        opSideStep = 0;
        opNextStep = 0;
        for (ii = 0; ii < 4; ii++) {
            Set[ii] = 0;
            Use[ii] = -1;
        }
        // each place that isn't empty starts with a character of its own, and the first of them begins
        for (ii = 0; ii < 4; ii++) {
            if (Controller[ii] != PRIM_ITEM_NON) {
                Set[ii] = pl;
                if (pl == 0) {
                    opNextStep = ii;
                }
                pl++;
            }
        }

        ObjNo[SP_GOLF] = TextureSetAll(ObjData, 1);
        ObjNo[SP_SEL0] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[SP_SEL0], 2, 0);
        ObjNo[SP_SELW] = TextureSetAll(&ObjData[2], 1);
        ObjNo[SP_FCE0] = CharaReadNext(Cfile, 7);
        ObjNo[SP_TOKU] = CharaReadNext(Tfile, 3);
        CopyTexture(ObjNo[SP_TOKU], 2, 0);
        ObjNo[SP_BALL] = CharaReadNext(Bfile, 5);
        CopyTexture(ObjNo[SP_BALL], 2, 0);
        ObjNo[SP_CHR0] = CharaReadDisk(Dfile, 7);
        for (ii = 1; ii < 4; ii++) {
            ObjNo[ii + SP_CHR0] = ObjNo[SP_CHR0] + ii * 7;
            for (jj = 0; jj < 7; jj++) {
                MoveTexture(ObjNo[ii + SP_CHR0] + jj, ObjNo[SP_CHR0] + jj);
            }
        }
        ObjNo[SP_MTAL] = ReadTexture("same/metalb");
        ObjNo[SP_MTA0] = CopyTexture(ObjNo[SP_MTAL], 4, 0);
        for (ii = 0; ii < 4; ii++) {
            MetalSet(ObjNo[SP_MTA0] + ii, Pos[ii]);
        }
        ObjNo[SP_PLL0] = TextureSetAll(&ObjData[3], 4);
        ObjNo[SP_NAM0] = CharaReadNext(Nfile, 7);
        ObjNo[SP_NAM1] = SearchTex();
        for (ii = 0; ii < 4; ii++) {
            if (Controller[ii] != PRIM_ITEM_NON) {
                SetName(ii, Set[ii], -1);
            }
        }
        opModeSw2++;
        break;
    case 1:
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- キャラクター選択                             ---\n");
        printf("----------------------------------------------------\n");
        GSND_PlaySe(SHUHEN_CHASEL_IN);
        for (ii = 0; ii < 4; ii++) {
            obj[ObjNo[SP_PLL0] + ii].sound = SHUHEN_CHASEL_APEAR;
        }
        opModeSw2++;
        break;
    case 2:    // everything comes in
    skip2:
        Fade_Inn(ObjNo[SP_GOLF], 60, 30);
        CharSel3(ObjNo[SP_SEL0], 1, 60);
        jj = 60;
        kk = 0;
        for (ii = 0; ii < 4; ii++) {
            if (Controller[ii] != PRIM_ITEM_NON) {
                MetalMov(ObjNo[SP_MTA0] + ii, Pos[ii], 30, 1);
                CharaDiskMov(ObjNo[ii + SP_CHR0], Pos[ii], Set[ii], 30, 1);
                Fade_Inn(ObjNo[SP_NAM1] + ii, 90, 30);
                if (Controller[ii] != PRIM_ITEM_NON) {    // always true here
                    if (ii & 1) {
                        MoveRinn(ObjNo[SP_PLL0] + ii, jj, 30);
                    } else {
                        MoveLinn(ObjNo[SP_PLL0] + ii, jj, 30);
                    }
                    jj += 10;
                    kk = ii;
                }
            }
        }

        if (obj[ObjNo[SP_NAM1] + kk].flags) {
            obj[ObjNo[SP_SELW]].viewf = -1;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:    // the place whose turn it is
        opSideStep = Set[opNextStep];

        for (ii = 0; ii < 7; ii++) {
            ost = &obj[ObjNo[SP_FCE0] + ii];
            ost->color.red = ost->color.green = ost->color.blue = 255;
        }

        lock = CheckCharMask();

        for (ii = 0; ii < 7; ii++) {
            obj[ObjNo[SP_FCE0] + ii].scrPx = FacePos[opNextStep * 2];
            obj[ObjNo[SP_FCE0] + ii].scrPy = FacePos[opNextStep * 2 + 1];
            obj[ObjNo[SP_FCE0] + ii].scrRv = opNextStep & 1;
            obj[ObjNo[SP_FCE0] + ii].viewf = -1;
        }

        for (ii = 0; ii < 3; ii++) {
            obj[ObjNo[SP_TOKU] + ii].scrPx = TokuPos[opNextStep * 2];
            obj[ObjNo[SP_TOKU] + ii].scrPy = TokuPos[opNextStep * 2 + 1];
            obj[ObjNo[SP_TOKU] + ii].viewf = -1;
        }
        MoveTexture(ObjNo[SP_TOKU] + 3, ObjNo[SP_TOKU] + (PlayerInitData0[opSideStep].tokui_club - 1));

        for (ii = 0; ii < 5; ii++) {
            obj[ObjNo[SP_BALL] + ii].scrPx = BallPos[opNextStep * 2];
            obj[ObjNo[SP_BALL] + ii].scrPy = BallPos[opNextStep * 2 + 1];
            obj[ObjNo[SP_BALL] + ii].viewf = -1;
        }
        MoveTexture(ObjNo[SP_BALL] + 5, ObjNo[SP_BALL] + PlayerInitData0[opSideStep].tokui);
        opModeSw2++;
        break;
    case 4:    // the discs go to their sizes, 128 for this place and 168 for the others
        Fade_Inn(ObjNo[SP_TOKU] + 3, 1, 6);

        Fade_Inn(ObjNo[SP_BALL] + 5, 1, 6);

        for (ii = 0; ii < 4; ii++) {
            ss = opNextStep == ii ? 128.0f / WinWidth : 168.0f / WinWidth;
            for (jj = 0; jj < 7; jj++) {
                ost = &obj[ObjNo[ii + SP_CHR0] + jj];
                if (ost->scr_w < ss) {
                    ost->scr_w += 0.0125f;
                    ost->scr_h += 0.0125f;
                    if (ost->scr_w > ss) {
                        ost->scr_w = ss;
                        ost->scr_h = ss;
                    }
                }
                if (ost->scr_w > ss) {
                    ost->scr_w -= 0.0125f;
                    ost->scr_h -= 0.0125f;
                    if (ost->scr_w < ss) {
                        ost->scr_w = ss;
                        ost->scr_h = ss;
                    }
                }
            }
            ss = opNextStep == ii ? 112.0f / WinWidth : 144.0f / WinWidth;
            ost = &obj[ObjNo[SP_MTA0] + ii];
            if (ost->scr_w < ss) {
                ost->scr_w += 0.0125f;
                ost->scr_h += 0.0125f;
                if (ost->scr_w > ss) {
                    ost->scr_w = ss;
                    ost->scr_h = ss;
                }
            }
            if (ost->scr_w > ss) {
                ost->scr_w -= 0.0125f;
                ost->scr_h -= 0.0125f;
                if (ost->scr_w < ss) {
                    ost->scr_w = ss;
                    ost->scr_h = ss;
                }
            }
            ost->scr_l = -ost->scr_w / 2.0f;
            ost->scr_t = -ost->scr_h / 2.0f;
        }

        Fade_Inn(ObjNo[SP_FCE0] + opSideStep, 1, 6);
        if (obj[ObjNo[SP_FCE0] + opSideStep].flags) {
            opModeSw2++;
        }
        break;
    case 5:
        for (ii = 0; ii < 4; ii++) {
            TexCntReset(ObjNo[ii + SP_CHR0]);
            TexCntReset(ObjNo[SP_MTA0] + ii);
            TexCntReset(ObjNo[SP_NAM1] + ii);
        }

        TexCntReset(ObjNo[SP_TOKU] + 3);

        TexCntReset(ObjNo[SP_BALL] + 5);

        TexCntReset(ObjNo[SP_NAM1] + 4);

        for (ii = 0; ii < 7; ii++) {
            TexCntReset(ObjNo[SP_FCE0] + ii);
        }
        opModeSw2++;
        break;
    case 6:    // circle takes the character, cross goes back a place, down and up change it
        if ((opPadTrg & 0x20) && !lock) {
            Use[opNextStep] = opSideStep;
            for (ii = 0; ii < 4; ii++) {
                opNextStep = (opNextStep + 1) & 3;
                if (opNextStep == 0) {
                    GSND_PlaySe(SHUHEN_CHASEL_APEAR);
                    opModeSw2 = 90;
                    opNextStep = 0;
                    break;
                }

                if (Controller[opNextStep] != PRIM_ITEM_NON) {
                    GSND_PlaySe(SHUHEN_RANK_PLAYER);
                    opModeSw2 = 3;
                    break;
                }
            }
            break;
        }
        if (opPadTrg & 0x40) {
            Use[opNextStep] = -1;
            for (ii = 0; ii < 4; ii++) {
                if (opNextStep == 0) {
                    GSND_PlaySe(SHUHEN_RANK_RANK);
                    opModeSw2 = 90;
                    opNextStep = 1;
                    break;
                }

                opNextStep = (opNextStep - 1) & 3;
                if (Controller[opNextStep] != PRIM_ITEM_NON) {
                    opModeSw2 = 3;
                    break;
                }
            }
            break;
        }
        if (opPadTrg & 0x4000) {
            vc = -1;
            opModeSw2++;
            break;
        }
        if (opPadTrg & 0x1000) {
            vc = 1;
            opModeSw2++;
            break;
        }
        break;
    case 7:    // the next character, or the one before
        GSND_PlaySe(SHUHEN_CHASEL_SENTAKU);
        MoveTexture(ObjNo[SP_TOKU] + 4, ObjNo[SP_TOKU] + 3);
        MoveTexture(ObjNo[SP_BALL] + 6, ObjNo[SP_BALL] + 5);
        MoveTexture(ObjNo[SP_NAM1] + 4, ObjNo[SP_NAM1] + opNextStep);
        if (vc == -1) {
            opSideStep = opSideStep == 6 ? 0 : opSideStep + 1;
        } else {
            opSideStep = opSideStep == 0 ? 6 : opSideStep - 1;
        }
        MoveTexture(ObjNo[SP_TOKU] + 3, ObjNo[SP_TOKU] + (PlayerInitData0[opSideStep].tokui_club - 1));
        MoveTexture(ObjNo[SP_BALL] + 5, ObjNo[SP_BALL] + PlayerInitData0[opSideStep].tokui);
        SetName(opNextStep, opSideStep, -1);
        Set[opNextStep] = opSideStep;

        lock = CheckCharMask();
        opModeSw2++;
        break;
    case 8:
        Fade_Out(ObjNo[SP_TOKU] + 4, 1, 6);
        Fade_Inn(ObjNo[SP_TOKU] + 3, 1, 6);
        Fade_Out(ObjNo[SP_BALL] + 6, 1, 6);
        Fade_Inn(ObjNo[SP_BALL] + 5, 1, 6);
        if (obj[ObjNo[opNextStep + SP_CHR0]].flags == 0) {
            MetalRot(ObjNo[SP_MTA0] + opNextStep, 15, 6, vc);
            CharaDiskRotate(ObjNo[opNextStep + SP_CHR0], Pos[opNextStep], opSideStep, 15, 6, vc, 7);
        }
        if (FadeOutInn_Main(ObjNo[SP_FCE0], opSideStep, vc, 7, ObjNo[SP_NAM1] + 4, ObjNo[SP_NAM1] + opNextStep)) {
            opModeSw2 = 5;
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
            for (ii = 0; ii < 7; ii++) {
                common.Player[ii].PlayerST = 2;
                common.Player[ii].Ope_Method = PRIM_ITEM_NON;
            }
            for (ii = 0; ii < 4; ii++) {
                if (Controller[ii] != PRIM_ITEM_NON) {
                    common.Player[Set[ii]].PlayerST = Controller[ii] == PRIM_ITEM_COM;
                    common.Player[Set[ii]].Ope_Method = Controller[ii];
                }
            }
            if (common.gameMode == GAMEV_TOUR) {
                opModeSw1 = OPMODESW_GI;
            } else {
                opModeSw1 = OPMODESW_CO;
            }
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

    RenderFrame();
}
