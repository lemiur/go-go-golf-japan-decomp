// game_scb.c -- the score board after a hole: its parts slide in, then the scores appear
//
// game_ScoreBoardInit loads the images: 0 is stx/score.stx, 1 the cup of the tournament.

#include "common.h"

enum {
    SPR_STR_RESULT, SPR_STR_OVERBOARD, SPR_STR_UNDERBOARD, SPR_STR_CUPNAME, SPR_STR_HOLE, SPR_OBJ_BACK,
    MAX_SPR_HR
};

static int hr_backtrans = 0;       // alpha of the fields for the scores
static int hr_mojitrans = 0;       // alpha of the hole numbers and the other words
static float hr_name_size = 0.0f;
static int hr_scr_cnt = 0;         // how many scores are there
// where the moving parts are: the titles (x of 0, y of 4), the rows of holes (x of 1 and 2), the cup (x of 3), and how high
// the fields are (y of 5)
static GameSprParam hr_param[MAX_SPR_HR];

/*
================
game_HrDispTitle
================
*/
static void game_HrDispTitle(float y, float x)
{
    LocalSpr hole;
    LocalSpr result;

    SPR_SetSprInfo(0, TI_HOLE, &hole);
    SPR_SetSprInfo(0, TI_RESULT, &result);

    SPR_NormSpr(&hole, 96, 0, 10.0f, y);

    SPR_NormSpr(&result, 96, 0, x, 14.0f);
}

/*
================
game_HrDispBoard

Draws the fields for the scores, y high: nine holes and the sum in two rows, and the total
================
*/
static void game_HrDispBoard(int trans, float y)
{
    GsBOXF box;
    static MagVec center = { 320.0f, 112.0f, 0.0f };
    float vx = 0.0f, vy = 0.0f;
    int i;

    SET_COLOR(&box.col, 0, 0, 0, trans);

    for (i = 0; i < 9; i++) {
        SET_VECTOR(&box.p, vx + 200.0f + i * 31, vy + 111.0f, center.z);
        box.w = 26.0f;
        box.h = y;
        RWSortBoxFill(&box);

        SET_VECTOR(&box.p, vx + 200.0f + i * 31, vy + 297.0f, center.z);
        box.w = 26.0f;
        box.h = y;
        RWSortBoxFill(&box);
    }

    SET_VECTOR(&box.p, vx + 200.0f + i * 31, vy + 111.0f, center.z);
    box.w = 50.0f;
    box.h = y;
    RWSortBoxFill(&box);

    SET_VECTOR(&box.p, vx + 200.0f + i * 31, vy + 297.0f, center.z);
    box.w = 50.0f;
    box.h = y;
    RWSortBoxFill(&box);

    SET_VECTOR(&box.p, vx + 534.0f, vy + 297.0f, center.z);
    box.w = 81.0f;
    box.h = y;
    RWSortBoxFill(&box);
}

/*
================
game_HrDispHole

Draws the bars above the two rows, each in four parts
================
*/
static void game_HrDispHole(int trans, float ox, float ux)
{
    LocalSpr bar1;
    LocalSpr bar2;
    LocalSpr bar3;
    LocalSpr bar4;

    SPR_SetSprInfo(0, BAR_01, &bar1);
    SPR_SetSprInfo(0, BAR_02, &bar2);
    SPR_SetSprInfo(0, BAR_03, &bar3);
    SPR_SetSprInfo(0, BAR_04, &bar4);

    SPR_NormSpr(&bar1, trans, 0, ox, 64.0f);
    SPR_NormSpr(&bar1, trans, 0, ux, 248.0f);

    SPR_NormSpr(&bar2, trans, 0, ox + 136.0f, 64.0f);
    SPR_NormSpr(&bar2, trans, 0, ux + 136.0f, 248.0f);

    SPR_NormSpr(&bar3, trans, 0, ox + 290.0f, 64.0f);
    SPR_NormSpr(&bar3, trans, 0, ux + 290.0f, 248.0f);

    SPR_NormSpr(&bar4, trans, 0, ox + 471.0f, 64.0f);
    SPR_NormSpr(&bar4, trans, 0, ux + 471.0f, 248.0f);
}

/*
================
game_HrDispTournament

Draws the cup of the tournament, on the tour only
================
*/
static void game_HrDispTournament(GameInfo *game, int trans, float x)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LocalSpr cup;

    if (GLB_common->gameMode == GAMEV_MATCH || GLB_common->gameMode == GAMEV_STO) {
        return;
    }

    SPR_SetSprInfo(1, SC_CUPNAME, &cup);
    SPR_NormSpr(&cup, trans, 0, x, 13.0f);
}

/*
================
game_HrDispHoleInfo

Draws the numbers of the holes and the words in, out, score and par
================
*/
static void game_HrDispHoleInfo(int trans)
{
    LocalSpr hl_num;
    LocalSpr in;
    LocalSpr out;
    LocalSpr sco;
    LocalSpr par;
    int i;

    SPR_SetSprInfo(0, HL_NUM, &hl_num);
    hl_num.w = 19.0f;

    i = 0;
    while (i < 9) {
        SPR_NormSprUVOfst(&hl_num, trans, 0, i * 31 + 204, 79.0f, i * 19, 0.0f);
        i++;
    }
    while (i < 18) {
        SPR_NormSprUVOfst(&hl_num, trans, 0, (i - 9) * 31 + 204, 263.0f, i * 19, 0.0f);
        i++;
    }

    SPR_SetSprInfo(0, TX01_IN, &in);
    SPR_SetSprInfo(0, TX02_OUT, &out);
    SPR_SetSprInfo(0, TX03_SCO, &sco);
    SPR_SetSprInfo(0, TX05_PAR, &par);

    SPR_NormSpr(&in, trans, 0, 496.0f, 263.0f);
    SPR_NormSpr(&out, trans, 0, 488.0f, 79.0f);
    SPR_NormSpr(&sco, trans, 0, 538.0f, 263.0f);
    SPR_NormSpr(&par, trans, 0, 141.0f, 122.0f);
    SPR_NormSpr(&par, trans, 0, 141.0f, 306.0f);
}

/*
================
game_HrDispPlayerName

Draws the players' names beside both rows
================
*/
static void game_HrDispPlayerName(GameInfo *game, float size)
{
    int i;
    int plnum;
    int sprnum;
    int imgnum;
    LocalSpr sp;

    sprnum = 0;

    plnum = game->player_num;

    for (i = 0; i < plnum; i++) {
        imgnum = game->plyr_ary[i].pd->no;

        SPR_SetSprInfo(sprnum, imgnum, &sp);
        SPR_ScaleSprRD(&sp, 255, 190.0f, i * 25 + 167, size, size);
        SPR_ScaleSprRD(&sp, 255, 190.0f, i * 25 + 353, size, size);
    }
}

/*
================
game_ScoreBoardInit

Loads the images and puts the parts outside the screen
================
*/
void game_ScoreBoardInit(GameInfo *game, Tsk *tsk)
{
    int cup;

    cup = game_NowPlayChk(game);

    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_H_RES, -1);
    game_ReadTexture(game, GAME_STX_CUP, cup);

    memset(hr_param, 0, sizeof(hr_param));

    hr_param[SPR_STR_RESULT].x = 640.0f;
    hr_param[SPR_STR_OVERBOARD].x = -577.0f;
    hr_param[SPR_STR_UNDERBOARD].x = 640.0f;
    hr_param[SPR_STR_CUPNAME].x = 640.0f;

    hr_param[SPR_STR_HOLE].y = 448.0f;
    hr_param[SPR_OBJ_BACK].y = 0.0f;

    hr_backtrans = 0;
    hr_mojitrans = 0;
    hr_name_size = 2.0f;
}

/*
================
game_ScoreBoardTsk01

The task of the score board. When the titles and rows are in place, it lets the rest appear, and then one score after
the other. Ends when the scores have been there for a moment
================
*/
void game_ScoreBoardTsk01(GameInfo *game, Tsk *tsk)
{
    int i;
    int ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well
    int jj;    // unused as well
    int trans;
    float tmp;

    SPR_SetDefaultRenderState();

    game_HrDispTitle(hr_param[SPR_STR_HOLE].y, hr_param[SPR_STR_RESULT].x);

    trans = hr_backtrans;

    game_HrDispBoard(trans, hr_param[SPR_OBJ_BACK].y);

    game_HrDispHole(255, hr_param[SPR_STR_OVERBOARD].x, hr_param[SPR_STR_UNDERBOARD].x);

    trans = hr_mojitrans;

    game_HrDispTournament(game, trans, hr_param[SPR_STR_CUPNAME].x);

    game_HrDispHoleInfo(trans);

    i = 0;

    i += game_SprChkSub(&hr_param[SPR_STR_RESULT].x, 10.0f, 60.0f);

    i += game_SprChkAdd(&hr_param[SPR_STR_OVERBOARD].x, 63.0f, 60.0f);

    i += game_SprChkSub(&hr_param[SPR_STR_UNDERBOARD].x, 63.0f, 60.0f);

    i += game_SprChkAdd(&hr_param[SPR_STR_HOLE].y, 83.0f, 60.0f);
    if (i < 4) {
        return;
    }

    hr_backtrans = 64;

    game_HrDispPlayerName(game, hr_name_size);

    i = 0;

    tmp = hr_mojitrans;
    i += game_SprChkAdd(&tmp, 255.0f, 10.0f);
    hr_mojitrans = tmp;

    i += game_SprChkSub(&hr_name_size, 1.0f, 0.1f);

    i += game_SprChkAdd(&hr_param[SPR_OBJ_BACK].y, 134.0f, 60.0f);

    i += game_SprChkSub(&hr_param[SPR_STR_CUPNAME].x, 160.0f, 60.0f);
    if (i < 4) {
        hr_scr_cnt = 0;
        return;
    }

    switch (GLB_common->gameMode) {
    case GAMEV_MATCH:
        hr_scr_cnt = game_SprPlayerMatchCalc(game, hr_scr_cnt);
        break;
    default:
        hr_scr_cnt = game_SprPlayerScoreCalc(game, hr_scr_cnt);
        break;
    }

    if (hr_scr_cnt - 4 < game->hole + 1) {
        return;
    }

    tsk->stat = 0xFFFF;
}
