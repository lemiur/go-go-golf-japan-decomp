// game_tpr.c -- the screen at the end of a round: congratulations to the winner, or the place in the tournament
//
// The images are 0 for the congratulations, 1 for the cups or the places in a single game, 2 for the places in a
// tournament, 3 for the players and 4 for a line of words.

#include "common.h"

enum { SPR_OBJ_RODER, SPR_OBJ_LODER, SPR_STR_NAME, SPR_OBJ_CUP, MAX_SPR_TR };

static float tr_mojisize = 0.0f;    // the size of the congratulations
static int tr_mojialpha = 64;       // alpha of the place while it moves in
// the place, coming from the right and from the left (x of 0 and 1), the player (2) and the alpha of the rest (3)
static GameSprParam tr_param[MAX_SPR_TR];

/*
================
TrDispObject01

Draws the sign of the tournament, on the tour only, and the congratulations unless flag is negative
================
*/
static void TrDispObject01(GameInfo *game, int trans, float size, int flag)
{
    int i;
    int j;
    LocalSpr cup;
    LocalSpr cong;

    if (GLB_common->gameMode == GAMEV_TOUR) {
        j = game_NowPlayChk(game);

        if (j) {
            i = (j - 1) % 4;
            i = 3 - i;
            SPR_SetSprInfo(1, i, &cup);
            SPR_NormSpr(&cup, trans, 0, 490.0f, 210.0f);
        }
    }

    if (flag >= 0) {
        SPR_SetSprInfo(0, CONG, &cong);
        SPR_ScaleSprCent(&cong, 255, 56.0f, 24.0f, size, size);
    }
}

/*
================
TrDispOder

Draws the place three times: in the middle and where it comes in from both sides
================
*/
static void TrDispOder(int rank, int trans, float rx, float lx, float y)
{
    LocalSpr sp;

    if (GLB_common->gameMode == GAMEV_TOUR) {
        SPR_SetSprInfo(2, rank, &sp);
    } else {
        SPR_SetSprInfo(1, rank + T01_WINR, &sp);
    }

    SPR_NormSpr(&sp, trans, 0, rx, y);

    SPR_NormSpr(&sp, trans, 0, 88.0f, y);

    SPR_NormSpr(&sp, trans, 0, lx, y);
}

/*
================
TrDispObject02

Draws the picture of player no, or nobody for a negative number, and on the tour a line of words
================
*/
static void TrDispObject02(GameInfo *game, int no, float x, float y)
{
    LocalSpr sp;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (no >= 0) {
        SPR_SetSprInfo(3, no, &sp);
        SPR_NormSpr(&sp, 255, 0, x, y);
    }

    if (GLB_common->gameMode == GAMEV_TOUR) {
        SPR_SetSprInfo(4, CE_CUPNAME, &sp);
        SPR_NormSpr(&sp, 255, 0, 160.0f, 374.0f);
    }
}

/*
================
TrTourInit

Loads the images and puts the parts outside the screen
================
*/
static int TrTourInit(GameInfo *game, Tsk *tsk)
{
    int cup;

    cup = game_NowPlayChk(game);

    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_JOUI, -1);
    game_ReadTexture(game, GAME_STX_CUP, cup);

    memset(tr_param, 0, sizeof(tr_param));

    tr_param[SPR_OBJ_RODER].x = 728.0f;
    tr_param[SPR_OBJ_LODER].x = -552.0f;

    tr_param[SPR_STR_NAME].x = 132.0f;
    tr_param[SPR_STR_NAME].y = 388.0f;

    tr_param[SPR_OBJ_CUP].alpha = 0;

    tr_mojisize = 0.0f;
    tr_mojialpha = 64;

    return 1;
}

/*
================
TrMatchPlayInit

The same for a game outside the tour
================
*/
static int TrMatchPlayInit(GameInfo *game, Tsk *tsk)
{
    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_JOUI, -1);

    memset(tr_param, 0, sizeof(tr_param));

    tr_param[SPR_OBJ_RODER].x = 728.0f;
    tr_param[SPR_OBJ_LODER].x = -552.0f;

    tr_param[SPR_STR_NAME].x = 152.0f;
    tr_param[SPR_STR_NAME].y = 368.0f;

    tr_param[SPR_OBJ_CUP].alpha = 0;

    tr_mojisize = 0.0f;
    tr_mojialpha = 64;

    return 1;
}

/*
================
TrTourDisp

Shows the best place that one of the players has reached, if it is one of the first six. Returns the next tsk->stat:
0xFFFF when everything is in place
================
*/
static int TrTourDisp(GameInfo *game, Tsk *tsk)
{
    int trans;
    int i;
    int j;
    int rank = 0;
    int no = -1;
    int min = 1000;
    int d_flag = 1;
    float tmp;

    SPR_SetDefaultRenderState();

    trans = tr_param[SPR_OBJ_CUP].alpha;

    TrDispObject01(game, trans, tr_mojisize, d_flag);

    i = 0;

    i += game_SprChkAdd(&tr_mojisize, 1.0f, 0.02f);

    tmp = tr_param[SPR_OBJ_CUP].alpha;
    i += game_SprChkAdd(&tmp, 255.0f, 5.0f);
    tr_param[SPR_OBJ_CUP].alpha = (int) tmp;
    if (i < 2) {
        return tsk->stat;
    }

    trans = tr_mojialpha;

    for (i = 0; i < game->player_num; i++) {
        if (!game->plyr_ary[i].pd) {
            continue;
        }
        if (game->plyr_ary[i].pd->PlayerST == 0) {
            j = game_NpcGetRank(game->plyr_ary[i].no) - 1;
            if (min >= j) {
                min = rank = j;
                no = game->plyr_ary[i].no;
            }
        }
    }
    if (rank >= 6) {
        return 0xFFFF;
    }

    TrDispOder(rank, trans, tr_param[SPR_OBJ_RODER].x, tr_param[SPR_OBJ_LODER].x, 144.0f);

    TrDispObject02(game, no, tr_param[SPR_STR_NAME].x, tr_param[SPR_STR_NAME].y);

    i = 0;

    if (!game_SprChkSub(&tr_param[SPR_OBJ_RODER].x, 88.0f, 40.0f)) {
        tr_param[SPR_OBJ_LODER].x += 40.0f;
    } else {
        i++;
        tr_param[SPR_OBJ_LODER].x = 88.0f;
        tr_mojialpha = 255;
    }

    if (!game_SprChkAdd(&tr_param[SPR_STR_NAME].x, 312.0f, 20.0f)) {
        tr_param[SPR_STR_NAME].y -= 20.0f;
    } else {
        i++;
        tr_param[SPR_STR_NAME].y = 208.0f;
    }
    if (i < 2) {
        return tsk->stat;
    }

    return 0xFFFF;
}

/*
================
TrMatchPlayDisp

Shows who has won: in a match play by the holes, otherwise by the strokes. With equal strokes the last of them wins,
with equal holes nobody. Returns the next tsk->stat
================
*/
static int TrMatchPlayDisp(GameInfo *game, Tsk *tsk)
{
    int trans;
    int i;
    int j;
    int rank = 0;
    int no = -1;
    int total[4];
    int pc[4] = { -1, -1, -1, -1 };
    float tmp;
    int player_no = 0;
    int d_flag = -1;
    int min = 1000;

    if (GLB_common->gameMode == GAMEV_MATCH) {
        player_no = 0;
        for (i = 0; i < game->player_num; i++) {
            if (!game->plyr_ary[i].pd) {
                continue;
            }
            if (game->plyr_ary[i].pd->PlayerST != 2) {
                total[player_no] = 0;
                pc[player_no] = i;
                for (j = 0; j < 18; j++) {
                    total[player_no] += game->plyr_ary[i].pd->UpDown[j];
                }
                player_no++;
            }
        }

        if (total[0] == total[1]) {
            d_flag = no = -1;
            rank = 1;
        } else {
            d_flag = no = total[0] > total[1] ? game->plyr_ary[pc[0]].no : game->plyr_ary[pc[1]].no;
            rank = 0;
        }
    } else {
        player_no = 0;
        for (i = 0; i < game->player_num; i++) {
            if (!game->plyr_ary[i].pd) {
                continue;
            }
            if (game->plyr_ary[i].pd->PlayerST != 2) {
                total[player_no] = game->plyr_ary[i].pl_totalScore;
                pc[player_no] = game->plyr_ary[i].no;
                player_no++;
            }
        }

        no = -1;
        min = 0xFFFF;
        for (i = 0; i < game->player_num; i++) {
            if (min >= total[i] && pc[i] != -1) {
                min = total[i];
                d_flag = no = pc[i];
            }
        }
        rank = 0;
    }

    SPR_SetDefaultRenderState();

    trans = tr_param[SPR_OBJ_CUP].alpha;

    TrDispObject01(game, trans, tr_mojisize, d_flag);

    i = 0;

    i += game_SprChkAdd(&tr_mojisize, 1.0f, 0.02f);

    tmp = tr_param[SPR_OBJ_CUP].alpha;
    i += game_SprChkAdd(&tmp, 255.0f, 5.0f);
    tr_param[SPR_OBJ_CUP].alpha = (int) tmp;
    if (i < 2) {
        return tsk->stat;
    }

    trans = tr_mojialpha;

    TrDispOder(rank, trans, tr_param[SPR_OBJ_RODER].x, tr_param[SPR_OBJ_LODER].x, 164.0f);

    TrDispObject02(game, no, tr_param[SPR_STR_NAME].x, tr_param[SPR_STR_NAME].y);

    i = 0;

    if (!game_SprChkSub(&tr_param[SPR_OBJ_RODER].x, 88.0f, 40.0f)) {
        tr_param[SPR_OBJ_LODER].x += 40.0f;
    } else {
        i++;
        tr_param[SPR_OBJ_LODER].x = 88.0f;
        tr_mojialpha = 255;
    }

    if (!game_SprChkAdd(&tr_param[SPR_STR_NAME].x, 332.0f, 20.0f)) {
        tr_param[SPR_STR_NAME].y -= 20.0f;
    } else {
        i++;
        tr_param[SPR_STR_NAME].y = 188.0f;
    }
    if (i < 2) {
        return tsk->stat;
    }

    return 0xFFFF;
}

/*
================
game_TopRankingInit
================
*/
void game_TopRankingInit(GameInfo *game, Tsk *tsk)
{
    int res = 0;

    if (GLB_common->gameMode == GAMEV_TOUR) {
        res = TrTourInit(game, tsk);
    } else {
        res = TrMatchPlayInit(game, tsk);
    }

    tsk->stat = res;
}

/*
================
game_TopRankingTsk01
================
*/
void game_TopRankingTsk01(GameInfo *game, Tsk *tsk)
{
    int res = 0;

    if (GLB_common->gameMode == GAMEV_TOUR) {
        res = TrTourDisp(game, tsk);
    } else {
        res = TrMatchPlayDisp(game, tsk);
    }

    tsk->stat = res;
}
