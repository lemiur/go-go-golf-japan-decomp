// game_tin.c -- the screen before a round of the tour: the tournament, the prize money, the other players
//
// Five tasks follow each other (tsk->stat is the number of the next), and each lets one more part appear. Image 0 and 1
// hold words, numbers and names, 2 and 3 the background and 4 the tournament.

#include "common.h"

static int cup_no = 0;      // which of the month's four tournaments, the last one first
static int ti_alpha = 0;    // alpha of the part that appears

/*
================
game_TiDispBack
================
*/
static void game_TiDispBack(void)
{
    LocalSpr spL;
    LocalSpr spR;

    SPR_SetSprInfo(2, TI_BACK_L, &spL);
    SPR_SetSprInfo(3, TI_BACK_R, &spR);

    SPR_NormSpr(&spL, 255, 0, 1.0f, 0.0f);
    SPR_NormSpr(&spR, 255, 0, 320.0f, 0.0f);
}

/*
================
game_TiDispTournament
================
*/
static void game_TiDispTournament(int alpha)
{
    LocalSpr str;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LocalSpr cup;

    SPR_SetSprInfo(4, TI_CUPNAME, &cup);

    SPR_NormSpr(&cup, alpha, 0, 160.0f, 60.0f);
}

/*
================
game_TiDispMoney

Draws the prize money and the par of the course. GLB_common->money counts units of 10,000 yen (man): one digit stands
before the sign for oku, 10,000 of them, and four before the one for man.
NOTE: anything above 100000 becomes 10000
================
*/
static void game_TiDispMoney(GameInfo *game, int alpha)
{
    LocalSpr total;
    LocalSpr oku;
    LocalSpr yen;
    LocalSpr par;
    LocalSpr suji;
    int gaku;
    int i;
    int j;

    i = game->course;
    gaku = GLB_common->money;
    if (gaku < 0 || gaku > 100000) {
        gaku = 10000;
    }

    SPR_SetSprInfo(0, S04_SUJI, &suji);
    SPR_SetSprInfo(0, S01_GAK, &total);
    SPR_SetSprInfo(0, S03_OKU, &oku);
    SPR_SetSprInfo(0, S02_MAN, &yen);
    SPR_SetSprInfo(0, i + HOLE1, &par);
    suji.w = 32.0f;

    SPR_NormSpr(&par, alpha, 0, 390.0f, 190.0f);

    if (gaku > 0) {
        SPR_NormSpr(&total, alpha, 0, 180.0f, 140.0f);

        i = gaku / 10000;
        if (i > 0) {
            SPR_NormSprUVOfst(&suji, alpha, 0, 340.0f, 138.0f, i * 32, 0.0f);
            SPR_NormSpr(&oku, alpha, 0, 365.0f, 140.0f);

            i = gaku % 10000;
            j = 3;
            while (j >= 0) {
                i = gaku % 10;
                SPR_NormSprUVOfst(&suji, alpha, 0, j * 32 + 415, 138.0f, i * 32, 0.0f);
                gaku /= 10;
                j--;
            }
        } else {
            i = gaku % 10000;
            j = 3;
            while (j >= 0 && gaku) {
                i = gaku % 10;
                SPR_NormSprUVOfst(&suji, alpha, 0, j * 32 + 415, 138.0f, i * 32, 0.0f);
                gaku /= 10;
                j--;
            }
        }
        SPR_NormSpr(&yen, alpha, 0, 535.0f, 140.0f);
    }
}

/*
================
game_TiDispPlayer

Draws the names of three opponents: first the others who play along, then the computer players with the same
tournament who have won the most.
BUG: no holds numbers of both kinds, so a computer player with the number of one who plays along is left out
================
*/
static void game_TiDispPlayer(int alpha)
{
    LocalSpr str;
    LocalSpr player[3];
    int i;
    int j;
    int k;
    int flag = 0;
    int no[3] = { -1, -1, -1 };
    int pno;
    int prize;
    int max;
    int cnt = 0;

    SPR_SetSprInfo(1, M01_SHU, &str);
    SPR_NormSpr(&str, alpha, 0, 456.0f, 252.0f);

    j = 0;

    for (i = 0; i < GOLF_PLAYER_MAX; i++) {
        if (GLB_common->Player[i].PlayerST == 0) {
            pno = i;
        } else if (GLB_common->Player[i].PlayerST == 1) {
            no[j] = GLB_common->Player[i].no;
            SPR_SetSprInfo(1, MEM6, &player[j]);
            player[j].h = 20.0f;
            SPR_NormSprUVOfst(&player[j], alpha, 0, 460.0f, j * 20 + 280, 0.0f, no[j] * 20);
            j++;
            cnt++;
            if (j >= 3) {
                break;
            }
        }
    }
    while (j < 3) {
        max = 0;
        flag = 0;
        for (i = 0; i < 60; i++) {
            for (k = 0; k < 3; k++) {
                if (i == no[k]) {
                    flag++;
                }
            }
            if (flag) {
                flag = 0;
                continue;
            }

            if (GLB_common->Player[pno].NowPlay == GLB_common->NpcPlayer[i].NowPlay) {
                prize = GLB_common->NpcPlayer[i].AllJapanPrize + GLB_common->NpcPlayer[i].AllWorldPrize;
                if (max <= prize) {
                    max = prize;
                    no[j] = i;
                }
            }
        }
        j++;
    }
    for (i = 0; i < 3; i++) {
        if (no[i] == -1) {
            SPR_SetSprInfo(1, MEM0, &player[i]);
            player[i].h = 20.0f;
            SPR_NormSprUVOfst(&player[i], alpha, 0, 460.0f, i * 20 + 280, 0.0f, i * 20);
        } else if (i > cnt - 1) {
            j = no[i] / 10;
            k = no[i] % 10;
            SPR_SetSprInfo(1, j, &player[i]);
            player[i].h = 20.0f;
            SPR_NormSprUVOfst(&player[i], alpha, 0, 460.0f, i * 20 + 280, 0.0f, k * 20);
        }
    }
}

/*
================
game_TiDispCup

Draws the sign of the tournament that cup_no names
================
*/
static void game_TiDispCup(int alpha)
{
    LocalSpr cup;

    SPR_SetSprInfo(0, cup_no, &cup);
    SPR_NormSpr(&cup, alpha, 0, 80.0f, 180.0f);
}

/*
================
game_TiDispNowLoading
================
*/
static void game_TiDispNowLoading(int alpha)
{
    LocalSpr str;

    SPR_SetSprInfo(1, LOADING, &str);

    SPR_NormSpr(&str, alpha, 0, 316.0f, 366.0f);
}

/*
================
game_TourInfoInit

Loads the images. The third course gets the background of the first: game_ReadTexture turns 12 into 8
================
*/
void game_TourInfoInit(GameInfo *game, Tsk *tsk)
{
    int i;
    int cup;

    cup = game_NowPlayChk(game);

    i = game->course * 2;

    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_TOUR, -1);
    game_ReadTexture(game, i + GAME_STX_BACK1, -1);
    game_ReadTexture(game, GAME_STX_CUP, cup);

    ti_alpha = 0;
}

/*
================
game_TourInfoTsk01

The tournament appears
================
*/
void game_TourInfoTsk01(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i;

    SPR_SetDefaultRenderState();

    game_TiDispBack();

    game_TiDispTournament(ti_alpha);

    tmp = ti_alpha;
    i = game_SprChkAdd(&tmp, 255.0f, 30.0f);
    ti_alpha = (int) tmp;

    if (i == 1) {
        ti_alpha = 0;
        tsk->stat = 2;
    }
}

/*
================
game_TourInfoTsk02

The prize money appears
================
*/
void game_TourInfoTsk02(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i;

    SPR_SetDefaultRenderState();

    game_TiDispBack();

    game_TiDispTournament(255);

    game_TiDispMoney(game, ti_alpha);

    tmp = ti_alpha;
    i = game_SprChkAdd(&tmp, 255.0f, 30.0f);
    ti_alpha = (int) tmp;

    if (i == 1) {
        ti_alpha = 0;
        tsk->stat = 3;
    }
}

/*
================
game_TourInfoTsk03

The opponents appear
================
*/
void game_TourInfoTsk03(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i;

    SPR_SetDefaultRenderState();

    game_TiDispBack();

    game_TiDispTournament(255);

    game_TiDispMoney(game, 255);

    game_TiDispPlayer(ti_alpha);

    tmp = ti_alpha;
    i = game_SprChkAdd(&tmp, 255.0f, 30.0f);
    ti_alpha = (int) tmp;

    if (i == 1) {
        ti_alpha = 0;
        tsk->stat = 4;
    }
}

/*
================
game_TourInfoTsk04

The sign of the tournament appears. The pro test has none
================
*/
void game_TourInfoTsk04(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i = 0;
    int j;
    int no;

    SPR_SetDefaultRenderState();

    game_TiDispBack();

    game_TiDispTournament(255);

    game_TiDispMoney(game, 255);

    game_TiDispPlayer(255);

    j = game_NowPlayChk(game);
    if (j) {
        no = (j - 1) % 4;
        cup_no = 3 - no;

        game_TiDispCup(ti_alpha);

        tmp = ti_alpha;
        i = game_SprChkAdd(&tmp, 255.0f, 30.0f);
        ti_alpha = (int) tmp;

        if (i == 1) {
            ti_alpha = 0;
            tsk->stat = 5;
        }
    } else {
        tsk->stat = 5;
    }
}

/*
================
game_TourInfoTsk05

The words "now loading" appear
================
*/
void game_TourInfoTsk05(GameInfo *game, Tsk *tsk)
{
    float tmp;
    int i;
    int j;

    SPR_SetDefaultRenderState();

    game_TiDispBack();

    game_TiDispTournament(255);

    game_TiDispMoney(game, 255);

    game_TiDispPlayer(255);

    j = game_NowPlayChk(game);
    if (j) {
        game_TiDispCup(255);
    }

    game_TiDispNowLoading(ti_alpha);

    tmp = ti_alpha;
    i = game_SprChkAdd(&tmp, 255.0f, 15.0f);
    ti_alpha = (int) tmp;

    if (i == 1) {
        tsk->stat = 0xFFFF;
    }
}
