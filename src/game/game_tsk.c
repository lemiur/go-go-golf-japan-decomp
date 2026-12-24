// game_tsk.c -- the tasks that draw a hole's pictures: one function for each thing on the screen, and the tasks that run the
// tour's announcement, the score board, the leader board and the ranking
//
// game_TskSetSpr starts a task and puts the GameInfo in its ptr. stat TSK_STAT_INIT is the first call, _TERM and _EXIT are
// the last one, see tsk.c. work[] holds what moves; the banners say what each number is. No task has a case for a stat of 0xFFFF:
// it draws a still picture or nothing until it is deleted.
//
// There are 30 frames a second. The first two numbers of SPR_SetSprInfo are a .stx file and a picture in it.

#include "common.h"

// For game_TskSprFace, for 1 to 4 players: x of the first player's pictures, and the step from one player to the next. ita is
// the board behind each player. pl, dist and score are read, but nothing is drawn there
float game_ita_xy[] = { 226.0f, 82.0f, 82.0f, 21.0f };
float game_ita_intvl[] = { 0.0f, 286.0f, 144.0f, 139.0f };
float game_chr_name_xy[] = { 302.0f, 158.0f, 158.0f, 97.0f };
float game_chr_name_intvl[] = { 0.0f, 287.0f, 144.0f, 130.0f };
float game_pl_xy[] = { 230.0f, 86.0f, 86.0f, 17.0f };
float game_pl_intvl[] = { 0.0f, 287.0f, 144.0f, 144.0f };
float game_dist_xy[] = { 330.0f, 186.0f, 186.0f, 117.0f };
float game_dist_intvl[] = { 0.0f, 287.0f, 144.0f, 142.0f };
float game_score_xy[] = { 253.0f, 109.0f, 109.0f, 40.0f };
float game_score_intvl[] = { 0.0f, 287.0f, 144.0f, 142.0f };
float game_chr_xy[] = { 241.0f, 97.0f, 97.0f, 36.0f };
float game_chr_intvl[] = { 0.0f, 287.0f, 144.0f, 137.0f };

/*
================
game_TskSetSpr

Starts a task of type GAME_TSK_SPR. TSK_Set returns NULL when all 64 are in use, which isn't tested here
================
*/
Tsk *game_TskSetSpr(GameInfo *game, TskFunc *func)
{
    Tsk *tsk;

    tsk = TSK_Set(GAME_TSK_SPR, func);
    tsk->ptr = game;
    return tsk;
}

/*
================
game_TskSprTest

Draws the first picture of stx/test.stx three times. Nothing starts this task
================
*/
void game_TskSprTest(Tsk *tsk)
{
    static GameSprParam param[3];    // never used
    GameInfo *game;
    LocalSpr sp;
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        SPR_ClrRasterData();
        game_ReadTexture(game, GAME_STX_TEST, -1);
        tsk->stat = 1;
    } else if (tsk->stat == 1) {
        SPR_SetSprInfo(0, 0, &sp);

        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
        SPR_NormSpr(&sp, 255, 0, 100.0f, 100.0f);
        SPR_NormSpr(&sp, 255, 0, 300.0f, 100.0f);
        SPR_NormSpr(&sp, 255, 0, 500.0f, 100.0f);
    }
}

/*
================
game_TskSprTourInfo

The announcement of the tour and the hole while the course loads. The game may not have a camera yet; then the task draws
with one of its own, made and destroyed in every frame
================
*/
void game_TskSprTourInfo(Tsk *tsk)
{
    GameInfo *game;
    Cam t_cam;
    Cam *cam;

    cam = NULL;

    game = tsk->ptr;

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        game_TourInfoInit(game, tsk);
        tsk->stat = 1;
    }

    if (!game->calg.cam) {
        cam = &t_cam;
        CAM_Init(cam);
    } else {
        cam = game->calg.cam;
    }
    CAM_SetCurrent(cam);
    CAM_Clear();
    CAM_Begin();

    switch (tsk->stat) {
    case 1:
        game_TourInfoTsk01(game, tsk);
        break;
    case 2:
        game_TourInfoTsk02(game, tsk);
        break;
    case 3:
        game_TourInfoTsk03(game, tsk);
        break;
    case 4:
        game_TourInfoTsk04(game, tsk);
        break;
    case 5:
    default:
        game_TourInfoTsk05(game, tsk);
        break;
    }

    CAM_End();
    CAM_ShowRaster();
    if (!game->calg.cam) {
        CAM_Term(cam);
    }
}

enum { HOLE_NO_TIME = 60, VIEW_TIME = 120 };

/*
================
game_TskSprPreShot

The pictures in front of a shot: the hole's number and the players' faces at once, the club and the ball after two seconds.
When this task ends, it asks the others to end, except the ball's
================
*/
void game_TskSprPreShot(Tsk *tsk)
{
    static GameSprParam param[3];    // never used
    GameInfo *game;
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_FuncExit(game_TskSprHoleNo);
        TSK_FuncExit(game_TskSprFace);

        TSK_FuncExit(game_TskSprClubSlct);
        TSK_FuncExit(game_TskSprClubName);

        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        game_TskSetSpr(game, game_TskSprHoleNo);
        game_TskSetSpr(game, game_TskSprFace);

        tsk->stat = 1;
    } else if (tsk->stat == 1) {
        if (tsk->timer == HOLE_NO_TIME) {
            game_TskSetSpr(game, game_TskSprClubSlct);
            game_TskSetSpr(game, game_TskSprClubName);
            game_TskSetSpr(game, game_TskSprBall);
            tsk->stat++;
        }
    }
}

/*
================
game_TskSprScoreBoard

Waits until no voice has been playing for a second, then shows the score board
================
*/
void game_TskSprScoreBoard(Tsk *tsk)
{
    GameInfo *game;

    game = tsk->ptr;

    TSK_FuncExit(game_TskSprBall);

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        if (VAG_CheckPlaying()) {
            tsk->timer = 0;
        }
        if (tsk->timer > 30) {
            VAG_CueClear();
            game_ScoreBoardInit(game, tsk);
            tsk->stat = 1;
        }
        return;
    }

    switch (tsk->stat) {
    case 1:
    default:
        game_ScoreBoardTsk01(game, tsk);
        break;
    }
}

/*
================
game_TskSprLeaderBoard

Waits until no voice has been playing for half a second, then shows the leader board
================
*/
void game_TskSprLeaderBoard(Tsk *tsk)
{
    GameInfo *game;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        if (VAG_CheckPlaying()) {
            tsk->timer = 0;
        }
        if (tsk->timer > 15) {
            VAG_CueClear();
            game_LeaderBoardInit(game, tsk);

            game_JikkyoResult(game);
            tsk->stat = 1;
        }
        return;
    }

    switch (tsk->stat) {
    case 1:
        game_LeaderBoardTsk01(game, tsk);
        break;
    case 2:
        game_LeaderBoardTsk02(game, tsk);
        break;
    case 3:
    default:
        game_LeaderBoardTsk03(game, tsk);
        break;
    }
}

/*
================
game_TskSprTopRanking
================
*/
void game_TskSprTopRanking(Tsk *tsk)
{
    GameInfo *game;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        game_TopRankingInit(game, tsk);
        tsk->stat = 1;
        return;
    }

    switch (tsk->stat) {
    case 1:
    default:
        game_TopRankingTsk01(game, tsk);
        break;
    }
}

enum { BS_XS = 452, BS_YS = 32 };

/*
================
game_TskSprHoleNo

The hole's number and par, and the map of the hole. The sign fades in, and after a second it shrinks to half its size and
moves up to the right, while the map fades in. work[0] and [1] are the sign's place, [2] its alpha, [6] its scale, and [7] the
map's alpha
================
*/
void game_TskSprHoleNo(Tsk *tsk)
{
    GameInfo *game;
    LocalSpr hole;
    LocalSpr h_num;
    LocalSpr par;
    LocalSpr p_num;
    float bs_x;
    float bs_y;
    float k;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->work[0] = BS_XS;
        tsk->work[1] = BS_YS;
        tsk->work[2] = 0.0f;
        tsk->work[6] = 1.0f;
        tsk->work[7] = 0.0f;
        tsk->stat = 1;
    }

    SPR_SetSprInfo(1, HOLE, &hole);
    SPR_SetSprInfo(1, game->hole + H_NUM01, &h_num);
    SPR_SetSprInfo(2, H_DATA2, &par);
    SPR_SetSprInfo(2, H_DAT1_B, &p_num);

    bs_x = tsk->work[0];
    bs_y = tsk->work[1];

    game_DrwRadar(game, tsk->work[7]);

    SPR_ScaleSpr(&hole, tsk->work[2], bs_x, bs_y, tsk->work[6], tsk->work[6]);

    SPR_ScaleSpr(&h_num, tsk->work[2], bs_x + tsk->work[6] * 124.0f, bs_y + tsk->work[6] * 8.0f, tsk->work[6], tsk->work[6]);

    // these two shrink only to 7/8
    k = (tsk->work[6] + 3.0f) * 0.25f;
    SPR_ScaleSpr(&par, tsk->work[2], bs_x - 28.0f + tsk->work[6] * 128.0f, bs_y + tsk->work[6] * 59.0f, k, k);

    p_num.w = 15.0f;    // one digit of the row
    SPR_ScaleSprUVOfst(&p_num, tsk->work[2], bs_x + tsk->work[6] * 141.0f, bs_y + tsk->work[6] * 59.0f, k, k,
            game->par_cnt * 15, 0.0f);
    tsk->work[2] += 10.0f;
    if (tsk->work[2] > 255.0f) {
        tsk->work[2] = 255.0f;
    }
    if (tsk->timer > 30) {
        if (tsk->work[6] > 0.5f) {
            tsk->work[6] = MAX(0.5f, tsk->work[6] - 0.05f);
            if (game->hole_disp_side == 0) {
                tsk->work[0] += 0.5f;
                tsk->work[1] -= 0.8f;
            } else {
                tsk->work[0] += 9.0f;
                tsk->work[1] -= 0.8f;
            }
        } else {
            tsk->work[6] = 0.5f;
        }
        tsk->work[7] = MIN(255.0f, tsk->work[7] + 20.0f);
    }
}

/*
================
game_TskSprClubSlct

The board of the club selection, which grows out of its corner. work[6] is its scale; what the other numbers moved isn't
drawn any more. The view from above (adrsViewSlct 2) doesn't have it
================
*/
void game_TskSprClubSlct(Tsk *tsk)
{
    GameInfo *game;
    static float t;    // never used
    LocalSpr sp;

    game = tsk->ptr;

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->work[6] = tsk->work[2] = 0.0f;
        tsk->work[0] = tsk->work[4] = 70.0f;
        tsk->work[1] = 270.0f;
        tsk->work[5] = 400.0f;
        tsk->work[3] = 0.0f;
        tsk->stat = 1;
    }
    if (tsk->timer < 150) {
        if (tsk->work[6] < 1.0f) {
            tsk->work[6] += 0.2f;
            if (tsk->work[6] > 1.0f) {
                tsk->work[6] = 1.0f;
            }
        } else if (tsk->work[2] < 1.0) {
            tsk->work[2] += 0.2;
        } else if (tsk->work[3] < 2.0f) {
            tsk->work[0] += cosf(DEG2RAD(RAD2DEG(tsk->work[3]))) * 12.0f;
            tsk->work[4] -= cosf(DEG2RAD(RAD2DEG(tsk->work[3]))) * 12.0f;
            tsk->work[1] += sinf(DEG2RAD(RAD2DEG(tsk->work[3]))) * 12.0f;
            tsk->work[5] -= sinf(DEG2RAD(RAD2DEG(tsk->work[3]))) * 12.0f;
            tsk->work[3] += 1.0f;
        } else {
            tsk->work[0] = 110.0f;
            tsk->work[4] = 34.0f;
            tsk->work[1] = 286.0f;
            tsk->work[5] = 388.0f;
        }
    }

    if (game->adrsViewSlct == GAME_ADRSVIEW_SHTPOINT) {
        return;
    } else {
        SPR_SetSprInfo(1, EN, &sp);
        SPR_ScaleSpr(&sp, 255, 21.0f, 284.0f, tsk->work[6], tsk->work[6]);
    }
}

/*
================
game_TskSprPowerMeter

Nothing starts this task, and it draws nothing
================
*/
void game_TskSprPowerMeter(Tsk *tsk)
{
    GameInfo *game;
    float swing_pow;
    LocalSpr sp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->stat = 1;
    }
    swing_pow = game->cur_plyr->swing.power;

    if (swing_pow > 0.75f) {
        // nothing under this test in the release
    } else if (swing_pow > 0.5f) {
        // nothing under this test in the release
    } else if (swing_pow > 0.25f) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}

/*
================
game_TskSprClubName

The club's picture and name. A club the player is good with has his own picture and a mark
================
*/
void game_TskSprClubName(Tsk *tsk)
{
    GameInfo *game;
    int j;
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    GameSprParam *p;    // unused as well
    Plyr *plyr;
    int club;
    int time;    // unused as well
    static GameSprParam param[3];    // set, but never read
    LocalSpr sp;

    game = tsk->ptr;

    if (game->adrsViewSlct == GAME_ADRSVIEW_SHTPOINT) {
        return;
    }

    plyr = game->cur_plyr;
    club = plyr->swing.club;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        for (j = 0; j < 3; j++) {
            param[j].x = 360.0f;
            param[j].y = 340.0f;
            param[j].r = -2.25f;
            param[j].kx = param[j].ky = 0.2f;
            param[j].alpha = 64;
        }
        tsk->stat = 1;
    }

    if (CLUB_GetBonus(plyr->pd->no, club) != 0.0f) {
        SPR_SetSprInfo(6, plyr->no, &sp);
        SPR_NormSpr(&sp, 96, 0, 40.0f, 320.0f);
    } else {
        if (club < CLUB_IRON_3) {
            SPR_SetSprInfo(6, C08_WD, &sp);
            SPR_NormSpr(&sp, 96, 0, 40.0f, 320.0f);
        } else if (club < CLUB_PUTTER) {
            SPR_SetSprInfo(6, C10_IN, &sp);
            SPR_NormSpr(&sp, 96, 0, 40.0f, 320.0f);
        } else {
            SPR_SetSprInfo(6, C09_PT, &sp);
            SPR_NormSpr(&sp, 96, 0, 40.0f, 320.0f);
        }
    }

    if (CLUB_GetBonus(plyr->pd->no, club) != 0.0f) {
        SPR_SetSprInfo(1, plyr->no + CN01_LAY, &sp);
        SPR_NormSpr(&sp, 255, 0, 30.0f, 350.0f);
    }

    SPR_SetSprInfo(1, club, &sp);
    SPR_NormSpr(&sp, 255, 0, 44.0f, 316.0f);
}

/*
================
game_TskSprBall

The big ball that shows where the club will hit it. work[2] is its scale; the mark comes when it has its full size
================
*/
void game_TskSprBall(Tsk *tsk)
{
    GameInfo *game;
    PlyrSwing *swing;
    LocalSpr siba;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LocalSpr ball;
    LocalSpr tmp;    // unused as well
    float pos_x;
    float pos_y;
    int flag;

    game = tsk->ptr;

    swing = &game->cur_plyr->swing;
    pos_x = swing->hitpos.x + swing->impactPos.x;
    pos_y = swing->hitpos.y + swing->impactPos.y;
    flag = 1;

    if (game->adrsViewSlct == GAME_ADRSVIEW_SHTPOINT) {
        return;
    }

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->work[2] = 0.0f;
        tsk->stat = 1;
    }

    SPR_SetSprInfo(1, BALL, &ball);

    SPR_ScaleSpr(&ball, 255, 515.0f, 330.0f, tsk->work[2], tsk->work[2]);
    if (tsk->work[2] < 1.0) {
        tsk->work[2] += 0.2;
    } else {
        // the swing went wrong and moved the mark: the words below the ball stay what they were
        if (swing->overswing == 1 || swing->impactPos.x != 0.0f) {
            flag = 0;
        }
        game_SprBallPoint(pos_x, pos_y, swing->club, flag);
    }
}

/*
================
game_TskSprWind

Lets a picture of the wind's arrow grow and shrink towards where the wind blows: dir counts 0 to 7 in steps of 45 degrees, and
the changes of u, v, w and h say that 0 is up, 2 right, 4 down and 6 left. Nothing starts this task, and it doesn't draw what
it works out.
BUG: tmp has no value, so wind is a copy of what was on the stack
================
*/
void game_TskSprWind(Tsk *tsk)
{
    GameInfo *game;
    static int wind_timer;
    static float wind_pos[4];
    static int wind_bak;
    static float wind_x;
    static float wind_y;
    int sw;
    int dir;
    float x;
    float y;
    LocalSpr speed;
    LocalSpr tmp;
    static LocalSpr wind;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        wind_timer = 1;
        wind_bak = -1;
        tsk->stat = 1;
    }
    dir = game->wind_dir;

    if (wind.raster != tmp.raster) {
        wind = tmp;
    }

    if (wind_bak != dir) {
        wind_bak = dir;
        wind_pos[0] = wind.u;
        wind_pos[1] = wind.v;
        wind_pos[2] = wind.h;
        wind_pos[3] = wind.w;

        wind_x = 5.0f;
        wind_y = 8.0f;
    }
    sw = 0;
    switch (dir) {
    case __WIND_NORTH:
    case __WIND_NE:
    case __WIND_NW:
        if (wind_timer == 1) {
            wind_y += wind_pos[2];
            wind.v += wind_pos[2];
            wind.h = 0.0f;
        } else if (wind_timer < 200) {
            if (wind_pos[2] > wind.h) {
                wind.h += 1.0f;
                wind.v -= 1.0f;
                wind_y -= 1.0f;
            } else {
                sw++;
            }
        } else if (wind_timer < 350) {
            if (wind.h > 0.0f) {
                sw++;
                wind.h -= 1.0f;
            }
        } else {
            wind_timer = 0;

            wind_y = 8.0f;
        }
        break;
    case __WIND_EAST:
        if (wind_timer == 1) {
            wind.w = 0.0f;
            wind.u = wind_pos[0];
        } else if (wind_timer < 200) {
            if (wind_pos[3] > wind.w) {
                wind.w += 1.0f;
            } else {
                sw++;
            }
        } else if (wind_timer < 350) {
            if (wind.w > 0.0f) {
                sw++;
                wind.w -= 1.0f;
                wind.u += 1.0f;
                wind_x += 1.0f;
            }
        } else {
            wind_timer = 0;

            wind_x = 5.0f;
        }
        break;
    case __WIND_SE:
    case __WIND_SOUTH:
    case __WIND_SW:
        if (wind_timer == 1) {
            wind.h = 0.0f;
            wind.v = wind_pos[1];
        } else if (wind_timer < 200) {
            if (wind_pos[2] > wind.h) {
                wind.h += 1.0f;
            } else {
                sw++;
            }
        } else if (wind_timer < 350) {
            if (wind.h > 0.0f) {
                sw++;
                wind.h -= 1.0f;
                wind.v += 1.0f;
                wind_y += 1.0f;
            }
        } else {
            wind_timer = 0;

            wind_y = 8.0f;
        }
        break;
    case __WIND_WEST:
        if (wind_timer == 1) {
            wind.w = 0.0f;
            wind.u += wind_pos[3];
            wind_x += wind_pos[3];
        } else if (wind_timer < 200) {
            if (wind_pos[3] > wind.w) {
                wind.w += 1.0f;
                wind.u -= 1.0f;
                wind_x -= 1.0f;
            } else {
                sw++;
            }
        } else if (wind_timer < 350) {
            if (wind.w > 0.0f) {
                sw++;
                wind.w -= 1.0f;
            }
        } else {
            wind_timer = 0;

            wind_x = 8.0f;
        }
        break;
    }
    wind_timer++;

    if (sw) {
        SPR_SetSprInfo(2, SU23_B, &speed);
        speed.w = 16.0f;

        y = 49.0f;
        x = speed.w * 2.0f + 85.0f;

        x -= speed.w;
    }
}

/*
================
game_TskSprShotButton

The button to press for the shot: three pictures in turn, two frames each
================
*/
void game_TskSprShotButton(Tsk *tsk)
{
    GameInfo *game;
    LocalSpr sp;
    int i = 0;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    }

    i = tsk->timer % 6 / 2;
    SPR_SetSprInfo(6, i + PRESS1, &sp);
    SPR_NormSpr(&sp, 255, 0, 92.0f, 252.0f);
}

/*
================
game_TskSprShotTiming

A word for how well the button was timed. work[0] is the result of game_GetInputTiming: 0 much too early, 1 early, 2 right,
3 late, 4 much too late. Right has nine words to choose from, and comes in from the left with two shadows. The words for early
move up, those for late down
================
*/
void game_TskSprShotTiming(Tsk *tsk)
{
    GameInfo *game;
    LocalSpr sp;
    LocalSpr sp2;
    LocalSpr sp3;
    int i;
    int j;
    static int rnd = 0;

    i = 0;
    j = 0;

    if (tsk->stat == TSK_STAT_INIT) {
        rnd = RND_Generate(0) % 9;
        tsk->stat = 1;
    }

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    }

    i = tsk->work[0];
    switch (i) {
    case 0:
        j = 0;
        break;
    case 1:
        j = 1;
        break;
    case 2:
        j = rnd + 2;
        break;
    case 3:
        j = 11;
        break;
    case 4:
        j = 12;
        break;
    default:
        j = 0;
        break;
    }
    SPR_SetSprInfo(5, j + FS_1_01, &sp);
    SPR_SetSprInfo(5, j + FS_1_01, &sp2);
    SPR_SetSprInfo(5, j + FS_1_01, &sp3);
    switch (i) {
    case 0:
        SPR_NormSpr(&sp, 255, 0, 80.0f, 270 - tsk->timer * 10);
        break;
    case 1:
        SPR_NormSpr(&sp, 255, 0, 80.0f, 290 - tsk->timer * 5);
        break;
    case 2:
        if (tsk->timer < 1) {
            SPR_NormSpr(&sp, 255, 0, 80 - (1 - tsk->timer) * 30, 310.0f);
        } else {
            SPR_NormSpr(&sp, 255, 0, 80.0f, 310.0f);
        }

        if (tsk->timer < 2) {
            SPR_NormSpr(&sp2, 64, 0, 80 - (2 - tsk->timer) * 30, 310.0f);
        }
        if (tsk->timer < 3) {
            SPR_NormSpr(&sp3, 32, 0, 80 - (3 - tsk->timer) * 30, 310.0f);
        }
        break;
    case 3:
        SPR_NormSpr(&sp, 255, 0, 80.0f, 330 + tsk->timer * 5);
        break;
    case 4:
        SPR_NormSpr(&sp, 255, 0, 80.0f, 350 + tsk->timer * 10);
        break;
    default:
        SPR_NormSpr(&sp, 255, 0, 80.0f, 310.0f);
        break;
    }
}

/*
================
game_TskSprOverSwing

Draws nothing any more, and deletes itself after half a second
================
*/
void game_TskSprOverSwing(Tsk *tsk)
{
    GameInfo *game;
    LocalSpr sp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    if (game->cur_plyr->swing.overswing) {
        if (tsk->timer & 8) {
            // nothing under this test in the release
        }
    }

    if (tsk->timer > 15) {
        TSK_DelSelf(tsk);
    }
}

/*
================
game_TskSprBallStop

Where the ball came to rest: bars slide in from both sides, the screen flashes white for three frames, and then the words stand
there: the kind of ground, how far the shot went, how far it is to the cup, whether the player got better at this kind of
shot, and the penalty stroke. work[0] and [4] are the bars' places; at the start work[0] says whether the player got better
================
*/
void game_TskSprBallStop(Tsk *tsk)
{
    GameInfo *game;
    Ball *ball;
    MagVec temp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    GsSQUARE squ;
    float x;    // unused as well
    float y;    // unused as well
    float d;    // unused as well
    int flash_flag;
    int moji_flag;
    int penalty_flag;
    static int growup;
    static int attr;
    static int ball_w;
    static float dist;
    static float rest;
    LocalSpr sdist;
    LocalSpr srest;
    LocalSpr level;
    LocalSpr type;
    LocalSpr bar;
    LocalSpr pena;

    game = tsk->ptr;
    ball = &game->cur_plyr->ball;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        TSK_FuncExit(game_TskSprBall);

        growup = tsk->work[0];
        tsk->work[0] = 640.0f;
        tsk->work[4] = -640.0f;

        attr = game->cur_plyr->ball.attr;
        ball_w = game->cur_plyr->swing.shot_type;
        dist = ball->dist;
        rest = UTL_GetDistanceXZ(&ball->p, &game->cup_p);
        tsk->stat = 1;
    }
    flash_flag = 0;
    moji_flag = 0;
    penalty_flag = 0;
    switch (tsk->stat) {
    case 1:
        if (tsk->work[0] > 0.0f) {
            tsk->work[0] -= 40.0f;
            tsk->work[4] += 40.0f;
        } else {
            tsk->timer = -1;
            tsk->stat++;
        }
        break;
    case 2:
        if (tsk->timer < 3) {
            flash_flag++;
        } else {
            penalty_flag = game_ChkPenalty(attr);
            moji_flag++;
        }
    }
    SPR_SetSprInfo(9, W00_BO, &bar);
    if (growup > 0 || penalty_flag > 0) {
        SPR_ScaleSpr(&bar, 255, tsk->work[0], 112.0f, 1.3f, 1.0f);
        SPR_ScaleSpr(&bar, 255, tsk->work[4], 262.0f, 1.3f, 1.0f);
        SPR_ScaleSpr(&bar, 255, tsk->work[0], 354.0f, 1.3f, 1.0f);
    } else {
        SPR_ScaleSpr(&bar, 255, tsk->work[0], 162.0f, 1.3f, 1.0f);
        SPR_ScaleSpr(&bar, 255, tsk->work[4], 312.0f, 1.3f, 1.0f);
    }

    if (flash_flag) {
        SET_COLOR(&squ.col, 255, 255, 255, 255);
        SET_VECTOR(&squ.p0, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&squ.p1, 640.0f, 0.0f, 0.0f);
        SET_VECTOR(&squ.p2, 0.0f, 448.0f, 0.0f);
        SET_VECTOR(&squ.p3, 640.0f, 448.0f, 0.0f);
        RWSortSquare(&squ);
    }
    if (moji_flag) {
        SPR_SetSprInfo(9, HIK2, &sdist);
        SPR_SetSprInfo(9, NOK1, &srest);
        if (growup > 0 || penalty_flag > 0) {
            game_SprGrdAttr(attr, 54.0f);
            SPR_NormSpr(&sdist, 255, 0, 78.0f, 150.0f);
            game_SprDispDistNum(dist, 315.0f, 150.0f);

            SPR_NormSpr(&srest, 255, 0, 181.0f, 213.0f);
            game_SprDispDistNum(rest, 322.0f, 213.0f);
            if (growup > 0) {
                SPR_SetSprInfo(9, LVU1, &level);
                SPR_SetSprInfo(9, ball_w + S01_STR1, &type);
                SPR_NormSpr(&level, 255, 0, 82.0f, 307.0f);
                SPR_NormSpr(&type, 255, 0, 338.0f, 305.0f);
            }
            if (penalty_flag > 0) {
                SPR_SetSprInfo(9, PENA01, &pena);
                SPR_NormSpr(&pena, 255, 0, 96.0f, 297.0f);
            }
        } else {
            game_SprGrdAttr(attr, 104.0f);
            SPR_NormSpr(&sdist, 255, 0, 78.0f, 200.0f);
            game_SprDispDistNum(dist, 315.0f, 200.0f);

            SPR_NormSpr(&srest, 255, 0, 181.0f, 263.0f);
            game_SprDispDistNum(rest, 322.0f, 263.0f);
        }
    }
}

/*
================
game_TskSprCupIn

The words for the score, see game_cpi.c. While they come in, stat 1 runs both functions
================
*/
void game_TskSprCupIn(Tsk *tsk)
{
    GameInfo *game;

    game = tsk->ptr;
    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        if (game_CupInInit(game, tsk)) {
            tsk->stat = 1;
        } else {
            tsk->stat = 0xFFFF;
        }
        return;
    }

    switch (tsk->stat) {
    case 1:
        game_CupIn01(game, tsk);
        // fall through
    case 2:
        game_CupIn02(game, tsk);
        // fall through
    default:
        break;
    }
}

/*
================
game_TskSprGiveUp

"Give up" rises to the middle of the screen while it fades in, stands there until two seconds are over, and fades out. work[0]
and [1] are its place, [3] its alpha
================
*/
void game_TskSprGiveUp(Tsk *tsk)
{
    GameInfo *game;
    LocalSpr sp;
    int flag = 0;

    game = tsk->ptr;

    SPR_SetSprInfo(5, K09_GIV1, &sp);

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->work[0] = (640.0f - sp.w) / 2.0f;
        tsk->work[1] = 450.0f;
        tsk->work[3] = 0.0f;
        tsk->stat = 1;
    }

    switch (tsk->stat) {
    case 1:
        flag += game_SprChkSub(&tsk->work[1], (448.0f - sp.h) / 2.0f, 20.0f);
        flag += game_SprChkAdd(&tsk->work[3], 255.0f, 20.0f);
        if (flag == 2) {
            tsk->stat = 2;
        }
        break;
    case 2:
        if (tsk->timer > 60) {
            flag += game_SprChkSub(&tsk->work[3], 0.0f, 20.0f);
        }
        if (flag == 1) {
            tsk->stat = 0xFFFF;
        }
        break;
    default:
        break;
    }

    SPR_NormSpr(&sp, tsk->work[3], 0, tsk->work[0], tsk->work[1]);
}

/*
================
game_TskSprFace

The players of the round with face, name and number of strokes. stat 1: the boards slide in from the right. stat 2: the names
follow, and the faces fade in. stat 3, two seconds later: all fades out. work[4] is the place of what slides in, [0] that of the
names, [6] the faces' alpha, and [2] the alpha at the end
================
*/
void game_TskSprFace(Tsk *tsk)
{
    static int stroke[4];
    GameInfo *game;
    MagVec temp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;
    float x[8];
    float z[8];
    float xx;
    int alpha;
    int plyr_num;
    LocalSpr name;
    LocalSpr face;
    LocalSpr sp;
    int xof;
    int yof;

    game = tsk->ptr;
    plyr_num = game->player_num;

    if (tsk->stat == TSK_STAT_TERM || tsk->stat == TSK_STAT_EXIT) {
        TSK_DelSelf(tsk);
        return;
    } else if (tsk->stat == TSK_STAT_INIT) {
        tsk->work[2] = 1.5f;
        tsk->work[4] = 640.0f;

        for (i = 0; i < plyr_num; i++) {
            if (game->cur_plyr->no == game->plyr_ary[i].no) {
                stroke[i] = game->plyr_ary[i].pl_count;
            } else {
                stroke[i] = game->plyr_ary[i].pl_count - 1;
            }
        }

        tsk->stat = 1;
    }

    switch (tsk->stat) {
    case 1:
        xx = game_ita_intvl[plyr_num - 1];
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(5, P1, &sp);
            SPR_NormSpr(&sp, 255, 0, tsk->work[4] + i * xx, 332.0f);
        }
        j = 0;

        j += game_SprChkSub(&tsk->work[4], game_ita_xy[plyr_num - 1], 120.0f);

        j += game_SprChkSub(&tsk->work[2], 1.0f, 0.05f);

        if (j >= 2) {
            tsk->work[0] = 640.0f;
            tsk->work[4] = 700.0f;
            tsk->work[1] = -640.0f;
            tsk->work[5] = -700.0f;
            tsk->timer = -1;
            tsk->stat++;
        }
        break;
    case 2:
        z[0] = game_ita_intvl[plyr_num - 1];
        x[0] = game_ita_xy[plyr_num - 1];
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(5, P1, &sp);
            SPR_NormSpr(&sp, 255, 0, x[0] + i * z[0], 332.0f);
        }

        z[1] = game_chr_name_intvl[plyr_num - 1];
        x[1] = game_chr_name_xy[plyr_num - 1];
        z[2] = game_pl_intvl[plyr_num - 1];
        x[2] = game_pl_xy[plyr_num - 1];
        z[3] = game_dist_intvl[plyr_num - 1];
        z[4] = game_score_intvl[plyr_num - 1];
        if (tsk->work[4] != x[1]) {
            // two shadows that go in front of the names
            for (i = 0; i < plyr_num; i++) {
                SPR_SetSprInfo(1, game->plyr_ary[i].pd->no + _N01_ARA, &name);
                SPR_NormSpr(&name, 64, 0, tsk->work[4] + i * z[1], 316.0f);
                SPR_NormSpr(&name, 64, 0, tsk->work[4] + (i * z[1] + 40.0f), 316.0f);
            }
        }

        game_SprChkSub(&tsk->work[0], x[1], 120.0f);
        game_SprChkSub(&tsk->work[4], x[1], 120.0f);

        z[5] = game_chr_intvl[plyr_num - 1];
        x[5] = game_chr_xy[plyr_num - 1];
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(4, game->plyr_ary[i].pd->no, &face);
            SPR_NormSpr(&face, tsk->work[6], 0, x[5] + i * z[5], 341.0f);
        }
        if (game_SprChkAdd(&tsk->work[6], 255.0f, 30.0f)) {
            if (tsk->timer > 60) {
                tsk->work[2] = 255.0f;
                tsk->timer = -1;
                tsk->stat++;
            }
        }

        game_SprChkAdd(&tsk->work[5], x[1], 120.0f);
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(1, game->plyr_ary[i].pd->no + _N01_ARA, &name);
            SPR_NormSpr(&name, 255, 0, tsk->work[0] + i * z[1], 316.0f);
            if (stroke[i] > -1 && stroke[i] < 10) {
                // the digits stand in two rows of five
                xof = stroke[i] % 5;
                yof = stroke[i] / 5;
                SPR_SetSprInfo(5, DASUU, &sp);
                sp.w = 67.0f;
                sp.h = 55.0f;
                SPR_NormSprUVOfst(&sp, 255, 0, x[0] + i * z[0] + 85.0f, 340.0f, xof * sp.w, yof * sp.h);

                SPR_SetSprInfo(5, STROKE, &sp);
                SPR_NormSpr(&sp, 255, 0, x[0] + i * z[0] + 75.0f, 395.0f);
            }
        }
        break;
    case 3:
        alpha = tsk->work[2] / 2.0f;
        z[0] = game_ita_intvl[plyr_num - 1];
        x[0] = game_ita_xy[plyr_num - 1];
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(5, P1, &sp);
            SPR_NormSpr(&sp, alpha, 0, x[0] + i * z[0], 332.0f);
        }

        z[1] = game_chr_name_intvl[plyr_num - 1];
        x[1] = game_chr_name_xy[plyr_num - 1];
        z[2] = game_pl_intvl[plyr_num - 1];
        x[2] = game_pl_xy[plyr_num - 1];
        z[3] = game_dist_intvl[plyr_num - 1];
        z[4] = game_score_intvl[plyr_num - 1];
        z[5] = game_chr_intvl[plyr_num - 1];
        x[5] = game_chr_xy[plyr_num - 1];
        alpha = tsk->work[2];
        for (i = 0; i < plyr_num; i++) {
            SPR_SetSprInfo(4, game->plyr_ary[i].pd->no, &face);
            SPR_NormSpr(&face, alpha, 0, x[5] + i * z[5], 341.0f);

            SPR_SetSprInfo(1, game->plyr_ary[i].pd->no + _N01_ARA, &name);
            SPR_NormSpr(&name, alpha, 0, x[1] + i * z[1], 316.0f);
            if (stroke[i] > -1 && stroke[i] < 10) {
                xof = stroke[i] % 5;
                yof = stroke[i] / 5;
                SPR_SetSprInfo(5, DASUU, &sp);
                sp.w = 67.0f;
                sp.h = 55.0f;
                SPR_NormSprUVOfst(&sp, 255, 0, x[0] + i * z[0] + 85.0f, 340.0f, xof * sp.w, yof * sp.h);

                SPR_SetSprInfo(5, STROKE, &sp);
                SPR_NormSpr(&sp, 255, 0, x[0] + i * z[0] + 75.0f, 395.0f);
            }
        }

        if (tsk->work[2] > 0.0f) {
            tsk->work[2] -= 30.0f;
        } else {
            TSK_DelSelf(tsk);
        }
        break;
    }
}
