// rsopen.c -- the end of a tour's month: the places in the five tournaments, prize money, promotions, and the record screen
//
// The numbers of players, groups and tournaments: see the top of opensub.c. Prize money is kept in units of 10,000 yen

// RULE-EXCEPTION: R25, the original called these without a prototype: S2jyuni, opgRankingScreen and DispMode pass an int whole,
// where the header's u_char would cut it, and have the blocks of implicit declarations. So the header's get other names here
#define PlayerScoreSum PlayerScoreSum_with_prototype
#define RankingSortBufTopGet RankingSortBufTopGet_with_prototype
#define nAddEgBdPar nAddEgBdPar_with_prototype
#include "opening.h"
#undef PlayerScoreSum
#undef RankingSortBufTopGet
#undef nAddEgBdPar

static RwInt32 DispMode(void);

static RwInt32 RrR;    // the group that the record screen is about
static RwInt32 Step1;
static RwInt32 Step2;    // set, and not read
static RwInt32 oqFlag;    // the player passed the pro test this month

/*
================
PlayerRankUpNpcUp

When the player becomes a pro: those of the characters 0 to 2 who aren't yet follow in 3, 9 and 6 months, this one included
================
*/
static void PlayerRankUpNpcUp(void)
{
    int i;
    u_char rcnt[3] = { 3, 9, 6 };

    for (i = 0; i < 3; i++) {
        if (common.Player[i].PlayerST == 0) {
            continue;
        }
        if (common.Player[i].Rank) {
            continue;
        }
        common.Player[i].RankUpCnt = rcnt[i];
    }
}

/*
================
PlayerRankChk

Promotes the player: to pro with one of the first five places in the pro test, to top pro and world pro by the prize money of the
year. It is declared with a result, but returns none
================
*/
static u_char PlayerRankChk(void)
{
    u_char pno;
    int iii;

    pno = opPlayerNoGet();

    switch (common.Player[pno].Rank) {
    case PLAYER_RANK_KEN:
        for (iii = 0; iii < 5; iii++) {
            if (jyunibuf[0][iii] == pno) {
                common.Player[pno].Rank = PLAYER_RANK_PRO;
                PlayerRankUpNpcUp();
                printf("自分（%s）がPROになりました！\n", common.Player[pno].strName);
                oqFlag = 1;
            }
        }
        break;
    case PLAYER_RANK_PRO:
        if (common.Player[pno].YearJapanPrize + common.Player[pno].YearWorldPrize >= 20000) {
            common.Player[pno].Rank = PLAYER_RANK_TPRO;
            printf("自分（%s）がTOPPROになりました！\n", common.Player[pno].strName);
        }
        break;
    case PLAYER_RANK_TPRO:
        if (common.Player[pno].YearWorldPrize >= 100000) {
            common.Player[pno].Rank = PLAYER_RANK_WPRO;
            printf("自分（%s）がWORLDPROになりました！\n", common.Player[pno].strName);
        }
        break;
    case PLAYER_RANK_WPRO:
        break;
    }
}

/*
================
nPlayerRankChk

The same for the characters 0 to 2 when the computer has them. They become a pro by winning the pro test, or when RankUpCnt runs
out. A new rank brings a new skill, higher with the ball that the character is best with
================
*/
static void nPlayerRankChk(void)
{
    int i;
    float jyukudata[8] = { 25.0f, 20.0f, 50.0f, 40.0f, 75.0f, 60.0f, 90.0f, 80.0f };    // for each rank: best ball, others
    float j;
    float jtokui;
    u_char jyukuflg;

    jyukuflg = 0;    // BUG: not for each character, so the ones after a promoted one get the skill of their rank again

    for (i = 0; i < 3; i++) {
        if (common.Player[i].PlayerST == 0) {
            continue;
        }
        switch (common.Player[i].Rank) {
        case PLAYER_RANK_KEN:
            if (jyunibuf[0][0] == i) {
                common.Player[i].Rank = PLAYER_RANK_PRO;
                common.Player[i].RankUpCnt = 0;
                jyukuflg = 1;
                printf("%sがPROになりました（優勝で）！\n", common.Player[i].strName);
            }

            if (common.Player[i].RankUpCnt) {
                if (--common.Player[i].RankUpCnt == 0) {
                    common.Player[i].Rank = PLAYER_RANK_PRO;
                    common.Player[i].RankUpCnt = 0;
                    jyukuflg = 1;
                    printf("%sがPROになりました（カウンタで）！\n", common.Player[i].strName);
                }
            }
            break;
        case PLAYER_RANK_PRO:
            if (common.Player[i].YearJapanPrize + common.Player[i].YearWorldPrize >= 20000) {
                common.Player[i].Rank = PLAYER_RANK_TPRO;
                jyukuflg = 1;
                printf("%sがTOPPROになりました！\n", common.Player[i].strName);
            }
            break;
        case PLAYER_RANK_TPRO:
            if (common.Player[i].YearWorldPrize >= 100000) {
                common.Player[i].Rank = PLAYER_RANK_WPRO;
                jyukuflg = 1;
                printf("%sがWORLDPROになりました！\n", common.Player[i].strName);
            }
            break;
        case PLAYER_RANK_WPRO:
            break;
        }

        if (jyukuflg == 1) {
            jtokui = jyukudata[common.Player[i].Rank * 2];
            j = jyukudata[common.Player[i].Rank * 2 + 1];

            common.Player[i].Straight.JyukuExp = j;
            common.Player[i].Draw.JyukuExp = j;
            common.Player[i].Fade.JyukuExp = j;
            common.Player[i].High.JyukuExp = j;
            common.Player[i].Low.JyukuExp = j;

            switch (PlayerInitData0[i].tokui) {
            case BL_STRAIGHT:
                common.Player[i].Straight.JyukuExp = jtokui;
                break;
            case BL_DRAW:
                common.Player[i].Draw.JyukuExp = jtokui;
                break;
            case BL_FADE:
                common.Player[i].Fade.JyukuExp = jtokui;
                break;
            case BL_HIGH:
                common.Player[i].High.JyukuExp = jtokui;
                break;
            case BL_LOW:
                common.Player[i].Low.JyukuExp = jtokui;
                break;
            }
        }
    }
}

/*
================
PlayerNowPlaySet

Chooses the tournament of the new month for the seven characters: one up for a win, one down from the sixth place on
================
*/
static void PlayerNowPlaySet(void)
{
    int i;
    int ii;
    u_char c;
    u_char *jyunibufpt;
    u_char nowp[5] = { NOWPLAY_KEN, NOWPLAY_JPN_B, NOWPLAY_JPN_A, NOWPLAY_WORLD_B, NOWPLAY_WORLD_A };

    for (i = 0; i < 7; i++) {
        c = nowplay2idx(common.Player[i].NowPlay);
        jyunibufpt = (u_char *) jyunibuf[c];
        for (ii = 0; ii < 10; ii++) {
            if (i == *jyunibufpt++) {
                break;
            }
        }

        printf("%d %d %d\n", i, ii, common.nMonth);

        switch (ii) {
        case 0:
            if (common.Player[i].Rank) {
                if (common.Player[i].NowPlay < NOWPLAY_WORLD_A) {
                    common.Player[i].NowPlay = nowp[c + 1];
                }
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            // BUG: oqFlag is about the player, but moves everyone in these places up. For one who is in tournament 5, nowp has no
            // entry left
            if (oqFlag) {
                common.Player[i].NowPlay = nowp[c + 1];
            }

            if (common.nMonth == 6 && common.Player[i].NowPlay == NOWPLAY_WORLD_A) {
                common.Player[i].NowPlay = NOWPLAY_WORLD_B;
            }

            if (common.nMonth == 6 && common.Player[i].NowPlay == NOWPLAY_JPN_A) {
                common.Player[i].NowPlay = NOWPLAY_JPN_B;
            }
            break;
        default:
            if (common.Player[i].NowPlay >= NOWPLAY_JPN_A) {
                common.Player[i].NowPlay = nowp[c - 1];
            }
            break;
        }
    }
}

/*
================
S2jyuni

Sorts the ten who played in one tournament (shiai) by their scores, into jyunibuf. The player comes before others with the same
score, and else the lower number
================
*/
static void S2jyuni(u_char shiai)
{
    Jyunistr jyunitmp[10];
    u_char s;
    u_char tops;
    u_char *jyunibufpt;
    int i;
    int ii;    // not used, but the debug info lists it

    s = 0;

    for (i = 0; i < 7; i++) {
        if (shiai == common.Player[i].NowPlay) {
            jyunitmp[s].pno = i;
            jyunitmp[s].score = PlayerScoreSum(i);
            s++;
        }
    }

    for (i = 0; i < 60; i++) {
        if (shiai == common.NpcPlayer[i].NowPlay) {
            jyunitmp[s].pno = i + 7;
            jyunitmp[s].score = PlayerScoreSum(i + 7);
            s++;
        }
    }

    jyunibufpt = (u_char *) jyunibuf[nowplay2idx(shiai)];

    for (i = 0; i < 10; i++) {
        for (s = 0; jyunitmp[s].pno == -1; s++) {
        }
        tops = s;

        for (; s != 10; s++) {
            if (jyunitmp[s].pno == -1) {
                continue;
            }
            if (jyunitmp[s].score < jyunitmp[tops].score) {
                tops = s;
            } else {
                if (jyunitmp[s].pno == opPlayerNoGet()) {
                    if (jyunitmp[s].score == jyunitmp[tops].score) {
                        tops = s;
                    }
                }
            }
        }

        *jyunibufpt = jyunitmp[tops].pno;
        jyunibufpt++;

        jyunitmp[tops].pno = -1;
    }
}

/*
================
jyuniMoney

Returns the prize money that pno won this month: his place's share of what the tournament pays
================
*/
static u_long jyuniMoney(u_char pno)
{
    u_long money = 0;
    u_char np;
    u_char MoneyTbl[10] = { 33, 20, 13, 9, 7, 6, 5, 3, 2, 1 };    // percent
    int i;

    if (pno >= 7) {
        if ((np = common.NpcPlayer[pno - 7].NowPlay) != NOWPLAY_NOT) {
            np--;
            for (i = 0; i < 10; i++) {
                if (jyunibuf[np][i] == pno) {
                    money = opTourData[common.nMonth - 1][np].money * MoneyTbl[i] / 100;
                }
            }
        }
    } else {
        if ((np = common.Player[pno].NowPlay) != NOWPLAY_NOT) {
            np--;
            for (i = 0; i < 10; i++) {
                if (jyunibuf[np][i] == pno) {
                    money = opTourData[common.nMonth - 1][np].money * MoneyTbl[i] / 100;
                }
            }
        }
    }
    return money;
}

/*
================
PlayerMoneyAdd

Adds this month's prize money: the tournaments 4 and 5 count as world prizes, 1 to 3 as Japanese ones
================
*/
static void PlayerMoneyAdd(void)
{
    int i;
    u_long money;
    u_long *ymoney;
    u_long *amoney;

    for (i = 0; i < 7; i++) {
        money = jyuniMoney(i);
        switch (common.Player[i].NowPlay) {
        case NOWPLAY_KEN:
            ymoney = &common.Player[i].YearJapanPrize;
            amoney = &common.Player[i].AllJapanPrize;
            break;
        case NOWPLAY_WORLD_A:
            ymoney = &common.Player[i].YearWorldPrize;
            amoney = &common.Player[i].AllWorldPrize;
            break;
        case NOWPLAY_WORLD_B:
            ymoney = &common.Player[i].YearWorldPrize;
            amoney = &common.Player[i].AllWorldPrize;
            break;
        case NOWPLAY_JPN_A:
            ymoney = &common.Player[i].YearJapanPrize;
            amoney = &common.Player[i].AllJapanPrize;
            break;
        case NOWPLAY_JPN_B:
            ymoney = &common.Player[i].YearJapanPrize;
            amoney = &common.Player[i].AllJapanPrize;
            break;
        case NOWPLAY_NOT:
            continue;
            break;
        }

        *ymoney += money;
        *amoney += money;
    }

    for (i = 0; i < 60; i++) {
        money = jyuniMoney(i + 7);
        switch (common.NpcPlayer[i].NowPlay) {
        case NOWPLAY_KEN:
            ymoney = &common.NpcPlayer[i].YearJapanPrize;
            amoney = &common.NpcPlayer[i].AllJapanPrize;
            break;
        case NOWPLAY_WORLD_A:
            ymoney = &common.NpcPlayer[i].YearWorldPrize;
            amoney = &common.NpcPlayer[i].AllWorldPrize;
            break;
        case NOWPLAY_WORLD_B:
            ymoney = &common.NpcPlayer[i].YearWorldPrize;
            amoney = &common.NpcPlayer[i].AllWorldPrize;
            break;
        case NOWPLAY_JPN_A:
            ymoney = &common.NpcPlayer[i].YearJapanPrize;
            amoney = &common.NpcPlayer[i].AllJapanPrize;
            break;
        case NOWPLAY_JPN_B:
            ymoney = &common.NpcPlayer[i].YearJapanPrize;
            amoney = &common.NpcPlayer[i].AllJapanPrize;
            break;
        case NOWPLAY_NOT:
            continue;
        }

        *ymoney += money;
        *amoney += money;
    }
}

/*
================
opgRankingScreen

Ends the month: places, statistics and prize money, then the record screen, then the date of the next month, promotions and the
tournaments that the characters play in next
================
*/
void opgRankingScreen(void)
{
    int i;
    int ii;
    u_char rrr;
    u_char pno;

    switch (opModeSw2) {
    case 0:
        opModeSw2++;
        break;
    case 1:
        for (i = 0; i < 5; i++) {
            for (ii = 0; ii < 10; ii++) {
                jyunibuf[i][ii] = -1;
            }
        }

        S2jyuni(1);
        S2jyuni(2);
        S2jyuni(3);
        S2jyuni(4);
        S2jyuni(5);

        for (i = 0; i < 5; i++) {
            for (ii = 0; ii < 10; ii++) {
                pno = jyunibuf[i][ii];
                if (pno >= 7) {
                    nAddEgBdPar(pno - 7);

                    if (common.NpcPlayer[pno - 7].GameNum != 0xFFFF) {
                        common.NpcPlayer[pno - 7].GameNum++;
                    }
                    if (common.NpcPlayer[pno - 7].AllGameNum != 0xFFFF) {
                        common.NpcPlayer[pno - 7].AllGameNum++;
                    }
                } else {
                    pAddEgBdPar(pno);

                    if (common.Player[pno].GameNum != 0xFFFF) {
                        common.Player[pno].GameNum++;
                    }
                    if (common.Player[pno].AllGameNum != 0xFFFF) {
                        common.Player[pno].AllGameNum++;
                    }
                }
            }
        }
        PlayerMoneyAdd();

        WinNumSet();

        switch (common.Player[opPlayerNoGet()].Rank) {
        case PLAYER_RANK_KEN:
            rrr = 1;
            break;
        case PLAYER_RANK_PRO:
            rrr = 1;
            break;
        case PLAYER_RANK_TPRO:
            rrr = 1;
            break;
        case PLAYER_RANK_WPRO:
            rrr = 0;
            break;
        }
        WinNumTopGet(rrr);

        switch (common.Player[opPlayerNoGet()].Rank) {
        case PLAYER_RANK_KEN:
            rrr = 1;
            break;
        case PLAYER_RANK_PRO:
            rrr = 1;
            break;
        case PLAYER_RANK_TPRO:
            rrr = 1;
            break;
        case PLAYER_RANK_WPRO:
            rrr = 0;
            break;
        }
        MoneyRankingSet(rrr);

        RankingSortBufSet();

        switch (common.Player[opPlayerNoGet()].Rank) {
        case PLAYER_RANK_KEN:
            rrr = 1;
            break;
        case PLAYER_RANK_PRO:
            rrr = 1;
            break;
        case PLAYER_RANK_TPRO:
            rrr = 1;
            break;
        case PLAYER_RANK_WPRO:
            rrr = 0;
            break;
        }

        RrR = rrr;
        Step2 = 0;
        Step1 = 0;
        // nothing uses the two places that these find
        for (i = 0; i < 36; i++) {
            if (winjyuni[i].pno == opPlayerNoGet()) {
                break;
            }
        }
        for (i = 0; i < 36; i++) {
            if (moneyjyuni[i].pno == opPlayerNoGet()) {
                break;
            }
        }
        opModeSw2 = 2;
        break;
    case 2:
        if (DispMode()) {
            opModeSw2 = 4;
        }
        break;
    case 3:    // no step leads here
        if (opPadTrg & 0x20) {
            opModeSw2++;
        }
        break;
    case 4:
        if (++common.nMonth >= 13) {
            if (++common.nYear >= 2100) {
                common.nYear = 2000;
            }
            common.nMonth = 1;
        }

        oqFlag = 0;

        PlayerRankChk();

        nPlayerRankChk();

        PlayerNowPlaySet();

        opModeSw2 = 50;
        break;
    case 50:
        opModeSwInit();

        opModeSw1 = OPMODESW_GI;
        break;
    default:
        break;
    }
}

enum {
    SP_BACK, SP_LINE, SP_DSK0, SP_DSK1, SP_MTAL, SP_MTA0, SP_MOD1, SP_SETU, SP_S123, SP_LEAD, SP_SCOR,
    SP_NAME, SP_SUJ0, SP_SUJ1, SP_SUJ2, SP_SUJ3, SP_OKU0, SP_MAN0, SP_KAI0, SP_YADO, SP_PSEN, SP_RANK,
    SP_THTH, SP_NBUF, SP_RBUF
};

static ObjIni ObjData[] = {
    { "same/white", 0.5f, 0.5f, 2.0f, 2.0f, 0, -1 },
    { "reco/t01_wdrk", 0.35f, 0.92f, 1.0f, 1.0f, 0, -1 },
    { "reco/t02_japn", 0.35f, 0.92f, 1.0f, 1.0f, 0, -1 },
    { "reco/t02_japn", 0.35f, 0.92f, 1.0f, 1.0f, 0, -1 },
    { "reco/b01_ysho", 0.65f, 0.15f, 1.0f, 1.0f, 0, -1 },
    { "reco/b02_sho", 0.65f, 0.15f, 1.0f, 1.0f, 0, -1 },
    { "reco/t_score", 0.65f, 0.15f, 1.0f, 1.0f, 0, -1 },
    { "reco/num_01", 0.05f, 0.7f, 1.0f, 1.0f, 0, -1 },
    { "reco/num_02", 0.1f, 0.52f, 1.0f, 1.0f, 0, -1 },
    { "reco/num_03", 0.15f, 0.34f, 1.0f, 1.0f, 0, -1 },
    { "reco/p01_lder", 0.25f, 0.8f, 1.0f, 1.0f, 0, -1 },
    { "reco/p02_ply", 0.75f, 0.8f, 1.0f, 1.0f, 0, -1 }
};

static RwChar *Dfile[] = {
    "reco/ec02_wld", "reco/ec02_wld", "reco/ec01_jpn", "reco/ec01_jpn", "reco/ec01_jpn", "reco/ec01_jpn"
};

static RwChar *Rfile[] = {
    "reco/rank/r_00", "reco/rank/r_01", "reco/rank/r_02", "reco/rank/r_03", "reco/rank/r_04", "reco/rank/r_05",
    "reco/rank/r_06", "reco/rank/r_07", "reco/rank/r_08", "reco/rank/r_09", "reco/rank/r_10", "reco/rank/r_th"
};

static RwChar *Nfile[] = { "same/mem0", "same/mem1", "same/mem2", "same/mem3", "same/mem4", "same/mem5", "same/mem6" };

/*
================
Round0

Turns the two discs a step further, and returns 1 when one has come round
================
*/
RwInt32 Round0(void)
{
    RwInt32 ii;
    RwInt32 rt;

    rt = 0;

    for (ii = 0; ii < 2; ii++) {
        MetalRou(ObjNo[SP_MTA0] + ii);
        CharaDiskRotate(ObjNo[ii + SP_DSK0], ii * 2, 0, 2, 45, 1, 2);
        if (obj[ObjNo[ii + SP_DSK0]].flags == 1) {
            TexCntReset(ObjNo[ii + SP_DSK0]);
            TexCntReset(ObjNo[SP_MTA0] + ii);
            opSideStep ^= 1;
            rt = 1;
        }
    }
    return rt;
}

static RwInt32 useCode[5] = { 0, 1, 3, 4, 2 };    // the statistics on the screen, as RankingSortBufTopGet numbers them

/*
================
DispMode

The record screen, one step at a time: the three with the most wins, the three with the most prize money, then for five statistics
the leader and the player with his place. Returns 1 when it is over.

While ViewSkip is set (L1 or L2 is down), a step is repeated within one frame until it is done
================
*/
static RwInt32 DispMode(void)
{
    RwInt32 ret = 0;
    RwInt32 ii;
    RwInt32 rr;
    RwInt32 kin;
    SuujiStruct *Sp;
    float px;
    float py;
    float pp;    // not used, but the debug info lists it
    static RwInt32 attr[5];    // the player's places

    if (Step1 >= 3 && Step1 < 17) {
        rr = Round0();
    }
    switch (Step1) {
    case 0:    // the textures
        ObjNo[SP_BACK] = TextureSetAll(ObjData, 1);
        ObjNo[SP_LINE] = Line2Set();
        ObjNo[SP_DSK0] = CharaReadDisk(&Dfile[RrR * 2], 2);
        ObjNo[SP_DSK1] = CopyTexture(ObjNo[SP_DSK0], 2, 1);
        ObjNo[SP_MTAL] = ReadTexture("same/metalb");
        ObjNo[SP_MTA0] = CopyTexture(ObjNo[SP_MTAL], 2, 0);
        MetalSet(ObjNo[SP_MTA0], 0);
        MetalSet(ObjNo[SP_MTA0] + 1, 2);
        ObjNo[SP_MOD1] = TextureSetAll(&ObjData[RrR + 1], 1);
        CopyTexture(ObjNo[SP_MOD1], 1, 0);
        ObjNo[SP_SETU] = TextureSetAll(&ObjData[4], 3);
        ObjNo[SP_S123] = TextureSetAll(&ObjData[7], 3);
        ObjNo[SP_LEAD] = TextureSetAll(&ObjData[10], 2);
        ObjNo[SP_NAME] = CharaReadNext(Nfile, 7);
        ObjNo[SP_SCOR] = ReadTexture("reco/tx01_str");
        ReadTexture("reco/tx02_dr");
        ReadTexture("reco/tx03_pat");
        ReadTexture("reco/tx04_ba");
        ReadTexture("reco/tx05_par");
        ObjNo[SP_SUJ0] = ReadTexture("reco/su40_01");
        ObjNo[SP_SUJ1] = ReadTexture("reco/su26_01");
        ObjNo[SP_SUJ2] = ReadTexture("reco/su26_02");
        ObjNo[SP_SUJ3] = ReadTexture("reco/kanma");
        ObjNo[SP_OKU0] = ReadTexture("reco/g01_oku");
        ObjNo[SP_MAN0] = ReadTexture("reco/g02_man");

        ObjNo[SP_KAI0] = ReadTexture("reco/ct02_kai");
        ObjNo[SP_YADO] = ReadTexture("reco/ct01_yed");
        ObjNo[SP_PSEN] = ReadTexture("reco/ct03_per");
        ObjNo[SP_RANK] = CharaReadNext(Rfile, 12);
        ObjNo[SP_NBUF] = CopyTexture(ObjNo[SP_NAME], 5, 0);
        ObjNo[SP_RBUF] = CopyTexture(ObjNo[SP_RANK], 5, 0);

        obj[ObjNo[SP_BACK]].sound = SHUHEN_MODSEL_IN;
        mvpat = 3;
        mflag = 1;
        Step1++;
        break;
    case 1:
        Fade_Inn(ObjNo[SP_BACK], 60, 30);
        if (obj[ObjNo[SP_BACK]].flags) {
            printf("\n");
            printf("----------------------------------------------------\n");
            printf("--- レコード画面                                 ---\n");
            printf("----------------------------------------------------\n");
            obj[ObjNo[SP_DSK0]].sound = SHUHEN_MODSEL_APEAR;
            Step1++;
        }
        break;
    case 2:    // title and discs come in
    skip2:
        Line2Mov(ObjNo[SP_LINE], 1, 30);
        Fade_Inn(ObjNo[SP_MOD1], 30, 30);
        MoveLinn(ObjNo[SP_MOD1], 30, 30);
        Fade_Inn(ObjNo[SP_MOD1] + 1, 30, 30);
        MoveRinn(ObjNo[SP_MOD1] + 1, 30, 30);
        CharaDiskMov(ObjNo[SP_DSK0], 0, 0, 60, 1);
        CharaDiskMov(ObjNo[SP_DSK1], 2, 0, 60, 1);
        MetalMov(ObjNo[SP_MTA0], 0, 60, 1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 60, 1);
        if (obj[ObjNo[SP_DSK1]].flags) {
            obj[ObjNo[SP_MOD1] + 1].viewf = -1;
            Step1++;
        } else if (ViewSkip) {
            goto skip2;
        }
        break;
    case 3:
    skip3:
        for (ii = 0; ii < 3; ii++) {
            Fade_Inn(ObjNo[SP_S123] + ii, ii * 15, 30);
        }
        if (obj[ObjNo[SP_S123] + 2].flags) {
            Step1++;
        } else if (ViewSkip) {
            goto skip3;
        }
        break;
    case 4:    // the three with the most wins
        for (ii = 0; ii < 3; ii++) {
            px = ii * 0.05f + 0.5f;
            py = 0.7f - ii * 0.18f;

            SetPlate(ObjNo[SP_NAME], ObjNo[SP_NBUF] + ii, winjyuni[ii].strName);
            PsetTexture(ObjNo[SP_NBUF] + ii, px, py + 0.04f);
            obj[ObjNo[SP_NBUF] + ii].sound = SHUHEN_RANK_PLAYER;

            Sp = &Suuji[ii];
            Sp->Suu = winjyuni[ii].WinNum;
            Sp->Mas = ObjNo[SP_SUJ0];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_KAI0];
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii], px, py);
        }
        Step1++;
        break;
    case 5:
    skip5:
        Fade_Inn(ObjNo[SP_SETU], 30, 45);
        for (ii = 0; ii < 3; ii++) {
            Zoom_Out(ObjNo[SP_NBUF] + ii, ii * 15 + 1, 30, 10.0f, 1.5f);
            MoveVsub(ObjNo[SP_NBUF] + ii, ii * 15 + 30, 30, ii * 0.05f + 0.25f);
            Fade_Inn_Suji(&Suuji[ii], ii * 15 + 1, 30);
            MoveVsub_Suji(&Suuji[ii], ii * 15 + 30, 30, ii * 0.05f + 0.65f);
        }
        if (obj[ObjNo[SP_NBUF] + 2].flags == 3) {
            Step1 = 10;
        } else if (ViewSkip) {
            goto skip5;
        }
        break;
    case 10:    // wait for the circle button
        if (opPadTrg & 0x20) {
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            for (ii = 0; ii < 3; ii++) {
                TexCntReset(ObjNo[SP_NBUF] + ii);
                SuujiStructCls(ii, 0);
            }
            TexCntReset(ObjNo[SP_SETU]);
            Step1++;
            break;
        }
        break;
    case 11:
    skip11:
        for (ii = 0; ii < 3; ii++) {
            Fade_Out(ObjNo[SP_NBUF] + ii, 1, 30);
            Fade_Out_Suji(&Suuji[ii], 1, 30);
        }
        Fade_Out(ObjNo[SP_SETU], 30, 45);

        if (obj[ObjNo[SP_SETU]].flags) {
            for (ii = 0; ii < 3; ii++) {
                SuujiStructCls(ii, 1);
            }
            Step1++;
        } else if (ViewSkip) {
            goto skip11;
        }
        break;
    case 12:    // the three with the most prize money
        for (ii = 0; ii < 3; ii++) {
            px = ii * 0.05f + 0.5f;
            py = 0.7f - ii * 0.18f;
            kin = moneyjyuni[ii].money;
            if (kin > 99999999) {    // eight digits are shown
                kin = 99999999;
            }
            SetPlate(ObjNo[SP_NAME], ObjNo[SP_NBUF] + ii, moneyjyuni[ii].strName);
            PsetTexture(ObjNo[SP_NBUF] + ii, px, py + 0.04f);
            obj[ObjNo[SP_NBUF] + ii].sound = SHUHEN_RANK_PLAYER;

            Sp = &Suuji[ii];
            Sp->Suu = kin / 10000;
            Sp->Mas = ObjNo[SP_SUJ0];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_OKU0];
            Sp->Ket = 4;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii], px, py);

            Sp = &Suuji[ii + 3];
            Sp->Suu = kin % 10000;
            Sp->Mas = ObjNo[SP_SUJ0];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_MAN0];
            Sp->Ket = 4;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii + 3], px + 0.2f, py);
        }
        Step1++;
        break;
    case 13:
    skip13:
        Fade_Inn(ObjNo[SP_SETU] + 1, 30, 45);
        for (ii = 0; ii < 3; ii++) {
            Zoom_Out(ObjNo[SP_NBUF] + ii, ii * 15 + 1, 30, 10.0f, 1.5f);
            MoveVsub(ObjNo[SP_NBUF] + ii, ii * 15 + 30, 30, ii * 0.05f + 0.25f);

            if (moneyjyuni[ii].money / 10000 != 0) {
                Fade_Inn_Suji(&Suuji[ii], ii * 15 + 1, 30);
                MoveVsub_Suji(&Suuji[ii], ii * 15 + 30, 30, ii * 0.05f + 0.52f);
            }

            Fade_Inn_Suji(&Suuji[ii + 3], ii * 15 + 1, 30);
            MoveVsub_Suji(&Suuji[ii + 3], ii * 15 + 30, 30, ii * 0.05f + 0.75f);
        }
        if (obj[ObjNo[SP_NBUF] + 2].flags == 3) {
            Step1 = 15;
        } else if (ViewSkip) {
            goto skip13;
        }
        break;
    case 15:    // wait for the circle button
        if (opPadTrg & 0x20) {
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            for (ii = 0; ii < 3; ii++) {
                TexCntReset(ObjNo[SP_S123] + ii);
                TexCntReset(ObjNo[SP_NBUF] + ii);
                SuujiStructCls(ii, 0);
                SuujiStructCls(ii + 3, 0);
            }
            TexCntReset(ObjNo[SP_SETU] + 1);
            Step1++;
            break;
        }
        break;
    case 16:    // everything leaves when the discs have come round
        if (rr) {
            TexCntReset(ObjNo[SP_DSK0]);
            TexCntReset(ObjNo[SP_DSK1]);
            TexCntReset(ObjNo[SP_MTA0]);
            TexCntReset(ObjNo[SP_MTA0] + 1);
            Step1++;
        }
        break;
    case 17:
    skip17:
        for (ii = 0; ii < 3; ii++) {
            Fade_Out(ObjNo[SP_S123] + ii, 1, 30);
            Fade_Out(ObjNo[SP_NBUF] + ii, 1, 30);
            if (moneyjyuni[ii].money / 10000 != 0) {
                Fade_Out_Suji(&Suuji[ii], 1, 30);
            }
            Fade_Out_Suji(&Suuji[ii + 3], 1, 30);
        }
        CharaDiskMov(ObjNo[SP_DSK0], 0, 0, 1, -1);
        CharaDiskMov(ObjNo[SP_DSK1], 2, 0, 1, -1);
        MetalMov(ObjNo[SP_MTA0], 0, 1, -1);
        MetalMov(ObjNo[SP_MTA0] + 1, 2, 1, -1);
        Fade_Out(ObjNo[SP_SETU] + 1, 30, 45);
        if (obj[ObjNo[SP_SETU] + 1].flags) {
            for (ii = 0; ii < 3; ii++) {
                SuujiStructCls(ii, 1);
                SuujiStructCls(ii + 3, 1);
            }
            Step1 = 20;
        } else if (ViewSkip) {
            goto skip17;
        }
        break;
    case 20:    // the leaders of the five statistics
        for (ii = 0; ii < 5; ii++) {
            px = 0.6f;
            py = 0.675f - ii * 0.125f;

            SetPlate(ObjNo[SP_NAME], ObjNo[SP_NBUF] + ii, rankingsortbuf[RankingSortBufTopGet(useCode[ii], RrR)].strName);
            PsetTexture(ObjNo[SP_NBUF] + ii, px, py + 0.05f);

            PsetTexture(ObjNo[SP_SCOR] + ii, px, py + 0.02);
        }
        Step1++;
        break;
    case 21:    // strokes: the leader's, then the place and the strokes of the player. The same for the others
        ii = 0;
        px = 0.6f;
        py = 0.675f - ii * 0.125f;

        Sp = &Suuji[ii * 3];

        Sp->Suu = rankingsortbuf[RankingSortBufTopGet(0, RrR)].sto;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = 0;
        Sp->Tan = -1;
        Sp->Ket = 3;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[ii * 3], px, py - 0.04f);

        attr[ii] = PlayerJyuniW;
        if (PlayerJyuniW < 11) {
            MoveTexture(ObjNo[SP_RBUF] + ii, PlayerJyuniW + ObjNo[SP_RANK]);
            PsetTexture(ObjNo[SP_RBUF] + ii, px, py + 0.02f);
        } else {
            Sp = &Suuji[ii * 3 + 1];
            Sp->Suu = PlayerJyuniW;
            Sp->Mas = ObjNo[SP_SUJ2];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_RANK] + 11;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 3 + 1], px, py + 0.02f);
        }

        Sp = &Suuji[ii * 3 + 2];
        Sp->Suu = rankingsortbuf[opPlayerNoGet()].sto;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = 0;
        Sp->Tan = -1;
        Sp->Ket = 3;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[ii * 3 + 2], px, py - 0.04f);
        Step1++;
        break;
    case 22:    // drives
        ii = 1;
        px = 0.6f;
        py = 0.675f - ii * 0.125f;

        Sp = &Suuji[ii * 3];

        Sp->Suu = rankingsortbuf[RankingSortBufTopGet(1, RrR)].dra;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_YADO];
        Sp->Ket = 3;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3], px, py - 0.04f);

        attr[ii] = PlayerJyuniW;
        if (PlayerJyuniW < 11) {
            MoveTexture(ObjNo[SP_RBUF] + ii, PlayerJyuniW + ObjNo[SP_RANK]);
            PsetTexture(ObjNo[SP_RBUF] + ii, px, py + 0.02f);
        } else {
            Sp = &Suuji[ii * 3 + 1];
            Sp->Suu = PlayerJyuniW;
            Sp->Mas = ObjNo[SP_SUJ2];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_RANK] + 11;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 3 + 1], px, py + 0.02f);
        }

        Sp = &Suuji[ii * 3 + 2];
        Sp->Suu = rankingsortbuf[opPlayerNoGet()].dra;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_YADO];
        Sp->Ket = 3;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3 + 2], px, py - 0.04f);
        Step1++;
        break;
    case 23:    // putts
        ii = 2;
        px = 0.6f;
        py = 0.675f - ii * 0.125f;

        Sp = &Suuji[ii * 3];

        Sp->Suu = rankingsortbuf[RankingSortBufTopGet(3, RrR)].pat;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_KAI0];
        Sp->Ket = 2;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3], px, py - 0.04f);

        attr[ii] = PlayerJyuniW;
        if (PlayerJyuniW < 11) {
            MoveTexture(ObjNo[SP_RBUF] + ii, PlayerJyuniW + ObjNo[SP_RANK]);
            PsetTexture(ObjNo[SP_RBUF] + ii, px, py + 0.02f);
        } else {
            Sp = &Suuji[ii * 3 + 1];
            Sp->Suu = PlayerJyuniW;
            Sp->Mas = ObjNo[SP_SUJ2];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_RANK] + 11;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 3 + 1], px, py + 0.02f);
        }

        Sp = &Suuji[ii * 3 + 2];
        Sp->Suu = rankingsortbuf[opPlayerNoGet()].pat;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_KAI0];
        Sp->Ket = 2;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3 + 2], px, py - 0.04f);
        Step1++;
        break;
    case 24:    // birdies
        ii = 3;
        px = 0.6f;
        py = 0.675f - ii * 0.125f;

        Sp = &Suuji[ii * 3];

        Sp->Suu = rankingsortbuf[RankingSortBufTopGet(4, RrR)].bd;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_KAI0];
        Sp->Ket = 2;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3], px, py - 0.04f);

        attr[ii] = PlayerJyuniW;
        if (PlayerJyuniW < 11) {
            MoveTexture(ObjNo[SP_RBUF] + ii, PlayerJyuniW + ObjNo[SP_RANK]);
            PsetTexture(ObjNo[SP_RBUF] + ii, px, py + 0.02f);
        } else {
            Sp = &Suuji[ii * 3 + 1];
            Sp->Suu = PlayerJyuniW;
            Sp->Mas = ObjNo[SP_SUJ2];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_RANK] + 11;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 3 + 1], px, py + 0.02f);
        }

        Sp = &Suuji[ii * 3 + 2];
        Sp->Suu = rankingsortbuf[opPlayerNoGet()].bd;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_KAI0];
        Sp->Ket = 2;
        Sp->Ika = 2;
        SuujiStructSet(&Suuji[ii * 3 + 2], px, py - 0.04f);
        Step1++;
        break;
    case 25:    // par on, in percent
        ii = 4;
        px = 0.6f;
        py = 0.675f - ii * 0.125f;

        Sp = &Suuji[ii * 3];

        Sp->Suu = rankingsortbuf[RankingSortBufTopGet(2, RrR)].paron * 100.0f + 0.5f;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_PSEN];
        Sp->Ket = 3;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[ii * 3], px, py - 0.04f);

        attr[ii] = PlayerJyuniW;
        if (PlayerJyuniW < 11) {
            MoveTexture(ObjNo[SP_RBUF] + ii, PlayerJyuniW + ObjNo[SP_RANK]);
            PsetTexture(ObjNo[SP_RBUF] + ii, px, py + 0.02f);
        } else {
            Sp = &Suuji[ii * 3 + 1];
            Sp->Suu = PlayerJyuniW;
            Sp->Mas = ObjNo[SP_SUJ2];
            Sp->Pir = 0;
            Sp->Tan = ObjNo[SP_RANK] + 11;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 3 + 1], px, py + 0.02f);
        }

        Sp = &Suuji[ii * 3 + 2];
        Sp->Suu = rankingsortbuf[opPlayerNoGet()].paron * 100.0f + 0.5f;
        Sp->Mas = ObjNo[SP_SUJ1];
        Sp->Pir = ObjNo[SP_SUJ3];
        Sp->Tan = ObjNo[SP_PSEN];
        Sp->Ket = 3;
        Sp->Ika = 0;
        SuujiStructSet(&Suuji[ii * 3 + 2], px, py - 0.04f);
        Step1++;
        break;
    case 26:
    skip26:
        MoveLinn(ObjNo[SP_LEAD], 1, 30);
        MoveRinn(ObjNo[SP_LEAD] + 1, 1, 30);
        if (obj[ObjNo[SP_LEAD] + 1].flags) {
            for (ii = 0; ii < 5; ii++) {
                obj[ObjNo[SP_NBUF] + ii].sound = SHUHEN_RANK_RANK;
            }
            Step1 = 30;
        } else if (ViewSkip) {
            goto skip26;
        }
        break;
    case 30:    // one line after the other comes in
    case 31:
    case 32:
    case 33:
    case 34:
        ii = Step1 - 30;

    skip30:
        Fade_Inn(ObjNo[SP_NBUF] + ii, 1, 10);
        MoveVsub(ObjNo[SP_NBUF] + ii, 10, 10, 0.2f);
        Fade_Inn(ObjNo[SP_SCOR] + ii, 1, 10);
        MoveVsub(ObjNo[SP_SCOR] + ii, 10, 10, 0.5f);
        Fade_Inn_Suji(&Suuji[ii * 3], 1, 10);
        MoveVsub_Suji(&Suuji[ii * 3], 10, 10, 0.25f);
        if (attr[ii] < 11) {
            Fade_Inn(ObjNo[SP_RBUF] + ii, 1, 10);
            MoveVsub(ObjNo[SP_RBUF] + ii, 10, 10, 0.75f);
        } else {
            Fade_Inn_Suji(&Suuji[ii * 3 + 1], 1, 10);
            MoveVsub_Suji(&Suuji[ii * 3 + 1], 10, 10, 0.75f);
        }
        Fade_Inn_Suji(&Suuji[ii * 3 + 2], 1, 10);
        MoveVsub_Suji(&Suuji[ii * 3 + 2], 10, 10, 0.75f);
        if (obj[ObjNo[SP_SCOR] + ii].flags == 3) {
            Step1++;
        } else if (ViewSkip) {
            goto skip30;
        }
        break;
    case 35:    // wait for the circle button
        if (opPadTrg & 0x20) {
            GSND_PlaySe(SHUHEN_CHASEL_APEAR);
            Step1 = 50;
            break;
        }
        break;
    case 50:    // everything fades out
        if (obj[ObjNo[SP_DSK1]].flags) {
            obj[ObjNo[SP_LINE]].viewf = -1;
            for (ii = 0; ii < 128; ii++) {
                if (obj[ii].viewf > 0) {
                    TexCntReset(ii);
                }
            }
            Step1++;
        }
        break;
    case 51:
    skip51:
        // BUG: the test for the end stands inside the loop, unlike in the other screens. So while ViewSkip is set, only the first
        // texture fades
        for (ii = 0; ii < 128; ii++) {
            if (obj[ii].viewf > 0) {
                Fade_Out(ii, 1, 60);
            }
            if (obj[ObjNo[SP_BACK]].flags) {
                FinishTexture();
                mflag = 4;

                ret = 1;
                break;
            } else if (ViewSkip) {
                goto skip51;
            }
        }
        break;
    default:
        break;
    }

    RenderFrame();
    return ret;
}
