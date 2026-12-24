// ball.c -- puts a ball on the ground and starts its flight. ball_mov.c moves it
//
// ball->stat is BALL_STAT_OTHERS before the shot, _STROKE in the air, _DROPPED after the first bounce, _STOP when the ball has
// stopped and _CUPIN in the cup. attr and its relatives are the kind of ground, L_...

#include "common.h"

/*
================
BALL_Init
================
*/
void BALL_Init(void)
{
    BALL_DbgDisp(0);
}

/*
================
BALL_InitOne

Puts a ball on the ground at pos, looking for it from 1 above pos down to -1. game_sht.c works with wind_vec, not ball_mov.c
================
*/
void BALL_InitOne(Ball *ball, int ball_type, MagVec *pos, MagVec *wind_vec)
{
    MagVec v2;
    MagVec v3;
    Cls tmpCls;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    ball->type = ball_type;
    ball->p = *pos;
    ball->hit.layer = ball->hit.tri = NULL;
    v2 = v3 = *pos;
    v2.y += 1.0f;
    v3.y = -1.0f;
    CLS_HitCheck(&ball->hit, &v2, &v3);
    ball->p.y = ball->hit.APos.y;
    ball->stat = BALL_STAT_OTHERS;
    SET_VECTOR(&ball->r, 0.0f, 0.0f, 0.0f);
    ball->no_grav = 0;
    BALL_ResetCalcParam(ball);
    ball->hit.tri = NULL;
    ball->stop_attr = ball->shot_attr = ball->attr = ball->hit.attr;
    ball->wind_vec = *wind_vec;
    ball->pin_exist = ball->shot_attr != L_GREEN;    // on the green the flag is taken out
    ball->pin_cls_cnt = 0;
    ball->gy = ball->p.y;
    ball->gy_nml = ball->hit.Normal;
    ball->cupHitFlg = 0;
    ball->same_spd_cnt = 0;
    ball->same_spd_k = 1.0f;
}

/*
================
BALL_ResetCalcParam

Lets the ball rest where it is, as the place of the next shot
================
*/
void BALL_ResetCalcParam(Ball *ball)
{
    ball->shot_p = ball->p;
    ball->pp = ball->p;
    SET_VECTOR(&ball->velocity, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&ball->first_v, 0.0f, 0.0f, 0.0f);

    ball->pre_bound_cnt = ball->bound_cnt = 0;
    ball->time = 0;
}

/*
================
BALL_GetAttr

Returns the kind of ground that was hit. Below the course (100, cls_SetBallGroundAttr) it is 0, OB
================
*/
int BALL_GetAttr(Cls *cls)
{
    if (cls->attr == 100) {
        return 0;
    }
    return cls->attr;
}

/*
================
BALL_GetDistToFlag

Not called
================
*/
float BALL_GetDistToFlag(Ball *ball)
{
    float remain;
    MagVec temp;

    RwV3dSub(&temp, &ball->p, &ball->target);
    remain = UTL_GetSizeVectorXZ(&temp);

    return remain;
}

/*
================
BALL_InitShot

Starts the flight with the values of game_ShtSetIpcData. The axis of the spin is given for a shot along -z and is turned
into the direction of this one here
================
*/
void BALL_InitShot(Ball *ball, BallIpc *ipc)
{
    MagMtx mtx;

    ball->first_v = ipc->first_v;
    ball->stat = BALL_STAT_STROKE;
    ball->shot_p = ball->p;
    ball->pp = ball->p;
    ball->velocity = ball->first_v;

    ball->hit_pos = ipc->hitpos;

    ball->pre_bound_cnt = ball->bound_cnt = 0;
    ball->time = 0;
    ball->rs = ipc->rs;
    CLS_GetPlayerHeight(&ball->hit, &ball->p, 1.0f);
    ball->attr = ball->shot_attr = ball->hit.attr;
    ball->pin_exist = ball->shot_attr != L_GREEN;
    UTL_InitMatrix(&mtx);
    UTL_TurnVMatrix(&mtx, &ball->first_v);
    UTL_Transform(&mtx, &ball->axis, &ipc->axis);
    UTL_NormalVector(&ball->axis, &ball->axis);
    // target is the cup: the hole is as deep as the ground lies under it
    ball->cup_depth = ball->target.y - CLS_GetPlayerHeight(NULL, &ball->target, 0.0f);
}
