// game_leb.c -- the leader board that is shown between the holes of a tournament
//
// game_TskSprLeaderBoard starts it and calls one of the three game_LeaderBoardTsk functions every frame, by tsk->stat.
// tsk->stat becomes 0xFFFF when everything stands.

#include "common.h"

enum {
    SPR_STR_LEADER, SPR_STR_BOARD, SPR_STR_CUPNAME, SPR_STR_SYOKINSOUGAKU, SPR_STR_MANYEN, SPR_STR_RANK,
    SPR_STR_NAME, SPR_STR_SCORE, SPR_STR_HOLE, SPR_OBJ_CUP, SPR_OBJ_OKU, SPR_OBJ_SENMAN, SPR_OBJ_HYAKUMAN,
    SPR_OBJ_JYUMAN, SPR_OBJ_MAN, SPR_STR_OKU, SPR_OBJ_ITA, SPR_STR_NAME00, SPR_STR_NAME01, SPR_STR_NAME02,
    SPR_STR_NAME03, SPR_STR_NAME04, SPR_STR_NAME05, SPR_STR_NAME06, SPR_STR_NAME07, SPR_STR_NAME08,
    SPR_STR_NAME09, MAX_SPR_LE
};

static float le_mpos[6] = { 0.0f, 560.0f, 221.0f, 306.0f, 476.0f, 557.0f };
static int le_itanum = 0;    // the bars of the table that have come in
static int le_trg_flag = 0;
// where the parts are while they come in: 0 to 2 titles, 3 to 8 the table's head, 9 the cup, 10 to 15 the digits of the
// prize money, 16 the bars, 17 to 26 the lines of the table
static GameSprParam le_param[MAX_SPR_LE];

/*
================
game_LeNameDispCalc

Draws the name of a player (0 to 6) or a computer player (from 7) with the letters of game_spr.c, 26 apart. A name is
katakana in Shift-JIS, two bytes for each letter: all of the page 0x83 but the long vowel mark, 0x815B
================
*/
static void game_LeNameDispCalc(LocalSpr *sp, int player_num, float x, float y, int trans)
{
    u_char name[14];
    int i;
    int j;
    int k;
    int vx;
    int vy;

    vx = (int) sp->u;
    vy = (int) sp->v;
    sp->w = 27.0f;
    sp->h = 23.0f;

    if (player_num < GOLF_PLAYER_MAX) {
        strcpy(name, GLB_common->Player[player_num].strName);
    } else {
        strcpy(name, GLB_common->NpcPlayer[player_num - GOLF_PLAYER_MAX].strName);
    }

    i = j = k = 0;
    while (name[i] && i < 13) {
        if (name[i] == 0x81) {
            i++;
            k = 207;
            j = 81;
        } else {
            i++;
            j = name[i] - 0x40;
            k = GAME_namemoji_xy_dat[j * 2 + 1];
            j = GAME_namemoji_xy_dat[j * 2];
        }
        sp->v = vy + k;
        sp->u = vx + j;

        SPR_NormSpr(sp, trans, 0, i / 2 * 26 + x, y);

        i++;
    }

    sp->u = vx;
    sp->v = vy;
}

/*
================
game_LeDispTitle
================
*/
static void game_LeDispTitle(float y, float x)
{
    LocalSpr leader;
    LocalSpr board;
    static GsBOXF box = { 0, { 0, 0, 0, 128 }, { 0.0f, 0.0f, 0.0f }, 640.0f, 448.0f };

    RWSortBoxFill(&box);

    SPR_SetSprInfo(0, TI_LEADER, &leader);
    SPR_SetSprInfo(0, TI_BOARD, &board);

    SPR_NormSpr(&leader, 64, 0, 16.0f, y);
    SPR_NormSpr(&board, 64, 0, x, 13.0f);
}

/*
================
game_LeDispTournament
================
*/
static void game_LeDispTournament(GameInfo *game, int trans, float x)
{
    LocalSpr cup;
    LocalSpr name;
    int i;
    int j;

    j = game_NowPlayChk(game);

    if (j) {
        i = (j - 1) % 4;
        i = 3 - i;
        SPR_SetSprInfo(1, i, &cup);
        SPR_NormSpr(&cup, trans, 0, 506.0f, 219.0f);
    }

    SPR_SetSprInfo(2, LE_CUPNAME, &name);
    SPR_NormSpr(&name, trans, 0, x, 384.0f);
}

enum { YPOS = 19, OFX = 8 };

/*
================
game_LeDispTotalMoney

Draws the prize money and the head of the table. mpos holds the places of the digits, dpos those of the words. k is the
money in 10,000 yen: a character for 100 million (oku) stands in front of the last four digits, one for 10,000 (man)
behind them
================
*/
static void game_LeDispTotalMoney(GameInfo *game, float *mpos, float *dpos, int k)
{
    LocalSpr sou;
    LocalSpr oku;
    LocalSpr su;
    LocalSpr man;
    LocalSpr rank;
    LocalSpr name;
    LocalSpr score;
    LocalSpr hole;
    int i;
    int j;
    float vx;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    SPR_SetSprInfo(1, SH01_SOG, &sou);
    SPR_SetSprInfo(1, SH03_OKU, &oku);
    SPR_SetSprInfo(1, SU46, &su);
    su.w = 32.0f;

    if (k > 0) {
        SPR_NormSpr(&sou, 255, 0, 175.0f, 20.0f);

        i = k / 10000;
        if (i > 0) {
            SPR_NormSprUVOfst(&su, 255, 0, mpos[0] + OFX, YPOS, i * 32, 0.0f);
            SPR_NormSpr(&oku, 255, 0, mpos[5], 20.0f);

            i = k % 10000;
            j = 4;
            while (j > 0) {
                i = k % 10;
                SPR_NormSprUVOfst(&su, 255, 0, mpos[j] + OFX, YPOS, i * 32, 0.0f);
                k /= 10;
                j--;
            }
        } else if (k > 0) {
            mpos[0] = 341.0f;

            i = k % 10000;
            j = 4;
            while (j > 0 && k) {
                i = k % 10;
                SPR_NormSprUVOfst(&su, 255, 0, mpos[j] + OFX, YPOS, i * 32, 0.0f);
                k /= 10;
                j--;
            }
        } else {
            SPR_NormSpr(&su, 255, 0, mpos[4] + OFX, YPOS);
        }

        SPR_SetSprInfo(1, SH02_MAN, &man);
        SPR_NormSpr(&man, 255, 0, dpos[1], 25.0f);
    }

    SPR_SetSprInfo(1, L03_RANK, &rank);
    SPR_SetSprInfo(1, L02_NAME, &name);
    SPR_SetSprInfo(1, L04_SCRE, &score);
    SPR_SetSprInfo(1, L01_HOLE, &hole);

    SPR_NormSpr(&rank, 255, 0, dpos[2], 60.0f);

    SPR_NormSpr(&name, 255, 0, dpos[3], 60.0f);

    SPR_NormSpr(&score, 255, 0, dpos[4], 60.0f);

    SPR_NormSpr(&hole, 255, 0, dpos[5], 60.0f);
}

/*
================
game_LeDispRanker

Draws one line of the table: the rank, the name, the score and the hole of the player who is in place line. With shadow
only the shadow, in black and 2 further down and to the right
================
*/
static void game_LeDispRanker(int line, int trans, BOOL shadow)
{
    LocalSpr rank;
    LocalSpr hole;
    LocalSpr name;
    LocalSpr score;
    int j;
    int k;
    int ii;
    float xof;
    float yof;
    float x;
    float y;
    MagCol col;

    if (shadow) {
        xof = 2.0f;
        yof = 2.0f;
        col.red = 0;
        col.green = 0;
        col.blue = 0;
        col.alpha = 128;
    } else {
        xof = 0.0f;
        yof = 0.0f;
        col.red = 255;
        col.green = 255;
        col.blue = 255;
        col.alpha = 255;
    }

    k = game_NpcGetRankingLine(line);

    y = line * 30 + 85 + yof;

    SPR_SetSprInfo(1, HO_NUM, &rank);
    rank.col = col;
    rank.w = 27.0f;

    j = game_NpcGetRank(k) - 1;

    SPR_NormSprUVOfst(&rank, trans, 0, 233 - line * 15 + xof, y - 2.0f, j * 26, 0.0f);

    SPR_SetSprInfo(1, HO_NUM, &hole);
    hole.col = col;
    hole.w = 27.0f;

    j = game_NpcGetHole(k) - 1;

    SPR_NormSprUVOfst(&hole, trans, 0, 556 - line * 15 + xof, y - 2.0f, j * 26, 0.0f);

    SPR_SetSprInfo(0, K24_1, &name);
    name.col = col;
    game_LeNameDispCalc(&name, k, 273 - line * 15 + xof, y, trans);

    SPR_SetSprInfo(1, SU23_A1, &score);
    score.col = col;
    score.w = 18.0f;

    ii = game_NpcGetCurScore(k);

    x = 479 - line * 15 + xof;

    if (ii == 0) {
        SPR_NormSprUVOfst(&score, trans, 0, x, y, 216.0f, 0.0f);
    } else if (ii > 0) {
        SPR_NormSprUVOfst(&score, trans, 0, x, y, 198.0f, 0.0f);
    } else {
        SPR_NormSprUVOfst(&score, trans, 0, x, y, 180.0f, 0.0f);
    }
    game_SprDispFlushLeftNumber(&score, trans, x + 18.0f, y, 1.0f, 1.0f, 18.0f, abs(ii));
}

/*
================
game_LeaderBoardInit

Loads the images and puts everything outside the screen
================
*/
void game_LeaderBoardInit(GameInfo *game, Tsk *tsk)
{
    int cup;

    cup = game_NowPlayChk(game);

    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_LEAD, -1);
    game_ReadTexture(game, GAME_STX_CUP, cup);

    memset(le_param, 0, sizeof(le_param));

    le_param[SPR_STR_BOARD].x = 640.0f;
    le_param[SPR_STR_CUPNAME].x = 640.0f;
    le_param[SPR_STR_LEADER].y = 448.0f;
    le_param[SPR_OBJ_CUP].alpha = 0;
    le_trg_flag = 0;
}

/*
================
game_LeaderBoardTsk01

The titles come in. The rest follows when they stand
================
*/
void game_LeaderBoardTsk01(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i;

    SPR_SetDefaultRenderState();

    game_LeDispTitle(le_param[SPR_STR_LEADER].y, le_param[SPR_STR_BOARD].x);

    i = 0;

    i += game_SprChkSub(&le_param[SPR_STR_BOARD].x, 15.0f, 80.0f);

    i += game_SprChkSub(&le_param[SPR_STR_LEADER].y, 100.0f, 80.0f);
    if (i < 2) {
        return;
    }

    game_LeDispTournament(game, le_param[SPR_OBJ_CUP].alpha, le_param[SPR_STR_CUPNAME].x);

    tmp = le_param[SPR_OBJ_CUP].alpha;
    game_SprChkAdd(&tmp, 255.0f, 5.0f);
    le_param[SPR_OBJ_CUP].alpha = (int) tmp;

    game_SprChkSub(&le_param[SPR_STR_CUPNAME].x, 160.0f, 20.0f);

    le_param[SPR_STR_SYOKINSOUGAKU].x = 640.0f;
    le_param[SPR_STR_MANYEN].x = 640.0f;
    le_param[SPR_STR_RANK].x = 640.0f;
    le_param[SPR_STR_NAME].x = 640.0f;
    le_param[SPR_STR_SCORE].x = 640.0f;
    le_param[SPR_STR_HOLE].x = 640.0f;

    le_param[SPR_OBJ_OKU].x = 640.0f;
    le_param[SPR_OBJ_SENMAN].x = 640.0f;
    le_param[SPR_OBJ_HYAKUMAN].x = 640.0f;
    le_param[SPR_OBJ_JYUMAN].x = 640.0f;
    le_param[SPR_OBJ_MAN].x = 640.0f;
    le_param[SPR_STR_OKU].x = 640.0f;

    tsk->stat = 2;
}

/*
================
game_LeaderBoardTsk02

The head of the table comes in, one part after the other
================
*/
void game_LeaderBoardTsk02(GameInfo *game, Tsk *tsk)
{
    float xx[6];
    float mpos[6];
    float dpos[6];
    int i;
    int j;

    SPR_SetDefaultRenderState();

    game_LeDispTitle(100.0f, 15.0f);
    game_LeDispTournament(game, 255, 160.0f);

    xx[0] = 341.0f;
    xx[5] = 376.0f;
    for (i = 1; i < 5; i++) {
        xx[i] = (i + 1) * 35 + xx[0] + 5.0f;
    }

    j = GLB_common->money;

    for (i = 0; i < 6; i++) {
        mpos[i] = le_param[i + SPR_OBJ_OKU].x;
        dpos[i] = le_param[i + SPR_STR_SYOKINSOUGAKU].x;
    }
    game_LeDispTotalMoney(game, mpos, dpos, j);

    game_SprChkSub(&le_param[SPR_STR_SYOKINSOUGAKU].x, 175.0f, 80.0f);

    if (j / 10000 > 0) {
        if (!game_SprChkSub(&le_param[SPR_OBJ_OKU].x, xx[0], 80.0f)) {
            return;
        }
    }
    if (!game_SprChkSub(&le_param[SPR_STR_OKU].x, xx[5], 80.0f)) {
        return;
    }
    for (i = SPR_OBJ_SENMAN; i < SPR_STR_OKU; i++) {
        if (!game_SprChkSub(&le_param[i].x, xx[i - SPR_OBJ_OKU], 80.0f)) {
            return;
        }
    }

    for (i = 1; i < 6; i++) {
        if (!game_SprChkSub(&le_param[i + SPR_STR_SYOKINSOUGAKU].x, le_mpos[i], 80.0f)) {
            return;
        }
    }

    le_param[SPR_OBJ_ITA].x = 640.0f;

    le_param[SPR_STR_NAME00].alpha = 0;
    le_param[SPR_STR_NAME01].alpha = 0;
    le_param[SPR_STR_NAME02].alpha = 0;
    le_param[SPR_STR_NAME03].alpha = 0;
    le_param[SPR_STR_NAME04].alpha = 0;
    le_param[SPR_STR_NAME05].alpha = 0;
    le_param[SPR_STR_NAME06].alpha = 0;
    le_param[SPR_STR_NAME07].alpha = 0;
    le_param[SPR_STR_NAME08].alpha = 0;
    le_param[SPR_STR_NAME09].alpha = 0;

    le_itanum = 0;

    tsk->stat = 3;
}

/*
================
game_LeaderBoardTsk03

The bars of the table come in from the right, then the lines appear one after the other.
guess: the bars were meant to come one by one, but le_itanum counts along in the loop that draws them, so all ten come
together
================
*/
void game_LeaderBoardTsk03(GameInfo *game, Tsk *tsk)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int k;
    int vx;    // unused as well
    int trans;    // unused as well
    float x;
    float y;
    float xx[6];
    float yy[5];
    float tmp;
    GsSQUARE squ;
    static MagVec center = { 320.0f, 112.0f, 0.0f };
    int flag;
    int player_no;

    for (i = 0; i < game->player_num; i++) {
        if (!game->plyr_ary[i].pd) {
            continue;
        }
        if (game->plyr_ary[i].pd->PlayerST == 0) {
            player_no = game->plyr_ary[i].no;
            break;
        }
    }

    SPR_SetDefaultRenderState();

    game_LeDispTitle(100.0f, 15.0f);
    game_LeDispTournament(game, 255, 160.0f);

    xx[0] = 341.0f;
    xx[5] = 376.0f;
    for (i = 1; i < 5; i++) {
        xx[i] = (i + 1) * 35 + xx[0] + 5.0f;
    }

    k = GLB_common->money;

    game_LeDispTotalMoney(game, xx, le_mpos, k);

    if (le_itanum < 10) {
        xx[0] = le_param[SPR_OBJ_ITA].x;
        xx[1] = xx[0] - 10.0f;

        yy[0] = le_itanum * 30 + 106;
        yy[1] = yy[0] + 22.0f;

        if (player_no == game_NpcGetRankingLine(le_itanum)) {    // the player's own line is green
            squ.col.red = 160;
            squ.col.green = 255;
            squ.col.blue = 0;
            squ.col.alpha = 128;
        } else {
            squ.col.red = 128;
            squ.col.green = 128;
            squ.col.blue = 128;
            squ.col.alpha = 128;
        }
        SET_VECTOR(&squ.p0, xx[0], yy[0], center.z);
        SET_VECTOR(&squ.p1, xx[0] + 50.0f, yy[0], center.z);
        SET_VECTOR(&squ.p2, xx[1], yy[1], center.z);
        SET_VECTOR(&squ.p3, xx[1] + 50.0f, yy[1], center.z);
        RWSortSquare(&squ);
    } else {
        le_trg_flag = 1;
    }

    i = x = y = 0.0f;
    while (i < 10) {
        xx[0] = 232 - i * 15;
        xx[1] = xx[0] - 10.0f;
        xx[2] = xx[0] + 377.0f;
        xx[3] = xx[1] + 377.0f;

        yy[0] = i * 30 + 85;
        yy[1] = yy[0] + 22.0f;

        if (i <= le_itanum) {
            if (i == le_itanum) {
                if (x + le_param[SPR_OBJ_ITA].x > xx[0]) {
                    xx[0] = x + le_param[SPR_OBJ_ITA].x;
                    xx[1] = xx[0] - 10.0f;
                }
                if (x + le_param[SPR_OBJ_ITA].x + 50.0f > xx[2]) {
                    xx[0] = x + le_param[SPR_OBJ_ITA].x;
                    xx[1] = xx[0] - 10.0f;
                    xx[2] = xx[0] + 50.0f;
                    xx[3] = xx[1] + 50.0f;
                }
            }

            if (player_no == game_NpcGetRankingLine(i)) {
                squ.col.red = 160;
                squ.col.green = 255;
                squ.col.blue = 128;
                squ.col.alpha = 128;
            } else {
                squ.col.red = 128;
                squ.col.green = 128;
                squ.col.blue = 128;
                squ.col.alpha = 128;
            }
            SET_VECTOR(&squ.p0, xx[0], yy[0], center.z);
            SET_VECTOR(&squ.p1, xx[2], yy[0], center.z);
            SET_VECTOR(&squ.p2, xx[1], yy[1], center.z);
            SET_VECTOR(&squ.p3, xx[3], yy[1], center.z);
            RWSortSquare(&squ);
        }

        i++;
        le_itanum++;
    }

    if (le_param[SPR_OBJ_ITA].x > -50.0f) {
        le_param[SPR_OBJ_ITA].x -= 160.0f;
        return;
    } else {
        if (le_itanum < 10) {
            le_itanum++;
            le_param[SPR_OBJ_ITA].x = 640.0f;
            return;
        }
    }

    i = 0;
    while (i < 10) {
        game_LeDispRanker(i, le_param[i + SPR_STR_NAME00].alpha, TRUE);

        game_LeDispRanker(i, le_param[i + SPR_STR_NAME00].alpha, FALSE);

        tmp = le_param[i + SPR_STR_NAME00].alpha;
        flag = game_SprChkAdd(&tmp, 255.0f, 128.0f);
        le_param[i + SPR_STR_NAME00].alpha = (int) tmp;
        if (flag == 0) {
            le_trg_flag = 0;
            return;
        }

        i++;
    }

    if (le_trg_flag == 1) {
        tsk->stat = 0xFFFF;
    }
}
