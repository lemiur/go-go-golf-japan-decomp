// dsopen.c -- the month of a tour: who plays in which tournament, the scores of the others, and the screen that shows it
//
// The tables behind the numbers of players, groups and tournaments: see the top of opensub.c

#include "opening.h"

static void NpcScoreMake(u_char npcno, u_char courseno, char rlevel);
static void PlayerNpcScoreMake(u_char pno, u_char courseno, char rlevel);
static void DouhanGet(void);
static void DontoListMake(u_char pro);
static void DontoExec(u_char pro);
static void SavePlayerJyuku(void);

static u_char tbufapt = 0;    // nothing uses this one and the next, nor testbufa and testbufb
static u_char tbufbpt = 0;
static char npcsortbuf[20];    // the computer players of one group in order, from DontoListMake
static u_char testbufa[10];
static u_char testbufb[10];
static char NRbuf[3];    // three tournaments of next month, as indices in opTourData, from NextRank

/*
================
NpcPowerUpJob

The rlevel for the scores of player i: 0, but in June and July, the months of the World Classics, 1 in the tournaments 2 and 3
and 2 in the tournaments 4 and 5
================
*/
static u_char NpcPowerUpJob(u_char i)
{
    u_char ret = 0;
    u_char NP;

    if (common.nMonth == 6 || common.nMonth == 7) {
        if (i >= 7) {
            NP = common.NpcPlayer[i - 7].NowPlay;
        } else {
            NP = common.Player[i].NowPlay;
        }
        switch (NP) {
        case 0:
            break;
        case 1:
            break;
        case 2:
        case 3:
            ret = 1;
            break;
        case 4:
        case 5:
            ret = 2;
            break;
        }
    }
    return ret;
}

/*
================
dsinit

Sets the month up: puts everyone into the tournaments, and makes up the scores in those where the player is not
================
*/
void dsinit(void)
{
    int i;
    int ii;
    u_char nowpi;
    u_char rlv;

    for (i = 0; i < 60; i++) {
        common.NpcPlayer[i].NowPlay = 0;
    }

    DontoListMake(0);
    DontoExec(0);
    DontoListMake(1);
    DontoExec(1);
    DontoListMake(2);
    DontoExec(2);

    DouhanGet();

    for (i = 0; i < 7; i++) {
        for (ii = 0; ii < 21; ii++) {
            common.Player[i].Score[ii] = -1;
        }
    }
    for (i = 0; i < 60; i++) {
        for (ii = 0; ii < 21; ii++) {
            common.NpcPlayer[i].Score[ii] = -1;
        }
    }

    for (i = 0; i < 7; i++) {
        if (common.Player[i].NowPlay != common.Player[opPlayerNoGet()].NowPlay) {
            nowpi = nowplay2idx(common.Player[i].NowPlay);
            rlv = NpcPowerUpJob(i);
            PlayerNpcScoreMake(i, opTourData[common.nMonth - 1][nowpi].course - 1, rlv);
        }
    }
    for (i = 0; i < 60; i++) {
        if (common.NpcPlayer[i].NowPlay) {
            if (common.NpcPlayer[i].NowPlay != common.Player[opPlayerNoGet()].NowPlay) {
                nowpi = nowplay2idx(common.NpcPlayer[i].NowPlay);
                rlv = NpcPowerUpJob(i);    // BUG: it takes i for a player's number, which is i + 7 here
                NpcScoreMake(i, opTourData[common.nMonth - 1][nowpi].course - 1, rlv);
            }
        }
    }

    SavePlayerJyuku();
}

/*
================
NextRank

Fills NRbuf with the tournaments that the player may get into next month, by the one he is in now. m is the month: out of the
tournaments 3 and 5 the way is another one in May
================
*/
static void NextRank(char m)
{
    int i;    // not used, but the debug info lists it
    int ii;    // not used either, but in the debug info
    u_char c;    // not used either, but in the debug info
    u_char *jyunibufpt;    // not used either, but in the debug info

    switch (common.Player[opPlayerNoGet()].NowPlay) {
    case 1:
        NRbuf[0] = 1;
        NRbuf[1] = 1;
        NRbuf[2] = 0;
        break;
    case 5:
        if (m == 5) {
            NRbuf[0] = 4;
            NRbuf[1] = 3;
            NRbuf[2] = 3;
        } else {
            NRbuf[0] = 4;
            NRbuf[1] = 4;
            NRbuf[2] = 3;
        }
        break;
    case 4:
        NRbuf[0] = 4;
        NRbuf[1] = 3;
        NRbuf[2] = 2;
        break;
    case 3:
        if (m == 5) {
            NRbuf[0] = 2;
            NRbuf[1] = 1;
            NRbuf[2] = 1;
        } else {
            NRbuf[0] = 3;
            NRbuf[1] = 2;
            NRbuf[2] = 1;
        }
        break;
    case 2:
        NRbuf[0] = 2;
        NRbuf[1] = 1;
        NRbuf[2] = 1;
        break;
    case 0:
        break;
    }
}

/*
================
NpcGoukeiGet

The sum (goukei) of a computer player's points for the course, for big games and for his level. The higher, the better his scores
================
*/
static int NpcGoukeiGet(u_char npcno, u_char courseno)
{
    NPCPLAYER *pt;
    int i;

    pt = &common.NpcPlayer[npcno];

    i = pt->NpcPoint.course[courseno] * 3 + pt->NpcPoint.biggame * 2 + pt->NpcPoint.level;

    return i;
}

/*
================
PlayerNpcGoukeiGet

The same for a character whom the computer plays
================
*/
static int PlayerNpcGoukeiGet(u_char pno, u_char courseno)
{
    PlayerData *pt;
    int i;

    pt = &common.Player[pno];

    i = pt->NpcPoint.course[courseno] * 3 + pt->NpcPoint.biggame * 2 + pt->NpcPoint.level;
    return i;
}

/*
================
NpcSBGet

Chance in a score, in tenths of a stroke: less than num + rrr strokes
================
*/
static int NpcSBGet(u_char num, u_char rrr)
{
    return Randl((u_char) (num + rrr) * 10);
}

/*
================
NPCScoreChk

Makes low scores rarer: two under par or less becomes an eagle one time in four, else a birdie. A birdie becomes a par half
the time
================
*/
static char NPCScoreChk(u_char par, char score)
{
    char ret;

    if (score - par <= -2) {
        if (Randl(4) == 0) {
            ret = par - 2;
        } else {
            ret = par - 1;
        }
        return ret;
    }

    if (score - par <= -1) {
        if (Randl(2) == 0) {
            ret = par - 1;
        } else {
            ret = par;
        }
        return ret;
    }

    return score;
}

/*
================
HoleLevelChk

Keeps a score from being better than the hole allows: HoleLevelTBL has the best result against par
================
*/
static char HoleLevelChk(u_char courseno, u_char holeno, char score)
{
    char HoleLevelTBL[][18] = {
        { -1, -1, -1, -1, -1, -1, -1, -2, -1, -1, 0, -1, -1, -1, -1, -1, -2, -1 },
        { -1, -1, -1, -1, -1, -2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -2, -1 },
        { -1, -2, -1, -1, -1, -1, -1, -2, -1, -1, -1, -1, -1, -1, -1, -1, -2, -1 }
    };
    char dasu;

    dasu = HoleParTBL[courseno][holeno].par;

    if (HoleLevelTBL[courseno][holeno] > score - dasu) {
        return dasu + HoleLevelTBL[courseno][holeno];
    }
    return score;
}

/*
================
NpcScoreMake

Makes up a round of 18 holes for a computer player
================
*/
static void NpcScoreMake(u_char npcno, u_char courseno, char rlevel)
{
    int i;
    int iSB;
    int iGO;
    char sc;

    for (i = 0; i < 18; i++) {
        iSB = NpcSBGet(HoleParTBL[courseno][i].par, rlevel);
        iGO = NpcGoukeiGet(npcno, courseno);

        sc = (HoleParTBL[courseno][i].par * 10 - iGO + iSB + rlevel) / 10;

        sc = NPCScoreChk(HoleParTBL[courseno][i].par, sc);
        sc = HoleLevelChk(courseno, i, sc);

        common.NpcPlayer[npcno].Score[i] = sc;
    }
}

/*
================
PlayerNpcScoreMake

The same for a character whom the computer plays
================
*/
static void PlayerNpcScoreMake(u_char pno, u_char courseno, char rlevel)
{
    int i;
    int iSB;
    int iGO;
    char sc;

    for (i = 0; i < 18; i++) {
        iSB = NpcSBGet(HoleParTBL[courseno][i].par, rlevel);
        iGO = PlayerNpcGoukeiGet(pno, courseno);
        sc = (HoleParTBL[courseno][i].par * 10 - iGO + iSB + rlevel) / 10;

        sc = NPCScoreChk(HoleParTBL[courseno][i].par, sc);
        sc = HoleLevelChk(courseno, i, sc);

        common.Player[pno].Score[i] = sc;
    }
}

/*
================
douhanbufptpp

Goes on to the next place in douhanbuf, from the last back to the first, and returns what is there
================
*/
static char douhanbufptpp(void)
{
    if (++douhanbufpt > &douhanbuf[6]) {
        douhanbufpt = douhanbuf;
    }
    return *douhanbufpt;
}

/*
================
DouhanGet

Chooses who plays with the player (douhan: company): of the characters in the same tournament the next one in turn gets
PlayerST 1, the others 2
================
*/
static void DouhanGet(void)
{
    int i;
    char c;
    u_char pno;
    u_char now;

    c = -1;

    for (i = 0; i < 7; i++) {
        douhanbuf[i] = -1;
    }
    pno = opPlayerNoGet();
    now = common.Player[pno].NowPlay;
    for (i = 0; i < 7; i++) {
        if (pno == i) {
            continue;
        }
        if (now == common.Player[i].NowPlay) {
            douhanbuf[i] = i;
        }
    }

    for (i = 0; i < 7; i++) {
        if (i != pno) {
            common.Player[i].PlayerST = 2;
        }
    }
    for (i = 0; i < 7; i++) {
        if (douhanbufptpp() != -1) {
            c = *douhanbufpt;
            break;
        }
    }

    if (c != -1) {
        common.Player[c].PlayerST = 1;
        common.Player[c].Ope_Method = 4;
    }

    // with the select button down, the characters 0 and 2 (Arashi and Reiko) play together when the player has one of them
    ArashiReiko = opPadData & 0x100;

    if (ArashiReiko) {
        if (common.Player[0].PlayerST == 0) {
            for (i = 0; i < 7; i++) {
                if (common.Player[i].PlayerST) {
                    common.Player[i].PlayerST = 2;
                }
            }
            common.Player[2].PlayerST = 1;
            common.Player[2].Ope_Method = 4;
        }
        if (common.Player[2].PlayerST == 0) {
            for (i = 0; i < 7; i++) {
                if (common.Player[i].PlayerST) {
                    common.Player[i].PlayerST = 2;
                }
            }
            common.Player[0].PlayerST = 1;
            common.Player[0].Ope_Method = 4;
        }
    }
}

/*
================
DontoListMake

Sorts the computer players of group pro by all the prize money they have won, into npcsortbuf
================
*/
static void DontoListMake(u_char pro)
{
    int i;
    int ii;
    int no;
    char tmpbuf[20];
    char *pt;
    char topno;
    char *nsbufpt;

    nsbufpt = npcsortbuf;
    no = pro * 20;
    for (i = 0; i < 20; i++) {
        tmpbuf[i] = no + i;
    }

    for (i = 0; i < 20; i++) {
        for (pt = tmpbuf; *pt == -1; pt++) {
        }
        topno = *pt;

        for (; pt != &tmpbuf[20]; pt++) {
            if (*pt == -1) {
                continue;
            }

            if (common.NpcPlayer[*pt].AllWorldPrize + common.NpcPlayer[*pt].AllJapanPrize
                > common.NpcPlayer[topno].AllWorldPrize + common.NpcPlayer[topno].AllJapanPrize) {
                topno = *pt;
            } else {
                // nothing under this test in the release
            }
        }

        for (ii = 0; ii < 20; ii++) {
            if (tmpbuf[ii] == topno) {
                tmpbuf[ii] = -1;
            }
        }
        *nsbufpt = topno + 7;
        nsbufpt++;
    }
}

/*
================
DontoExec

Puts the computer players of group pro into the tournaments of the month, until each has 10 players, with the characters who are
in it already. Group 2 goes to the pro test, by chance; group 0 to the tournaments 5 and 4, group 1 to 3 and 2
================
*/
static void DontoExec(u_char pro)
{
    char pbuf[7];    // filled, and not read. The same for pl, dpl and pbufpt
    char pl = -1;
    char dpl = -1;
    char nnn;    // not used, but the debug info lists it
    char *pbufpt;
    char *pt;
    char c;
    u_char uc;    // not used either, but in the debug info
    int i;
    u_long money_a;
    u_long money_b;
    u_char num_a;
    u_char num_b;
    u_char num_ken;
    u_char now_a;
    u_char now_b;

    for (i = 0; i < 7; i++) {
        pbuf[i] = -1;
    }
    pbufpt = pbuf;
    num_a = 0;
    num_b = 0;
    num_ken = 0;

    for (i = 0; i < 7; i++) {
        switch (pro) {
        case 0:
            if (common.Player[i].NowPlay == 5) {
                num_a++;
            }
            if (common.Player[i].NowPlay == 4) {
                num_b++;
            }
            break;
        case 1:
            if (common.Player[i].NowPlay == 3) {
                num_a++;
            }
            if (common.Player[i].NowPlay == 2) {
                num_b++;
            }
            break;
        case 2:
            if (common.Player[i].NowPlay == 1) {
                num_ken++;
            }
            break;
        }
    }

    if (pro == 2) {
        // in April and September the best come first, else the last
        if (common.nMonth != 4 && common.nMonth != 9) {
            pt = &npcsortbuf[19];
            for (i = 0; i < 10; i++) {
                c = *pt;
                *pt = npcsortbuf[i];
                npcsortbuf[i] = c;
                pt--;
            }
        }

        pt = npcsortbuf;
        while (num_ken < 10) {
            if (pt >= &npcsortbuf[20]) {
                pt = npcsortbuf;
            }
            if (*pt == -1) {
                continue;    // BUG: pt stays where it is, so a second way through the list never ends here
            }
            if (Randl(4)) {
                common.NpcPlayer[*pt - 7].NowPlay = 1;
                num_ken++;
                *pt = -1;
            }
            pt++;
        }
    } else {
        // BUG: the tournaments 5, 4, 3 and 2 have the indices 4, 3, 2 and 1
        if (pro == 0) {
            money_a = opTourData[common.nMonth - 1][0].money;
            money_b = opTourData[common.nMonth - 1][1].money;
            now_a = 5;
            now_b = 4;
        } else {
            money_a = opTourData[common.nMonth - 1][2].money;
            money_b = opTourData[common.nMonth - 1][3].money;
            now_a = 3;
            now_b = 2;
        }

        // each goes where the prize money for one player is higher, or to the other one when there is no room
        pt = npcsortbuf;
        while (num_a < 10 || num_b < 10) {
            if (money_a / (num_a + 1) > money_b / (num_b + 1)) {
                if (num_a >= 10) {
                    goto to_b;
                }
            to_a:
                common.NpcPlayer[*pt - 7].NowPlay = now_a;
                num_a++;

                pt++;
            } else {
                if (num_b >= 10) {
                    goto to_a;
                }
            to_b:
                common.NpcPlayer[*pt - 7].NowPlay = now_b;
                num_b++;

                pt++;
            }
        }
    }
}

/*
================
SavePlayerJyuku

Keeps the player's skill with the five balls
================
*/
static void SavePlayerJyuku(void)
{
    u_char pno;

    pno = opPlayerNoGet();

    Pjyuku_S = common.Player[pno].Straight.JyukuExp;
    Pjyuku_D = common.Player[pno].Draw.JyukuExp;
    Pjyuku_F = common.Player[pno].Fade.JyukuExp;
    Pjyuku_H = common.Player[pno].High.JyukuExp;
    Pjyuku_L = common.Player[pno].Low.JyukuExp;
}

/*
================
RunTourProg

Leaves the game what it needs for the tournament, and ends the opening
================
*/
void RunTourProg(void)
{
    RwInt32 ply;
    RwInt32 mon;
    RwInt32 year;    // not used, but the debug info lists it
    RwInt32 syu;
    RwInt32 kin;

    mon = common.nMonth;
    ply = opPlayerNoGet();
    syu = common.Player[ply].NowPlay;
    kin = opTourData[mon - 1][syu - 1].money;

    common.gameMode = 0;
    common.PlayerCourse = opTourData[mon - 1][syu - 1].course;
    strcpy(common.strName, opTourData[mon - 1][syu - 1].strName);
    common.money = kin;
    opSetExecModule(2);
}

static ObjIni ObjData[] = {
    { "same/white", 0.5f, 0.5f, 2.0f, 2.0f, 0, -1 },
    { "data/sy/t_ready", 0.35f, 0.92f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/bar_3", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/bar_2", 0.5f, 0.5f, 0.0f, 1.0f, 0, -1 },
    { "data/sy/bar_1", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/ts01_st", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/ts02_dr", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/ts03_fd", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/ts04_hi", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/ts05_ro", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/nt01_1st", 0.4f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/nt01_2th", 0.4f, 0.425f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/nt01_6th", 0.4f, 0.35f, 1.0f, 1.0f, 0, -1 }
};

static ObjIni SelData[] = {
    { "data/sy/tr00_rea", 0.35f, 0.75f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/tr01_s_2", 0.3f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/tr03_s_2", 0.6f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/tr01_s_1", 0.3f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "data/sy/tr03_s_1", 0.6f, 0.5f, 1.0f, 1.0f, 0, -1 }
};

static RwChar *FceData[] = {
    "same/cf01_ara", "same/cf02_sin", "same/cf03_rei", "same/cf04_rik", "same/cf05_kan", "same/cf06_lil",
    "same/cf07_war"
};

static RwChar *NamData[] = {
    "data/n0/na01_ara", "data/n0/na02_sin", "data/n0/na03_rei", "data/n0/na04_rik", "data/n0/na05_kan",
    "data/n0/na06_liy", "data/n0/na07_war"
};

static RwChar *ClbData[] = {
    "data/n0/cl01_ara", "data/n0/cl02_sin", "data/n0/cl03_rei", "data/n0/cl04_rik", "data/n0/cl05_kan",
    "data/n0/cl06_liy", "data/n0/cl07_war"
};

static RwChar *LnkData[] = { "data/n0/tx04_kn", "data/n0/tx03_pr", "data/n0/tx02_tp", "data/n0/tx01_wt" };

static RwChar *Dfile[] = {
    "data/en/en01_sta", "data/en/en01_sta", "data/en/en02_nex", "data/en/en02_nex", "data/en/en03_tr2",
    "data/en/en05_sv2", "data/en/en03_tr", "data/en/en05_sv"
};

static RwChar *Chikei[] = { "data/i01_yam", "data/i02_umi", "data/i03_iwa" };

/*
================
Round2

Turns the two discs a step further, and returns 1 when one has come round
================
*/
RwInt32 Round2(RwInt32 offset)
{
    RwInt32 ii;
    RwInt32 rt = 0;

    for (ii = 0; ii < 2; ii++) {
        MetalRou(ObjNo[6] + ii);
        CharaDiskRotate(ObjNo[ii + 3] + offset, ii * 2, 0, 2, 45, 1, 2);
        if (obj[ObjNo[ii + 3] + offset].flags == 1) {
            TexCntReset(ObjNo[ii + 3] + offset);
            TexCntReset(ObjNo[6] + ii);
            opSideStep ^= 1;
            rt = 1;
        }
    }
    return rt;
}

/*
================
opgDataScreen

The data screen of a tour, one step at a time: the player and his skill, the tournament with its prize money and those of next
month, then the choice between playing and saving.

While ViewSkip is set (L1 or L2 is down), a step is repeated within one frame until it is done
================
*/
void opgDataScreen(void)
{
    RwInt32 ii;
    RwInt32 jj;
    SuujiStruct *Sp;
    static float pp[5];
    static float so;    // not used, but the debug info lists it
    static RwInt32 ply;
    static RwInt32 month;
    static RwInt32 year;    // stored, and not read. The same for rnk
    static RwInt32 nxtmonth;
    static RwInt32 nxtyear;
    static RwInt32 syu;
    static RwInt32 kin;
    static RwInt32 rnk;
    static RwInt32 cnt;    // not used either, but in the debug info
    static RwInt32 vct;

    switch (opModeSw2) {
    case 0:
        dsinit();
        ply = opPlayerNoGet();

        year = common.nYear;
        month = common.nMonth;
        nxtyear = common.nYear;
        nxtmonth = common.nMonth;
        if (++nxtmonth >= 13) {
            if (++nxtyear >= 2100) {
                nxtyear = 2000;
            }
            nxtmonth = 1;
        }
        syu = common.Player[ply].NowPlay;
        kin = opTourData[month - 1][syu - 1].money;
        if (kin > 99999999) {    // eight digits are shown
            kin = 99999999;
        }
        NextRank(month);
        switch (common.Player[opPlayerNoGet()].Rank) {
        case 0:
            rnk = 2;
            break;
        case 1:
            rnk = 1;
            break;
        case 2:
            rnk = 1;
            break;
        case 3:
            rnk = 0;
            break;
        }
        opModeSw2++;
        break;
    case 1:    // the textures
        if (TexBufMode == 0) {
            ObjNo[0] = TextureSetAll(ObjData, 1);
        }
        ObjNo[1] = Line2Set();
        ObjNo[11] = ReadTexture(FceData[ply]);
        PsetTexture(ObjNo[11], 0.175f, 0.55f);
        ObjNo[2] = TextureSetAll(&ObjData[1], 1);
        CopyTexture(ObjNo[2], 1, 0);
        ObjNo[3] = CharaReadDisk(Dfile, 8);
        ObjNo[4] = CopyTexture(ObjNo[3], 8, 1);
        ObjNo[5] = ReadTexture("same/metalb");
        ObjNo[6] = CopyTexture(ObjNo[5], 2, 0);
        MetalSet(ObjNo[6], 0);
        MetalSet(ObjNo[6] + 1, 2);
        ObjNo[7] = TextureSetAll(&ObjData[2], 1);
        CopyTexture(ObjNo[7], 4, 0);
        ObjNo[8] = TextureSetAll(&ObjData[3], 1);
        CopyTexture(ObjNo[8], 4, 0);
        ObjNo[9] = TextureSetAll(&ObjData[4], 1);
        CopyTexture(ObjNo[9], 4, 0);
        ObjNo[10] = TextureSetAll(&ObjData[5], 5);
        for (ii = 0; ii < 5; ii++) {
            obj[ObjNo[7] + ii].scr_l = 0.0f;
            PsetTexture(ObjNo[7] + ii, 0.44f, 0.75f - ii * 0.1f);
            obj[ObjNo[8] + ii].scr_l = 0.0f;
            PsetTexture(ObjNo[8] + ii, 0.44f, 0.75f - ii * 0.1f);
            PsetTexture(ObjNo[9] + ii, 0.5f, 0.75f - ii * 0.1f);
            PsetTexture(ObjNo[10] + ii, 0.35f, 0.73f - ii * 0.1f);
        }
        opModeSw2++;
        break;
    case 2:
        ObjNo[12] = ReadTexture(NamData[ply]);
        PsetTexture(ObjNo[12], 0.5f, 0.15f);
        ObjNo[13] = ReadTexture(ClbData[ply]);
        PsetTexture(ObjNo[13], 0.8f, 0.3f);
        ObjNo[14] = ReadTexture("data/n0/toku_k");
        PsetTexture(ObjNo[14], 0.775f, 0.3f);
        ObjNo[15] = ReadTexture(LnkData[common.Player[ply].Rank]);
        PsetTexture(ObjNo[15], 0.875f, 0.175f);
        ObjNo[16] = ReadTexture(CupData[month - 1][syu - 1]);
        PsetTexture(ObjNo[16], 0.75f, 0.75f);
        ObjNo[17] = ReadTexture("data/su41");
        ObjNo[18] = ReadTexture("data/t01_tuki");
        ObjNo[19] = ReadTexture("data/s04_suji");
        ObjNo[20] = ReadTexture("data/s01_oku");
        ObjNo[21] = ReadTexture("data/s02_man");
        ObjNo[22] = TextureSetAll(&ObjData[10], 3);
        ObjNo[23] = ReadTexture(CupData[nxtmonth - 1][NRbuf[0]]);
        ReadTexture(CupData[nxtmonth - 1][NRbuf[1]]);
        ReadTexture(CupData[nxtmonth - 1][NRbuf[2]]);
        ObjNo[24] = ReadTexture(Chikei[opTourData[nxtmonth - 1][NRbuf[0]].course - 1]);
        ReadTexture(Chikei[opTourData[nxtmonth - 1][NRbuf[1]].course - 1]);
        ReadTexture(Chikei[opTourData[nxtmonth - 1][NRbuf[2]].course - 1]);
        for (ii = 0; ii < 3; ii++) {
            PsetTexture(ObjNo[23] + ii, 0.65f, 0.5f - ii * 0.075f);
            RestTexture(ObjNo[23] + ii, 0.5f, 0.5f);
            PsetTexture(ObjNo[24] + ii, 0.9f, 0.5f - ii * 0.075f);
        }
        ObjNo[25] = TextureSetAll(SelData, 1);
        ObjNo[26] = TextureSetAll(&SelData[1], 4);

        opModeSw2++;
        break;
    case 3:    // the numbers
        Sp = Suuji;
        Sp->Suu = month;
        Sp->Mas = ObjNo[17];
        Sp->Pir = 0;
        Sp->Tan = ObjNo[18];
        Sp->Ket = 2;
        Sp->Ika = 0;
        SuujiStructSet(Suuji, 0.5f, 0.75f);

        Sp = &Suuji[1];
        Sp->Suu = nxtmonth;
        Sp->Mas = ObjNo[17];
        Sp->Pir = 0;
        Sp->Tan = ObjNo[18];
        Sp->Ket = 2;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[1], 0.25f, 0.5f);

        // the prize money, in groups of four digits
        Sp = &Suuji[2];
        Sp->Suu = kin / 10000;
        Sp->Mas = ObjNo[19];
        Sp->Pir = 0;
        Sp->Tan = ObjNo[20];
        Sp->Ket = 4;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[2], 0.6f, 0.65f);

        Sp = &Suuji[3];
        Sp->Suu = kin % 10000;
        Sp->Mas = ObjNo[19];
        Sp->Pir = 0;
        Sp->Tan = ObjNo[21];
        Sp->Ket = 4;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[3], 0.87f, 0.65f);

        if (kin / 10000 == 0) {
            SuujiStructMsk(2, -2);
            if (kin % 10000 == 0) {
                SuujiStructMsk(3, -2);
            }
        }

        if (TexBufMode == 0) {
            obj[ObjNo[0]].sound = 3;
            RwTextureDestroy(obj[ObjNo[0]].tx);
            mvpat = 3;
            mflag = 1;
        }
        opModeSw2++;
        break;
    case 4:
        if (TexBufMode == 0) {
            Fade_Inn(ObjNo[0], 60, 30);
            if (obj[ObjNo[0]].flags) {
                obj[ObjNo[3]].sound = 4;
                opModeSw2++;
            }
        } else {
            GSND_PlaySe(3);
            obj[ObjNo[3]].sound = 4;
            opModeSw2++;
        }
        break;
    case 5:    // the player and the discs come in
    skip5:
        Line2Mov(ObjNo[1], 1, 30);
        Fade_Inn(ObjNo[2], 30, 30);
        MoveLinn(ObjNo[2], 30, 30);
        Fade_Inn(ObjNo[2] + 1, 30, 30);
        MoveRinn(ObjNo[2] + 1, 30, 30);
        Fade_Inn(ObjNo[11], 15, 30);
        Fade_Inn(ObjNo[12], 30, 30);
        CharaDiskMov(ObjNo[3], 0, 0, 30, 1);
        CharaDiskMov(ObjNo[4], 2, 0, 30, 1);
        MetalMov(ObjNo[6], 0, 30, 1);
        MetalMov(ObjNo[6] + 1, 2, 30, 1);
        if (obj[ObjNo[3]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- データ画面                                   ---\n");
            printf("----------------------------------------------------\n");
            obj[ObjNo[2] + 1].viewf = -1;
            for (ii = 0; ii < 5; ii++) {
                obj[ObjNo[9] + ii].sound = 12;
            }
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip5;
        }
        break;
    case 6:    // the club he is best with, his rank and the bars for his skill
    skip6:
        Round2(0);
        Fade_Inn(ObjNo[13], 15, 30);
        Fade_Inn(ObjNo[14], 15, 30);
        Fade_Inn(ObjNo[15], 1, 30);
        for (ii = 0; ii < 5; ii++) {
            MoveLinn(ObjNo[7] + ii, ii * 6 + 30, 12);
            MoveLinn(ObjNo[8] + ii, ii * 6 + 30, 12);
            MoveLinn(ObjNo[9] + ii, ii * 6 + 30, 12);
            Fade_Inn(ObjNo[10] + ii, ii * 6 + 45, 12);
        }
        if (obj[ObjNo[10] + 4].flags) {
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip6;
        }
        break;
    case 7:
        Round2(0);
        pp[0] = common.Player[ply].Straight.JyukuExp * common.Player[ply].Straight.Soshitsu / 5000.0f;
        pp[1] = common.Player[ply].Draw.JyukuExp * common.Player[ply].Draw.Soshitsu / 5000.0f;
        pp[2] = common.Player[ply].Fade.JyukuExp * common.Player[ply].Fade.Soshitsu / 5000.0f;
        pp[3] = common.Player[ply].High.JyukuExp * common.Player[ply].High.Soshitsu / 5000.0f;
        pp[4] = common.Player[ply].Low.JyukuExp * common.Player[ply].Low.Soshitsu / 5000.0f;
        opModeSw2++;
        break;
    case 8:    // the bars grow
    skip8:
        Round2(0);
        jj = 0;
        for (ii = 0; ii < 5; ii++) {
            if (obj[ObjNo[8] + ii].scrSw < pp[ii]) {
                obj[ObjNo[8] + ii].scrSw += 0.01f;
            } else {
                obj[ObjNo[8] + ii].scrSw = pp[ii];
                jj++;
            }
        }
        if (jj == 5) {
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip8;
        }
        break;
    case 9:    // wait for the circle button
        Round2(0);
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2++;
            break;
        }
        break;
    case 10:    // the first page leaves
    skip10:
        if (Round2(0)) {
            TexCntReset(ObjNo[13]);
            TexCntReset(ObjNo[14]);
            for (ii = 0; ii < 5; ii++) {
                TexCntReset(ObjNo[7] + ii);
                TexCntReset(ObjNo[8] + ii);
                TexCntReset(ObjNo[9] + ii);
                TexCntReset(ObjNo[10] + ii);
                obj[ObjNo[9] + ii].sound = 13;
            }
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip10;
        }
        break;
    case 11:
    skip11:
        CharaDiskMov(ObjNo[3], 0, 0, 1, -1);
        CharaDiskMov(ObjNo[4], 2, 0, 1, -1);
        MetalMov(ObjNo[6], 0, 1, -1);
        MetalMov(ObjNo[6] + 1, 2, 1, -1);
        MoveLout(ObjNo[13], 30, 12);
        MoveLout(ObjNo[14], 30, 12);
        for (ii = 0; ii < 5; ii++) {
            MoveLout(ObjNo[7] + ii, ii * 6 + 6, 12);
            MoveLout(ObjNo[8] + ii, ii * 6 + 6, 12);
            MoveLout(ObjNo[9] + ii, ii * 6 + 6, 12);
            MoveLout(ObjNo[10] + ii, ii * 6, 12);
        }
        if (obj[ObjNo[13]].flags) {
            TexCntReset(ObjNo[6]);
            TexCntReset(ObjNo[6] + 1);
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip11;
        }
        break;
    case 12:    // the tournament of this month
    skip12:
        CharaDiskMov(ObjNo[3] + 2, 0, 0, 1, 1);
        CharaDiskMov(ObjNo[4] + 2, 2, 0, 1, 1);
        MetalMov(ObjNo[6], 0, 1, 1);
        MetalMov(ObjNo[6] + 1, 2, 1, 1);
        if (obj[ObjNo[4] + 2].flags) {
            obj[ObjNo[16]].sound = 12;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip12;
        }
        break;
    case 13:
    skip13:
        Round2(2);
        Zoom_Out(ObjNo[16], 1, 45, 10.0f, 1.0f);
        MoveLinn_Suji(Suuji, 1, 30);
        Zoom_Out_Suji(&Suuji[2], 15, 30, 10.0f, 1.0f);
        MoveLinn_Suji(&Suuji[2], 15, 30);
        Zoom_Out_Suji(&Suuji[3], 15, 30, 10.0f, 1.0f);
        MoveLinn_Suji(&Suuji[3], 15, 30);

        if (obj[ObjNo[16]].flags) {
            TexCntReset(ObjNo[16]);
            SuujiStructCls(0, 0);
            SuujiStructCls(2, 0);
            SuujiStructCls(3, 0);

            for (ii = 0; ii < 3; ii++) {
                obj[ObjNo[22] + ii].sound = 15;
            }
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip13;
        }
        break;
    case 14:    // it moves up, and those of next month come in
    skip14:
        Round2(2);
        MoveVsub_Suji(Suuji, 1, 90, 0.1f);
        MoveVsub(ObjNo[16], 1, 120, 0.5f);

        MoveVsub_Suji(&Suuji[2], 1, 120, 0.5f);
        MoveVsub_Suji(&Suuji[3], 1, 120, 0.77f);

        MoveLinn_Suji(&Suuji[1], 60, 30);
        for (ii = 0; ii < 3; ii++) {
            MoveLinn(ObjNo[22] + ii, ii * 12 + 90, 12);
            MoveLinn(ObjNo[23] + ii, ii * 12 + 90, 12);
            MoveLinn(ObjNo[24] + ii, ii * 12 + 90, 12);
        }
        if (obj[ObjNo[22] + 2].flags) {
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip14;
        }
        break;
    case 15:    // wait for the circle button
        Round2(2);
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2++;
            break;
        }
        break;
    case 16:    // the second page leaves
    skip16:
        if (Round2(2)) {
            TexCntReset(ObjNo[11]);
            TexCntReset(ObjNo[16]);
            for (ii = 0; ii < 3; ii++) {
                TexCntReset(ObjNo[22] + ii);
                TexCntReset(ObjNo[23] + ii);
                TexCntReset(ObjNo[24] + ii);
                obj[ObjNo[24] + ii].sound = 13;
            }

            for (ii = 0; ii < 4; ii++) {
                SuujiStructCls(ii, 0);
            }

            opModeSw2++;
        } else if (ViewSkip) {
            goto skip16;
        }
        break;
    case 17:
    skip17:
        CharaDiskMov(ObjNo[3] + 2, 0, 0, 1, -1);
        CharaDiskMov(ObjNo[4] + 2, 2, 0, 1, -1);
        MetalMov(ObjNo[6], 0, 1, -1);
        MetalMov(ObjNo[6] + 1, 2, 1, -1);
        Fade_Out(ObjNo[11], 15, 30);
        MoveLout_Suji(Suuji, 2, 12);
        MoveLout(ObjNo[16], 4, 12);
        MoveLout_Suji(&Suuji[2], 6, 12);
        MoveLout_Suji(&Suuji[3], 8, 12);

        MoveLout_Suji(&Suuji[1], 12, 12);
        for (ii = 0; ii < 3; ii++) {
            MoveLout(ObjNo[22] + ii, ii * 12 + 1, 12);
            MoveLout(ObjNo[23] + ii, ii * 12 + 1, 12);
            MoveLout(ObjNo[24] + ii, ii * 12 + 1, 12);
        }
        if (obj[ObjNo[11]].flags) {
            for (ii = 0; ii < 4; ii++) {
                SuujiStructCls(ii, 1);
            }
            obj[ObjNo[3] + 4].sound = 4;
            TexCntReset(ObjNo[6]);
            TexCntReset(ObjNo[6] + 1);
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip17;
        }
        break;
    case 18:    // the choice: 0 play, 1 save
    skip18:
        CharaDiskMov(ObjNo[3] + 4, 0, 0, 1, 1);
        CharaDiskMov(ObjNo[4] + 6, 2, 0, 1, 1);
        MetalMov(ObjNo[6], 0, 1, 1);
        MetalMov(ObjNo[6] + 1, 2, 1, 1);
        if (obj[ObjNo[3] + 4].flags) {
            opModeSw2 = 20;
        } else if (ViewSkip) {
            goto skip18;
        }
        break;
    case 20:
    skip20:
        Zoom_Out(ObjNo[25], 1, 30, 10.0f, 1.0f);
        Fade_Inn(ObjNo[26], 1, 30);
        Fade_Inn(ObjNo[26] + 3, 1, 30);
        if (obj[ObjNo[25]].flags) {
            for (ii = ObjNo[26]; ii <= ObjNo[26] + 4; ii++) {
                TexCntReset(ii);
            }
            opNextStep = 0;
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip20;
        }
        break;
    case 21:
        TexCntReset(ObjNo[3] + 4);
        TexCntReset(ObjNo[4] + 6);
        TexCntReset(ObjNo[6]);
        TexCntReset(ObjNo[6] + 1);
        opModeSw2++;
        // fall through
    case 22:    // circle takes it, right and left change it
        ZoomCursor(ObjNo[26], opNextStep, 2, 0.01f, 1.2f);
        if (opPadTrg & 0x20) {
            GSND_PlaySe(1);
            opModeSw2 = 50;
            break;
        }
        if (opPadTrg & 0x2000) {
            GSND_PlaySe(8);
            opNextStep ^= 1;
            vct = 1;
            opModeSw2 = 23;
            break;
        }
        if (opPadTrg & 0x8000) {
            GSND_PlaySe(8);
            opNextStep ^= 1;
            vct = -1;
            opModeSw2 = 23;
            break;
        }
        break;
    case 23:    // the discs turn to the other one
    skip23:
        ZoomCursor(ObjNo[26], opNextStep, 2, 0.01f, 1.2f);
        if (obj[ObjNo[3] + 4].flags) {
            opModeSw2 = 21;
        } else {
            CharaDiskRotate(ObjNo[3] + 4, 0, opNextStep, 15, 6, vct, 2);
            CharaDiskRotate(ObjNo[4] + 6, 2, opNextStep, 15, 6, vct, 2);
            MetalRot(ObjNo[6], 15, 6, vct);
            MetalRot(ObjNo[6] + 1, 15, 6, vct);
            if (ViewSkip) {
                goto skip23;
            }
        }
        break;
    case 50:    // everything leaves
        TexCntReset(ObjNo[3] + 4 + opNextStep);
        TexCntReset(ObjNo[4] + 6 + opNextStep);
        TexCntReset(ObjNo[6]);
        TexCntReset(ObjNo[6] + 1);
        for (ii = ObjNo[26]; ii <= ObjNo[26] + 4; ii++) {
            obj[ii].scrSw = 1.0f;
            obj[ii].scrSh = 1.0f;
        }
        opModeSw2++;
        break;
    case 51:
    skip51:
        CharaDiskMov(ObjNo[3] + 4 + opNextStep, 0, 0, 1, -1);
        CharaDiskMov(ObjNo[4] + 6 + opNextStep, 2, 0, 1, -1);
        MetalMov(ObjNo[6], 0, 1, -1);
        MetalMov(ObjNo[6] + 1, 2, 1, -1);
        if (obj[ObjNo[3] + 4 + opNextStep].flags) {
            obj[ObjNo[1]].viewf = -1;
            for (ii = 0; ii < 128; ii++) {
                if (obj[ii].viewf > 0) {
                    TexCntReset(ii);
                }
            }
            opModeSw2++;
        } else if (ViewSkip) {
            goto skip51;
        }
        break;
    case 52:
    skip52:
        for (ii = 0; ii < 128; ii++) {
            if (obj[ii].viewf > 0) {
                Fade_Out(ii, 1, 30);
            }
        }
        if (obj[ObjNo[25]].flags) {
            FinishTexture();
            mflag = 4;
            if (TexBufMode) {
                TextureLock = 0;
                TexBufReset(0);
                TextureInit(0);
                Mas_FinishTexture();
            }

            opModeSw2 = 99;
        } else if (ViewSkip) {
            goto skip52;
        }
        break;
    case 99:
        opModeSwInit();
        switch (opNextStep) {
        case 0:
            RunTourProg();
            break;
        case 1:
            opModeSw1 = 8;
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
