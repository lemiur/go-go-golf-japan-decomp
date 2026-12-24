// game_cpi.c -- the words that come up when the ball is in the hole: hole in one, birdie, par and so on
//
// The words for a score under par shrink from five times their size. The others slide in from both sides as two pictures that
// meet in the middle. After that they stand for a while and leave to the left.

#include "common.h"

enum {
    SPR_STR_HOLEINONE, SPR_STR_ALBATROSS, SPR_STR_EAGLE, SPR_STR_BIRDY, SPR_STR_PAR, SPR_STR_BOGY,
    SPR_STR_DOUBLEBOGY, SPR_STR_TRIPLEBOGY
};

static int ci_timer = 0;
static int flag = 0;    // how many frames the pictures have been sliding
static int rate = 0;    // never used

// where the pictures start, for a score of -4 (hole in one) to 3: x0 and y0 the first one, x1 and y1 the second
static int pos_x0[] = { 64, 64, 64, 64, -160, -256, -504, -504 };
static int pos_y0[] = { 138, 138, 138, 142, 158, 154, 154, 154 };
static int pos_x1[] = { 0, 0, 0, 0, 640, 640, 640, 640 };
static int pos_y1[] = { 0, 0, 0, 0, 158, 154, 154, 154 };

static GameSprParam param[2];

/*
================
game_ChkScore

Returns the strokes over par on this hole; under par it is negative. -4 is a hole in one, whatever the par
================
*/
static int game_ChkScore(GameInfo *game)
{
    int i;
    int j;
    int ret;

    ret = 0;

    i = game->cur_plyr->pl_count;

    j = game->par_cnt;

    if (i == 1) {
        ret = -4;
    } else {
        ret = i - j;
    }

    return ret;
}

/*
================
game_CupInInit

Returns 0 if there is no picture for the score: more than three over par
================
*/
int game_CupInInit(GameInfo *game, Tsk *tsk)
{
    int score;

    score = game_ChkScore(game);

    if (score > 3) {
        return 0;
    }

    memset(param, 0, sizeof(param));

    flag = 0;
    rate = 0;
    ci_timer = 0;

    return 1;
}

/*
================
game_CupIn01

The pictures come in. When they have arrived, the task goes on to stat 2
================
*/
void game_CupIn01(GameInfo *game, Tsk *tsk)
{
    int score;
    int stat;
    LocalSpr sp;

    score = game_ChkScore(game);

    switch (score) {
    case -4:
        stat = SPR_STR_HOLEINONE;
        SPR_SetSprInfo(7, K01_HIN1, &sp);
        break;
    case -3:
        stat = SPR_STR_ALBATROSS;
        SPR_SetSprInfo(7, K02_ALB1, &sp);
        break;
    case -2:
        stat = SPR_STR_EAGLE;
        SPR_SetSprInfo(7, K03_EAG1, &sp);
        break;
    case -1:
        stat = SPR_STR_BIRDY;
        SPR_SetSprInfo(7, K04_BIR1, &sp);
        break;
    case 0:
        stat = SPR_STR_PAR;
        SPR_SetSprInfo(8, K07_PAR, &sp);
        break;
    case 1:
        stat = SPR_STR_BOGY;
        SPR_SetSprInfo(8, K05_BO1, &sp);
        break;
    case 2:
        stat = SPR_STR_DOUBLEBOGY;
        SPR_SetSprInfo(8, K06_DBO1, &sp);
        break;
    case 3:
        stat = SPR_STR_TRIPLEBOGY;
        SPR_SetSprInfo(8, K08_TBO1, &sp);
        break;
    }

    if (score < 0) {
        // one picture that shrinks to its size
        if (ci_timer == 0) {
            param[0].x = pos_x0[stat];
            param[0].y = pos_y0[stat];
            param[0].kx = 5.0f;
            param[0].ky = 5.0f;
            param[0].alpha = 0;
        } else {
            if (param[0].kx > 1.0f) {
                param[0].kx -= 0.5f;
                param[0].ky -= 0.5f;
                param[0].alpha += 30;
                if (param[0].kx < 1.0f) {
                    param[0].kx = 1.0f;
                    param[0].ky = 1.0f;
                }
                if (param[0].alpha > 255) {
                    param[0].alpha = 255;
                }
            } else {
                ci_timer = 0;
                tsk->stat = 2;
            }
        }
        SPR_ScaleSprCent(&sp, param[0].alpha, param[0].x, param[0].y, param[0].kx, param[0].ky);
    } else {
        // the same picture twice, from the left and from the right, ten frames to the middle
        if (ci_timer == 0) {
            param[0].x = pos_x0[stat];
            param[0].y = pos_y0[stat];
            param[1].x = pos_x1[stat];
            param[1].y = pos_y1[stat];
            param[0].alpha = 0;
            param[1].alpha = 0;
        } else {
            if (flag < 10) {
                param[0].x += ((640.0f - sp.w) / 2.0f + sp.w) / 10.0f;
                param[1].x -= ((640.0f - sp.w) / 2.0f + sp.w) / 10.0f;
                param[0].alpha += 25;
                param[1].alpha += 25;
                if (param[0].x > (640.0f - sp.w) / 2.0f) {
                    param[0].x = (640.0f - sp.w) / 2.0f;
                    param[1].x = (640.0f - sp.w) / 2.0f;
                }
                if (param[0].alpha > 255) {
                    param[0].alpha = 255;
                    param[1].alpha = 255;
                }
                flag++;
            } else {
                param[0].x = (640.0f - sp.w) / 2.0f;
                param[1].x = (640.0f - sp.w) / 2.0f;
                ci_timer = 0;
                tsk->stat = 2;
            }
        }
        SPR_NormSpr(&sp, param[0].alpha, 0, param[0].x, param[0].y);
        SPR_NormSpr(&sp, param[1].alpha, 0, param[1].x, param[1].y);
    }
    ci_timer++;
}

/*
================
game_CupIn02

The picture stands for 20 frames, then moves out to the left and fades. After that the task does nothing until it is
deleted: game_TskSprCupIn does nothing at a stat of 0xFFFF
================
*/
void game_CupIn02(GameInfo *game, Tsk *tsk)
{
    int score;
    int stat;    // set, but never read
    LocalSpr sp;
    int flag;
    float tmp;

    flag = 0;

    score = game_ChkScore(game);

    switch (score) {
    case -4:
        stat = SPR_STR_HOLEINONE;
        SPR_SetSprInfo(7, K01_HIN1, &sp);
        break;
    case -3:
        stat = SPR_STR_ALBATROSS;
        SPR_SetSprInfo(7, K02_ALB1, &sp);
        break;
    case -2:
        stat = SPR_STR_EAGLE;
        SPR_SetSprInfo(7, K03_EAG1, &sp);
        break;
    case -1:
        stat = SPR_STR_BIRDY;
        SPR_SetSprInfo(7, K04_BIR1, &sp);
        break;
    case 0:
        stat = SPR_STR_PAR;
        SPR_SetSprInfo(8, K07_PAR, &sp);
        break;
    case 1:
        stat = SPR_STR_BOGY;
        SPR_SetSprInfo(8, K05_BO1, &sp);
        break;
    case 2:
        stat = SPR_STR_DOUBLEBOGY;
        SPR_SetSprInfo(8, K06_DBO1, &sp);
        break;
    case 3:
        stat = SPR_STR_TRIPLEBOGY;
        SPR_SetSprInfo(8, K08_TBO1, &sp);
        break;
    }

    if (ci_timer > 20) {
        flag += game_SprChkSub(&param[0].x, -sp.w, 50.0f);
        tmp = param[0].alpha;
        flag += game_SprChkSub(&tmp, 0.0f, 50.0f);
        param[0].alpha = tmp;
        if (flag == 2) {
            tsk->stat = 0xFFFF;
            return;
        }
    }

    SPR_NormSpr(&sp, param[0].alpha, 0, param[0].x, param[0].y);
    ci_timer++;
}
