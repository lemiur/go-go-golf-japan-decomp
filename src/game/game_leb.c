// game_leb.c -- the leader board that is shown between the holes of a tournament
//
// game_TskSprLeaderBoard starts it and calls one of the three game_LeaderBoardTsk functions every frame, by tsk->stat.
// tsk->stat becomes 0xFFFF when everything stands.

#include "common.h"

static float le_mpos[6] = { 0.0f, 560.0f, 221.0f, 306.0f, 476.0f, 557.0f };
static int le_itanum = 0;    // the bars of the table that have come in
static int le_trg_flag = 0;
// where the parts are while they come in: 0 to 2 titles, 3 to 8 the table's head, 9 the cup, 10 to 15 the digits of the
// prize money, 16 the bars, 17 to 26 the lines of the table
static GameSprParam le_param[27];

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

    if (player_num < 7) {
        strcpy(name, GLB_common->Player[player_num].strName);
    } else {
        strcpy(name, GLB_common->NpcPlayer[player_num - 7].strName);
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

    SPR_SetSprInfo(0, 2, &leader);
    SPR_SetSprInfo(0, 1, &board);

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

    SPR_SetSprInfo(2, 0, &name);
    SPR_NormSpr(&name, trans, 0, x, 384.0f);
}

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

    SPR_SetSprInfo(1, 11, &sou);
    SPR_SetSprInfo(1, 13, &oku);
    SPR_SetSprInfo(1, 6, &su);
    su.w = 32.0f;

    if (k > 0) {
        SPR_NormSpr(&sou, 255, 0, 175.0f, 20.0f);

        i = k / 10000;
        if (i > 0) {
            SPR_NormSprUVOfst(&su, 255, 0, mpos[0] + 8.0f, 19.0f, i * 32, 0.0f);
            SPR_NormSpr(&oku, 255, 0, mpos[5], 20.0f);

            i = k % 10000;
            j = 4;
            while (j > 0) {
                i = k % 10;
                SPR_NormSprUVOfst(&su, 255, 0, mpos[j] + 8.0f, 19.0f, i * 32, 0.0f);
                k /= 10;
                j--;
            }
        } else if (k > 0) {
            mpos[0] = 341.0f;

            i = k % 10000;
            j = 4;
            while (j > 0 && k) {
                i = k % 10;
                SPR_NormSprUVOfst(&su, 255, 0, mpos[j] + 8.0f, 19.0f, i * 32, 0.0f);
                k /= 10;
                j--;
            }
        } else {
            SPR_NormSpr(&su, 255, 0, mpos[4] + 8.0f, 19.0f);
        }

        SPR_SetSprInfo(1, 12, &man);
        SPR_NormSpr(&man, 255, 0, dpos[1], 25.0f);
    }

    SPR_SetSprInfo(1, 9, &rank);
    SPR_SetSprInfo(1, 8, &name);
    SPR_SetSprInfo(1, 10, &score);
    SPR_SetSprInfo(1, 7, &hole);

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

    SPR_SetSprInfo(1, 4, &rank);
    rank.col = col;
    rank.w = 27.0f;

    j = game_NpcGetRank(k) - 1;

    SPR_NormSprUVOfst(&rank, trans, 0, 233 - line * 15 + xof, y - 2.0f, j * 26, 0.0f);

    SPR_SetSprInfo(1, 4, &hole);
    hole.col = col;
    hole.w = 27.0f;

    j = game_NpcGetHole(k) - 1;

    SPR_NormSprUVOfst(&hole, trans, 0, 556 - line * 15 + xof, y - 2.0f, j * 26, 0.0f);

    SPR_SetSprInfo(0, 0, &name);
    name.col = col;
    game_LeNameDispCalc(&name, k, 273 - line * 15 + xof, y, trans);

    SPR_SetSprInfo(1, 5, &score);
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
    game_ReadTexture(game, 4, -1);
    game_ReadTexture(game, 7, cup);

    memset(le_param, 0, sizeof(le_param));

    le_param[1].x = 640.0f;
    le_param[2].x = 640.0f;
    le_param[0].y = 448.0f;
    le_param[9].alpha = 0;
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

    game_LeDispTitle(le_param[0].y, le_param[1].x);

    i = 0;

    i += game_SprChkSub(&le_param[1].x, 15.0f, 80.0f);

    i += game_SprChkSub(&le_param[0].y, 100.0f, 80.0f);
    if (i < 2) {
        return;
    }

    game_LeDispTournament(game, le_param[9].alpha, le_param[2].x);

    tmp = le_param[9].alpha;
    game_SprChkAdd(&tmp, 255.0f, 5.0f);
    le_param[9].alpha = (int) tmp;

    game_SprChkSub(&le_param[2].x, 160.0f, 20.0f);

    le_param[3].x = 640.0f;
    le_param[4].x = 640.0f;
    le_param[5].x = 640.0f;
    le_param[6].x = 640.0f;
    le_param[7].x = 640.0f;
    le_param[8].x = 640.0f;

    le_param[10].x = 640.0f;
    le_param[11].x = 640.0f;
    le_param[12].x = 640.0f;
    le_param[13].x = 640.0f;
    le_param[14].x = 640.0f;
    le_param[15].x = 640.0f;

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
        mpos[i] = le_param[i + 10].x;
        dpos[i] = le_param[i + 3].x;
    }
    game_LeDispTotalMoney(game, mpos, dpos, j);

    game_SprChkSub(&le_param[3].x, 175.0f, 80.0f);

    if (j / 10000 > 0) {
        if (!game_SprChkSub(&le_param[10].x, xx[0], 80.0f)) {
            return;
        }
    }
    if (!game_SprChkSub(&le_param[15].x, xx[5], 80.0f)) {
        return;
    }
    for (i = 11; i < 15; i++) {
        if (!game_SprChkSub(&le_param[i].x, xx[i - 10], 80.0f)) {
            return;
        }
    }

    for (i = 1; i < 6; i++) {
        if (!game_SprChkSub(&le_param[i + 3].x, le_mpos[i], 80.0f)) {
            return;
        }
    }

    le_param[16].x = 640.0f;

    le_param[17].alpha = 0;
    le_param[18].alpha = 0;
    le_param[19].alpha = 0;
    le_param[20].alpha = 0;
    le_param[21].alpha = 0;
    le_param[22].alpha = 0;
    le_param[23].alpha = 0;
    le_param[24].alpha = 0;
    le_param[25].alpha = 0;
    le_param[26].alpha = 0;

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
        xx[0] = le_param[16].x;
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
                if (x + le_param[16].x > xx[0]) {
                    xx[0] = x + le_param[16].x;
                    xx[1] = xx[0] - 10.0f;
                }
                if (x + le_param[16].x + 50.0f > xx[2]) {
                    xx[0] = x + le_param[16].x;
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

    if (le_param[16].x > -50.0f) {
        le_param[16].x -= 160.0f;
        return;
    } else {
        if (le_itanum < 10) {
            le_itanum++;
            le_param[16].x = 640.0f;
            return;
        }
    }

    i = 0;
    while (i < 10) {
        game_LeDispRanker(i, le_param[i + 17].alpha, TRUE);

        game_LeDispRanker(i, le_param[i + 17].alpha, FALSE);

        tmp = le_param[i + 17].alpha;
        flag = game_SprChkAdd(&tmp, 255.0f, 128.0f);
        le_param[i + 17].alpha = (int) tmp;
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
