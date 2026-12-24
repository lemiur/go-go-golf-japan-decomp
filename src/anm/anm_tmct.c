// anm_tmct.c -- "time control": keeps the ball and the times of a swing
//
// Nothing in the game reads any of it: neither ANM_time_control nor the two statics.

#include "common.h"

TIMECONTROL ANM_time_control;
static float anm_now_rate;
static float anm_time_scale;

/*
================
ANM_TmDataClear
================
*/
void ANM_TmDataClear(Ball *ball)
{
    ANM_time_control.decideTime = 0;
    ANM_time_control.nowTime = 0;
    ANM_time_control.impTime = 0;
    ANM_time_control.finish = 0;
    ANM_time_control.ball = *ball;
    ANM_time_control.attr = ball->hit.attr;
}

/*
================
timeScaleSet

scale is in frames per second. BUG: the calls in game/game_cam.c were compiled without a prototype and pass a double in an integer
register, so what arrives here is what another function left in the float register
================
*/
void timeScaleSet(float scale)
{
    anm_now_rate = scale;
    anm_time_scale = anm_now_rate / 30.0f;
}

/*
================
ANM_TmctSetNowTime
================
*/
void ANM_TmctSetNowTime(u_int time)
{
    ANM_time_control.nowTime = time;
}

/*
================
ANM_TmctSetImpTime
================
*/
void ANM_TmctSetImpTime(u_int time)
{
    ANM_time_control.impTime = time;
}

/*
================
ANM_TmctSetDecideTime
================
*/
void ANM_TmctSetDecideTime(u_int time)
{
    ANM_time_control.decideTime = time;
}

/*
================
ANM_TmctSetAttr
================
*/
void ANM_TmctSetAttr(int attr)
{
    ANM_time_control.attr = attr;
}

/*
================
ANM_TmctSetBall
================
*/
void ANM_TmctSetBall(Ball *ball)
{
    ANM_time_control.ball = *ball;
}
