// game_lcl.c -- helpers of game.c: the players' order, the wind, where a ball can be played, the impact
//
// Bits of the pad's buttons: 0x10 triangle, 0x20 circle, 0x40 cross, 0x80 square, 0x1000 up, 0x2000 right, 0x4000 down,
// 0x8000 left. The shot is on circle.
// pd->PlayerST is 0 for the player, 1 for who plays along and 2 for a computer player. pd->Ope_Method is the pad, PRIM_ITEM_CON1 or
// _CON2, or PRIM_ITEM_COM for the computer.

// RULE-EXCEPTION: R25, the original called game_PlayShot without a prototype: game_ImpactGameRoutine passes the float as a
// double. functions.h has a prototype, so the function gets another name while the headers are read
#define game_PlayShot game_PlayShot_with_prototype
#include "common.h"
#undef game_PlayShot

// position and angles of the camera behind the score board, by course and hole
static MagVec scb_cam_tbl[][18][2] = {
    {
        {
            { 166.65f, 11.49f, -263.41f },
            { 1.45f, 70.77f, -2.21f }
        },
        {
            { -180.93f, 14.49f, -258.53f },
            { 2.01f, 149.72f, 2.25f }
        },
        {
            { -5.47f, 20.17f, -170.85f },
            { 5.53f, 14.25f, 0.32f }
        },
        {
            { -80.45f, 51.96f, -439.26f },
            { 14.48f, 47.12f, -32.94f }
        },
        {
            { 100.69f, 108.58f, -39.52f },
            { 34.48f, 177.82f, 2.33f }
        },
        {
            { -16.49f, 20.02f, -157.33f },
            { 9.61f, -161.03f, -0.1f }
        },
        {
            { 92.46f, 4.3f, -190.72f },
            { 0.39f, 156.33f, -0.18f }
        },
        {
            { -185.77f, 13.84f, -323.89f },
            { 14.1f, 152.7f, 2.27f }
        },
        {
            { 27.55f, 10.8f, -447.98f },
            { 6.26f, -165.74f, -9.14f }
        },
        {
            { 136.55f, 15.41f, -308.28f },
            { 16.93f, -25.23f, 2.0f }
        },
        {
            { 97.67f, 25.39f, -173.24f },
            { 4.03f, -113.53f, -6.3f }
        },
        {
            { 179.75f, 15.45f, -366.56f },
            { 22.58f, -15.65f, -2.11f }
        },
        {
            { 133.33f, 7.99f, -164.38f },
            { -3.19f, -148.57f, 21.04f }
        },
        {
            { -147.46f, 33.23f, -220.5f },
            { 20.59f, 82.93f, 5.05f }
        },
        {
            { 64.72f, 81.52f, 11.13f },
            { 12.17f, -126.12f, -2.1f }
        },
        {
            { -73.43f, 38.16f, -75.53f },
            { 26.85f, 159.5f, 23.84f }
        },
        {
            { 48.2f, 9.11f, -175.96f },
            { -36.38f, 150.23f, 0.98f }
        },
        {
            { -22.28f, 7.78f, -368.73f },
            { -11.1f, -60.1f, 0.86f }
        }
    },
    {
        {
            { 16.65f, 32.51f, -66.15f },
            { 0.14f, -179.29f, 0.94f }
        },
        {
            { 49.77f, 22.1f, -107.31f },
            { 0.73f, -117.91f, -0.66f }
        },
        {
            { 28.33f, 14.98f, -161.93f },
            { 4.65f, -167.35f, 12.81f }
        },
        {
            { -36.54f, 16.84f, -310.8f },
            { 3.07f, -1.79f, 0.4f }
        },
        {
            { 35.86f, 39.54f, -163.02f },
            { 59.51f, -101.79f, 8.7f }
        },
        {
            { -25.3f, 16.9f, -206.5f },
            { -13.66f, 173.49f, 3.36f }
        },
        {
            { -7.74f, 268.92f, -55.62f },
            { 84.47f, -174.33f, 5.16f }
        },
        {
            { 2.84f, 27.0f, -162.82f },
            { 3.02f, -176.75f, 1.97f }
        },
        {
            { 4.1f, 32.34f, -321.25f },
            { 6.64f, -2.26f, 0.35f }
        },
        {
            { -143.18f, 24.91f, -356.43f },
            { 0.09f, -4.13f, 0.48f }
        },
        {
            { 26.71f, 11.45f, -171.78f },
            { 13.57f, -13.87f, 4.29f }
        },
        {
            { 2.0f, 32.95f, -186.79f },
            { 9.81f, -12.05f, -1.16f }
        },
        {
            { -242.63f, 60.17f, -498.57f },
            { 16.26f, 39.73f, -2.09f }
        },
        {
            { -18.07f, 78.76f, -484.43f },
            { 23.31f, 5.03f, -1.36f }
        },
        {
            { 151.47f, 57.71f, 8.44f },
            { 12.94f, -125.72f, 0.43f }
        },
        {
            { 93.32f, 26.63f, -92.93f },
            { 19.83f, -130.79f, -2.09f }
        },
        {
            { -82.39f, 61.79f, -486.83f },
            { 32.68f, 47.89f, -0.64f }
        },
        {
            { -73.69f, 72.68f, -420.03f },
            { 25.46f, 37.15f, 6.58f }
        }
    },
    {
        {
            { 54.44f, 37.12f, -258.95f },
            { 11.47f, -156.52f, 2.0f }
        },
        {
            { -15.58f, 18.28f, -152.07f },
            { 26.64f, -172.82f, 26.36f }
        },
        {
            { -103.04f, 18.84f, -310.63f },
            { 33.43f, -151.74f, 4.36f }
        },
        {
            { -192.01f, 38.38f, -312.63f },
            { -3.79f, 122.02f, -0.32f }
        },
        {
            { -33.1f, 104.26f, -314.86f },
            { 34.54f, 11.37f, -26.79f }
        },
        {
            { -4.36f, 109.38f, -132.94f },
            { 81.54f, -93.71f, -96.45f }
        },
        {
            { 13.9f, 77.43f, -397.41f },
            { 27.44f, -179.04f, 7.98f }
        },
        {
            { -217.15f, 38.56f, -73.73f },
            { 14.93f, 106.13f, 11.08f }
        },
        {
            { 171.02f, 50.28f, -312.68f },
            { 14.98f, -85.77f, 6.68f }
        },
        {
            { 34.31f, 20.42f, -227.19f },
            { 17.29f, -114.5f, 19.16f }
        },
        {
            { -103.37f, 61.58f, -420.95f },
            { 14.85f, 13.06f, -26.92f }
        },
        {
            { 27.86f, 18.0f, -135.9f },
            { -0.17f, 156.15f, 39.59f }
        },
        {
            { 25.46f, 34.08f, -535.68f },
            { 11.62f, 7.84f, -0.2f }
        },
        {
            { -41.8f, 40.21f, -328.06f },
            { 14.16f, -67.23f, 17.33f }
        },
        {
            { -59.74f, 42.45f, -225.46f },
            { 28.54f, 52.9f, 2.17f }
        },
        {
            { 49.52f, 54.38f, -187.44f },
            { 18.44f, -39.54f, 2.19f }
        },
        {
            { 64.9f, 17.5f, -156.67f },
            { 4.57f, -95.16f, 0.0f }
        },
        {
            { -133.34f, 19.77f, -376.19f },
            { 15.97f, 32.95f, 1.9f }
        }
    }
};
static GameRadarInfo game_radar_tbl[3][18] = {
    {
        { 55.0f, 200.0f, 195.0f, 44.0f, 239, 231, 0, 0 },
        { 140.0f, 212.0f, 30.0f, 30.0f, 169, 232, 0, 0 },
        { 41.0f, 116.0f, 43.0f, 24.0f, 86, 128, -30, 25 },
        { 66.4f, 240.0f, 69.6f, 32.8f, 142, 256, 0, 0 },
        { 62.0f, 192.0f, 161.0f, 41.0f, 215, 217, 0, 0 },
        { 81.081f, 216.216f, 41.441f, 36.036f, 128, 249, 0, 0 },
        { 24.0f, 173.0f, 85.0f, 56.0f, 147, 194, 0, 0 },
        { 167.176f, 229.77f, 58.015f, 41.221f, 190, 256, 0, 0 },
        { 38.514f, 231.757f, 52.027f, 37.162f, 104, 256, -20, 10 },
        { 12.0f, 210.0f, 98.0f, 33.0f, 141, 222, -5, 0 },
        { 31.0f, 124.0f, 107.0f, 36.0f, 160, 174, -5, 10 },
        { 15.385f, 237.607f, 122.222f, 45.299f, 162, 256, -5, 0 },
        { 30.0f, 230.0f, 112.0f, 49.0f, 157, 253, -5, 0 },
        { 112.0f, 227.0f, 106.0f, 40.0f, 172, 245, 0, 0 },
        { 16.529f, 242.149f, 123.967f, 23.967f, 172, 256, 0, 0 },
        { 94.0f, 139.0f, 41.0f, 25.0f, 117, 169, 0, 0 },
        { 20.588f, 237.5f, 106.618f, 29.411f, 135, 256, -5, 0 },
        { 68.254f, 243.65f, 69.048f, 25.397f, 128, 254, -20, 10 }
    },
    {
        { 83.824f, 207.353f, 41.912f, 26.471f, 121, 256, 0, 0 },
        { 135.0f, 234.0f, 30.0f, 43.0f, 182, 256, 0, 0 },
        { 66.0f, 232.0f, 36.0f, 44.0f, 146, 256, 0, 0 },
        { 91.0f, 224.0f, 55.0f, 38.0f, 128, 243, 0, 0 },
        { 110.185f, 224.074f, 97.222f, 41.667f, 145, 256, 0, 0 },
        { 39.716f, 219.858f, 134.752f, 37.589f, 165, 256, -5, 0 },
        { 45.0f, 81.0f, 17.0f, 19.0f, 61, 97, 10, 30 },
        { 74.38f, 224.793f, 71.074f, 23.967f, 117, 256, -10, 0 },
        { 66.393f, 227.049f, 70.492f, 55.738f, 128, 254, -10, 0 },
        { 172.0f, 227.0f, 69.0f, 21.0f, 190, 242, 0, 0 },
        { 49.0f, 147.0f, 67.0f, 42.0f, 127, 176, -5, 0 },
        { 52.0f, 137.0f, 49.0f, 52.0f, 128, 155, 0, 20 },
        { 119.118f, 227.206f, 34.559f, 33.824f, 216, 256, 0, 0 },
        { 73.171f, 230.894f, 68.293f, 34.146f, 128, 253, -10, 0 },
        { 35.0f, 223.0f, 43.0f, 25.0f, 116, 241, 0, 0 },
        { 74.0f, 155.0f, 43.0f, 30.0f, 128, 169, 0, 10 },
        { 78.313f, 242.169f, 42.169f, 34.337f, 121, 256, 0, 0 },
        { 45.454f, 231.405f, 48.76f, 41.322f, 181, 256, 0, 0 }
    },
    {
        { 54.286f, 236.19f, 78.095f, 21.905f, 103, 256, -20, 0 },
        { 58.0f, 162.0f, 40.0f, 41.0f, 94, 176, 0, 20 },
        { 109.0f, 243.0f, 33.0f, 39.0f, 144, 256, 0, 0 },
        { 140.351f, 237.719f, 71.053f, 21.053f, 192, 256, 0, 0 },
        { 101.0f, 207.0f, 92.0f, 28.0f, 175, 226, 0, 20 },
        { 47.0f, 131.0f, 34.0f, 39.0f, 100, 146, 0, 20 },
        { 47.407f, 233.333f, 54.815f, 41.481f, 124, 256, 0, 0 },
        { 187.736f, 220.755f, 87.736f, 36.792f, 239, 256, 0, 0 },
        { 53.913f, 222.608f, 105.217f, 25.217f, 182, 256, 0, 0 },
        { 61.74f, 234.783f, 49.565f, 35.652f, 147, 256, 0, 0 },
        { 106.164f, 247.945f, 52.74f, 51.37f, 175, 256, 0, 0 },
        { 67.5f, 242.5f, 87.5f, 26.667f, 144, 256, 0, 10 },
        { 20.423f, 232.394f, 43.662f, 21.831f, 103, 256, 0, 0 },
        { 184.921f, 213.492f, 108.73f, 49.206f, 225, 256, 0, 0 },
        { 56.0f, 161.0f, 56.0f, 37.0f, 112, 190, -10, 20 },
        { 80.0f, 202.0f, 44.0f, 17.0f, 128, 220, 0, 0 },
        { 49.0f, 236.0f, 52.0f, 52.0f, 95, 256, -20, 20 },
        { 110.0f, 246.0f, 49.0f, 45.0f, 139, 256, 0, 0 }
    }
};

/*
================
game_InitWork

Gets the GameInfo ready for a round. The players come in the order of their Ope_Method.
BUG: the break behind the fourth player leaves only the inner loop, so a fifth would be written behind plyr_ary
================
*/
void game_InitWork(GameInfo *game)
{
    int opeMethod;
    int i;
    int j;
    int n;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Plyr *plyr;

    game->mrg_file_buf = MEM_Alloc(MAGSYS_MEMTYPE_MRGFILE, 0, 0x460000);
    game->stx_file_buf = MEM_Alloc(MAGSYS_MEMTYPE_STX_FILE, 0, 1044000);
    SPR_SetCmpBuf((char *) game->mrg_file_buf + 1856000);
    game->phase = GAME_PHASE_INIT;
    game->next_phase = -1;
    game->timer = 0;
    game->stat = 0;
    game->timer = 0;
    game->disp = 0;
    game->drw_init_stat = GAME_DRW_INIT_STAT_START;
    game->course = GLB_common->course;
    game->hole = 0;

    game->par_cnt = DAT_GetPar(game->course, game->hole);
    game->stx_idx = -1;
    game->pause = 0;
    SET_VECTOR(&game->morph_p, 0.0f, 10.0f, 0.0f);

    j = 0;
    for (opeMethod = 0; opeMethod < PRIM_ITEM_MAX; opeMethod++) {
        for (i = 0; i < GOLF_PLAYER_MAX; i++) {
            if (GLB_common->Player[i].PlayerST == 2) {
                continue;
            }
            if (GLB_common->Player[i].Ope_Method != opeMethod) {
                continue;
            }
            plyr = &game->plyr_ary[j];
            plyr->no = i;

            plyr->pd = &GLB_common->Player[i];

            plyr->pd->Status = PLYR_HOLE_EXIST;
            game->order[j] = j;
            plyr->is_cpu = plyr->pd->Ope_Method == PRIM_ITEM_COM;
            plyr_CpuGolferSet(plyr);
            plyr->driver_first = 1;
            plyr->hole = 0;
            plyr->pl_totalScore = 0;
            j++;
            if (j >= 4) {
                break;
            }
        }
    }
    game->player_num = j;
    game->leader = 0;
    game->dff_skip_attr = -1;
    game->dff_skip_attr = 0;

    game->club_adjust = 0;

    UTL_InitCaptureNo(0);
}

/*
================
game_PlayDemoEndCheck

Ends the demo when a button is pressed, any but L3 and R3
================
*/
void game_PlayDemoEndCheck(GameInfo *game)
{
    if (GLB_common->gameMode != GAMEV_PLAYDEMO) {
        return;
    }
    if (game->phase >= GAME_PHASE_PL_MOUNT && game->phase < GAME_PHASE_TERM) {
        if (game->drw_init_stat == GAME_DRW_INIT_STAT_END) {
            if (game->disp == 1) {
                if (IPT_GetAllPadBtn(1) & 0xF9FF) {
                    GSND_PlaySe(SS_INPUT);
                    game->next_phase = GAME_PHASE_TERM;
                }
            }
        }
    }
}

/*
================
game_GetBonus

How much harder the player's club and the kind of shot hit the ball, in percent
================
*/
float game_GetBonus(GameInfo *game)
{
    PlyrSwing *swing;
    int cb;
    int fb;

    swing = &game->cur_plyr->swing;
    cb = (int) CLUB_GetBonus(game->cur_plyr->pd->PlayerType, swing->club);
    fb = (int) PLYR_GetDistanceBonus(game->cur_plyr, game->cur_plyr->swing.shot_type);

    return cb + fb;
}

/*
================
game_GetRestartPos

Puts the ball where the player goes on after it has come to rest where it can't be played: from there back towards the
last shot until the ground is playable, then away from the target until the player can stand there, then up to five steps
more if that leads to the fairway. If that is further from the target than the last shot, the ball goes back there
================
*/
void game_GetRestartPos(GameInfo *game)
{
    MagVec restartPos;
    MagVec restartPos2;
    MagVec tempBuf;
    MagVec sub;
    float t0;
    float len;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int attr;
    int attr2;
    int count;
    float mul;
    Cls tmp_cls;

    attr = L_OB;

    mul = 0.0f;

    tmp_cls.tri = NULL;
    tmp_cls.layer = NULL;

    RwV3dSub(&sub, &game->cur_plyr->ball.shot_p, &game->cur_plyr->ball.stop_p);
    t0 = atan2f(sub.z, sub.x);

    restartPos = game->cur_plyr->ball.stop_p;
    mul = 0.0f;

    while (1) {
        restartPos.y = CLS_GetPlayerHeight(&tmp_cls, &restartPos, 0.0f);
        attr = tmp_cls.attr;

        if (!game_IsUnplayableGround(attr)) {
            break;
        }
        mul += 0.01;

        tempBuf.x = sub.x * mul;
        tempBuf.z = sub.z * mul;
        tempBuf.y = 0.0f;
        RwV3dAdd(&restartPos, &game->cur_plyr->ball.stop_p, &tempBuf);
        if (mul > 1000.0f) {
            printf("plyr_GetRestartPos NotFound\n");
            break;
        }
    }

    mul = 0.01f;

    RwV3dSub(&sub, &game->cur_plyr->ball.target, &restartPos);
    t0 = atan2f(sub.z, sub.x);
    tmp_cls.tri = NULL;
    tmp_cls.layer = NULL;

    count = 0;

    while (1) {
        restartPos.y = CLS_GetPlayerHeight(&tmp_cls, &restartPos, 0.0f);

        attr = tmp_cls.attr;
        if (!game_IsUnplayableGround(attr)) {
            if (game_CheckBallCanShotPos(game, &restartPos)) {
                break;
            }
        }

        if (UTL_GetDistanceXZ(&game->cur_plyr->ball.shot_p, &game->cur_plyr->ball.target)
                < UTL_GetDistanceXZ(&restartPos, &game->cur_plyr->ball.target)) {
            game->cur_plyr->ball.p = game->cur_plyr->ball.shot_p;
            return;
        }

        restartPos.x -= cosf(t0) * 2.0f;
        restartPos.z -= sinf(t0) * 2.0f;
    }

    restartPos2 = restartPos;
    count = 0;
    attr2 = attr;
    while (attr2 != L_FAIRWAY) {
        restartPos2.x -= cosf(t0) * 2.0f;
        restartPos2.z -= sinf(t0) * 2.0f;
        restartPos2.y = CLS_GetPlayerHeight(&tmp_cls, &restartPos2, 0.0f);
        attr2 = tmp_cls.attr;
        if (++count >= 5) {
            break;
        }
    }

    if (attr2 == L_FAIRWAY) {
        restartPos = restartPos2;
    }

    if (game_IsUnplayableGround(attr)) {
        game->cur_plyr->ball.p = game->cur_plyr->ball.shot_p;
    } else if (UTL_GetDistanceXZ(&game->cur_plyr->ball.shot_p, &game->cur_plyr->ball.target)
            < UTL_GetDistanceXZ(&restartPos, &game->cur_plyr->ball.target)) {
        game->cur_plyr->ball.p = game->cur_plyr->ball.shot_p;
    } else {
        game->cur_plyr->ball.p = restartPos;
    }
}

/*
================
game_HoleOutAll

Ends the hole for the computer players too, and enters the result of a match
================
*/
void game_HoleOutAll(GameInfo *game)
{
    Plyr *plyr;
    int i;

    plyr = game->cur_plyr;

    game_NpcAllPlayerHoleOut(game, plyr->pd->PlayerHole);

    if (GLB_common->gameMode == GAMEV_MATCH) {
        PLYR_MatchPointDataSet(plyr->pd->PlayerHole, &game->plyr_ary[0], &game->plyr_ary[1]);
    }

    for (i = 0; i < game->player_num; i++) {
        game->plyr_ary[i].pd->PlayerHole++;
    }
}

/*
================
game_BtnProc

The buttons while the player aims. Returns 1 when the swing begins. For a putt, a push of the right stick counts as the
button
================
*/
int game_BtnProc(GameInfo *game)
{
    Plyr *plyr;

    plyr = game->cur_plyr;

    if (plyr->spnt[plyr->spnt_slct].swing.club == CLUB_PUTTER && game->calg.alg_no != CALG_PAD_CONTROL) {
        if (abs(IPT_menu_pad->ax2) + abs(IPT_menu_pad->ay2) > 100) {
            IPT_menu_pad->btn_e |= 0x20;
            game->analog_putting = 1;
        }
    }
    if (IPT_menu_pad->btn_e & 0x20) {
        PLYR_NowFrameSet(plyr, 0.0f);

        plyr->swing = plyr->spnt[plyr->spnt_slct].swing;

        if (GSND_GetSoundFlag(0)) {
            GSND_StopSe(SS_CHANGE_DIRECT);
        }

        return 1;
    }

    if (IPT_menu_pad->btn_e & 0x40) {
        GSND_PlaySe(SS_POPUP_IN);

        if (GSND_GetSoundFlag(0)) {
            GSND_StopSe(SS_CHANGE_DIRECT);
        }
        return 0;
    }
    return 0;
}

/*
================
game_Select

Left and right choose one of the player's shot points. Returns 1 if that changes the swing.
flag is always 1. The other half would let the player turn
================
*/
int game_Select(GameInfo *game)
{
    Plyr *plyr;
    PlyrSwing *swing;
    int flag;

    plyr = game->cur_plyr;

    flag = 1;

    if (flag) {
        if (plyr->spnt_num >= 2) {
            if ((IPT_menu_pad->btn_e & 0x8000) || (IPT_menu_pad->btn_e & 0x2000)) {
                GSND_PlaySe(SS_CAMERA);
                if (IPT_menu_pad->btn_e & 0x8000) {
                    if (--plyr->spnt_slct < 0) {
                        plyr->spnt_slct = plyr->spnt_num - 1;
                    }
                } else {
                    if (++plyr->spnt_slct >= plyr->spnt_num) {
                        plyr->spnt_slct = 0;
                    }
                }
                plyr->swing = plyr->spnt[plyr->spnt_slct].swing;
                plyr->game_lv = game_GetPlyrGameLv(game);
                return 1;
            }
        }
    } else {
        swing = &plyr->spnt[plyr->spnt_slct].swing;
        if ((IPT_menu_pad->btn_r & 0x8000) || (IPT_menu_pad->btn_r & 0x2000)) {
            if (IPT_menu_pad->btn_r & 0x2000) {
                if (IPT_menu_pad->btn_e & 0x2000) {
                    swing->theta -= 0.2f;
                    swing->ry -= 0.2f;
                } else {
                    swing->theta -= 0.5f;
                    swing->ry -= 0.5f;
                }
            } else if (IPT_menu_pad->btn_r & 0x8000) {
                if (IPT_menu_pad->btn_e & 0x8000) {
                    swing->theta += 0.2f;
                    swing->ry += 0.2f;
                } else {
                    swing->theta += 0.5f;
                    swing->ry += 0.5f;
                }
            }
            PLYR_GetGroundTheta(plyr, swing, &plyr->ball.p);
            swing->ball = plyr->ball;
            game_ShtSimulate(plyr, swing, 2, plyr->spnt_slct);
            plyr->swing = plyr->spnt[plyr->spnt_slct].swing;
            return 1;
        }
    }
    return 0;
}

/*
================
game_AdrsViewSelect

Up and down choose one of three views while the player aims
================
*/
void game_AdrsViewSelect(GameInfo *game)
{
    if ((IPT_menu_pad->btn_e & 0x1000) || (IPT_menu_pad->btn_e & 0x4000)) {
        if (IPT_menu_pad->btn_e & 0x4000) {
            if (--game->adrsViewSlct < 0) {
                game->adrsViewSlct = GAME_ADRSVIEW_LONG;
            } else {
                GSND_PlaySe(SS_POPUP_IN);
            }
        } else {
            if (++game->adrsViewSlct >= GAME_ADRSVIEW_MAX) {
                game->adrsViewSlct = GAME_ADRSVIEW_SHTPOINT;
            } else {
                GSND_PlaySe(SS_POPUP_IN);
            }
        }
    }
}

/*
================
game_SetCurrentPlayer

Returns who plays next: whoever hasn't begun, in their order, then the one who is furthest from the cup or is still off
the green
================
*/
char game_SetCurrentPlayer(GameInfo *game)
{
    int i;
    int cur;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    cur = 0;
    if (game->player_num == 1) {
        return cur;
    }

    for (i = 0; i < game->player_num; i++) {
        if (game->plyr_ary[game->order[i]].pd->Status != PLYR_HOLE_OUT && game->plyr_ary[game->order[i]].pl_count == 0) {
            return game->order[i];
        }
    }

    while (game->plyr_ary[cur].pd->Status == PLYR_HOLE_OUT) {
        cur++;
    }

    for (i = cur + 1; i < game->player_num; i++) {
        if (game->plyr_ary[i].remain > game->plyr_ary[cur].remain
                || (game->plyr_ary[cur].ball.attr == L_GREEN && game->plyr_ary[i].ball.attr != L_GREEN)) {
            if (game->plyr_ary[i].pd->Status != PLYR_HOLE_OUT) {
                cur = i;
            }
        }
    }
    return cur;
}

/*
================
game_EverybodyHoleOut
================
*/
int game_EverybodyHoleOut(GameInfo *game)
{
    int i;
    int sum;

    sum = 0;
    for (i = 0; i < game->player_num; i++) {
        if (game->plyr_ary[i].pd->Status == PLYR_HOLE_OUT) {
            sum++;
        }
    }

    if (sum == game->player_num) {
        return 1;
    }

    return 0;
}

/*
================
game_JikkyoCupin

The commentary for a ball that goes in
================
*/
void game_JikkyoCupin(GameInfo *game)
{
    int kitei;
    int score;
    int sa;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    kitei = DAT_GetPar(game->course, game->cur_plyr->hole);
    score = game->cur_plyr->pl_count;
    GSND_JikkyoCupin(game->cur_plyr, kitei, score);
}

/*
================
game_JikkyoResult

The commentary for the leader board, about the player, or about who plays along if there is none. max_score has no effect,
because both loops end at the first one they find
================
*/
void game_JikkyoResult(GameInfo *game)
{
    int res;
    int player = -1;
    int i;
    int max_score;

    max_score = 9999;

    for (i = 0; i < game->player_num; i++) {
        if (game->plyr_ary[i].pd->PlayerST == 0 && game->plyr_ary[i].pl_totalScore < max_score) {
            player = i;
            max_score = game->plyr_ary[i].pl_totalScore;
            break;
        }
    }

    if (player == -1) {
        for (i = 0; i < game->player_num; i++) {
            if (game->plyr_ary[i].pd->PlayerST == 1 && game->plyr_ary[i].pl_totalScore < max_score) {
                player = i;
                max_score = game->plyr_ary[i].pl_totalScore;
                break;
            }
        }
    }

    if (player == -1) {
        printf("jikkyoResult ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        return;
    }

    res = game->par_cnt < game->plyr_ary[player].pd->Score[game->hole];

    GSND_JikkyoResult(&game->plyr_ary[player], game->hole, res, game_GetScoreSa(game));
}

/*
================
game_GetScoreSa

Returns the current player's distance in strokes to the leader, or to the second if he leads himself
================
*/
int game_GetScoreSa(GameInfo *game)
{
    int topplayer;
    int sa;

    topplayer = game_NpcGetRankingLine(0);
    if (topplayer == game->cur_plyr->no) {
        topplayer = game_NpcGetRankingLine(1);
    }
    sa = game_NpcGetCurScore(game->cur_plyr->no) - game_NpcGetCurScore(topplayer);

    return sa;
}

/*
================
game_WindMake

Sets the wind of a hole: its direction from the table, its strength at random, from the table's - 4 to + 2. level is
always 0
================
*/
void game_WindMake(GameInfo *game)
{
    static int AdjustDir[3] = { 3, 5, 9 };
    static int AdjustPow[3] = { 7, 8, 9 };
    int course;
    int hole;
    int level;
    float ang;
    float pow;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int rand_pow;
    int rand_dir;

    course = game->course;
    hole = game->hole;
    level = 0;

    switch (level) {
    case 0:
        rand_pow = 2 - RND_Generate(0) % AdjustPow[0];
        break;
    case 1:
        rand_pow = 4 - RND_Generate(0) % AdjustPow[1];
        break;
    case 2:
        rand_pow = 6 - RND_Generate(0) % AdjustPow[2];
        break;
    default:
        printf("Error in game_WindMake()!!\n");
    }
    rand_dir = 0;

    game->wind_pow = MAX(0, DAT_GetWindPow(course, hole) + rand_pow);
    game->wind_dir = (DAT_GetWindDir(course, hole) + rand_dir) & 7;

    switch (game->wind_dir) {
    case 0:
        ang = 90.0f;
        break;
    case 1:
        ang = 45.0f;
        break;
    case 2:
        ang = 0.0f;
        break;
    case 3:
        ang = 315.0f;
        break;
    case 4:
        ang = 270.0f;
        break;
    case 5:
        ang = 225.0f;
        break;
    case 6:
        ang = 180.0f;
        break;
    case 7:
        ang = 135.0f;
        break;
    default:
        printf("ball_CalcWindPower Error\n");
    }
    SET_VECTOR(&game->wind_vec, cosf(DEG2RAD(ang)), 0.0f, -sinf(DEG2RAD(ang)));
}

/*
================
game_GetDispClub

Returns the club that the screen shows
================
*/
int game_GetDispClub(GameInfo *game)
{
    int club;

    if (game->phase == GAME_PHASE_DRW_INIT && game->img_phase == GAME_IMAGESHOT_STOP) {
        club = game->cur_plyr->spnt[game->cur_plyr->spnt_slct].swing.club;
    } else {
        club = game->cur_plyr->swing.club;
    }
    if (club < 0 || club >= CLUB_MAX) {
        printf("Error in [game_GetDispClub]   club:%d  phase:%d\n", club, game->phase);
        club = CLUB_WOOD_1;
    }

    return club;
}

/*
================
game_DownSwingMotionSet

The player has chosen the strength of the swing: it turns round at frame shot_co
================
*/
void game_DownSwingMotionSet(Plyr *plyr, int shot_co)
{
    ANM_HideObject(plyr->pd->no + 8);

    ANM_TmctSetDecideTime(shot_co);

    plyr->swing.frame_trg = shot_co;
    if (plyr->swing.frame_trg < 1.0f) {
        plyr->swing.frame_trg = 1.0f;
    }
}

/*
================
game_SetFirstOrder

The order at the first tee: by Ope_Method, so the computer comes last
================
*/
void game_SetFirstOrder(GameInfo *game)
{
    int i;
    int j;

    for (i = 0; i < game->player_num; i++) {
        game->order[i] = i;
    }

    for (i = 0; i < game->player_num; i++) {
        for (j = i + 1; j < game->player_num; j++) {
            if (game->plyr_ary[game->order[i]].pd->Ope_Method > game->plyr_ary[game->order[j]].pd->Ope_Method) {
                UTL_SwapInt(&game->order[i], &game->order[j]);
            }
        }
    }
}

/*
================
game_SetOrderEveryHole

The order at the other tees: by the strokes for the hole before
================
*/
void game_SetOrderEveryHole(GameInfo *game)
{
    int i;
    int j;
    int curHole;

    curHole = game->hole;

    for (i = 0; i < game->player_num; i++) {
        for (j = i + 1; j < game->player_num; j++) {
            if (game->plyr_ary[game->order[i]].pd->Score[curHole - 1]
                    > game->plyr_ary[game->order[j]].pd->Score[curHole - 1]) {
                UTL_SwapInt(&game->order[i], &game->order[j]);
            }
        }
    }
}

/*
================
game_SetOrder
================
*/
void game_SetOrder(GameInfo *game)
{
    if (game->hole == 0) {
        game_SetFirstOrder(game);
    } else {
        game_SetOrderEveryHole(game);
    }
}

/*
================
game_IsNeededPlayOff
================
*/
BOOL game_IsNeededPlayOff(GameInfo *game)
{
    return FALSE;
}

/*
================
game_SetPlayOff

Goes to the last hole once more
================
*/
void game_SetPlayOff(GameInfo *game)
{
    printf(" GoToPlayOff!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    game->hole = 17;
    game->next_phase = GAME_PHASE_COURSE_DATA_INIT;
}

/*
================
game_GetPlyrGameLv

Returns the part of a badly timed impact that is forgiven (game_ImpactGameRoutine): more for a shorter shot, half in a
hazard
================
*/
float game_GetPlyrGameLv(GameInfo *game)
{
    float gameLv;
    float scoreLead;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float distRemain;

    distRemain = UTL_GetDistanceXZ(&game->cur_plyr->spnt[game->cur_plyr->spnt_slct].pos, &game->cur_plyr->ball.shot_p);

    if (distRemain < 3.0f) {
        gameLv = 0.85f;
    } else if (distRemain < 7.0f) {
        gameLv = 0.825f;
    } else if (distRemain < 30.0f) {
        gameLv = 0.8f;
    } else if (distRemain < 60.0f) {
        gameLv = 0.775f;
    } else if (distRemain < 120.0f) {
        gameLv = 0.75f;
    } else if (distRemain < 180.0f) {
        gameLv = 0.725f;
    } else if (distRemain < 220.0f) {
        gameLv = 0.7f;
    } else {
        gameLv = 0.675f;
    }

    if (game_IsHazzard(game->cur_plyr->ball.shot_attr)) {
        gameLv /= 2.0f;
    }

    return gameLv;
}

/*
================
game_SetNowPad

IPT_menu_pad becomes the pad of the player, or one without a button pressed for the computer
================
*/
void game_SetNowPad(Plyr *plyr)
{
    static Ipt cpuIpt;

    if (plyr->pd->Ope_Method == PRIM_ITEM_CON1) {
        IPT_menu_pad = &IPT_pad[0];
    } else if (plyr->pd->Ope_Method == PRIM_ITEM_CON2) {
        IPT_menu_pad = &IPT_pad[1];
    } else {
        memset(&cpuIpt, 0, sizeof(cpuIpt));
        IPT_menu_pad = &cpuIpt;
    }
}

/*
================
game_IsUnplayableGround

Ground from which the ball has to be moved
================
*/
BOOL game_IsUnplayableGround(int attr)
{
    if (attr == L_OB || attr == L_ETCOB
            || attr == L_PONDS || attr == L_PONDB
            || attr == L_WOOD || attr == L_WOOD3D
            || attr == L_WATER || attr == L_SEA
            || attr == L_FALL || attr == L_ROCK) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
game_IsUnplayable
================
*/
BOOL game_IsUnplayable(GameInfo *game)
{
    if (game_IsUnplayableGround(game->cur_plyr->ball.stop_attr)) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
game_CheckMatchPlayHoleEnd

Returns TRUE when a hole of a match is decided. A player who can't catch up any more gets one stroke more than the other
================
*/
BOOL game_CheckMatchPlayHoleEnd(GameInfo *game)
{
    if (game->plyr_ary[0].pd->Status == PLYR_HOLE_OUT && game->plyr_ary[1].pd->Status == PLYR_HOLE_OUT) {
        return TRUE;
    }

    if (game->plyr_ary[0].pd->Status == PLYR_HOLE_OUT && game->plyr_ary[0].pl_count <= game->plyr_ary[1].pl_count) {
        game->plyr_ary[1].pl_count = game->plyr_ary[0].pl_count + 1;
        PLYR_HoleOut(&game->plyr_ary[1]);
        return TRUE;
    }

    if (game->plyr_ary[1].pd->Status == PLYR_HOLE_OUT && game->plyr_ary[1].pl_count <= game->plyr_ary[0].pl_count) {
        game->plyr_ary[0].pl_count = game->plyr_ary[1].pl_count + 1;
        PLYR_HoleOut(&game->plyr_ary[0]);
        return TRUE;
    }
    return FALSE;
}

/*
================
game_InitBall

Puts a ball at pos, with the wind of the hole
================
*/
void game_InitBall(GameInfo *game, Ball *ball, MagVec *pos)
{
    MagVec wv;

    RwV3dScale(&wv, &game->wind_vec, game->wind_pow);
    BALL_InitOne(ball, 0, pos, &wv);
}

/*
================
game_IsAllPlayerCpu
================
*/
BOOL game_IsAllPlayerCpu(GameInfo *game)
{
    int loop;

    for (loop = 0; loop < game->player_num; loop++) {
        if (!game->plyr_ary[loop].is_cpu) {
            break;
        }
    }

    if (loop == game->player_num) {
        return TRUE;
    }

    return FALSE;
}

/*
================
game_FreeShot

For tests, with the debug pad: chooses the club, the direction and the kind of shot, and puts the ball back
================
*/
void game_FreeShot(GameInfo *game)
{
    Plyr *plyr;
    PlyrSpnt *spnt;
    PlyrSwing *swing;

    plyr = game->cur_plyr;
    spnt = &plyr->spnt[plyr->spnt_slct];
    swing = &spnt->swing;
    if (IPT_dbg_pad->btn_e & 0x1000) {
        if (--swing->club < 0) {
            swing->club = CLUB_PUTTER;
        }
    } else if (IPT_dbg_pad->btn_e & 0x4000) {
        if (++swing->club >= CLUB_MAX) {
            swing->club = CLUB_WOOD_1;
        }
    }
    if (IPT_dbg_pad->btn & 0x40) {
        if (IPT_dbg_pad->btn & 0x8000) {
            swing->ry -= 0.5f;
            swing->theta -= 0.5f;
        } else if (IPT_dbg_pad->btn & 0x2000) {
            swing->ry += 0.5f;
            swing->theta += 0.5f;
        }
    }
    if (IPT_dbg_pad->btn_e & 0x8000) {
        if (--spnt->type < 0) {
            spnt->type = BALL_LOW;
        }
    } else if (IPT_dbg_pad->btn_e & 0x2000) {
        if (++spnt->type >= BALL_TYPE_MAX) {
            spnt->type = BALL_STRAIGHT;
        }
    }
    swing->frame_best = swing->frame_max;
    swing->shot_situation = swing->club;
    plyr->swing = *swing;
    game_SetShotType(spnt);
    if (IPT_dbg_pad->btn_e & 0x40) {
        swing->ball.p = swing->ball.shot_p;
        plyr->ball.p = swing->ball.shot_p;
        swing->power = 1.0f;
        game_ShtSimulate(plyr, swing, 0, plyr->spnt_slct);
    }
}

/*
================
game_TeePegMove

The tee peg flies away after a tee shot, and turns until it lands
================
*/
void game_TeePegMove(GameInfo *game)
{
    MagVec pre_p;
    Cls tmp_cls;

    pre_p = game->tee_peg_drw_p;
    RwV3dAdd(&game->tee_peg_drw_p, &game->tee_peg_drw_p, &game->tee_peg_drw_v);
    tmp_cls.layer = NULL;
    tmp_cls.tri = NULL;
    if (CLS_HitCheck(&tmp_cls, &pre_p, &game->tee_peg_drw_p)) {
        game->tee_peg_drw_p = tmp_cls.APos;
        game->tee_peg_drw_r.x = 0.0f;
        SET_VECTOR(&game->tee_peg_drw_v, 0.0f, 0.0f, 0.0f);
    } else if (UTL_GetSizeVector(&game->tee_peg_drw_v) > 0.0f) {
        game->tee_peg_drw_v.y -= 9.8f / 30.0f / 30.0f;    // gravity, 30 frames a second
        RwV3dScale(&game->tee_peg_drw_v, &game->tee_peg_drw_v, 0.9f);
        game->tee_peg_drw_r.x += 23.0f;
        game->tee_peg_drw_r.z += 37.0f;
    }
}

/*
================
game_IsSeriousHazzard

Out of bounds, water, rock or a fall: a ball there is lost or has to be moved
================
*/
BOOL game_IsSeriousHazzard(int attr)
{
    if (attr == L_PONDS || attr == L_PONDB
            || attr == L_OB || attr == L_ETCOB
            || attr == L_SEA || attr == L_WATER
            || attr == L_ROCK || attr == L_FALL) {
        return TRUE;
    }
    return FALSE;
}

/*
================
game_IsHazzard

Ground that makes a shot harder
================
*/
BOOL game_IsHazzard(int attr)
{
    if (attr == L_FAIRWAYEDGE || attr == L_ROUGH || attr == L_BUNKER
            || attr == L_TREE || attr == L_ROAD || attr == L_WOOD || attr == L_WOOD3D
            || attr == L_DIPOT || attr == L_FOREST || attr == L_BRIDGE) {
        return TRUE;
    }
    return FALSE;
}

/*
================
game_CheckBallCanShotPos

Can a player stand beside a ball at ball_p? No, if the ground there is more than 1 m higher or lower, or a tree is in
between.
BUG: it looks 1.5 m from the ball towards the cup. vecBallToPlyr, which points to where the player stands, isn't used
================
*/
BOOL game_CheckBallCanShotPos(GameInfo *game, MagVec *ball_p)
{
    MagVec vecBallToCup;
    MagVec vecBallToPlyr;
    MagVec plyrStandPos;
    Plyr *plyr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float plyrY;
    float distYOfsPlyrToBall;
    Cls treeCheckCls;

    treeCheckCls.layer = NULL;
    treeCheckCls.tri = NULL;

    RwV3dSub(&vecBallToCup, &game->cup_p, ball_p);
    UTL_VectorRotateY(&vecBallToPlyr, &vecBallToCup, 90.0f);
    UTL_MoveVectorSclXZ(&plyrStandPos, &vecBallToCup, ball_p, 1.5f);
    plyrY = CLS_GetPlayerHeight(NULL, &plyrStandPos, 0.0f);
    distYOfsPlyrToBall = fabs(plyrY - ball_p->y);

    if (distYOfsPlyrToBall > 1.0f) {
        return FALSE;
    } else {
        if (CLS_CheckTree(&treeCheckCls, ball_p, &plyrStandPos)) {
            return FALSE;
        } else {
            return TRUE;
        }
    }
}

/*
================
game_IsBeforeWinning

Does the player win if this putt goes in? In a match that depends on the lead and on both players' strokes
for the hole, otherwise on the scores of all players at the last hole.
BUG: in a match the lead is always the first player's, also when the second one plays
================
*/
int game_IsBeforeWinning(GameInfo *game)
{
    int loop;
    int opp;
    int my_cnt;
    int opp_cnt;
    int upDownTotal;
    int s;
    int s2;
    int top;
    int tour;
    int i;
    int j;
    Plyr *plyr;

    if (game->cur_plyr->swing.club != CLUB_PUTTER) {
        return 0;
    }
    if (game->player_num == 1) {
        return 0;
    }
    if (GLB_common->gameMode == GAMEV_MATCH) {
        if (game->cur_plyr->swing.club == CLUB_PUTTER) {
            opp = game->cur_plyr->no == 0;
            upDownTotal = 0;
            for (loop = 0; loop <= game->hole; loop++) {
                upDownTotal += game->plyr_ary[0].pd->UpDown[loop];
            }
            s = upDownTotal - 16 + game->hole;    // his lead if he wins this hole, less the holes that are left
            if (s <= 0) {
                return 0;
            }
            my_cnt = game->cur_plyr->pl_count;
            opp_cnt = game->plyr_ary[opp].pl_count;
            if (game->plyr_ary[opp].pd->Status == PLYR_HOLE_OUT) {
                opp_cnt--;
            }
            if (my_cnt > opp_cnt) {
                return 0;
            }
            if (my_cnt == opp_cnt) {
                if (s >= 2) {
                    return 1;
                } else {
                    return 0;
                }
            }

            return 1;
        }
    } else if (GLB_common->gameMode == GAMEV_STO || GLB_common->gameMode == GAMEV_TOUR) {
        if (game->hole < 17) {
            return 0;
        }
        tour = game->cur_plyr->pd->NowPlay;

        top = 9999;
        for (i = 0, j = 0; i < 60; i++) {
            if (j >= 10) {
                break;
            }
            if (GLB_common->NpcPlayer[i].NowPlay == tour) {
                s = game_NpcGetCurScore(i + GOLF_PLAYER_MAX);
                if (s < top) {
                    top = s;
                }
                j++;
            }
        }

        for (i = 0; i < GOLF_PLAYER_MAX; i++) {
            if (j >= 10) {
                break;
            }
            if (GLB_common->Player[i].NowPlay == tour && GLB_common->Player[i].PlayerST == 2) {
                s = game_NpcGetCurScore(i);
                if (s < top) {
                    top = s;
                }
            }
        }
        s = game->cur_plyr->pl_totalScore + game->cur_plyr->pl_count - game->cur_plyr->par_count;
        if (s > top - 2) {
            return 0;
        }

        for (i = 0; i < game->player_num; i++) {
            if (game->plyr_ary[i].no != game->cur_plyr->no && game->plyr_ary[i].pd->PlayerST != 2) {
                plyr = &game->plyr_ary[i];
                s2 = plyr->pl_totalScore + plyr->pl_count - plyr->par_count;
                if (s > s2 - 2) {
                    return 0;
                }
            }
        }
        return 1;
    }
    return 0;
}

/*
================
game_ImpactGameRoutine

The second press of the button, at the impact. The player can press up to 5 frames before and after it; the computer does
it at frame_trg_impact, and a putt with the stick hits exactly. The further off, the further from its middle the ball is
hit. game_TskSprShotTiming gets the result in work[0], from 0 much too early to 4 much too late
================
*/
void game_ImpactGameRoutine(GameInfo *game)
{
    Plyr *plyr;
    float impactOfs;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float inputTimingOfs;
    int nowBallTime;
    int btn;
    Tsk *tsk;

    plyr = game->cur_plyr;

    if (game->impactButtonTriggerd == 0 && plyr->swing.frame >= plyr->swing.frame_impact - 5.0f) {
        TSK_FuncExit(game_TskSprShotTiming);

        if (plyr->swing.swing_image_alpha >= 150.0f && !TSK_GetNumByFunc(game_TskSprShotButton)) {
            game_TskSetSpr(game, game_TskSprShotButton);
        }
        btn = 0;
        if (game->analog_putting) {
            if (PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_impact)) {
                btn = 1;
            }
        }
        if ((IPT_menu_pad->btn_e & 0x20) && !game->cur_plyr->is_cpu && game->analog_putting == 0) {
            btn = 1;
        }

        if ((PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_trg_impact) && game->cur_plyr->is_cpu)
                || plyr->swing.frame >= plyr->swing.frame_impact + 5.0f) {
            btn = 1;
        }

        if (btn) {
            plyr->swing.frame_trg_impact = plyr->swing.frame;
            game->impactButtonTriggerd = 1;

            TSK_FuncExit(game_TskSprShotButton);

            tsk = game_TskSetSpr(game, game_TskSprShotTiming);

            if (PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_impact)) {
                plyr->swing.best_shot += 1;
                tsk->work[0] = game_GetInputTiming(game, plyr->swing.frame_impact, plyr->swing.frame,
                        plyr->swing.swing_frame_step, TRUE);
            } else {
                inputTimingOfs = game_GetInputOfs60Fr(game, 1);
                plyr->swing.impactPos.x = (plyr->swing.frame_impact - (plyr->swing.frame + inputTimingOfs)) / 2.0f
                        * (1.0 - plyr->game_lv);

                tsk->work[0] = game_GetInputTiming(game, plyr->swing.frame_impact, plyr->swing.frame,
                        plyr->swing.swing_frame_step, FALSE);
            }

            if (tsk->work[0] == 2.0f) {
                SND_PlaySoundParamDirect(2014, 127, 60);
                SND_PlaySoundParamDirect(2015, 127, 60);
            } else if (tsk->work[0] == 1.0f || tsk->work[0] == 3.0f) {
                GSND_PlaySeParam(SS_BAT1, 111, 60);
            } else {
                GSND_PlaySeParam(SS_INPUT, 96, 60);
            }

            game_PlayShot(plyr->swing.club, plyr->swing.power);
            GSND_PlayPlyrVoice(plyr, GSND_VOICE_TIMING_IMPACT);

            if (game->impactTriggered) {
                nowBallTime = plyr->ball.time;
                TRC_PlayBall(0, 0, &plyr->ball, &plyr->ball);
                game_ImpactDataInit(game);
                TRC_PlayBall(0, nowBallTime, &plyr->ball, &plyr->ball);
            }
            game_AvoidBallSamePos(game);
        }
    }
}

/*
================
game_ImpactDataInit

Works out the flight of the ball for the swing as it is now, and lets it start
================
*/
void game_ImpactDataInit(GameInfo *game)
{
    Plyr *plyr;

    plyr = game->cur_plyr;

    plyr->swing.ball = plyr->ball;
    game_ShtSimulate(plyr, &plyr->swing, 1, -2);
    game_ShtSetTurnTime(&plyr->swing.ball);
    plyr->swing.ball.p = plyr->swing.ball.shot_p;
    plyr->swing.ball.gy = plyr->swing.ball.p.y;
    SET_VECTOR(&plyr->swing.ball.velocity, 0.0f, 0.0f, 0.0f);
    plyr->swing.ball.same_spd_k = 1.0f;
    game->trc_src = plyr->swing.ball;
    plyr->ball = plyr->swing.ball;
    BALL_InitShot(&plyr->ball, &plyr->swing.ipc);
}

/*
================
game_SetRadarSize

Copies the sizes and places of the hole's map from the table
================
*/
void game_SetRadarSize(GameInfo *game)
{
    GameRadarInfo *tbl;

    tbl = &game_radar_tbl[game->course][game->hole];
    game->radar_base_w = tbl->w;
    game->radar_base_h = tbl->h;
    game->radar_tee_x = tbl->tee_x;
    game->radar_tee_y = tbl->tee_y;
    game->radar_cup_x = tbl->cup_x;
    game->radar_cup_y = tbl->cup_y;
    game->radar_ofst_x = tbl->ofx;
    game->radar_ofst_y = tbl->ofy;
    game->hole_disp_side = game->radar_cup_x < game->radar_base_w / 2.0f;
}

/*
================
game_ChkAroundAttr

Notes the kinds of ground 1 m from the ball, on four sides
================
*/
void game_ChkAroundAttr(GameInfo *game)
{
    MagVec p;
    MagVec pp;

    pp = game->cur_plyr->ball.p;
    SET_VECTOR(&p, pp.x + 1.0f, pp.y, pp.z);
    game->around_attr[0] = CLS_GetPointAttrXZ(NULL, &p);
    SET_VECTOR(&p, pp.x - 1.0f, pp.y, pp.z);
    game->around_attr[1] = CLS_GetPointAttrXZ(NULL, &p);
    SET_VECTOR(&p, pp.x, pp.y, pp.z + 1.0f);
    game->around_attr[2] = CLS_GetPointAttrXZ(NULL, &p);
    SET_VECTOR(&p, pp.x, pp.y, pp.z - 1.0f);
    game->around_attr[3] = CLS_GetPointAttrXZ(NULL, &p);
}

/*
================
game_ChkGroundFairwayGreen

Is there fairway or green around the ball?
================
*/
int game_ChkGroundFairwayGreen(GameInfo *game)
{
    int *attr;

    attr = game->around_attr;
    if (attr[0] != L_FAIRWAY && attr[0] != L_GREEN
            && attr[1] != L_FAIRWAY && attr[1] != L_GREEN
            && attr[2] != L_FAIRWAY && attr[2] != L_GREEN
            && attr[3] != L_FAIRWAY && attr[3] != L_GREEN) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
game_SetScoreBoardCam
================
*/
void game_SetScoreBoardCam(GameInfo *game)
{
    game->cam.p = scb_cam_tbl[game->course][game->hole][0];
    game->cam.r = scb_cam_tbl[game->course][game->hole][1];
    UTL_SetDefaultFocus(&game->cam);
    game->calg.func = NULL;
}

enum { TEST_NUM = 5 };

/*
================
game_IsShotEnable

Can a player hit a ball at bp? On the green always, in a serious hazard never. Elsewhere he must be able to
stand and swing in all five directions up to 60 degrees from the cup's
================
*/
int game_IsShotEnable(GameInfo *game, MagVec *bp)
{
    Plyr *plyr;
    PlyrSwing tmp_swing;
    Cls tmp_cls;
    float d;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float base_r;
    float of_r[] = { -60.0f, -30.0f, 60.0f, 30.0f, 0.0f };
    int i;
    MagVec v;
    MagVec v2;
    MagVec pp;
    MagVec p_norm;
    MagVec p_head;
    MagVec p_nee;
    MagVec b_norm;
    MagVec bp_s;
    MagVec bp_e;

    CLS_GetPlayerHeight(&tmp_cls, bp, 5.0f);
    if (tmp_cls.attr == L_GREEN) {
        return 1;
    }
    if (game_IsSeriousHazzard(tmp_cls.attr)) {
        return 0;
    }
    b_norm = tmp_cls.Normal;
    plyr = game->cur_plyr;
    tmp_swing.club = CLUB_WOOD_1;
    tmp_swing.motion_type = 2;
    RwV3dSub(&v, &game->cup_p, bp);
    base_r = RAD2DEG(atan2f(-v.x, -v.z));
    for (i = 0; i < TEST_NUM; i++) {
        tmp_swing.ry = tmp_swing.theta = base_r + of_r[i];
        PLYR_GetGroundTheta(plyr, &tmp_swing, bp);
        pp = tmp_swing.plyr_pos;
        tmp_cls.tri = NULL;
        tmp_cls.layer = NULL;
        CLS_GetPlayerHeight(&tmp_cls, &pp, 5.0f);
        p_norm = tmp_cls.Normal;
        UTL_ResizeVector(&v, &p_norm, 2.0f);
        RwV3dAdd(&p_head, &pp, &v);
        SET_VECTOR(&p_nee, pp.x, pp.y + 0.3f, pp.z);
        SET_VECTOR(&v, 0.0f, 0.5f, -1.0f);
        UTL_VectorRotateY(&v, &v, tmp_swing.theta);
        RwV3dCrossProduct(&v2, &b_norm, &v);
        RwV3dCrossProduct(&v, &v2, &b_norm);    // along the ground in the direction of the shot
        UTL_ResizeVector(&v, &v, 1.0f);
        bp_s = *bp;
        RwV3dAdd(&bp_e, bp, &v);
        bp_s.y += 0.3f;
        bp_e.y += 0.3f;
        if (fabsf(bp->y - pp.y) > 2.0f) {
            printf("Ｙ差\n");    // difference in y
            return 0;
        } else if (p_norm.y < 0.7f) {
            printf("斜度がきつくて立てない\n");    // too steep to stand
            return 0;
        } else if (RwV3dDotProduct(&b_norm, &p_norm) < 0.85f) {
            printf("ボールの斜面とプレイヤーの斜面が違いすぎる\n");    // the ball's slope and the player's differ too much
            return 0;
        } else if (CLS_HitCheck(NULL, bp, &p_nee)) {
            printf("ボールから膝\n");    // ball to knee
            return 0;
        } else if (CLS_HitCheck(NULL, &p_head, &p_nee)) {
            printf("頭から膝\n");    // head to knee
            return 0;
        } else if (CLS_HitCheck(NULL, &bp_s, &bp_e)) {
            printf("ボール射出方向\n");    // the direction the ball leaves in
            return 0;
        }
    }
    return 1;
}

/*
================
game_NoPenaUnPlayableMove

Moves a ball that can't be played, without a penalty: to the best place within 5 m, or else towards the tee until it can
be played. The same kind of ground is best, then a small difference in height and a short way
================
*/
void game_NoPenaUnPlayableMove(GameInfo *game)
{
    Plyr *plyr;
    Ball *ball;
    MagVec bp;
    MagVec v;
    MagVec v2;
    MagVec best_pos;
    int score;
    int hi_score;
    Cls tmp_cls;
    int i;
    int j;

    plyr = game->cur_plyr;
    ball = &plyr->ball;
    bp = ball->p;
    if (game_IsShotEnable(game, &bp)) {
        return;
    }
    if (game_IsSeriousHazzard(ball->attr)) {
        ball->attr = L_FAIRWAY;
    }
    tmp_cls.tri = NULL;
    tmp_cls.layer = NULL;
    printf("--- no pena ball move(5m) ---\n");

    hi_score = -1;
    for (j = 1; j < 11; j++) {
        SET_VECTOR(&v, 0.0f, 0.0f, j * 0.5f);
        for (i = 0; i < 12; i++) {
            UTL_VectorRotateY(&v2, &v, i * 30);
            RwV3dAdd(&v2, &v2, &bp);
            v2.y = CLS_GetPlayerHeight(&tmp_cls, &v2, 5.0f);
            if (game_IsShotEnable(game, &v2)) {
                score = 0;
                if (tmp_cls.attr == ball->attr) {
                    score += 50;
                }
                score = (int) (score + MAX(0.0f, 30.0f - fabsf(bp.y - v2.y) * 10.0f));
                score += MAX(0, 10 - j);
                if (score > hi_score) {
                    hi_score = score;
                    best_pos = v2;
                }
            }
        }
    }
    if (hi_score >= 0) {
        ball->p = best_pos;
        return;
    }

    printf("--- no pena ball move(tee) ---\n");

    RwV3dSub(&v, &game->tee_p, &bp);
    j = (int) UTL_GetSizeVectorXZ(&v);
    UTL_NormalVector(&v, &v);
    for (i = 0; i < j; i++) {
        RwV3dAdd(&bp, &bp, &v);
        bp.y = CLS_GetPlayerHeight(&tmp_cls, &bp, 5.0f);
        if (game_IsShotEnable(game, &bp)) {
            ball->p = bp;
            ball->gy = ball->p.y;
            ball->gy_nml = tmp_cls.Normal;
            return;
        }
    }

    ball->p = game->tee_p;
}

/*
================
game_GiveUpCheck

A player has to give up the hole after five strokes over par
================
*/
BOOL game_GiveUpCheck(GameInfo *game)
{
    int max;

    max = game->par_cnt + 5;

    if (game->cur_plyr->pl_count >= max) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
game_GetInputTiming

How well the button was pressed: 2 exactly at frame dst, 1 and 0 too early, 3 and 4 too late, 0 and 4 by more than two
frames
================
*/
int game_GetInputTiming(GameInfo *game, float dst, float input, float frm_step, BOOL bestShot)
{
    float timing;
    int ret;
    Plyr *plyr;

    plyr = game->cur_plyr;

    timing = (dst - input) / frm_step;

    if (bestShot) {
        ret = 2;
    } else if (timing < -2.0f) {
        ret = 4;
    } else if (timing < 0.0f) {
        ret = 3;
    } else if (timing > 2.0f) {
        ret = 0;
    } else {
        ret = 1;
    }

    return ret;
}

/*
================
game_GetInputOfs60Fr

The game reads the pad twice in each of its frames. Returns what to add to the frame number for the reading in which the
button was pressed, in halves: type 0 is the best strength, 1 the impact
================
*/
float game_GetInputOfs60Fr(GameInfo *game, int type)
{
    Plyr *plyr;
    float inputTimingOfs = 0.0f;
    float bestTiming;

    plyr = game->cur_plyr;
    if (type == 0) {
        bestTiming = plyr->swing.frame_best;
    } else {
        bestTiming = plyr->swing.frame_impact;
    }

    if (plyr->swing.frame <= bestTiming) {
        if (plyr->pd->Ope_Method == PRIM_ITEM_CON1) {
            if (IPT_pad_buf[0][1].btn_e & 0x20) {
                inputTimingOfs = -0.5f;
            } else {
                inputTimingOfs = 0.0f;
            }
        } else if (plyr->pd->Ope_Method == PRIM_ITEM_CON2) {
            if (IPT_pad_buf[1][1].btn_e & 0x20) {
                inputTimingOfs = -0.5f;
            } else {
                inputTimingOfs = 0.0f;
            }
        } else {
            inputTimingOfs = 0.0f;
        }

        if (type == 0) {
            inputTimingOfs += 1.0;
        }
    } else {
        if (plyr->pd->Ope_Method == PRIM_ITEM_CON1) {
            if (IPT_pad_buf[0][1].btn_e & 0x20) {
                inputTimingOfs = -1.0f;
            } else {
                inputTimingOfs = -0.5f;
            }
        } else if (plyr->pd->Ope_Method == PRIM_ITEM_CON2) {
            if (IPT_pad_buf[1][1].btn_e & 0x20) {
                inputTimingOfs = -1.0f;
            } else {
                inputTimingOfs = -0.5f;
            }
        } else {
            inputTimingOfs = 0.0f;
        }
    }

    return inputTimingOfs;
}

/*
================
game_AvoidBallSamePos

If the ball of this shot is going to stop within 0.2 m of another one, the other one is moved aside. Not on the green, in
the cup or in a serious hazard
================
*/
void game_AvoidBallSamePos(GameInfo *game)
{
    int loop;
    float dist;
    MagVec newBallPos;
    Cls tmpCls;

    for (loop = 0; loop < game->player_num; loop++) {
        if (game->cur_plyr->no == game->plyr_ary[loop].no) {
            continue;
        }
        if (game->cur_plyr->swing.ball.stop_attr == L_GREEN
                || game->cur_plyr->swing.ball.stop_attr == L_CUP
                || game_IsSeriousHazzard(game->cur_plyr->swing.ball.stop_attr)
                || game->plyr_ary[loop].ball.stop_attr == L_GREEN
                || game->plyr_ary[loop].ball.stop_attr == L_CUP
                || game_IsSeriousHazzard(game->plyr_ary[loop].ball.stop_attr)) {
            continue;
        }
        dist = UTL_GetDistanceXZ(&game->cur_plyr->swing.ball.stop_p, &game->plyr_ary[loop].ball.p);

        if (dist < 0.2f) {
            newBallPos = game->plyr_ary[loop].ball.p;
            newBallPos.x += 0.2f;
            newBallPos.z -= 0.2f;
            newBallPos.y = CLS_GetPlayerHeight(&tmpCls, &newBallPos, 1.0f);

            if (newBallPos.y == -10.0f) {
                newBallPos.y = CLS_GetPlayerHeight(&tmpCls, &newBallPos, 0.0f);
            }

            if (tmpCls.attr == game->plyr_ary[loop].ball.stop_attr) {
                game->plyr_ary[loop].drwBall.p = game->plyr_ary[loop].ball.p = newBallPos;
            }
        }
    }
}
