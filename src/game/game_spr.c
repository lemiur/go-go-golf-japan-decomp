// game_spr.c -- what is drawn over the picture of the course: numbers, the kind of ground, the radar, the score table
//
// A sprite is SPR_SetSprInfo(image, number in it). Which images there are depends on the files that game_ReadTexture has
// loaded. The digits of a font stand side by side in one sprite: w is set to the width of a digit, and u chooses it.

#include "common.h"

// where each katakana of a name stands in its image, x and y, from the Shift-JIS code 0x8340 on
int GAME_namemoji_xy_dat[] = {
    0, 230, 0, 0, 27, 230, 27, 0, 54, 230, 54, 0, 81, 230, 81, 0, 108, 230, 108, 0, 0, 23, 0, 276, 27, 23, 27, 276,
    54, 23, 54, 276, 81, 23, 81, 276, 108, 23, 108, 276, 0, 46, 0, 299, 27, 46, 27, 299, 54, 46, 54, 299, 81, 46,
    81, 299, 108, 46, 108, 299, 0, 69, 0, 322, 27, 69, 27, 322, 0, 253, 54, 69, 54, 322, 81, 69, 81, 322, 108, 69,
    108, 322, 0, 92, 27, 92, 54, 92, 81, 92, 108, 92, 0, 115, 0, 345, 0, 368, 27, 115, 27, 345, 27, 368, 54, 115,
    54, 345, 54, 368, 81, 115, 81, 345, 81, 368, 108, 115, 108, 345, 108, 368, 0, 138, 27, 138, 108, 207, 54, 138,
    81, 138, 108, 138, 27, 253, 0, 161, 54, 253, 27, 161, 81, 253, 54, 161, 0, 184, 27, 184, 54, 184, 81, 184, 108,
    184, 108, 207, 0, 207, 108, 207, 108, 207, 27, 207, 54, 207, 108, 207, 108, 207, 108, 207
};
static char *STX_fn[] = {
    "stx/h_pre.stx", "stx/tour.stx", "stx/game.stx", "stx/score.stx", "stx/leader.stx", "stx/joui.stx",
    "stx/sei.stx", "stx/cup.stx", "stx/back1.stx", "stx/back2.stx", "stx/back3.stx", "stx/test.stx"
};

/*
================
game_ReadTexture

Loads file idx of STX_fn, all its images or only image no. The first 200 KB of the buffer are left alone
================
*/
void game_ReadTexture(GameInfo *game, int idx, int no)
{
    int mt;
    int len = 0;
    RwMemory mem;

    if (idx >= GAME_STX_NUM) {
        idx = GAME_STX_BACK1;
    }

    {
        char tmpfile[256];

        MAGSYS_AddFilePath(tmpfile, STX_fn[idx]);

        len = MAGSYS_LoadFile(tmpfile, (char *) game->stx_file_buf + 200 * 1024, 0);
    }

    while (!MAGSYS_IsLoadFileEnd()) {
    }
    printf("LOAD STX FILE END");

    mt = MEM_SetType(MAGSYS_MEMTYPE_SET_STX);

    mem.start = (RwUInt8 *) game->stx_file_buf + 200 * 1024;
    mem.length = len;
    SPR_SetStx(rwSTREAMMEMORY, rwSTREAMREAD, &mem, no);
    MEM_SetType(mt);
    game->stx_idx = idx;
}

/*
================
game_SprDispFlushLeftNumber

Draws the number keta from x on, without leading zeros. step 0 stands for the width of a digit. Returns the x behind
it
================
*/
float game_SprDispFlushLeftNumber(LocalSpr *sp, int alpha, float x, float y, float kx, float ky, float step, int keta)
{
    float tmpu;
    float width;
    int rank;
    int rnum;

    tmpu = sp->u;
    width = sp->w;
    if (step == 0.0f) {
        step = width * kx;
    }
    rank = 1;
    while (rank < keta) {
        rank *= 10;
    }
    if (rank > keta && rank != 1) {
        rank /= 10;
    }
    while (rank) {
        rnum = keta / rank % 10;
        sp->u = tmpu + rnum * width;
        SPR_ScaleSpr(sp, alpha, x, y, kx, ky);
        x += step * kx;
        rank /= 10;
    }
    sp->u = tmpu;
    return x;
}

/*
================
game_SprDispFlushRightNumber

Draws suu with its last digit at x and at least keta digits. Returns the x in front of it
================
*/
float game_SprDispFlushRightNumber(LocalSpr *sp, int alpha, float x, float y, float kx, float ky, float step, int suu,
        int keta)
{
    float tmpu;
    float width;

    tmpu = sp->u;
    width = sp->w;
    if (step == 0.0f) {
        step = width * kx;
    }

    sp->u = tmpu + suu % 10 * width;
    SPR_ScaleSpr(sp, alpha, x, y, kx, ky);
    x -= step;
    suu /= 10;
    keta--;

    while (suu || keta > 0) {
        sp->u = tmpu + suu % 10 * width;
        SPR_ScaleSpr(sp, alpha, x, y, kx, ky);
        x -= step;
        suu /= 10;
        keta--;
    }
    sp->u = tmpu;
    return x;
}

/*
================
game_SprDispHoleNum

Works out a place and draws nothing. Not called
================
*/
void game_SprDispHoleNum(int no, float x, float y, int flag, int cgno)
{
    Spr *sp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int alpha;
    float k;

    if (flag < 16) {
        alpha = 255;
    } else {
        alpha = 64;
    }

    k = 0.0f;
    x += 48.0f;

    x -= 16.0f;
}

/*
================
game_SprChkSub

Takes step off val, but not below min. Returns 1 when it has got there
================
*/
int game_SprChkSub(float *val, float min, float step)
{
    *val -= step;
    if (*val < min) {
        *val = min;
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_SprChkAdd

Adds step to val, but not beyond max. Returns 1 when it has got there
================
*/
int game_SprChkAdd(float *val, float max, float step)
{
    *val += step;
    if (*val > max) {
        *val = max;
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_SprDispDistNum

Draws a distance given in metres: in yards, but below 1 as 0.nn with another unit behind it
================
*/
void game_SprDispDistNum(float suu, float x, float y)
{
    int num;
    LocalSpr sp;
    LocalSpr sy;
    LocalSpr ten;

    SPR_SetSprInfo(9, YS, &ten);
    SPR_SetSprInfo(9, NUM, &sp);
    sp.w = 48.0f;

    if (suu < 1.0) {
        num = (int) (suu * 100.0f);
        SPR_SetSprInfo(9, YM, &sy);

        SPR_NormSpr(&sp, 255, 0, x, y);
        SPR_NormSpr(&ten, 255, 0, x + 48.0f, y);

        x += 177.0f;
        SPR_NormSpr(&sy, 255, 0, x, y + 5.0f);
        x -= 48.0f;
        game_SprDispFlushRightNumber(&sp, 255, x, y, 1.0f, 1.0f, 48.0f, num, 2);
    } else {
        num = (int) (suu / 0.914f);
        SPR_SetSprInfo(9, Y, &sy);

        x += 144.0f;
        SPR_NormSpr(&sy, 255, 0, x, y + 5.0f);
        x -= 48.0f;
        game_SprDispFlushRightNumber(&sp, 255, x, y, 1.0f, 1.0f, 48.0f, num, 0);
    }
}

/*
================
game_SprDispParNum

Draws a score. The low four bits of flag choose the form: 0 is a sign and the number, anything else the number with a
mark behind it. From 16 on it is faint
================
*/
void game_SprDispParNum(int suu, float x, float y, float kx, float ky, int flag)
{
    LocalSpr sp;
    int alpha;

    if (flag < 16) {
        alpha = 255;
    } else {
        alpha = 64;
    }

    SPR_SetSprInfo(1, SU19, &sp);
    sp.w = 13.0f;
    if (flag & 0xF) {
        x += kx * 42.0f;
        SPR_ScaleSprUVOfst(&sp, alpha, x, y, kx, ky, sp.w * 10.0f + sp.u, 0.0f);
        x -= kx * 14.0f;
        game_SprDispFlushRightNumber(&sp, alpha, x, y, kx, ky, 14.0f, suu, 0);
    } else {
        if (suu == 0) {
            SPR_ScaleSprUVOfst(&sp, alpha, x, y, kx, ky, sp.w * 11.0f, 0.0f);
        } else if (suu > 0) {
            SPR_ScaleSprUVOfst(&sp, alpha, x, y, kx, ky, sp.w * 12.0f, 0.0f);
        } else {
            SPR_ScaleSprUVOfst(&sp, alpha, x, y, kx, ky, sp.w * 13.0f, 0.0f);
        }
        game_SprDispFlushLeftNumber(&sp, alpha, kx * 14.0f + x, y, kx, ky, 14.0f, abs(suu));
    }
}

/*
================
game_ChkPenalty

Returns whether a ball there costs a penalty stroke
================
*/
int game_ChkPenalty(int attr)
{
    int ret;

    switch (attr) {
    case L_OB:
    case L_PONDS:
    case L_PONDB:
    case L_WATER:
    case L_SEA:
    case L_FALL:
    case L_ROCK:
    case L_ETCOB:
        ret = 1;
        break;
    default:
        ret = 0;
        break;
    }

    return ret;
}

/*
================
game_SprGrdAttr

Draws the name of the ground, in the middle of the screen at y
================
*/
void game_SprGrdAttr(int attr, float y)
{
    LocalSpr sp;
    float x;

    switch (attr) {
    case L_OB:
    case L_ETCOB:
        SPR_SetSprInfo(3, J12_OB1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_FAIRWAY:
    case L_TREE:
    case L_WOOD:
    case L_WOOD3D:
        SPR_SetSprInfo(3, J02_FW1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_FAIRWAYEDGE:
        SPR_SetSprInfo(3, J03_LRO1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_ROUGH:
    case L_FOREST:
        SPR_SetSprInfo(3, J04_LRH1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_PONDS:
    case L_PONDB:
    case L_WATER:
    case L_SEA:
    case L_FALL:
        SPR_SetSprInfo(3, J05_PD1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_BUNKER:
        SPR_SetSprInfo(3, J06_BAN1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_GREEN:
    case L_FLAG:
    case L_PIN:
    case L_CUP:
        SPR_SetSprInfo(3, J09_GRN1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_GREENEDGE:
        SPR_SetSprInfo(3, J10_GED1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_TEE:
        SPR_SetSprInfo(3, J01_TEE1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_ROAD:
    case L_BRIDGE:
    case L_ROCK:
        SPR_SetSprInfo(3, J11_ROD1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    case L_DIPOT:
        SPR_SetSprInfo(3, J08_DIT1, &sp);
        x = (640.0f - sp.w) / 2.0f;
        SPR_NormSpr(&sp, 255, 0, x, y);
        break;
    default:
        break;
    }
}

/*
================
game_SprBallPoint

Draws where the club meets the ball: a blinking point (bp_x and bp_y from -2 to 2) and the name of the shot below it.
The name is looked up only with flag set, and stays
================
*/
void game_SprBallPoint(float bp_x, float bp_y, int club, int flag)
{
    float x;
    float y;
    float cz;
    GsGTRIANGLE gtri;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LocalSpr point;
    static LocalSpr str;
    static float rate = 0.0f;
    static int cflg = 0;
    int pos_x;
    int pos_y;

    pos_x = (int) bp_x;
    pos_y = (int) bp_y;
    x = pos_x * 24 + 553;
    y = 368 - pos_y * 12;
    cz = 0.0f;

    SPR_SetSprInfo(2, POINT, &point);
    // rate goes from 0 to 127, so the point from half to full brightness
    SET_COLOR(&point.col, (char) rate + 128, (char) rate + 128, (char) rate + 128, 255);
    SPR_NormSprCent(&point, 255, 0, x + 2.0f, y + 0.0f);

    if (game_SprChkAdd(&rate, 127.0f, 6.0f) == 1) {
        rate = 0.0f;
    }

    if (pos_x == 2) {
        if (flag) {
            SPR_SetSprInfo(2, SJ06_FOK, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    } else if (pos_x == 1) {
        if (flag) {
            SPR_SetSprInfo(2, SJ02_DRW, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    } else if (pos_x == -1) {
        if (flag) {
            SPR_SetSprInfo(2, SJ03_FAD, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    } else if (pos_x == -2) {
        if (flag) {
            SPR_SetSprInfo(2, SJ07_SLC, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    } else if (pos_y > 0) {
        if (flag) {
            SPR_SetSprInfo(2, SJ05_LOW, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    } else if (pos_y < 0) {
        if (pos_y == -2 && club >= CLUB_IRON_9) {
            if (flag) {
                SPR_SetSprInfo(2, SJ08_BK, &str);
            }
            SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
        } else {
            if (flag) {
                SPR_SetSprInfo(2, SJ04_HI, &str);
            }
            SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
        }
    } else {
        if (flag) {
            SPR_SetSprInfo(2, SJ01_STR, &str);
        }
        SPR_NormSpr(&str, 255, 0, 487.0f, 404.0f);
    }
}

/*
================
game_SprDispCenteringNumber

Draws a number up to 999 with its middle at x
================
*/
void game_SprDispCenteringNumber(LocalSpr *sp, int rate, float x, float y, float kx, float ky, int k)
{
    float tmpu;
    float width;

    tmpu = sp->u;
    width = sp->w;

    if (k >= 1000) {
        k = 999;
    }
    if (k >= 100) {
        sp->u = tmpu + k / 100 * width;
        SPR_ScaleSpr(sp, rate, x - width * kx * 1.5f, y, kx, ky);
        k %= 100;
        sp->u = tmpu + k / 10 * width;
        SPR_ScaleSpr(sp, rate, x - width * kx * 0.5f, y, kx, ky);
        sp->u = tmpu + k % 10 * width;
        SPR_ScaleSpr(sp, rate, width * kx * 0.5f + x, y, kx, ky);
    } else if (k >= 10) {
        sp->u = tmpu + k / 10 * width;
        SPR_ScaleSpr(sp, rate, x - width * kx, y, kx, ky);
        sp->u = tmpu + k % 10 * width;
        SPR_ScaleSpr(sp, rate, x, y, kx, ky);
    } else {
        sp->u = tmpu + k % 10 * width;
        SPR_ScaleSpr(sp, rate, x - width * kx * 0.5f, y, kx, ky);
    }
    sp->u = tmpu;
}

/*
================
game_NowPlayChk

Returns which tournament of the tour is on: 0 is the pro test, then four in each month
================
*/
int game_NowPlayChk(GameInfo *game)
{
    int i = 0;
    int j = 0;
    int nowplay;
    int pnum = 0;

    for (i = 0; i < GOLF_PLAYER_MAX; i++) {
        if (GLB_common->Player[i].PlayerST == 0) {
            pnum = i;
            break;
        }
    }

    nowplay = GLB_common->Player[pnum].NowPlay;

    if (nowplay != PLYR_TOUR_KEN) {
        switch (nowplay) {
        case PLYR_TOUR_JPN_B:
            j = 1;
            break;
        case PLYR_TOUR_JPN_A:
            j = 2;
            break;
        case PLYR_TOUR_WORLD_B:
            j = 3;
            break;
        case PLYR_TOUR_WORLD_A:
            j = 4;
            break;
        default:
            return 1;
        }
        i = (GLB_common->nMonth - 1) * 4 + j;
    } else {
        i = 0;
    }

    return i;
}

/*
================
disp_score_sub

Takes the digits in the colour for par, below par or above it
================
*/
void disp_score_sub(LocalSpr *sp, int score, int par)
{
    if (score == par) {
        SPR_SetSprInfo(0, SU19GRE, sp);
    } else if (score < par) {
        SPR_SetSprInfo(0, SU19BLUE, sp);
    } else {
        SPR_SetSprInfo(0, SU19RED, sp);
    }
    sp->w = 13.0f;
}

/*
================
game_SprPlayerScoreCalc

Draws the score table of a stroke play, one step of scr_cnt more with every call: the pars, each player's strokes, one
player after the other, and at the end the totals against par. Returns the next scr_cnt
================
*/
int game_SprPlayerScoreCalc(GameInfo *game, int scr_cnt)
{
    LocalSpr sp;
    LocalSpr shadow;
    int i;
    int ii;
    int j;
    int jj;
    int k;
    int kk;
    int cnt;
    int cnt0;
    int hole = game->hole + 1;
    int plnum = game->player_num;
    MagCol col;
    int par;
    int out_par_sum;
    int in_par_sum;

    SET_COLOR(&col, 0, 0, 0, 128);

    SPR_SetSprInfo(0, SU19YEL, &sp);
    SPR_SetSprInfo(0, SU19YEL, &shadow);
    sp.w = 13.0f;
    shadow.w = sp.w;
    shadow.col = col;

    if (hole < 10) {
        kk = hole;
        ii = 0;
    } else {
        kk = 9;
        ii = hole - 9;
    }

    cnt = scr_cnt;
    cnt0 = scr_cnt;

    if (scr_cnt >= kk) {
        cnt = kk - 1;
    }

    if (scr_cnt >= ii) {
        cnt0 = ii - 1;
    }

    if (cnt < kk) {
        i = 0;
        j = 0;
        while (i < cnt + 1) {
            k = DAT_GetPar(game->course, i);

            game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, 122.0f, 1.0f, 1.0f, k);
            game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, 120.0f, 1.0f, 1.0f, k);
            j += k;
            i++;
        }
        if (i >= 9) {
            out_par_sum = j;

            game_SprDispCenteringNumber(&shadow, 255, 502.0f, 122.0f, 1.0f, 1.0f, j);
            game_SprDispCenteringNumber(&sp, 255, 500.0f, 120.0f, 1.0f, 1.0f, j);
        }
    }

    if (cnt0 < ii) {
        i = 0;
        j = 0;
        while (i < cnt0 + 1) {
            k = DAT_GetPar(game->course, i + 9);

            game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, 306.0f, 1.0f, 1.0f, k);
            game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, 304.0f, 1.0f, 1.0f, k);
            j += k;
            i++;
        }
        if (i >= 9) {
            in_par_sum = j;

            game_SprDispCenteringNumber(&sp, 255, 502.0f, 306.0f, 1.0f, 1.0f, j);    // BUG: should be &shadow
            game_SprDispCenteringNumber(&sp, 255, 500.0f, 304.0f, 1.0f, 1.0f, j);
        }
    }

    scr_cnt++;

    SPR_SetSprInfo(0, SU19BLUE, &sp);
    SPR_SetSprInfo(0, SU19BLUE, &shadow);
    sp.w = 13.0f;
    shadow.w = sp.w;
    shadow.col = col;

    ii = 0;
    while (ii < plnum) {
        if (hole >= 10) {
            j = 9;
        } else {
            j = hole;
        }

        cnt = scr_cnt - (ii + 2);

        if (cnt >= j) {
            cnt = j - 1;
        }

        if (cnt < j) {
            i = 0;
            jj = 0;

            while (i < cnt + 1) {
                k = game->plyr_ary[ii].pd->Score[i];
                par = DAT_GetPar(game->course, i);

                if (k >= 100) {
                    k = 99;
                }

                disp_score_sub(&sp, k, par);

                shadow = sp;
                shadow.col = col;

                game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, ii * 25 + 143 + 2.0f, 1.0f, 1.0f, k);
                game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, ii * 25 + 143, 1.0f, 1.0f, k);
                jj += k;
                i++;
            }
            if (i >= 9) {
                disp_score_sub(&sp, jj, out_par_sum);

                shadow = sp;
                shadow.col = col;

                game_SprDispCenteringNumber(&shadow, 255, 502.0f, ii * 25 + 143 + 2.0f, 1.0f, 1.0f, jj);
                game_SprDispCenteringNumber(&sp, 255, 500.0f, ii * 25 + 143, 1.0f, 1.0f, jj);
            }
        }

        if (hole >= 10) {
            j = hole - 9;
        } else {
            j = 0;
        }
        cnt = scr_cnt - (ii + 2);

        if (cnt >= j) {
            cnt = j - 1;
        }

        if (cnt < j) {
            i = 0;
            jj = 0;
            while (i < cnt + 1) {
                k = game->plyr_ary[ii].pd->Score[i + 9];
                par = DAT_GetPar(game->course, i + 9);

                if (k >= 100) {
                    k = 99;
                }

                disp_score_sub(&sp, k, par);

                shadow = sp;
                shadow.col = col;

                game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, ii * 25 + 327 + 2.0f, 1.0f, 1.0f, k);
                game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, ii * 25 + 327, 1.0f, 1.0f, k);
                jj += k;
                i++;
            }
            if (i >= 9) {
                disp_score_sub(&sp, jj, in_par_sum);

                shadow = sp;
                shadow.col = col;

                game_SprDispCenteringNumber(&shadow, 255, 502.0f, ii * 25 + 327 + 2.0f, 1.0f, 1.0f, jj);
                game_SprDispCenteringNumber(&sp, 255, 500.0f, ii * 25 + 327, 1.0f, 1.0f, jj);
            }
        }
        ii++;
    }

    if (scr_cnt >= 15) {
        ii = 0;
        while (ii < plnum) {
            k = game->plyr_ary[ii].pl_totalScore;

            if (k == 0) {
                j = 10;
                SPR_SetSprInfo(0, SU19GRE, &sp);
            } else if (k > 0) {
                j = 11;
                SPR_SetSprInfo(0, SU19RED, &sp);
            } else {
                j = 12;
                SPR_SetSprInfo(0, SU19BLUE, &sp);
            }

            sp.w = 13.0f;

            shadow = sp;
            shadow.col = col;

            SPR_NormSprUVOfst(&shadow, 255, 0, 552.0f, ii * 25 + 321 + 2.0f, j * sp.w, 0.0f);
            SPR_NormSprUVOfst(&sp, 255, 0, 550.0f, ii * 25 + 321, j * sp.w, 0.0f);
            game_SprDispFlushLeftNumber(&shadow, 255, 564.0f, ii * 25 + 321 + 2.0f, 1.0f, 1.0f, 0.0f, abs(k));
            game_SprDispFlushLeftNumber(&sp, 255, 562.0f, ii * 25 + 321, 1.0f, 1.0f, 0.0f, abs(k));
            ii++;
        }
    }

    return scr_cnt;
}

/*
================
game_SprPlayerMatchCalc

The same for a match play: circles, crosses and triangles for the holes won, lost and halved, and at the end by how
many holes a player is up or down
================
*/
int game_SprPlayerMatchCalc(GameInfo *game, int scr_cnt)
{
    LocalSpr sp;
    LocalSpr shadow;
    LocalSpr maru;
    LocalSpr batu;
    LocalSpr sankaku;
    LocalSpr updown;
    int i;
    int ii;
    int j;
    int jj;
    int k;
    int kk;
    int cnt;
    int cnt0;
    int hole;
    int plnum;
    MagCol col;

    hole = game->hole + 1;
    plnum = game->player_num;

    SET_COLOR(&col, 0, 0, 0, 128);

    SPR_SetSprInfo(0, SU19YEL, &sp);
    SPR_SetSprInfo(0, SU19YEL, &shadow);
    sp.w = 13.0f;
    shadow.w = sp.w;
    shadow.col = col;

    if (hole < 10) {
        kk = hole;
        ii = 0;
    } else {
        kk = 9;
        ii = hole - 9;
    }

    cnt = scr_cnt;
    cnt0 = scr_cnt;

    if (scr_cnt >= kk) {
        cnt = kk - 1;
    }

    if (scr_cnt >= ii) {
        cnt0 = ii - 1;
    }

    if (cnt < kk) {
        i = 0;
        j = 0;
        while (i < cnt + 1) {
            k = DAT_GetPar(game->course, i);

            game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, 122.0f, 1.0f, 1.0f, k);
            game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, 120.0f, 1.0f, 1.0f, k);
            j += k;
            i++;
        }
        if (i >= 9) {
            // nothing under this test in the release
        }
    }

    if (cnt0 < ii) {
        i = 0;
        j = 0;
        while (i < cnt0 + 1) {
            k = DAT_GetPar(game->course, i + 9);

            game_SprDispCenteringNumber(&shadow, 255, i * 31 + 210 + 2.0f, 306.0f, 1.0f, 1.0f, k);
            game_SprDispCenteringNumber(&sp, 255, i * 31 + 210, 304.0f, 1.0f, 1.0f, k);
            j += k;
            i++;
        }
        if (i >= 9) {
            // nothing under this test in the release
        }
    }

    scr_cnt++;

    SPR_SetSprInfo(0, SHOHAI_1, &maru);
    SPR_SetSprInfo(0, SHOHAI_2, &batu);
    SPR_SetSprInfo(0, SHOHAI_3, &sankaku);

    ii = 0;
    while (ii < plnum) {
        if (hole >= 10) {
            j = 9;
        } else {
            j = hole;
        }

        cnt = scr_cnt - (ii + 2);

        if (cnt >= j) {
            cnt = j - 1;
        }

        if (cnt < j) {
            i = 0;
            jj = 0;

            while (i < cnt + 1) {
                k = game->plyr_ary[ii].pd->UpDown[i];

                if (k == 0) {
                    SPR_NormSpr(&sankaku, 255, 0, i * 31 + 205, ii * 25 + 143);
                } else if (k > 0) {
                    SPR_NormSpr(&maru, 255, 0, i * 31 + 205, ii * 25 + 143);
                } else {
                    SPR_NormSpr(&batu, 255, 0, i * 31 + 205, ii * 25 + 143);
                }
                jj += k;
                i++;
            }
            if (i >= 9) {
                // nothing under this test in the release
            }
        }

        if (hole >= 10) {
            j = hole - 9;
        } else {
            j = 0;
        }
        cnt = scr_cnt - (ii + 2);

        if (cnt >= j) {
            cnt = j - 1;
        }

        if (cnt < j) {
            i = 0;
            jj = 0;
            while (i < cnt + 1) {
                k = game->plyr_ary[ii].pd->UpDown[i + 9];

                if (k == 0) {
                    SPR_NormSpr(&sankaku, 255, 0, i * 31 + 205, ii * 25 + 327);
                } else if (k > 0) {
                    SPR_NormSpr(&maru, 255, 0, i * 31 + 205, ii * 25 + 327);
                } else {
                    SPR_NormSpr(&batu, 255, 0, i * 31 + 205, ii * 25 + 327);
                }
                jj += k;
                i++;
            }
            if (i >= 9) {
                // nothing under this test in the release
            }
        }

        ii++;
    }

    if (scr_cnt >= 15) {
        ii = 0;
        while (ii < plnum) {
            k = 0;
            for (i = 0; i < hole; i++) {
                k += game->plyr_ary[ii].pd->UpDown[i];
            }

            if (k == 0) {
                SPR_SetSprInfo(0, T03_EVEN, &updown);
                SPR_NormSpr(&updown, 255, 0, 545.0f, ii * 25 + 325);
            } else if (k > 0) {
                SPR_SetSprInfo(0, T01_WIN, &updown);
                SPR_NormSpr(&updown, 255, 0, 560.0f, ii * 25 + 325);
            } else {
                SPR_SetSprInfo(0, T02_DWN, &updown);
                SPR_NormSpr(&updown, 255, 0, 560.0f, ii * 25 + 325);
            }
            if (k) {
                SPR_SetSprInfo(0, SU25, &sp);
                sp.w = 16.0f;
                game_SprDispFlushRightNumber(&sp, 255, 540.0f, ii * 25 + 323, 1.0f, 1.0f, 0.0f, abs(k), 0);
            }
            ii++;
        }
    }

    return scr_cnt;
}

/*
================
RWIM2DVERTEXSetScreen
================
*/
static inline void RWIM2DVERTEXSetScreen(RwSky2DVertex *v2d, float x, float y, float z)
{
    RwIm2DVertexSetScreenX(v2d, x);
    RwIm2DVertexSetScreenY(v2d, y);
    RwIm2DVertexSetScreenZ(v2d, z);
}

/*
================
game_DrwRadar

Draws the map of the hole while a shot is prepared and played: the ball, the cup, the places the shot could go to, and
a line to the one that is chosen. Every mark has a dark one below it
================
*/
void game_DrwRadar(GameInfo *game, int base_alpha)
{
    Plyr *plyr;
    Ball *ball;
    float base_x;
    float base_y;
    float base_w;
    float base_h;
    float ofx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float ofy;    // unused as well
    float tee_x;
    float tee_y;
    float scale_x;
    float scale_z;
    float d;
    float x;
    float y;
    float z;
    float k;
    float r;
    GsBOXF box;
    GsBOXF box2;
    GsBOXF box3;
    GsBOXF box4;
    GsBOXF *b;
    int alpha;
    int cmn_alpha;
    int i;
    int j;
    MagVec v0;
    MagVec v1;
    RwSky2DVertex v2d[4];
    static int col = 0;
    int col2;

    if (game->phase < GAME_PHASE_BALL_IMAGE || game->phase > GAME_PHASE_PL_HOLE_IN_DEMO) {
        return;
    }
    if (!game->radar_spr.raster) {
        return;
    }

    base_w = game->radar_base_w;
    base_h = game->radar_base_h;
    tee_x = game->radar_tee_x;
    tee_y = game->radar_tee_y;
    scale_z = fabsf(game->radar_cup_y - tee_y) / fabsf(game->cup_p.z - game->tee_p.z);
    d = fabsf(game->cup_p.x - game->tee_p.x);
    if (d <= 50.0) {
        scale_x = scale_z * 1.1f;
    } else {
        scale_x = fabsf(game->radar_cup_x - tee_x) / d;
    }

    base_x = 636.0f - base_w;
    if (game->hole_disp_side == 1) {
        base_x = (base_x + 440.0f) * 0.5f;
    }
    base_y = 32.0f;
    base_x += game->radar_ofst_x;
    base_y += game->radar_ofst_y;
    game->radar_spr.w = base_w;
    game->radar_spr.h = base_h;
    game->radar_spr.u = 0.0f;
    game->radar_spr.v = 0.0f;
    SPR_NormSpr(&game->radar_spr, base_alpha, 0, base_x, base_y);
    if (base_alpha < 200) {
        return;
    }
    plyr = game->cur_plyr;
    ball = &plyr->drwBall;

    box.w = 2.0f;
    box.h = 3.0f;
    box2.w = 8.0f;
    box2.h = 7.0f;
    box3.w = box.w + 2.0f;
    box3.h = box.h + 1.0f;
    box4.w = box2.w + 3.0f;
    box4.h = box2.h + 2.0f;
    SET_COLOR(&box2.col, 0, 0, 0, 192);
    SET_COLOR(&box4.col, 0, 0, 0, 192);

    SET_VECTOR(&box3.p, base_x + tee_x + ball->p.x * scale_x - box3.w / 2.0f,
            base_y + tee_y + ball->p.z * scale_z - box3.h / 2.0f, 0.0f);
    box4.p = box3.p;
    box4.p.x -= 4.0f;
    box4.p.y -= 2.0f;
    RWSortBoxFill(&box4);
    cmn_alpha = (int) MIN(255.0f, sinf(DEG2RAD(game->timer * 10 % 360)) * 128.0f + 128.0f);
    if (ball->stat == BALL_STAT_STROKE || ball->stat == BALL_STAT_DROPPED) {
        alpha = 255;
    } else {
        alpha = cmn_alpha;
    }
    SET_COLOR(&box3.col, 255, 255, 255, alpha);
    RWSortBoxFill(&box3);
    SET_VECTOR(&v0, box3.p.x + 2.0f, box3.p.y + 3.0f, 0.0f);

    SET_VECTOR(&box.p, base_x + tee_x + ball->target.x * scale_x - box.w / 2.0f,
            base_y + tee_y + ball->target.z * scale_z - box.h / 2.0f, 0.0f);
    box2.p = box.p;
    box2.p.x -= 3.0f;
    box2.p.y -= 2.0f;
    RWSortBoxFill(&box2);
    SET_COLOR(&box.col, 160, 160, 255, cmn_alpha);
    RWSortBoxFill(&box);
    if (ball->attr == L_GREEN) {
        return;
    }

    alpha = (int) MIN(255.0f, sinf(DEG2RAD(game->timer * 20 % 360)) * 128.0f + 128.0f);
    for (i = 0; i <= plyr->spnt_num; i++) {
        if (i == plyr->spnt_slct) {
            continue;
        } else if (i == plyr->spnt_num) {
            j = plyr->spnt_slct;
        } else {
            j = i;
        }
        if (game->debug_info) {
            x = plyr->spnt[j].pos.x;
            z = plyr->spnt[j].pos.z;
        } else {
            x = plyr->spnt[j].swing.ball.stop_p.x;
            z = plyr->spnt[j].swing.ball.stop_p.z;
        }
        if (i == plyr->spnt_num) {
            b = &box3;
            SET_COLOR(&b->col, 255, 0, 0, alpha);
        } else {
            b = &box;
            SET_COLOR(&box.col, 255, 200, 0, cmn_alpha);
        }
        SET_VECTOR(&b->p, base_x + tee_x + x * scale_x - b->w / 2.0f, base_y + tee_y + z * scale_z - b->h / 2.0f,
                0.0f);
        if (i == plyr->spnt_num) {
            box4.p = box3.p;
            box4.p.x -= 4.0f;
            box4.p.y -= 2.0f;
            RWSortBoxFill(&box4);
            SET_VECTOR(&v1, b->p.x + 2.0f, b->p.y + 3.0f, 0.0f);
        } else {
            box2.p = box.p;
            box2.p.x -= 3.0f;
            box2.p.y -= 2.0f;
            RWSortBoxFill(&box2);
        }
        RWSortBoxFill(b);
    }

    x = v1.x - v0.x;
    y = v1.y - v0.y;
    d = sqrtf(x * x + y * y);
    k = 6.0f / d;
    x *= k;
    y *= k;
    v0.x += x;
    v0.y += y;
    v1.x -= x;
    v1.y -= y;
    r = RAD2DEG(atan2f(y, x));
    x = sinf(DEG2RAD(r));
    y = -cosf(DEG2RAD(r));
    col2 = MIN(255, (int) ((sinf(DEG2RAD(col)) + 1.0f) * 128.0f));

    RWIM2DVERTEXSetScreen(v2d, x * 3.0f + v0.x + y * 2.0f, y * 3.0f + v0.y - x * 2.0f, v0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], x * 3.0f + v1.x - y * 2.0f, y * 3.0f + v1.y + x * 2.0f, v1.z);
    // BUG: 0.0f stands where x * 3.0f belongs, so the dark strip below the line is crooked
    RWIM2DVERTEXSetScreen(&v2d[2], v0.x - 0.0f + y * 2.0f, v0.y - y * 3.0f - x * 2.0f, v0.z);
    RWIM2DVERTEXSetScreen(&v2d[3], v1.x - 0.0f - y * 2.0f, v1.y - y * 3.0f + x * 2.0f, v1.z);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], 0.0f, 0.0f, 0.0f, col2 / 2);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERNAFILTERMODE);

    RWIM2DVERTEXSetScreen(v2d, v0.x + x, v0.y + y, v0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], v1.x + x, v1.y + y, v1.z);
    RwIm2DVertexSetIntRGBA(&v2d[0], 105.0f, 105.0f, 105.0f, 255.0f);
    RwIm2DVertexSetIntRGBA(&v2d[1], 105.0f, 105.0f, 105.0f, 255.0f);
    RwIm2DRenderLine(v2d, 2, 0, 1);
    RWIM2DVERTEXSetScreen(v2d, v0.x - x, v0.y - y, v0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], v1.x - x, v1.y - y, v1.z);
    RwIm2DRenderLine(v2d, 2, 0, 1);

    RWIM2DVERTEXSetScreen(v2d, v0.x, v0.y, v0.z);
    RWIM2DVERTEXSetScreen(&v2d[1], v1.x, v1.y, v1.z);
    RwIm2DVertexSetIntRGBA(&v2d[0], col2 * (200.0f / 255.0f), col2, 0.0f, 192.0f);
    RwIm2DVertexSetIntRGBA(&v2d[1], col2 * (200.0f / 255.0f), col2, 0.0f, 192.0f);
    col = (col + 10) % 360;
    RwIm2DRenderLine(v2d, 2, 0, 1);
}
