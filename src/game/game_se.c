// game_se.c -- the sounds of a shot: the club, the ball in the air, where it comes down, and the hole
//
// Every camera has a function that plays the sounds of the flight, game_PlaySeCAM_..., named after it (GAME_CAM_...). It
// gets the distance from the camera to the ball and the address of a counter that is 0 when the camera starts.
// calg.sys_timer counts the camera's frames.
//
// BUG: dist is in metres, but the functions compare it with thousands: dist < 10000 always holds, dist > 60000 never.
// BUG: six of them test and move the pointer cTrig in place of the counter. It is never NULL, so these sounds are never
// played.

#include "common.h"

static CameraSeFunc cameraSeFunc[66] = {
    { GAME_CAM_ADR, game_PlaySeCAM_ADR },
    { GAME_CAM_BACK_SWING, game_PlaySeCAM_BACK_SWING },
    { GAME_CAM_DOWN_SWING, game_PlaySeCAM_DOWN_SWING },
    { GAME_CAM_I_FAWAY_0, game_PlaySeCAM_I_FAWAY_0 },
    { GAME_CAM_I_FAWAY_1, game_PlaySeCAM_I_FAWAY_1 },
    { GAME_CAM_I_RF_0, game_PlaySeCAM_I_RF_0 },
    { GAME_CAM_I_RF_1, game_PlaySeCAM_I_RF_1 },
    { GAME_CAM_I_RF_2, game_PlaySeCAM_I_RF_2 },
    { GAME_CAM_I_RF_3, game_PlaySeCAM_I_RF_3 },
    { GAME_CAM_I_BK_0, game_PlaySeCAM_I_BK_0 },
    { GAME_CAM_I_BK_1, game_PlaySeCAM_I_BK_1 },
    { GAME_CAM_I_BK_2, game_PlaySeCAM_I_BK_2 },
    { GAME_CAM_I_WATER_0, game_PlaySeCAM_I_WATER_0 },
    { GAME_CAM_I_WATER_1, game_PlaySeCAM_I_WATER_1 },
    { GAME_CAM_I_FO_0, game_PlaySeCAM_I_FO_0 },
    { GAME_CAM_I_FO_1, game_PlaySeCAM_I_FO_1 },
    { GAME_CAM_I_PAT_0, game_PlaySeCAM_I_PAT_0 },
    { GAME_CAM_F_I_DRAW_0, game_PlaySeCAM_F_I_DRAW_0 },
    { GAME_CAM_F_I_DRAW_1, game_PlaySeCAM_F_I_DRAW_1 },
    { GAME_CAM_F_I_DRAW_2, game_PlaySeCAM_F_I_DRAW_2 },
    { GAME_CAM_F_I_FADE_0, game_PlaySeCAM_F_I_FADE_0 },
    { GAME_CAM_F_I_FADE_1, game_PlaySeCAM_F_I_FADE_1 },
    { GAME_CAM_F_I_FADE_2, game_PlaySeCAM_F_I_FADE_2 },
    { GAME_CAM_F_I_STRA_0, game_PlaySeCAM_F_I_STRA_0 },
    { GAME_CAM_F_I_STRA_1, game_PlaySeCAM_F_I_STRA_1 },
    { GAME_CAM_F_I_STRA_2, game_PlaySeCAM_F_I_STRA_2 },
    { GAME_CAM_F_W_DRAW_0, game_PlaySeCAM_F_W_DRAW_0 },
    { GAME_CAM_F_W_DRAW_1, game_PlaySeCAM_F_W_DRAW_1 },
    { GAME_CAM_F_W_DRAW_2, game_PlaySeCAM_F_W_DRAW_2 },
    { GAME_CAM_F_W_DRAW_3, game_PlaySeCAM_F_W_DRAW_3 },
    { GAME_CAM_F_W_DRAW_4, game_PlaySeCAM_F_W_DRAW_4 },
    { GAME_CAM_F_W_FADE_0, game_PlaySeCAM_F_W_FADE_0 },
    { GAME_CAM_F_W_FADE_1, game_PlaySeCAM_F_W_FADE_1 },
    { GAME_CAM_F_W_FADE_2, game_PlaySeCAM_F_W_FADE_2 },
    { GAME_CAM_F_W_FADE_3, game_PlaySeCAM_F_W_FADE_3 },
    { GAME_CAM_F_W_FADE_4, game_PlaySeCAM_F_W_FADE_4 },
    { GAME_CAM_F_W_STRA_0, game_PlaySeCAM_F_W_STRA_0 },
    { GAME_CAM_F_W_STRA_1, game_PlaySeCAM_F_W_STRA_1 },
    { GAME_CAM_F_W_STRA_2, game_PlaySeCAM_F_W_STRA_2 },
    { GAME_CAM_F_W_STRA_3, game_PlaySeCAM_F_W_STRA_3 },
    { GAME_CAM_F_W_STRA_4, game_PlaySeCAM_F_W_STRA_4 },
    { GAME_CAM_LAND_0, game_PlaySeCAM_LAND_0 },
    { GAME_CAM_L_FAWAY_0, game_PlaySeCAM_L_FAWAY_0 },
    { GAME_CAM_L_FAWAY_1, game_PlaySeCAM_L_FAWAY_1 },
    { GAME_CAM_L_BK_0, game_PlaySeCAM_L_BK_0 },
    { GAME_CAM_L_WOOD_0, game_PlaySeCAM_L_WOOD_0 },
    { GAME_CAM_L_WOOD_1, game_PlaySeCAM_L_WOOD_1 },
    { GAME_CAM_L_GREEN_0, game_PlaySeCAM_L_GREEN_0 },
    { GAME_CAM_L_RF_0, game_PlaySeCAM_L_RF_0 },
    { GAME_CAM_L_RF_1, game_PlaySeCAM_L_RF_1 },
    { GAME_CAM_L_RF_2, game_PlaySeCAM_L_RF_2 },
    { GAME_CAM_L_WATER_0, game_PlaySeCAM_L_WATER_0 },
    { GAME_CAM_L_WATER_1, game_PlaySeCAM_L_WATER_1 },
    { GAME_CAM_L_WATER_2, game_PlaySeCAM_L_WATER_2 },
    { GAME_CAM_L_PAT_0, game_PlaySeCAM_L_PAT_0 },
    { GAME_CAM_L_PAT_1, game_PlaySeCAM_L_PAT_1 },
    { GAME_CAM_BALL_STOP, game_PlaySeCAM_BALL_STOP },
    { GAME_CAM_F_SMPLE_0, game_PlaySeCAM_F_SMPLE_0 },
    { GAME_CAM_F_BALL_SIGHT, game_PlaySeCAM_F_BALL_SIGHT },
    { GAME_CAM_FLY_NORMAL, game_PlaySeCAM_FLY_NORMAL },
    { GAME_CAM_LAND_NORMAL, game_PlaySeCAM_LAND_NORMAL },
    { 65, NULL }
};
static int gsnd_FlgBackSpin;    // a backspin was seen; nothing comes of it
static int gsnd_FlgBallKoro;    // the sound of the rolling ball is still to come

/*
================
game_PlaySe
================
*/
void game_PlaySe(int index)
{
    printf("GAMESE>SENUM[%d]\n", index);
    GSND_PlaySeParam(index, 50, 60);
}

/*
================
game_PlaySeCAM_ADR
================
*/
void game_PlaySeCAM_ADR(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_BACK_SWING
================
*/
void game_PlaySeCAM_BACK_SWING(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_DOWN_SWING
================
*/
void game_PlaySeCAM_DOWN_SWING(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_FAWAY_0
================
*/
void game_PlaySeCAM_I_FAWAY_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_FAWAY_1
================
*/
void game_PlaySeCAM_I_FAWAY_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYGO;
        break;
    }
    if (dist > 60000 && *cTrig == 0) {
        index1 = SS_FLYFAR;
        (*cTrig)++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_RF_0
================
*/
void game_PlaySeCAM_I_RF_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_RF_1
================
*/
void game_PlaySeCAM_I_RF_1(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_RF_2
================
*/
void game_PlaySeCAM_I_RF_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYFAR;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_RF_3
================
*/
void game_PlaySeCAM_I_RF_3(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SWING_L;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_BK_0
================
*/
void game_PlaySeCAM_I_BK_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_BK_1
================
*/
void game_PlaySeCAM_I_BK_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYGO;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_BK_2
================
*/
void game_PlaySeCAM_I_BK_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYFAR;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_WATER_0
================
*/
void game_PlaySeCAM_I_WATER_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_WATER_1
================
*/
void game_PlaySeCAM_I_WATER_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYGO;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_FO_0
================
*/
void game_PlaySeCAM_I_FO_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_I_FO_1
================
*/
void game_PlaySeCAM_I_FO_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPINNEARH;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_I_PAT_0
================
*/
void game_PlaySeCAM_I_PAT_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_F_I_DRAW_0
================
*/
void game_PlaySeCAM_F_I_DRAW_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    if (dist < 10000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_FLYCOME;
        cTrig++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_DRAW_1
================
*/
void game_PlaySeCAM_F_I_DRAW_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPINNEARH;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_DRAW_2
================
*/
void game_PlaySeCAM_F_I_DRAW_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYNEAR;
        break;
    case 30:
        index1 = SS_FLYNEAR;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_FADE_0
================
*/
void game_PlaySeCAM_F_I_FADE_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    if (dist < 20000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_FLYCOME;
        cTrig++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_FADE_1
================
*/
void game_PlaySeCAM_F_I_FADE_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYGO;
        break;
    }
    if (dist < 20000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_SPINNEARL;
        cTrig++;
    }
    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_FADE_2
================
*/
void game_PlaySeCAM_F_I_FADE_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_STRA_0
================
*/
void game_PlaySeCAM_F_I_STRA_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_F_I_STRA_1
================
*/
void game_PlaySeCAM_F_I_STRA_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYCOME;
        break;
    }
    if (dist < 10000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_FLYGO;
        cTrig++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_I_STRA_2
================
*/
void game_PlaySeCAM_F_I_STRA_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_DRAW_0
================
*/
void game_PlaySeCAM_F_W_DRAW_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPINNEARH;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_DRAW_1
================
*/
void game_PlaySeCAM_F_W_DRAW_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYCOME;
        break;
    }
    if (dist < 10000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_FLYGO;
        cTrig++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_DRAW_2
================
*/
void game_PlaySeCAM_F_W_DRAW_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 0:
        index1 = SS_FLYGO;
        break;
    case 1:
        index1 = SS_SPIN;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_DRAW_3
================
*/
void game_PlaySeCAM_F_W_DRAW_3(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_DRAW_4
================
*/
void game_PlaySeCAM_F_W_DRAW_4(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_F_W_FADE_0
================
*/
void game_PlaySeCAM_F_W_FADE_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPIN;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_FADE_1
================
*/
void game_PlaySeCAM_F_W_FADE_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPINNEARH;
        break;
    }
    if (dist < 10000 && !cTrig) {    // BUG: the pointer, see the top of the file
        index1 = SS_FLYGO;
        cTrig++;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_FADE_2
================
*/
void game_PlaySeCAM_F_W_FADE_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_FADE_3
================
*/
void game_PlaySeCAM_F_W_FADE_3(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_F_W_FADE_4
================
*/
void game_PlaySeCAM_F_W_FADE_4(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_F_W_STRA_0
================
*/
void game_PlaySeCAM_F_W_STRA_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYCOME;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_STRA_1
================
*/
void game_PlaySeCAM_F_W_STRA_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPINNEARH;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_STRA_2
================
*/
void game_PlaySeCAM_F_W_STRA_2(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 0:
        index1 = SS_SPINNEARL;    // BUG: no break, so this sound is never played
    case 1:
        index1 = SS_FLYCOME;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_STRA_3
================
*/
void game_PlaySeCAM_F_W_STRA_3(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_SPIN;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_W_STRA_4
================
*/
void game_PlaySeCAM_F_W_STRA_4(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_LAND_0
================
*/
void game_PlaySeCAM_LAND_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_FAWAY_0
================
*/
void game_PlaySeCAM_L_FAWAY_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    case 2:
        index1 = SS_FLYCOME;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_FAWAY_1
================
*/
void game_PlaySeCAM_L_FAWAY_1(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_BK_0
================
*/
void game_PlaySeCAM_L_BK_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_WOOD_0
================
*/
void game_PlaySeCAM_L_WOOD_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_DROP;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_WOOD_1
================
*/
void game_PlaySeCAM_L_WOOD_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_LEAF;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_GREEN_0
================
*/
void game_PlaySeCAM_L_GREEN_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_RF_0
================
*/
void game_PlaySeCAM_L_RF_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_LEAF;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_RF_1
================
*/
void game_PlaySeCAM_L_RF_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_LEAF;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_RF_2
================
*/
void game_PlaySeCAM_L_RF_2(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_WATER_0
================
*/
void game_PlaySeCAM_L_WATER_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_WATER_1
================
*/
void game_PlaySeCAM_L_WATER_1(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYCOME;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_L_WATER_2
================
*/
void game_PlaySeCAM_L_WATER_2(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_PAT_0
================
*/
void game_PlaySeCAM_L_PAT_0(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_L_PAT_1
================
*/
void game_PlaySeCAM_L_PAT_1(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_BALL_STOP
================
*/
void game_PlaySeCAM_BALL_STOP(GameInfo *game, int dist, int *cTrig)
{
}

/*
================
game_PlaySeCAM_FLY_NORMAL
================
*/
void game_PlaySeCAM_FLY_NORMAL(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 18:
        index1 = SS_FLYNEAR;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_LAND_NORMAL
================
*/
void game_PlaySeCAM_LAND_NORMAL(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        if (game->cur_plyr->ball.p.y >= 10.0f) {
            // nothing under this test in the release
        }

        printf("GAMESE>game_PlaySeCAM_LAND_NORMAL[%f]\n", game->cur_plyr->ball.p.y);
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
====
game_PlaySeCAM_F_SMPLE_0
====================
*/
void game_PlaySeCAM_F_SMPLE_0(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 1:
        index1 = SS_FLYCOME;
        break;
    case 10:
        index1 = SS_FLYFAR;
        SND_FadeMidiValue(SS_FLYFAR, 127, 127, 0, 0, 0, 0);
        break;
    case 100:
        SND_FadeMidiValue(SS_FLYFAR, 127, 50, 1, 0, 0, 0);
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_PlaySeCAM_F_BALL_SIGHT
================
*/
void game_PlaySeCAM_F_BALL_SIGHT(GameInfo *game, int dist, int *cTrig)
{
    int index1 = -1;

    switch (game->calg.sys_timer) {
    case 4:
        index1 = SS_FLYNEAR;
        break;
    case 7:
        index1 = SS_SPIN;
        break;
    }

    if (index1 != -1) {
        game_PlaySe(index1);
    }
}

/*
================
game_ExecCameraSound

Runs the sound function of the camera that is on. cameraNum is its number
================
*/
void game_ExecCameraSound(int cameraNum, GameInfo *game)
{
    int i;
    int dist;
    static int prevCamera = -9999;
    static int cPlay = 0;
    static int cTrigger = 0;
    static void (*func)();

    dist = (int) UTL_GetDistance(&game->cam.p, &game->cur_plyr->ball.p);

    if (prevCamera != cameraNum) {
        for (i = 0; i < GAME_CAM_NUM; i++) {
            if (cameraSeFunc[i].nCamera == game->calg.alg_no) {
                func = cameraSeFunc[i].seFunc;
                break;
            }
        }

        printf("GAMESE>---- CAM_NUM [%d] FUNC_NUM[%d]----\n", cameraNum, i);

        if (i == 65) {
            func = NULL;
        }
        cTrigger = 0;
        prevCamera = cameraNum;
        cPlay = 0;
    } else {
        cPlay++;
    }

    if (func) {
        func(game, dist, &cTrigger);
    }
}

/*
================
game_ExecSe

The sounds of the flight, for shots longer than 50
================
*/
void game_ExecSe(GameInfo *game)
{
    float dist;

    dist = (int) UTL_GetDistance(&game->cur_plyr->ball.shot_p, &game->cur_plyr->ball.stop_p);
    if (dist > 50.0f) {
        game_ExecCameraSound(game->calg.alg_no, game);
    }
}

/*
================
game_AttrSound
================
*/
void game_AttrSound(GameInfo *game)
{
    game_NearCupSnd(game);
    game_HitWoodSnd(game);
}

/*
================
game_CupSnd

The ball at the pin, on the edge of the hole and in it. The crowd cheers for two under par or better
================
*/
void game_CupSnd(GameInfo *game)
{
    Plyr *plyr;
    Ball *ball;
    int d;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    plyr = game->cur_plyr;
    if (plyr->ball.attr == L_PIN && game->pin_se_cnt[plyr->no] < 2) {
        GSND_PlaySe(SS_PIN);
        game->pin_se_cnt[plyr->no]++;
    } else if (plyr->ball.attr != L_CUP) {
        if (plyr->ball.pre_attr == L_CUP || plyr->ball.pre_attr == L_PIN) {
            GSND_StopSe(SS_FUCHI);
        }
        return;
    }

    ball = &plyr->ball;
    if (ball->p.y > ball->target.y - 0.042f) {    // less than its diameter below the edge
        if (plyr->ball.pre_attr != L_CUP && game->pin_se_cnt[plyr->no] < 2) {
            GSND_PlaySequence(CUP_REFLECT, 0);
            GSND_PlaySeParam(SS_FUCHI, 127, 60);
        }
    } else if (!game->flag_cupin[plyr->no]) {
        GSND_BallStop();
        GSND_StopSe(SS_FUCHI);
        GSND_PlaySequence(HOLE_IN1, 0);
        game->flag_cupin[plyr->no] = 1;
        if (plyr->pl_count + 1 - plyr->par_count < -1) {
            printf("GAMESE>CUP[%d][%d]\n", plyr->pl_count, plyr->par_count);
            if (plyr->pl_count == 0) {
                GSND_PlaySeParam(SS_NICESHOT, 90, 65);
            } else {
                GSND_PlaySeParam(SS_NICESHOT, 85, 64);
            }
        }
    }
}

/*
================
game_NearCupSnd

The crowd at a ball that stops beside the hole or runs past it: sorry for a putt, pleased with a shot from further
away. flgBallAway is 1 once the ball moves away from the hole, and 2 when the crowd has been heard
================
*/
void game_NearCupSnd(GameInfo *game)
{
    Plyr *plyr;
    Ball *ball;
    float remain;
    float premain;
    float dist;
    static int flgBallAway = 0;

    plyr = game->cur_plyr;
    if ((plyr->ball.attr != L_GREEN && plyr->swing.club != CLUB_PUTTER) || plyr->ball.attr == L_CUP) {
        return;
    }

    ball = &plyr->ball;

    dist = UTL_GetDistanceXZ(&ball->stop_p, &ball->target);
    remain = UTL_GetDistanceXZ(&ball->p, &ball->target);
    premain = UTL_GetDistanceXZ(&ball->pp, &ball->target);

    if (remain > premain && flgBallAway == 0) {
        flgBallAway = 1;
    } else if (ball->time == 1 || remain < premain) {
        flgBallAway = 0;
    }

    if (dist < 0.42f) {
        if (ball->stat == BALL_STAT_STOP && ball->stop_attr == L_GREEN) {
            printf("-GREEN- TRIGGER_1\n");
            if (ball->shot_attr == L_GREEN || plyr->swing.club == CLUB_PUTTER) {
                SND_PlaySoundParamDirect(SS_ZANNEN, 110, 60);
            } else {
                SND_PlaySoundParamDirect(SS_NICESHOT, 70, 60);
            }
        }
    } else {
        if (ball->stop_attr == L_GREEN && premain < 0.42f && flgBallAway == 1) {
            if (ball->shot_attr == L_GREEN || plyr->swing.club == CLUB_PUTTER) {
                SND_PlaySoundParamDirect(SS_ZANNEN, 115, 62);
            } else {
                SND_PlaySoundParamDirect(SS_NICESHOT, 80, 62);
            }
            flgBallAway++;
            printf("-GREEN- TRIGGER_2\n");
        }
    }
}

/*
================
game_HitWoodSnd

The ball flies into a tree
================
*/
void game_HitWoodSnd(GameInfo *game)
{
    Plyr *plyr;
    Ball *ball;
    static int cnt;

    plyr = game->cur_plyr;
    if (plyr->ball.attr != L_WOOD) {
        cnt = 0;
        return;
    }

    cnt++;
    ball = &plyr->ball;

    if (cnt == 1) {
        GSND_PlaySeParam(SS_LEAF, 127, 60);
    }
}

/*
================
game_HazardWaterSnd

Only reports the water. Not called. BUG: the printf has no number for its %d
================
*/
void game_HazardWaterSnd(GameInfo *game)
{
    Plyr *plyr;
    Ball *ball;
    static int cnt;

    plyr = game->cur_plyr;
    if (plyr->ball.attr != L_WATER && plyr->ball.attr != L_PONDB && plyr->ball.attr != L_SEA) {
        cnt = 0;
        return;
    }

    cnt++;
    ball = &plyr->ball;

    if (cnt == 1) {
        printf("GAMESE>water hazard[%d]\n");
    }
}

/*
================
game_PlayBoundFirst

The sound of the ball on the ground, by its kind, and more quietly with every bounce
================
*/
void game_PlayBoundFirst(GameInfo *game, int attr, int cnt)
{
    int index = -1;
    int vol = 100;
    int key = 60;
    Plyr *plyr;

    plyr = game->cur_plyr;

    switch (attr) {
    case L_BUNKER:
        index = SS_BANKER1;
        break;
    case L_PONDB:
    case L_WATER:
    case L_SEA:
        index = SS_WATER1;
        break;
    case L_FAIRWAY:
    case L_FAIRWAYEDGE:
    case L_GREEN:
        index = SS_CHUCKDAN_HIGH;
        break;
    case L_WOOD:
        index = SS_LEAF;
        break;
    case L_ROUGH:
        index = SS_ROUGH;
        break;
    case L_FLAG:
    case L_PIN:
        if (game->pin_se_cnt[plyr->no] < 2) {
            index = SS_PIN;
            vol = 127;
            game->pin_se_cnt[plyr->no]++;
        }
        break;
    case L_ROAD:
    case L_ROCK:
        index = SS_ASPHALT;
        break;
    case L_WOOD3D:
        index = SS_MIKI;
        break;
    default:
        index = SS_CHUCKDAN_HIGH;
        break;
    }

    vol -= (cnt - 1) * 10;
    if (vol <= 0) {
        vol = 0;
    }

    GSND_PlaySeParam(index, vol, key);
    printf("----ATTR----[%d] \n", attr);
}

/*
================
game_PlayBound

What the ball does on the ground: the commentary when it comes down, the rolling when it doesn't bounce any more, and
a sound for every bounce. 99 as attr is the air
================
*/
void game_PlayBound(GameInfo *game)
{
    int soundIndex;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int velo;
    int lvol;    // unused as well
    int rvol;    // unused as well
    float hight_a;
    float hight_b;
    Plyr *plyr;

    plyr = game->cur_plyr;

    switch (plyr->ball.stat) {
    case BALL_STAT_STROKE:
    case BALL_STAT_DROPPED:
    case BALL_STAT_STOP:
        break;
    default:
        return;
    }

    switch (plyr->ball.attr) {
    case L_SKY:
        hight_a = plyr->ball.p.y - plyr->ball.drop_p.y;
        hight_b = plyr->ball.pp.y - plyr->ball.drop_p.y;
        if (hight_a < 25.0f && hight_b >= 25.0f) {
            // nothing under this test in the release
        }
        // fall through
    case L_OB:
        return;
        break;
    }

    if (UTL_GetDistance(&plyr->ball.p, &plyr->ball.stop_p) < 3.0f || plyr->ball.bound_cnt == 1) {
        GSND_JikkyoBound(&plyr->ball, plyr);
    }

    if (RwV3dDotProduct(&plyr->ball.prev_v, &plyr->ball.velocity) < 0.0f && plyr->ball.attr == L_GREEN
            && plyr->swing.hitpos.y == -2.0f && plyr->swing.club >= CLUB_IRON_9) {
        gsnd_FlgBackSpin = 1;
    }
    if (fabsf(RwV3dDotProduct(&plyr->ball.velocity, &plyr->ball.hit.Normal)) < 0.025f) {
        if (fabsf(RwV3dDotProduct(&plyr->ball.prev_v, &plyr->ball.hit.Normal)) >= 0.025f) {
            if (UTL_GetDistance(&plyr->ball.p, &plyr->ball.stop_p) > 0.7f) {
                if (gsnd_FlgBallKoro) {
                    GSND_PlaySe(SS_KOROKORO);
                    gsnd_FlgBallKoro = 0;
                }
                if (gsnd_FlgBackSpin) {
                    gsnd_FlgBackSpin = 0;
                }
            }
        }
    }

    if (fabsf(RwV3dDotProduct(&plyr->ball.prev_v, &plyr->ball.hit.Normal)) < 0.025f
            && (plyr->ball.bound_cnt != 1 || plyr->ball.attr != L_BUNKER)) {
        return;
    }

    switch (plyr->ball.bound_cnt) {
    case 0:
        return;
        break;
    case 1:
        GSND_StopSe(SS_FLYFAR);
        game_PlayBoundFirst(game, plyr->ball.attr, plyr->ball.bound_cnt);
        velo = 0;
        break;
    default:
        game_PlayBoundFirst(game, plyr->ball.attr, plyr->ball.bound_cnt);
        if (plyr->ball.bound_cnt == 3) {
            // nothing under this test in the release
        }
        break;
    }
    printf("-BOUND_COUNT-[%d]\n", plyr->ball.bound_cnt);
}

short ShotSETbl[][3] = {
    { SS_1W_L, SS_1W_M, SS_1W_S },
    { SS_5I_L, SS_5I_M, SS_5I_S },
    { SS_9I_L, SS_9I_M, SS_9I_S }
};

/*
================
game_PlayShot

The club meets the ball: by the club and the power
================
*/
void game_PlayShot(int club, float power)
{
    int index;
    int clublate;
    int topposi;

    gsnd_FlgBackSpin = 0;
    gsnd_FlgBallKoro = 1;

    switch (club) {
    case CLUB_WOOD_1:
    case CLUB_WOOD_3:
    case CLUB_WOOD_4:
    case CLUB_WOOD_5:
        clublate = 0;
        break;
    case CLUB_IRON_3:
    case CLUB_IRON_4:
    case CLUB_IRON_5:
        clublate = 1;
        break;
    case CLUB_IRON_6:
    case CLUB_IRON_7:
    case CLUB_IRON_8:
    case CLUB_IRON_9:
        clublate = 2;
        break;
    case CLUB_PICTHING_W:
    case CLUB_SAND_W:
        clublate = 2;
        break;
    case CLUB_PUTTER:
        clublate = -1;
        break;
    default:
        clublate = 0;
    }
    if (power >= 0.99f) {
        topposi = 0;
    } else if (power >= 0.9f) {
        topposi = 0;
    } else if (power >= 0.8f) {
        topposi = 1;
    } else if (power >= 0.7f) {
        topposi = 1;
    } else {
        topposi = 2;
    }

    if (clublate == -1) {
        index = SS_PATTING;
    } else {
        index = ShotSETbl[clublate][topposi];
    }

    printf("CLUBLATE[%d][%d]\n", clublate, index);
    SND_PlaySoundParamDirect(index, 127, 60);
}
