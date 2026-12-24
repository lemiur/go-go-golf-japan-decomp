// opensub.c -- the opening's tables: rankings by wins, money and statistics, and what they are computed from
//
// The tables count the players as 0 to 6 and the computer players (NpcPlayer) as 7 to 66. The computer players stand in three
// groups of 20, best first; pro is the group. Player.Rank goes the other way:
// PLAYER_RANK_KEN for group 2, _PRO and _TPRO for group 1, _WPRO for group 0.
//
// par, "par on" (greens in regulation) and "par save" are used as in Japan; bd, eg, bg and dbg are birdies, eagles, bogeys and
// double bogeys, gs and bs what is better or worse than these

// RULE-EXCEPTION: R25, the original called Randl without a prototype: nGetPat passes its u_int whole, where the header's u_char
// would cut it, and nGetDra has the blocks of an implicit declaration. So the header's gets another name here
#define Randl Randl_with_prototype
#include "opening.h"
#undef Randl

/*
================
opSetExecModule

Ends the opening: ProgID is the program that runs next
================
*/
void opSetExecModule(int ProgID)
{
    SetExecModule(ProgID);
    opExitFlg = 1;
}

/*
================
opModeSwInit
================
*/
void opModeSwInit(void)
{
    opModeSw2 = 0;
    opModeSw3 = 0;
    opModeSw4 = 0;
    opModeSw5 = 0;
    opModeSw6 = 0;
    opModeSw7 = 0;
    opModeSw8 = 0;
}

/*
================
opResetAlls
================
*/
void opResetAlls(void)
{
}

/*
================
nowplay2idx

NowPlay is the tournament of the month, 1 (the pro test) to 5, or 0 for none. Returns its index in jyunibuf and opTourData
================
*/
u_char nowplay2idx(u_char np)
{
    if (np) {
        np--;
    }
    return np;
}

/*
================
jyuniGet

Returns the place (jyuni), 1 to 10, in the tournament that pno plays in, or -1
================
*/
char jyuniGet(u_char pno)
{
    u_char np;
    int i;
    char ret = -1;

    if (pno >= 7) {
        if (common.NpcPlayer[pno - 7].NowPlay == NOWPLAY_NOT) {
            return ret;
        }
        if ((np = common.NpcPlayer[pno - 7].NowPlay) != NOWPLAY_NOT) {
            np--;
            for (i = 0; i < 10; i++) {
                if (jyunibuf[np][i] == pno) {
                    ret = i + 1;
                }
            }
        }
    } else {
        if (common.Player[pno].NowPlay == NOWPLAY_NOT) {
            return ret;
        }
        if ((np = common.Player[pno].NowPlay) != NOWPLAY_NOT) {
            np--;
            for (i = 0; i < 10; i++) {
                if (jyunibuf[np][i] == pno) {
                    ret = i + 1;
                }
            }
        }
    }
    return ret;
}

/*
================
opPlayerNoGet

Returns the number of the character whom the player has (PlayerST 0), or 7
================
*/
u_char opPlayerNoGet(void)
{
    u_char i;

    for (i = 0; i < 7; i++) {
        if (common.Player[i].PlayerST == 0) {
            break;
        }
    }
    return i;
}

/*
================
PlayerScoreSum

Adds up the holes played so far
================
*/
u_int PlayerScoreSum(u_char pno)
{
    u_int sc = 0;
    int i;

    if (pno >= 7) {
        pno -= 7;
        for (i = 0; i < 18; i++) {
            if (common.NpcPlayer[pno].Score[i] == -1) {
                break;
            }
            sc += common.NpcPlayer[pno].Score[i];
        }
    } else {
        for (i = 0; i < 18; i++) {
            if (common.Player[pno].Score[i] == -1) {
                break;
            }
            sc += common.Player[pno].Score[i];
        }
    }
    return sc;
}

/*
================
PNchk

Returns 1 for a computer player
================
*/
u_char PNchk(u_char pno)
{
    if (pno < 7) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
WinNumSet

Counts a win for the first in each tournament but the pro test
================
*/
void WinNumSet(void)
{
    char pno;
    int i;

    for (i = 1; i < 5; i++) {
        pno = jyunibuf[i][0];
        if (pno >= 7) {
            pno -= 7;
            if (common.NpcPlayer[pno].WinNum != 0xFFFF) {
                common.NpcPlayer[pno].WinNum++;
            }
            if (common.NpcPlayer[pno].WinNum != 0xFFFF) {    // BUG: not AllWinNum, which this guards. The same below
                common.NpcPlayer[pno].AllWinNum++;
            }
        } else {
            if (common.Player[pno].WinNum != 0xFFFF) {
                common.Player[pno].WinNum++;
            }
            if (common.Player[pno].WinNum != 0xFFFF) {
                common.Player[pno].AllWinNum++;
            }
        }
    }
}

/*
================
WinNumTopGet

Sorts the players and computer players of group pro by their wins, into winjyuni
================
*/
void WinNumTopGet(u_char pro)
{
    char pno;    // not used, but the debug info lists it
    int i;
    int ii;
    u_char uc;
    u_char d;    // not used either, but in the debug info
    OpeningMoneyjyuni mjtmp[36];
    OpeningMoneyjyuni *mjtmppt;
    OpeningMoneyjyuni *toppt;

    for (i = 0; i < 36; i++) {
        mjtmp[i].f = -1;
        mjtmp[i].pno = 0;

        winjyuni[i].f = -1;
        winjyuni[i].pno = 0;
        winjyuni[i].strName[0] = 'A';
    }

    for (i = 0; i < 20; i++) {
        mjtmp[i].pno = pro * 20 + i + 7;
        mjtmp[i].WinNum = common.NpcPlayer[pro * 20 + i].WinNum;
        mjtmp[i].f = 0;
    }

    ii = 20;

    switch (pro) {
    case 0:
        uc = 3;
        break;
    case 1:
        uc = 1;
        break;
    case 2:
        uc = 0;
        break;
    }
    for (i = 0; i < 7; i++) {
        if (uc == common.Player[i].Rank) {
            mjtmp[ii].pno = i;
            mjtmp[ii].WinNum = common.Player[i].WinNum;
            mjtmp[ii].f = 0;
            ii++;
        }
    }

    if (uc == 1) {
        uc = 2;
        for (i = 0; i < 7; i++) {
            if (uc == common.Player[i].Rank) {
                mjtmp[ii].pno = i;
                mjtmp[ii].WinNum = common.Player[i].WinNum;
                mjtmp[ii].f = 0;
                ii++;
            }
        }
    }

    for (i = 0; i < ii; i++) {
        for (mjtmppt = mjtmp; mjtmppt->f == -1; mjtmppt++) {
        }
        toppt = mjtmppt;
        for (; mjtmppt != &mjtmp[36]; mjtmppt++) {
            if (mjtmppt->f == -1) {
                continue;
            }
            if (mjtmppt->WinNum > toppt->WinNum) {
                toppt = mjtmppt;
            } else {
                // nothing under this test in the release
            }
        }

        winjyuni[i].WinNum = toppt->WinNum;
        winjyuni[i].pno = toppt->pno;
        winjyuni[i].f = 0;

        toppt->f = -1;
    }

    for (i = 0; winjyuni[i].f != -1; i++) {
        if (winjyuni[i].pno >= 7) {
            strcpy(winjyuni[i].strName, NpcInitData0[winjyuni[i].pno - 7].strName);
        } else {
            strcpy(winjyuni[i].strName, PlayerInitData0[winjyuni[i].pno].strName);
        }
    }
}

/*
================
MoneyRankingSet

The same by their prize money, into moneyjyuni
================
*/
void MoneyRankingSet(u_char pro)
{
    char pno;    // not used, but the debug info lists it
    int i;
    int ii;
    u_char uc;
    u_char d;    // not used either, but in the debug info
    OpeningMoneyjyuni mjtmp[36];
    OpeningMoneyjyuni *mjtmppt;
    OpeningMoneyjyuni *toppt;

    for (i = 0; i < 36; i++) {
        mjtmp[i].f = -1;
        mjtmp[i].money = 4444;
        mjtmp[i].pno = 0;
        moneyjyuni[i].f = -1;
        moneyjyuni[i].money = 4444;
        moneyjyuni[i].pno = 0;
        moneyjyuni[i].strName[0] = 'A';
    }

    for (i = 0; i < 20; i++) {
        mjtmp[i].pno = pro * 20 + i + 7;

        mjtmp[i].money = common.NpcPlayer[pro * 20 + i].YearJapanPrize + common.NpcPlayer[pro * 20 + i].YearWorldPrize;
        mjtmp[i].f = 0;
    }

    ii = 20;

    switch (pro) {
    case 0:
        uc = 3;
        break;
    case 1:
        uc = 1;
        break;
    case 2:
        uc = 0;
        break;
    }
    for (i = 0; i < 7; i++) {
        if (uc == common.Player[i].Rank) {
            mjtmp[ii].pno = i;

            mjtmp[ii].money = common.Player[i].YearJapanPrize + common.Player[i].YearWorldPrize;
            mjtmp[ii].f = 0;
            ii++;
        }
    }

    if (uc == 1) {
        uc = 2;
        for (i = 0; i < 7; i++) {
            if (uc == common.Player[i].Rank) {
                mjtmp[ii].pno = i;

                mjtmp[ii].money = common.Player[i].YearJapanPrize + common.Player[i].YearWorldPrize;
                mjtmp[ii].f = 0;
                ii++;
            }
        }
    }

    for (i = 0; i < ii; i++) {
        for (mjtmppt = mjtmp; mjtmppt->f == -1; mjtmppt++) {
        }
        toppt = mjtmppt;
        for (; mjtmppt != &mjtmp[36]; mjtmppt++) {
            if (mjtmppt->f == -1) {
                continue;
            }
            if (mjtmppt->money > toppt->money) {
                toppt = mjtmppt;
            } else {
                // nothing under this test in the release
            }
        }

        moneyjyuni[i].money = toppt->money;
        moneyjyuni[i].pno = toppt->pno;
        moneyjyuni[i].f = 0;

        toppt->f = -1;
    }

    for (i = 0; moneyjyuni[i].f != -1; i++) {
        if (moneyjyuni[i].pno >= 7) {
            strcpy(moneyjyuni[i].strName, NpcInitData0[moneyjyuni[i].pno - 7].strName);
        } else {
            strcpy(moneyjyuni[i].strName, PlayerInitData0[moneyjyuni[i].pno].strName);
        }
    }
}

/*
================
nGetSto

Average strokes in a round. Adds the last round first.

Like all functions nGet..., it is for a computer player, from 7 on, or for one of the 7 characters whom the computer plays
(PlayerST 2). The functions pGet... are for the player and the one who plays with him
================
*/
static float nGetSto(u_char pno)
{
    int i;
    u_int total = 0;
    float ret = 0.0f;

    if (pno >= 7) {
        pno -= 7;

        for (i = 0; i < 18; i++) {
            if (common.NpcPlayer[pno].Score[i] == -1) {
                continue;
            }
            total += common.NpcPlayer[pno].Score[i];
        }
        common.NpcPlayer[pno].ShotPatnum += total;
        ret = (float) common.NpcPlayer[pno].ShotPatnum / common.NpcPlayer[pno].GameNum;
    } else {
        for (i = 0; i < 18; i++) {
            if (common.Player[pno].Score[i] == -1) {
                continue;
            }
            total += common.Player[pno].Score[i];
        }
        common.Player[pno].ShotPatnum += total;
        ret = (float) common.Player[pno].ShotPatnum / common.Player[pno].GameNum;
    }
    return ret;
}

/*
================
nGetDra

Average length of a drive. The 14 drives of the last round are made up first: 250 to 340 for group 0, 240 to 300 for group 1,
220 to 270 for group 2, and 15 more for those who are best with the driver
================
*/
static float nGetDra(u_char pno)
{
    u_int plus;
    int i;
    float ret;
    u_int base = 220;
    u_char pro;
    u_int r;

    if (pno >= 7) {
        pno -= 7;

        if (pno >= 40) {
            pro = 2;
        } else if (pno >= 20) {
            pro = 1;
        } else {
            pro = 0;
        }

        if (common.NpcPlayer[pno].NpcPoint.tokui_club == 1) {
            base = 235;
        }

        for (i = 0; i < 14; i++) {
            switch (pro) {
            case 0:
                plus = Randl(91) + 30 + base;
                break;
            case 1:
                plus = Randl(61) + 20 + base;
                break;
            case 2:
                plus = Randl(51) + base;
                break;
            }
            common.NpcPlayer[pno].DriverDistance += plus;
        }
        common.NpcPlayer[pno].DriverNum += i;
        ret = (float) common.NpcPlayer[pno].DriverDistance / common.NpcPlayer[pno].DriverNum;
    } else {
        if (common.Player[pno].Rank == PLAYER_RANK_KEN) {
            pro = 2;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_PRO) {
            pro = 1;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_TPRO) {
            pro = 1;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_WPRO) {
            pro = 0;
        }
        if (common.Player[pno].NpcPoint.tokui_club == 1) {
            base = 235;
        }
        for (i = 0; i < 14; i++) {
            switch (pro) {
            case 0:
                r = Randl(91);
                plus = r + 30 + base;
                break;
            case 1:
                r = Randl(61);
                plus = r + 20 + base;
                break;
            case 2:
                r = Randl(51);
                plus = r + base;
                break;
            }
            common.Player[pno].DriverDistance += plus;
        }
        common.Player[pno].DriverNum += i;
        ret = (float) common.Player[pno].DriverDistance / common.Player[pno].DriverNum;
    }
    return ret;
}

/*
================
nGetParon

Greens in regulation, estimated from the scores: each eagle, birdie, par, bogey and double bogey counts for a part of one.
keisu2 is for those who are best with the irons
================
*/
static float nGetParon(u_char pno)
{
    float keisu[5] = { 1.0f, 0.9f, 0.8f, 0.2f, 0.0f };
    float keisu2[5] = { 1.0f, 1.0f, 0.9f, 0.2f, 0.0f };
    u_char parcnt[5] = { 0 };    // BUG: too small, the counts run over all rounds
    float ppp;
    float ret;
    int i;
    float *keisupt;

    ppp = 0.0f;

    if (pno >= 7) {
        pno -= 7;

        if (common.NpcPlayer[pno].NpcPoint.tokui_club == 2) {
            keisupt = keisu2;
        } else {
            keisupt = keisu;
        }
        parcnt[0] = common.NpcPlayer[pno].GoodShotNum + common.NpcPlayer[pno].EagleNum;
        parcnt[1] = common.NpcPlayer[pno].BdNum;
        parcnt[2] = common.NpcPlayer[pno].ParNum;
        parcnt[3] = common.NpcPlayer[pno].BogieNum;
        parcnt[4] = common.NpcPlayer[pno].DBogieNum + common.NpcPlayer[pno].BadShotNum;

        for (i = 0; i < 5; i++) {
            ppp += *keisupt * parcnt[i];
            keisupt++;
        }
        ret = ppp / (common.NpcPlayer[pno].GameNum * 18);
    } else {
        if (common.Player[pno].NpcPoint.tokui_club == 2) {
            keisupt = keisu2;
        } else {
            keisupt = keisu;
        }
        parcnt[0] = common.Player[pno].GoodShotNum + common.Player[pno].EagleNum;
        parcnt[1] = common.Player[pno].BdNum;
        parcnt[2] = common.Player[pno].ParNum;
        parcnt[3] = common.Player[pno].BogieNum;
        parcnt[4] = common.Player[pno].DBogieNum + common.Player[pno].BadShotNum;

        for (i = 0; i < 5; i++) {
            ppp += *keisupt * parcnt[i];
            keisupt++;
        }

        ret = ppp / (common.Player[pno].GameNum * 18);
    }
    return ret;
}

/*
================
nGetPat

Putts on a hole, made up: 1.9 for group 2 and 1.7 for the others, and up to 0.1 more, or 0.05 for those who are best with the putter
================
*/
static float nGetPat(u_char pno)
{
    float ret;
    u_int para = 100;
    u_char pro;

    if (pno >= 7) {
        pno -= 7;

        if (pno >= 40) {
            pro = 2;
        } else if (pno >= 20) {
            pro = 1;
        } else {
            pro = 0;
        }
        if (common.NpcPlayer[pno].NpcPoint.tokui_club == 3) {
            para = 50;
        }
    } else {
        if (common.Player[pno].Rank == PLAYER_RANK_KEN) {
            pro = 2;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_PRO) {
            pro = 1;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_TPRO) {
            pro = 1;
        }
        if (common.Player[pno].Rank == PLAYER_RANK_WPRO) {
            pro = 0;
        }
        if (common.Player[pno].NpcPoint.tokui_club == 3) {
            para = 50;
        }
    }
    if (pro == 2) {
        ret = (Randl(para) + 1) * 0.001 + 1.9;
    } else {
        ret = (Randl(para) + 1) * 0.001 + 1.7;
    }
    return ret;
}

/*
================
nGetBd

Birdies or better in a round
================
*/
static float nGetBd(u_char pno)
{
    float ret;

    if (pno >= 7) {
        pno -= 7;
        ret = ((float) common.NpcPlayer[pno].BdNum + common.NpcPlayer[pno].EagleNum + common.NpcPlayer[pno].GoodShotNum)
                / common.NpcPlayer[pno].GameNum;
    } else {
        ret = ((float) common.Player[pno].BdNum + common.Player[pno].EagleNum + common.Player[pno].GoodShotNum)
                / common.Player[pno].GameNum;
    }

    return ret;
}

/*
================
nGetEg
================
*/
static u_int nGetEg(u_char pno)
{
    return common.NpcPlayer[pno].EagleNum;
}

/*
================
nGetParsave

Share of the holes with par or better
================
*/
static float nGetParsave(u_char pno)
{
    u_int total = 0;
    float ret;

    if (pno >= 7) {
        pno -= 7;
        total = common.NpcPlayer[pno].EagleNum + common.NpcPlayer[pno].BdNum + common.NpcPlayer[pno].ParNum;
        ret = (float) total / (common.NpcPlayer[pno].GameNum * 18);
    } else {
        total = common.Player[pno].EagleNum + common.Player[pno].BdNum + common.Player[pno].ParNum;
        ret = (float) total / (common.Player[pno].GameNum * 18);
    }
    return ret;
}

/*
================
pGetSto
================
*/
static float pGetSto(u_char pno)
{
    int i;
    u_int total = 0;
    float ret = 0.0f;

    for (i = 0; i < 18; i++) {
        if (common.Player[pno].Score[i] == -1) {
            continue;
        }
        total += common.Player[pno].Score[i];
    }
    common.Player[pno].ShotPatnum += total;

    ret = (float) common.Player[pno].ShotPatnum / common.Player[pno].GameNum;
    return ret;
}

/*
================
pGetDra
================
*/
static float pGetDra(u_char pno)
{
    float ret = 0.0f;

    if (common.Player[pno].DriverNum == 0) {
        return 0.0f;
    }
    ret = (float) common.Player[pno].DriverDistance / common.Player[pno].DriverNum;
    return ret;
}

/*
================
pGetParon
================
*/
static float pGetParon(u_char pno)
{
    float ret = 0.0f;

    ret = (float) common.Player[pno].ParOnNum / (common.Player[pno].GameNum * 18);

    return ret;
}

/*
================
pGetPat
================
*/
static float pGetPat(u_char pno)
{
    float ret = 0.0f;

    ret = (float) common.Player[pno].PatNum / (common.Player[pno].GameNum * 18);

    return ret;
}

/*
================
pGetBd
================
*/
static float pGetBd(u_char pno)
{
    float ret = 0.0f;

    ret = ((float) common.Player[pno].BdNum + common.Player[pno].EagleNum + common.Player[pno].GoodShotNum)
            / common.Player[pno].GameNum;

    return ret;
}

/*
================
pGetParsave
================
*/
static float pGetParsave(u_char pno)
{
    u_int total;
    float ret;

    total = common.Player[pno].EagleNum + common.Player[pno].BdNum + common.Player[pno].ParNum;
    ret = (float) total / (common.Player[pno].GameNum * 18);
    return ret;
}

/*
================
RankingSortBufTopGet

Sorts group pro by one of the statistics: 0 strokes, 1 drives, 2 par on, 3 putts, 4 birdies, 5 eagles, 6 par save. Returns the
number of the first, and leaves the place of the player in PlayerJyuniW.

0 strokes or putts means that someone played nowhere, and shouldn't win. BUG: nothing beats it when the first in the list has it
================
*/
u_char RankingSortBufTopGet(u_char para, u_char pro)
{
    int i;
    u_char rbuf[69];
    u_char cnt = 0;
    RankingSort *rsbpt;
    RankingSort *toppt;
    u_char playerno;

    for (i = 0; i < 69; i++) {
        rbuf[i] = 255;
    }
    for (i = 0; i < 67; i++) {
        rankingsortbuf[i].f = -1;
    }
    for (i = 0; i < 7; i++) {
        switch (pro) {
        case 0:
            if (rankingsortbuf[i].Rank == PLAYER_RANK_WPRO) {
                rankingsortbuf[i].f = 0;
                cnt++;
            }
            break;
        case 1:
            if (rankingsortbuf[i].Rank == PLAYER_RANK_PRO) {
                rankingsortbuf[i].f = 0;
                cnt++;
            }
            if (rankingsortbuf[i].Rank == PLAYER_RANK_TPRO) {
                rankingsortbuf[i].f = 0;
                cnt++;
            }
            break;
        case 2:
            if (rankingsortbuf[i].Rank == PLAYER_RANK_KEN) {
                rankingsortbuf[i].f = 0;
                cnt++;
            }
            break;
        }
    }

    for (i = 0; i < 20; i++) {
        rankingsortbuf[pro * 20 + i + 7].f = 0;
    }
    cnt += 20;

    switch (para) {
    case 0:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }

                if (rsbpt->sto < toppt->sto) {
                    if (rsbpt->sto != 0.0) {
                        toppt = rsbpt;
                    }
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 1:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->dra > toppt->dra) {
                    toppt = rsbpt;
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 2:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->paron > toppt->paron) {
                    toppt = rsbpt;
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 3:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->pat < toppt->pat) {
                    if (rsbpt->pat != 0.0) {
                        toppt = rsbpt;
                    }
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 4:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->bd > toppt->bd) {
                    toppt = rsbpt;
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 5:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->eg > toppt->eg) {
                    toppt = rsbpt;
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    case 6:
        for (i = 0; i < cnt; i++) {
            for (rsbpt = rankingsortbuf; rsbpt->f == -1; rsbpt++) {
            }
            toppt = rsbpt;
            for (; rsbpt < &rankingsortbuf[67]; rsbpt++) {
                if (rsbpt->f == -1) {
                    continue;
                }
                if (rsbpt->parsave > toppt->parsave) {
                    toppt = rsbpt;
                } else {
                    // nothing under this test in the release
                }
            }

            rbuf[i] = toppt->pno;

            toppt->f = -1;
        }
        break;
    }

    playerno = opPlayerNoGet();
    for (i = 0; i < cnt; i++) {
        if (rbuf[i] == playerno) {
            PlayerJyuniW = i + 1;
            break;
        }
    }

    return rbuf[0];
}

/*
================
rsb_init_WinNum

The functions rsb_init_... fill one member of rankingsortbuf[i] each
================
*/
static void rsb_init_WinNum(int i)
{
    if (i >= 7) {
        rankingsortbuf[i].WinNum = common.NpcPlayer[i - 7].WinNum;
    } else {
        rankingsortbuf[i].WinNum = common.Player[i].WinNum;
    }
}

/*
================
rsb_init_money
================
*/
static void rsb_init_money(int i)
{
    if (i >= 7) {
        rankingsortbuf[i].money = common.NpcPlayer[i - 7].YearJapanPrize + common.NpcPlayer[i - 7].YearWorldPrize;
    } else {
        rankingsortbuf[i].money = common.Player[i].YearJapanPrize + common.Player[i].YearWorldPrize;
    }
}

/*
================
rsb_init_Rank

BUG: the groups begin at 47 and 27, not at 48 and 28. Nothing reads the Rank of a computer player
================
*/
static void rsb_init_Rank(int i)
{
    if (i >= 7) {
        if (i >= 48) {
            rankingsortbuf[i].Rank = PLAYER_RANK_KEN;
        } else if (i >= 28) {
            rankingsortbuf[i].Rank = PLAYER_RANK_PRO;
        } else {
            rankingsortbuf[i].Rank = PLAYER_RANK_WPRO;
        }
    } else {
        rankingsortbuf[i].Rank = common.Player[i].Rank;
    }
}

/*
================
rsb_init_NowPlay
================
*/
static void rsb_init_NowPlay(int i)
{
    if (i >= 7) {
        rankingsortbuf[i].NowPlay = common.NpcPlayer[i - 7].NowPlay;
    } else {
        rankingsortbuf[i].NowPlay = common.Player[i].NowPlay;
    }
}

/*
================
rsb_init_eg
================
*/
static void rsb_init_eg(int i)
{
    if (i >= 7) {
        rankingsortbuf[i].eg = common.NpcPlayer[i - 7].EagleNum;
    } else {
        rankingsortbuf[i].eg = common.Player[i].EagleNum;
    }
}

/*
================
RankingSortBufSet

Fills rankingsortbuf with the statistics of everyone. Computer players who are in no tournament this month keep zeros
================
*/
void RankingSortBufSet(void)
{
    char pno;    // not used, but the debug info lists it
    int i;
    int ii;    // not used either, but in the debug info
    u_char uc;    // not used either, but in the debug info
    u_char d;    // not used either, but in the debug info

    for (i = 0; i < 67; i++) {
        rankingsortbuf[i].sto = 0.0f;
        rankingsortbuf[i].dra = 0.0f;
        rankingsortbuf[i].paron = 0.0f;
        rankingsortbuf[i].pat = 0.0f;
        rankingsortbuf[i].bd = 0.0f;
        rsb_init_eg(i);
        rankingsortbuf[i].parsave = 0.0f;
        rsb_init_WinNum(i);
        rsb_init_money(i);
        rsb_init_Rank(i);
        rsb_init_NowPlay(i);
        rankingsortbuf[i].pno = 0;
        rankingsortbuf[i].f = -1;
    }

    for (i = 0; i < 7; i++) {
        if (common.Player[i].PlayerST != 2) {
            rankingsortbuf[i].sto = pGetSto(i);
            rankingsortbuf[i].dra = pGetDra(i);
            rankingsortbuf[i].paron = pGetParon(i);
            rankingsortbuf[i].pat = pGetPat(i);
            rankingsortbuf[i].bd = pGetBd(i);
            rankingsortbuf[i].parsave = pGetParsave(i);
        } else {
            rankingsortbuf[i].sto = nGetSto(i);
            rankingsortbuf[i].dra = nGetDra(i);
            rankingsortbuf[i].paron = nGetParon(i);
            rankingsortbuf[i].pat = nGetPat(i);
            rankingsortbuf[i].bd = nGetBd(i);
            rankingsortbuf[i].parsave = nGetParsave(i);
        }
        rankingsortbuf[i].pno = i;
        rankingsortbuf[i].f = 0;
    }

    for (i = 7; i < 67; i++) {
        rankingsortbuf[i].pno = i;

        if (common.NpcPlayer[i - 7].NowPlay) {
            rankingsortbuf[i].sto = nGetSto(i);
            rankingsortbuf[i].dra = nGetDra(i);
            rankingsortbuf[i].paron = nGetParon(i);
            rankingsortbuf[i].pat = nGetPat(i);
            rankingsortbuf[i].bd = nGetBd(i);
            rankingsortbuf[i].parsave = nGetParsave(i);
        }
    }

    for (i = 0; i < 67; i++) {
        if (i >= 7) {
            strcpy(rankingsortbuf[i].strName, NpcInitData0[i - 7].strName);
        } else {
            strcpy(rankingsortbuf[i].strName, PlayerInitData0[i].strName);
        }
    }
}

/*
================
nAddEgBdPar

Adds the holes of the last round to the counts of eagles, birdies and so on
================
*/
void nAddEgBdPar(u_char pno)
{
    int i;
    u_char r;
    u_char c;
    char *pt;
    u_int eg;
    u_int bd;
    u_int par;
    u_int bg;
    u_int dbg;
    u_int gs;
    u_int bs;

    eg = 0;
    bd = 0;
    par = 0;
    bg = 0;
    dbg = 0;
    gs = 0;
    bs = 0;

    if (common.NpcPlayer[pno].NowPlay) {
        r = nowplay2idx(common.NpcPlayer[pno].NowPlay);
        c = opTourData[common.nMonth - 1][r].course - 1;
        pt = common.NpcPlayer[pno].Score;
    } else {
        return;
    }

    for (i = 0; i < 18; i++) {
        if (*pt > 0) {
            if (HoleParTBL[c][i].par - *pt >= 3) {
                gs++;
            }
            if (HoleParTBL[c][i].par - *pt == 2) {
                eg++;
            }
            if (HoleParTBL[c][i].par - *pt == 1) {
                bd++;
            }
            if (HoleParTBL[c][i].par == *pt) {
                par++;
            }
            if (HoleParTBL[c][i].par - *pt == -1) {
                bg++;
            }
            if (HoleParTBL[c][i].par - *pt == -2) {
                dbg++;
            }
            if (HoleParTBL[c][i].par - *pt < -2) {
                bs++;
            }
        }
        pt++;
    }
    common.NpcPlayer[pno].GoodShotNum += gs;
    common.NpcPlayer[pno].EagleNum += eg;
    common.NpcPlayer[pno].BdNum += bd;
    common.NpcPlayer[pno].ParNum += par;
    common.NpcPlayer[pno].BogieNum += bg;
    common.NpcPlayer[pno].DBogieNum += dbg;
    common.NpcPlayer[pno].BadShotNum += bs;
}

/*
================
pAddEgBdPar

The same for a player
================
*/
void pAddEgBdPar(u_char pno)
{
    int i;
    u_char r;
    u_char c;
    char *pt;
    u_int eg;
    u_int bd;
    u_int par;
    u_int bg;
    u_int dbg;
    u_int tbg;    // guess: triple bogeys. Nothing counts them
    u_int gs;
    u_int bs;

    eg = 0;
    bd = 0;
    par = 0;
    bg = 0;
    dbg = 0;
    tbg = 0;
    gs = 0;
    bs = 0;

    if (common.Player[pno].NowPlay) {
        r = nowplay2idx(common.Player[pno].NowPlay);
        c = opTourData[common.nMonth - 1][r].course - 1;
        pt = common.Player[pno].Score;
    } else {
        return;
    }

    for (i = 0; i < 18; i++) {
        if (*pt > 0) {
            if (HoleParTBL[c][i].par - *pt >= 3) {
                gs++;
            }
            if (HoleParTBL[c][i].par - *pt == 2) {
                eg++;
            }
            if (HoleParTBL[c][i].par - *pt == 1) {
                bd++;
            }
            if (HoleParTBL[c][i].par == *pt) {
                par++;
            }
            if (HoleParTBL[c][i].par - *pt == -1) {
                bg++;
            }
            if (HoleParTBL[c][i].par - *pt == -2) {
                dbg++;
            }
            if (HoleParTBL[c][i].par - *pt < -2) {
                bs++;
            }
        }
        pt++;
    }
    common.Player[pno].GoodShotNum += gs;
    common.Player[pno].EagleNum += eg;
    common.Player[pno].BdNum += bd;
    common.Player[pno].ParNum += par;
    common.Player[pno].BogieNum += bg;
    common.Player[pno].DBogieNum += dbg;
    common.Player[pno].BadShotNum += bs;
}
