// ball_mov.c -- how a ball flies, bounces, rolls, and falls into the cup
//
// Lengths are in metres and speeds in metres a frame. There are 30 frames a second, so 9.8f / 30.0f / 30.0f is what
// gravity adds to a speed in one of them. ball->rs is the spin around ball->axis in degrees a frame. ball->target is the
// middle of the cup, at the height of its rim.
//
// The ball's radius is 0.021 and the cup's 0.075, so a ball less than 0.075f - 0.021f from the middle is clear of the rim.
// The pin is hit from 0.0335 on. guess: 0.0125 for the pin and 0.021 for the ball.
//
// The kinds of ground are L_... L_SKY is none: the ball is in the air.

#include "common.h"

static int ball_dbg_disp;    // print what happens to the ball

/*
================
ball_CalcReflect

Bounces the ball off the ground in hit: turns its speed into the ground's directions, slows it down by the tables, turns
it back, and lets the spin and the ground act on each other. Stops the ball on OB, ETCOB and PONDB. The flag and the pin
do nothing here
================
*/
void ball_CalcReflect(Ball *ball, Cls *hit)
{
    MagMtx mtx;
    MagVec v;
    MagVec *nv;
    MagVec old;    // set, but never read
    MagVec spn_v;
    MagVec gs_axis;
    MagVec rel_gs_axis;
    MagVec gs_v;
    MagVec v2;
    MagVec v3;
    MagVec v4;
    int attr;
    float rx;
    float rz;
    float xy;
    float k;
    float s;
    float s2;
    float hk;
    float vk;
    float vhk;
    float sv_k;
    float k_max_spd;
    float vy;
    float g_spd;
    float efct_k;
    float rel_g_spd;
    // how much of the speed is left after a bounce, by kind of ground: straight away from it
    static const float ReflectTblV[30] = {
        0.25f, 0.33f, 0.25f, 0.17f, 0.2f,    // OB, FAIRWAY, FAIRWAYEDGE, ROUGH, PONDS
        0.0f, 0.01f, 0.4f, 0.25f, 0.3f,    // PONDB, BUNKER, GREEN, GREENEDGE, TEE
        1.0f, 0.1f, 0.9f, -0.98f, 0.7f,    // FLAG, TREE, ROAD, WOOD, WOOD3D
        0.5f, 0.4f, 0.4f, 0.0f, 0.2f,    // PIN, DIPOT, CUP, WATER, FOREST
        0.0f, 0.7f, 0.0f, 0.7f,    // SEA, BRIDGE, FALL, ROCK
        0.7f, 0.3f, 0.01f    // ETCHARD, ETCNORM, ETCSOFT
    };
    // the same along the ground
    static const float ReflectTblH[30] = {
        0.7f, 0.95f, 0.86f, 0.78f, 0.99f,    // OB, FAIRWAY, FAIRWAYEDGE, ROUGH, PONDS
        0.0f, 0.3f, 0.999f, 0.97f, 0.92f,    // PONDB, BUNKER, GREEN, GREENEDGE, TEE
        0.99f, 0.5f, 0.97f, 0.9f, 0.8f,    // FLAG, TREE, ROAD, WOOD, WOOD3D
        0.8f, 0.8f, 0.99f, 0.0f, 0.75f,    // PIN, DIPOT, CUP, WATER, FOREST
        0.0f, 0.999f, 0.0f, 0.999f,    // SEA, BRIDGE, FALL, ROCK
        0.999f, 0.97f, 0.3f    // ETCHARD, ETCNORM, ETCSOFT
    };
    // how much the spin changes the speed
    static const float spin_efct_tbl[30] = {
        1.0f, 1.0f, 1.0f, 0.7f, 1.0f,    // OB, FAIRWAY, FAIRWAYEDGE, ROUGH, PONDS
        1.0f, 0.5f, 2.0f, 1.5f, 1.0f,    // PONDB, BUNKER, GREEN, GREENEDGE, TEE
        1.0f, 1.0f, 1.0f, 1.0f, 1.0f,    // FLAG, TREE, ROAD, WOOD, WOOD3D
        1.0f, 1.0f, 2.0f, 0.5f, 1.0f,    // PIN, DIPOT, CUP, WATER, FOREST
        0.5f, 1.0f, 0.5f, 1.0f,    // SEA, BRIDGE, FALL, ROCK
        1.0f, 1.0f, 1.0f    // ETCHARD, ETCNORM, ETCSOFT
    };

    attr = BALL_GetAttr(hit);
    if (attr == L_FLAG || attr == L_PIN) {
        return;
    }
    if (attr == L_OB || attr == L_ETCOB || attr == L_PONDB) {
        SET_VECTOR(&ball->velocity, 0.0f, 0.0f, 0.0f);
        return;
    }

    if (attr == L_WOOD3D && ball_IsHitAttrCanThrow(ball, attr)) {
        return;
    }

    if (attr == L_WOOD) {    // through the leaves, a little slower
        RwV3dScale(&ball->velocity, &ball->velocity, ReflectTblV[13] * -1.0f);
        return;
    }

    UTL_InitMatrix(&mtx);

    old = ball->velocity;
    nv = &hit->Normal;
    UTL_NormalVector(nv, nv);
    // the first bounce is more upright than the ground, and after 120 the ground counts as level
    if (ball->bound_cnt == 0 && nv->y > 0.7f) {
        nv->y += 1.0f;
        UTL_NormalVector(nv, nv);
    } else if (ball->bound_cnt > 120) {
        SET_VECTOR(nv, 0.0f, 1.0f, 0.0f);
    }
    xy = sqrtf(nv->x * nv->x + nv->y * nv->y);
    rx = RAD2DEG(atan2f(hit->Normal.z, xy));
    UTL_RotateX(&mtx, -rx);
    rz = RAD2DEG(-atan2f(nv->x, nv->y));
    UTL_RotateZ(&mtx, -rz);
    UTL_Transform(&mtx, &v, &ball->velocity);
    vk = ReflectTblV[attr];
    if (UTL_GetSizeVector(&ball->velocity) < 9.8f / 30.0f / 30.0f * 2.0f && v.y < 9.8f / 30.0f / 30.0f
            && (hit->attr == L_GREEN || nv->y > 0.95f)) {
        vk *= 0.1f;
    }
    v.y *= -vk;
    vy = fabsf(v.y);
    if (vy > 0.1f) {
        vhk = 0.8f;
    } else {
        vhk = (0.1f - vy) * 0.2f / 0.1f + 0.8f;
    }

    hk = ReflectTblH[attr] * vhk;
    if (nv->y < 0.6f) {
        hk = 1.0f;
    } else if (nv->y < 0.95f) {
        hk = sqrtf(sqrtf(hk));
    }
    v.x *= hk;
    v.z *= hk;
    UTL_InitMatrix(&mtx);
    UTL_RotateZ(&mtx, rz);
    UTL_RotateX(&mtx, rx);
    UTL_Transform(&mtx, &ball->velocity, &v);

    vy = fabsf(v.y);
    if (vy > 0.05f) {
        vhk = 0.3f;
    } else {
        vhk = (0.05f - vy) * 0.7f / 0.05f + 0.3f;
    }
    efct_k = MIN(1.0f, spin_efct_tbl[attr]) * vhk;

    // s is the speed of the ball's surface, spn_v what the spin does along the ground, gs_v the ball's own speed along it,
    // and v how fast the ball slips
    k = 1.0f - fabsf(RwV3dDotProduct(&ball->axis, &hit->Normal));
    s = ball->rs * (0.021f * 2.0f * 3.1415927f) / 360.0f;
    RwV3dCrossProduct(&spn_v, &ball->axis, &hit->Normal);
    UTL_ResizeVector(&spn_v, &spn_v, s * k);
    RwV3dCrossProduct(&gs_axis, &hit->Normal, &ball->velocity);
    UTL_NormalVector(&gs_axis, &gs_axis);
    RwV3dCrossProduct(&gs_v, &gs_axis, &hit->Normal);
    g_spd = RwV3dDotProduct(&gs_v, &ball->velocity);
    RwV3dScale(&gs_v, &gs_v, g_spd);

    RwV3dSub(&v, &spn_v, &gs_v);
    RwV3dCrossProduct(&rel_gs_axis, &hit->Normal, &v);
    UTL_NormalVector(&rel_gs_axis, &rel_gs_axis);
    rel_g_spd = UTL_GetSizeVectorXZ(&v);

    k_max_spd = 0.01f;
    s2 = MAX(0.0f, UTL_GetSizeVectorXZ(&ball->velocity) + rel_g_spd - 0.001f);
    sv_k = (1.0f - MIN(1.0f, s2 / k_max_spd)) * 0.5f + 0.5f;
    hk = ReflectTblH[attr];
    RwV3dScale(&v2, &v, efct_k * sv_k);
    RwV3dAdd(&ball->velocity, &ball->velocity, &v2);

    // the ground brakes the spin
    RwV3dScale(&v3, &ball->axis, s);
    RwV3dScale(&v4, &rel_gs_axis, rel_g_spd * efct_k);
    RwV3dSub(&ball->axis, &v3, &v4);
    k = UTL_NormalVector(&ball->axis, &ball->axis);
    if (UTL_GetSizeVector(&ball->axis) < 0.1f) {
        SET_VECTOR(&ball->axis, 1.0f, 0.0f, 0.0f);
    }

    ball->rs = k * 360.0f / (0.021f * 2.0f * 3.1415927f);
    ball->rs *= hk;
}

/*
================
ball_IsHitAttrCanThrow

Returns 1 for WOOD, which the ball flies through. The test for WOOD3D near the place of the shot has no effect
================
*/
BOOL ball_IsHitAttrCanThrow(Ball *ball, int attr)
{
    if (attr == L_WOOD) {
        return 1;
    } else {
        if (attr == L_WOOD3D && UTL_GetDistanceXZ(&ball->shot_p, &ball->p) < 30.0f
                && UTL_GetSizeVectorXZ(&ball->velocity) > 0.4f) {
            return 0;
        } else {
            return 0;
        }
    }
}

/*
================
ball_PullUp

Takes the part of the speed that goes into the ground away, so that the ball follows it
================
*/
void ball_PullUp(Ball *ball)
{
    MagVec v;

    if (ball_IsHitAttrCanThrow(ball, ball->hit.attr)) {
        return;
    }
    if (RwV3dDotProduct(&ball->velocity, &ball->hit.Normal) < 0.0f) {
        RwV3dCrossProduct(&v, &ball->hit.Normal, &ball->velocity);
        RwV3dCrossProduct(&ball->velocity, &v, &ball->hit.Normal);
    }
}

/*
================
BALL_Stop

Puts the ball to rest where it is
================
*/
void BALL_Stop(Ball *ball)
{
    SET_VECTOR(&ball->velocity, 0.0f, 0.0f, 0.0f);
    ball->rs = 0.0f;
    ball->stop_p = ball->p;
    ball->stop_time = ball->time;
    ball->stop_attr = ball->attr;
    ball->p.y = CLS_GetPlayerHeight(&ball->hit, &ball->p, 1.0f);
    ball->gy_nml = ball->hit.Normal;
    ball->gy = ball->p.y;
    ball->same_spd_cnt = 0;
    if (ball_dbg_disp) {
        printf("--- 停止 ---\n");    // stop
    }
}

/*
================
BALL_Move

Moves the ball by one frame. Does nothing before the shot and after the stop. All callers pass 0 for rising_no_cls, and
only a test without effect looks at it
================
*/
void BALL_Move(Ball *ball, int rising_no_cls)
{
    int sink;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int cup_proc;
    MagVec v;
    MagVec v2;
    MagVec v3;
    MagVec pp;
    MagVec p;
    float f;
    float f2;
    float d;
    float k;
    float ch;    // unused as well
    float s;
    MagVec pre_v;    // set, but never read
    Cls tmpCls;
    int cup_bottom;
    int stop_flag;
    int no_reflect;
    int bound;

    if (ball->stat == BALL_STAT_STOP || ball->stat == BALL_STAT_OTHERS) {
        return;
    }

    ball->pp = ball->p;
    ball->prev_v = ball->velocity;
    ball->pre_hit = ball->hit;
    ball->pre_attr = ball->attr;
    ball->pre_bound_cnt = ball->bound_cnt;
    ball->attr = L_SKY;
    pre_v = ball->velocity;
    cup_bottom = 0;

    RwV3dAdd(&ball->p, &ball->p, &ball->velocity);

    cup_proc = ball_CupReflect(ball);
    if (cup_proc) {
        // on the bottom of the cup
        if (ball->p.y < ball->target.y - ball->cup_depth) {
            ball->p.y = ball->target.y - ball->cup_depth;
            ball->velocity.x *= 0.8f;
            ball->velocity.y *= -0.5f;
            ball->velocity.z *= 0.8f;
            ball->velocity.y += -9.8f / 30.0f / 30.0f;
            ball_SetRsSynchroV(ball);
            ball->rs *= 0.5f;
            ball->attr = L_CUP;
            SET_VECTOR(&ball->hit.Normal, 0.0f, 1.0f, 0.0f);
            cup_bottom = 1;
        }
    } else {
        pp = ball->pp;
        p = ball->p;
        no_reflect = 0;
        // a slow ball near the ground stays on it
        if (UTL_GetSizeVector(&ball->velocity) < 9.8f / 30.0f / 30.0f * 3.0f) {
            d = CLS_GetPlayerHeight(&ball->hit, &p, 1.0f);
            if (fabsf(d - p.y) < 9.8f / 30.0f / 30.0f * 2.0f && ball->hit.Normal.y > 0.7f) {
                p.y = d;
                ball->p = p;
                ball->attr = ball->hit.attr;
                ball_CalcReflect(ball, &ball->hit);
                ball_PullUp(ball);
                if (ball_dbg_disp) {
                    printf("這わせる\n");    // let it crawl
                }
                no_reflect = 1;
            }
        }
        bound = 0;
        if (no_reflect == 0) {
            if (CLS_HitCheck(&ball->hit, &pp, &p)) {
                bound = 1;
            } else {
                // nothing on the way: look whether the ball is below the ground all the same
                tmpCls.tri = NULL;
                tmpCls.layer = NULL;
                v2 = v3 = ball->p;
                v2.y += fabsf(ball->velocity.y) + 1.0f;
                v3.y = -5.0f;
                if (CLS_HitCheck(&tmpCls, &v2, &v3)) {
                    d = tmpCls.APos.y;
                    ball->gy_nml = tmpCls.Normal;
                    ball->gy = d;
                    if (d > ball->p.y) {
                        ball->hit = tmpCls;
                        ball->attr = ball->hit.attr;
                        bound = 1;
                    }
                }
            }
        }
        if (bound) {
            ball->attr = BALL_GetAttr(&ball->hit);
            if (ball_IsHitAttrCanThrow(ball, ball->attr)) {
                ball_CalcReflect(ball, &ball->hit);
            } else {
                ball->p = ball->hit.APos;
                if (ball->attr != L_WOOD3D && ball->attr != L_WOOD && ball->hit.Normal.y > 0.0f) {    // not a tree
                    v2 = v3 = ball->p;
                    v2.y += fabsf(ball->velocity.y) + 0.5f;
                    v3.y += -0.5f;
                    if (CLS_HitCheck(&ball->hit, &v2, &v3)) {
                        ball->p.y = ball->hit.APos.y;
                        ball->gy_nml = ball->hit.Normal;
                        ball->gy = ball->hit.APos.y;
                    }
                }

                if (ball->bound_cnt == 0) {
                    ball->drop_p = ball->p;
                    ball->drop_time = ball->time;
                    ball->drop_attr = ball->attr;
                }
                ball->bound_cnt++;

                f = RwV3dDotProduct(&ball->hit.Normal, &ball->velocity);
                // a hard fall into a level BUNKER or ROUGH: the ball is stuck
                if (ball->hit.Normal.y > 0.95f
                        && ((ball->attr == L_BUNKER && f < -0.4f) || (ball->attr == L_ROUGH && f < -1.5f))) {
                    ball->buried = 1;
                    ball->stat = BALL_STAT_STOP;
                } else {
                    ball->buried = 0;
                }

                if (ball->attr == L_PONDB || ball->attr == L_OB || ball->attr == L_ETCOB) {
                    if (ball_dbg_disp) {
                        printf("／／／ＯＢ停止\n");    // stop, out of bounds
                    }
                    ball->stat = BALL_STAT_STOP;
                } else {
                    if (ball->stat == BALL_STAT_STROKE) {
                        ball->stat = BALL_STAT_DROPPED;
                    }
                    f = UTL_GetSizeVector(&ball->velocity);
                    if (no_reflect == 0) {
                        v2 = ball->velocity;
                        ball_CalcReflect(ball, &ball->hit);
                        f2 = UTL_GetSizeVector(&ball->velocity);
                        // the rest of the frame's way goes on after the bounce, and once more after a second one
                        if ((ball->velocity.y > -9.8f / 30.0f / 30.0f || f2 > 9.8f / 30.0f / 30.0f * 2.0f)
                                && f2 < 0.5f) {
                            pp = ball->p;
                            d = UTL_GetDistance(&ball->p, &ball->pp);
                            k = d / f2;
                            if (k < 1.0f) {
                                if (ball_dbg_disp) {
                                    printf("反射後\n");    // after the bounce
                                }
                                RwV3dScale(&v, &ball->velocity, 1.0f - k);
                                RwV3dAdd(&ball->p, &ball->p, &v);
                                p = ball->p;
                                if (CLS_HitCheck(&ball->hit, &pp, &p)) {
                                    ball_CalcReflect(ball, &ball->hit);
                                    ball->p = ball->hit.APos;
                                    f = UTL_GetSizeVector(&v) * f2 / f;
                                    d = UTL_GetDistance(&ball->p, &pp);
                                    k = d / f;
                                    if (k < 1.0f) {
                                        if (ball_dbg_disp) {
                                            printf("反射後２\n");    // after the second bounce
                                        }
                                        RwV3dScale(&v, &v, 1.0f - k);
                                        RwV3dAdd(&ball->p, &ball->p, &v);
                                        d = CLS_GetPlayerHeight(&ball->hit, &ball->p, 1.0f);
                                        ball->gy_nml = ball->hit.Normal;
                                        ball->gy = d;
                                        if (d > ball->p.y) {
                                            ball->p.y = d;
                                        }
                                    }
                                }
                            }
                        }
                        if (rising_no_cls == 0 && ball->bound_cnt == 1) {
                            if (f <= UTL_GetSizeVector(&ball->velocity)) {
                                // nothing under this test in the release
                            }
                        }
                    }
                }
            }

            ball_PullUp(ball);
        }
    }

    stop_flag = 0;
    d = UTL_GetDistanceXZ(&ball->p, &ball->target);
    s = UTL_GetSizeVectorXZ(&ball->velocity);
    // a ball stops after 15 seconds, or when it is slow on level ground, or after 5 seconds of slowness on steep ground (1 in
    // the cup)
    if (ball->time > 30 * 15) {
        stop_flag = 1;
    } else if (ball->attr != L_SKY && ball->attr != L_PIN && fabsf(ball->velocity.y) < 9.8f / 30.0f / 30.0f * 2.0f
            && ball->rs < 180.0f) {
        if (s < 0.03f / 30.0f * 0.3f || (s < 0.03f / 30.0f && d > 0.106f)) {
            if (d < 0.075f && ball->p.y < ball->target.y - 0.021f) {
                ball_CupReflect(ball);
            }
            if (ball->hit.Normal.y <= 0.95f || (ball->attr == L_CUP && ball->hit.Normal.y <= 0.6f)) {
                ball->stop_judge_timer++;
            } else {
                ball->stop_judge_timer = 0;
            }
            if (ball->stop_judge_timer == 0 || ball->stop_judge_timer > 30 * 5
                    || (ball->stop_judge_timer > 30 && ball->hit.attr == L_CUP)) {
                stop_flag = 1;
            }
        } else {
            ball->stop_judge_timer = 0;
        }
    } else {
        ball->stop_judge_timer = 0;
    }
    // not on the way down into the cup
    if (cup_proc && UTL_GetDistanceXZ(&ball->p, &ball->target) <= 0.075f - 0.021f && cup_bottom == 0) {
        stop_flag = 0;
    }
    if (stop_flag) {
        if (ball_dbg_disp) {
            printf("／／／停止\n");    // stop
        }
        if (ball->attr == L_SKY || ball->attr == L_PIN) {
            p = ball->p;
            p.y -= 1.0f;
            ball->p.y += 0.1f;
            if (CLS_HitCheck(&ball->hit, &ball->p, &p)) {
                ball->p.y = ball->hit.APos.y;
            } else {
                ball->p.y = CLS_GetPlayerHeight(&ball->hit, &ball->p, 1.0f);
                ball->gy_nml = ball->hit.Normal;
                ball->gy = ball->p.y;
            }
            ball->attr = ball->hit.attr;
        }
        ball->stat = BALL_STAT_STOP;
    }

    if (ball->p.y < -1.0f) {
        tmpCls.tri = ball->hit.tri;
        tmpCls.layer = ball->hit.layer;
        ball->p.y = CLS_GetPlayerHeight(&tmpCls, &ball->p, 0.0f);
        ball->gy_nml = tmpCls.Normal;
        ball->gy = ball->p.y;
        if (ball->p.y < 0.0f) {
            // nothing under this test in the release
        }
    }

    if (ball->stat == BALL_STAT_STOP) {
        BALL_Stop(ball);
    } else {
        v = v2 = ball->velocity;
        if (cup_proc == 0) {
            ball_CalcVel(ball);
        }
        v3 = ball->velocity;
        if (ball->bound_cnt == 0 && v2.y >= 0.0f && v3.y <= 0.0f) {
            ball->top_time = ball->time;
            ball->top = ball->p;
        }
        if (ball_dbg_disp) {
            // speed
            printf("速度(%4d)：(%8.5f %8.5f %8.5f) → (%8.5f %8.5f %8.5f) rs=%8.5f attr(%d)\n", ball->time, v.x,
                    v.y, v.z, ball->velocity.x, ball->velocity.y, ball->velocity.z, ball->rs, ball->attr);
        }
        if (ball->attr != L_SKY && ball->attr != L_GREEN && ball->attr != L_GREENEDGE && ball->velocity.y < 0.0f
                && ball->rs < 360.0f) {
            // the speed of a slow ball hardly changes for more than 15 frames: less gravity, or more on steep ground
            ball->sc_pre_pre_spd = ball->sc_pre_spd;
            ball->sc_pre_spd = ball->sc_spd;
            ball->sc_spd = UTL_GetSizeVector(&ball->velocity);
            if (ball->sc_spd < 0.05f) {
                f = MIN(ball->sc_pre_spd - ball->sc_spd, ball->sc_pre_pre_spd - ball->sc_spd);
                if (fabsf(f / MAX(1e-07, fabsf(ball->sc_spd))) < 0.001f) {
                    ball->same_spd_cnt++;
                    if (ball_dbg_disp) {
                        printf("++++++++++ same_spd_cnt = %4d\n", ball->same_spd_cnt);
                    }
                }
                if (ball->same_spd_cnt > 15) {
                    k = MIN(10, ball->same_spd_cnt - 15);    // has no effect
                    if (ball->hit.Normal.y > 0.95f) {
                        k = 0.99f;
                    } else {
                        k = 1.01f;
                    }
                    k = MAX(0.0f, k);
                    ball->same_spd_k *= k;
                }
            }
        }
        ball_CountTime(ball);
    }
    ball->dist = UTL_GetDistanceXZ(&ball->p, &ball->shot_p);
}

/*
================
ball_CalcVel

Changes the ball's speed by one frame of gravity. In the air, the air and the spin act on it, too; on the ground, the
spin fades
================
*/
void ball_CalcVel(Ball *ball)
{
    float temp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float k;
    MagVec gravity;
    MagVec v;
    MagVec v2;    // unused as well

    SET_VECTOR(&gravity, 0.0f, -9.8f / 30.0f / 30.0f, 0.0f);
    if (ball->attr != L_SKY && ball->attr != L_PIN && ball->attr != L_WOOD && ball->attr != L_WOOD3D
            && ball->hit.Normal.y >= 0.8) {
        gravity.y *= 0.3f;
    }
    gravity.y *= ball->same_spd_k;

    switch (ball->stat) {
    case BALL_STAT_OTHERS:
        break;
    case BALL_STAT_STROKE:
    case BALL_STAT_DROPPED:
        ball->no_grav = 0;
        if (ball->attr == L_SKY || ball->attr == L_PIN) {
            ball_ClcAirResist(&ball->velocity);
            ball_CalcSpinPower(ball);

            RwV3dAdd(&ball->velocity, &ball->velocity, &gravity);
        } else {
            ball->rs *= 0.97f;
            ball->rs -= (ball->attr == L_GREEN && ball->bound_cnt < 120) ? 2.5f : 15.0f;
            ball->rs = MAX(0.0f, ball->rs);
            k = 0.0f;
            if (ball->hit.Normal.y > 0.95f) {
                // the longer the ball rolls, the more it is pressed to the ground, and the less it rolls
                if (ball->bound_cnt > 60 && ball->attr != L_CUP) {
                    k = MIN(100.0f, ball->bound_cnt - 30.0f);
                }
                RwV3dScale(&v, &ball->hit.Normal, k * (-9.8f / 30.0f / 30.0f));
                RwV3dAdd(&v, &v, &gravity);
                RwV3dScale(&v, &v, 1.0f / (k + 1.0f));
            } else {
                RwV3dScale(&v, &gravity, 3.0f);
            }
            RwV3dAdd(&ball->velocity, &ball->velocity, &v);
        }
        break;
    }
}

float airResist = 0.993f;

/*
================
ball_ClcAirResist

Slows a ball in the air down
================
*/
void ball_ClcAirResist(MagVec *v)
{
    RwV3dScale(v, v, airResist);
}

/*
================
ball_CalcSpinPower

Pushes a spinning ball in the air across its way: up, down or to the side. The spin gets slower
================
*/
void ball_CalcSpinPower(Ball *ball)
{
    MagVec v;
    MagVec a;
    MagVec mv;
    float k;
    float s;
    float bs;
    float ret;
    float ret2;

    ret = UTL_NormalVector(&v, &ball->velocity);
    ret2 = UTL_NormalVector(&a, &ball->axis);
    if (ret != 0.0f && ret2 != 0.0f) {
        k = 1.0f - fabsf(RwV3dDotProduct(&v, &a));
        s = k * 0.021f * 2.0f * 3.1415927f * ball->rs / 360.0f;
        bs = UTL_GetSizeVector(&ball->velocity);
        s *= bs * bs;
        RwV3dCrossProduct(&mv, &a, &v);
        RwV3dScale(&mv, &mv, s * 0.015f);

        RwV3dAdd(&ball->velocity, &ball->velocity, &mv);
    }
    ball->rs *= 0.997f;
}

float upPowerDiv = 400.0f;

/*
================
ball_CalcUpPower

Not called
================
*/
void ball_CalcUpPower(Ball *ball)
{
    ball->velocity.y += UTL_GetSizeVectorXZ(&ball->velocity) / upPowerDiv * UTL_GetSizeVectorXZ(&ball->velocity);
}

/*
================
ball_CupReflect

Lets the pin and the cup act on a ball that is near them. Returns 1 if they did, and BALL_Move then doesn't look for the
ground.

d is the distance from the middle of the cup, seen from above, nd the smallest one on this frame's way
================
*/
int ball_CupReflect(Ball *ball)
{
    MagVec v;
    MagVec v0;
    MagVec v2;
    MagVec v3;
    MagVec v4;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec axis;
    MagVec up;
    MagVec v_in;
    MagVec v_out;
    MagVec v_out2;
    MagVec v_parallel;
    MagVec v_cross;
    MagVec tp;
    MagVec pp;
    MagVec p;
    MagVec p2;
    MagVec cp2;    // unused as well
    MagVec c1;
    MagVec c2;
    MagVec bv;
    MagVec bv2;
    float d;
    float nd;
    float d2;
    float test_d;
    float f;
    float spd_parallel;
    float w;
    float k;
    float knum;
    float ry;
    float cy;
    float vs;
    float sky_time;
    MagMtx mtx;
    int pass;
    Cls tmp_cls;

    SET_VECTOR(&up, 0.0f, 1.0f, 0.0f);

    RwV3dSub(&v, &ball->target, &ball->p);
    SET_VECTOR(&v0, v.x, 0.0f, v.z);
    d = UTL_GetSizeVectorXZ(&v0);
    bv = ball->velocity;
    SET_VECTOR(&bv2, bv.x, 0.0f, bv.z);
    vs = UTL_GetSizeVector(&bv);
    if ((vs + 0.085f) * 2.0f < d) {
        return 0;
    }
    SET_VECTOR(&tp, ball->target.x, 0.0f, ball->target.z);
    SET_VECTOR(&pp, ball->pp.x, 0.0f, ball->pp.z);
    SET_VECTOR(&p, ball->p.x, 0.0f, ball->p.z);
    nd = UTL_GetCrossPntOfLineAndCircle(&c1, &c2, &p, &pp, &tp, 0.075f);
    RwV3dSub(&v2, &ball->target, &ball->pp);
    pass = 1;    // the ball has gone by the middle in this frame
    if ((v2.x * bv.x + v2.z * bv.z) * (v.x * bv.x + v.z * bv.z) >= 0.0f) {
        pass = 0;
    }
    // the nearest point of the line isn't on this frame's way
    if (d - vs > nd) {
        nd = MIN(d, UTL_GetDistanceXZ(&tp, &pp));
        if (ball_dbg_disp) {
            printf("nd修正\n");    // nd corrected
        }
    }
    if (ball->pin_exist && ((pass && nd < 0.0335f) || d < 0.0335f) && ball->p.y > ball->target.y - 0.084f
            && ball->p.y <= ball->target.y + 2.45f) {
        // bounce off the pin: turn the speed so that z leads to the pin, and turn that part round
        UTL_GetPnt2LineVertical(&v2, &tp, &pp, &p);
        RwV3dCrossProduct(&v_out, &v2, &bv);
        ry = RAD2DEG(acosf(nd / 0.0335f));
        if (v_out.y < 0.0f) {
            ry *= -1.0f;
        }
        ry += RAD2DEG(atan2f(bv.x, bv.z));
        UTL_VectorRotateY(&v3, &bv, -ry);
        v3.x *= 0.9f;
        v3.z *= -0.5f;
        v3.y *= 0.99f;
        if (ball->pin_cls_cnt > 0) {
            v3.z *= 0.5f;
        }
        UTL_VectorRotateY(&ball->velocity, &v3, ry);
        // and put the ball where it touches the pin
        d2 = 0.0335f;
        d2 = d2 * d2 - nd * nd;
        if (d2 > 0.0f) {
            d2 = sqrtf(d2);
        } else {
            d2 = 0.01f;
        }
        UTL_ResizeVector(&v3, &bv2, d2);
        RwV3dAdd(&p2, &tp, &v2);
        RwV3dSub(&p2, &p2, &v3);
        ball->p.x = p2.x;
        ball->p.z = p2.z;
        d = UTL_GetDistanceXZ(&ball->p, &tp) - 0.01f;
        if (d < 0.0335f) {
            UTL_ResizeVector(&v2, &v, 0.0335f - d);
            v2.y = 0.0f;
            RwV3dSub(&ball->p, &ball->p, &v2);
        }

        ball_SetRsSynchroV(ball);
        ball->attr = L_PIN;
        ball->pin_cls_cnt++;
        if (ball_dbg_disp) {
            printf("ピンはね\n");    // bounce off the pin
        }
        return 1;
    }
    if (ball->p.y > ball->target.y + 0.01f) {
        return 0;
    }
    // v_parallel is the speed around the cup, v_cross the speed towards its middle
    UTL_InitMatrix(&mtx);
    RwV3dCrossProduct(&axis, &up, &v);
    UTL_NormalVector(&axis, &axis);
    spd_parallel = RwV3dDotProduct(&bv, &axis);
    RwV3dScale(&v_parallel, &axis, spd_parallel);
    RwV3dSub(&v_cross, &bv, &v_parallel);
    test_d = MIN(pass ? nd : d, UTL_GetDistanceXZ(&ball->pp, &ball->target));
    if (test_d < 0.085f) {
        // too fast to fall in
        if (UTL_GetSizeVectorXZ(&bv2) > 0.1f) {
            if (d < 0.075f && ball->p.y < ball->target.y) {
                ball->p.y = ball->target.y;
            }
            return 0;
        }

        if (ball->cupHitFlg == 0) {
            ball->cupHitFlg = 1;
            ball->cupHitSpeed = UTL_GetSizeVectorXZ(&ball->velocity);
        }
        // v_in pulls the ball in
        SET_VECTOR(&v_in, 0.0f, 0.0f, 0.0f);
        if (d < 0.085f) {
            if (d < 0.075f) {
                f = 0.075f - d;
                if (f > 0.021f || ball->pp.y < ball->target.y - 0.021f) {
                    SET_VECTOR(&v_in, 0.0f, -9.8f / 30.0f / 30.0f, 0.0f);
                    if (ball->pre_attr != L_SKY) {
                        v_in.y *= 0.5f;
                    }
                    if (ball->pin_exist && d < 0.0335f) {
                        UTL_ResizeVector(&v2, &v0, 0.0335f - d);
                        RwV3dSub(&ball->p, &ball->p, &v2);
                        printf("ピン話\n");    // guess: "hanashi", off the pin, with the wrong character
                        ball->attr = L_PIN;
                    } else if (f <= 0.021f) {
                        UTL_ResizeVector(&v2, &v0, 0.021f - f);
                        RwV3dAdd(&ball->p, &ball->p, &v2);
                        printf("カップ話\n");    // the same for the cup
                    }
                    if (ball_dbg_disp) {
                        printf("落ち\n");    // falls
                    }
                    RwV3dAdd(&ball->velocity, &ball->velocity, &v_in);
                    ball->rs *= 0.9f;
                    return 1;
                } else {
                    // over the rim
                    RwMatrixRotate(&mtx, &axis, -RAD2DEG(acosf(1.0f - f / 0.021f)), rwCOMBINEPRECONCAT);
                    SET_VECTOR(&v2, 0.0f, -9.8f / 30.0f / 30.0f * 0.2f, 0.0f);
                    UTL_Transform(&mtx, &v_in, &v2);

                    ball->attr = L_GREEN;
                    if (ball_dbg_disp) {
                        printf("寄り\n");    // nearer
                    }
                }
            } else {
                RwMatrixRotate(&mtx, &axis, -3.0f, rwCOMBINEPRECONCAT);
                UTL_ResizeVector(&v2, &v, 9.8f / 30.0f / 30.0f);
                UTL_Transform(&mtx, &v_in, &v2);
                ball->attr = L_GREEN;
                if (ball_dbg_disp) {
                    printf("エッジ寄り\n");    // nearer, at the edge
                }
            }
        }

        // v_out and v_out2 push it out
        SET_VECTOR(&v_out, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&v_out2, 0.0f, 0.0f, 0.0f);
        if (test_d < 0.075f) {
            if (RwV3dDotProduct(&v_cross, &v0) < 0.0f) {
                w = (0.075f - test_d) / 0.021f;
                if (w <= 1.0f) {
                    w *= spd_parallel / (0.075f * 2.0f * 3.1415927f);
                    UTL_ResizeVector(&v_out, &v_cross, w * 0.2f);
                    ball->attr = L_GREEN;
                    if (ball_dbg_disp) {
                        printf("遠心力\n");    // centrifugal force
                    }
                }
            }

            if ((test_d >= 0.075f - 0.021f || d >= 0.075f - 0.021f) && ball->p.y + 0.021f < ball->target.y) {
                // below the rim and into the wall: keep only the speed around the cup
                if (RwV3dDotProduct(&v, &bv2) < 0.0f) {
                    UTL_ResizeVector(&v2, &v0, 0.075f - 0.021f);
                    ball->p.x = ball->target.x - v2.x;
                    ball->p.z = ball->target.z - v2.z;
                    ball->velocity = v_parallel;
                    if (UTL_GetSizeVectorXZ(&ball->velocity) < 0.001f) {
                        ball->velocity.x = ball->velocity.z = 0.0f;
                    }
                    ball->attr = L_SKY;
                    if (ball_dbg_disp) {
                        printf("くっつけ\n");    // stuck to it
                    }
                    if (ball->attr == L_SKY) {
                        ball->velocity.y -= 9.8f / 30.0f / 30.0f;
                    }
                    ball->rs *= 0.1f;
                    RwV3dScale(&ball->velocity, &ball->velocity, 0.97f);
                    return 1;
                }
            } else if (bv.y <= 0.0f) {
                if (vs + 0.075f > d && (d >= 0.075f - 0.021f
                        || UTL_GetDistanceXZ(&ball->pp, &ball->target) >= 0.075f - 0.021f)) {
                    // roll over the cup in steps of a millimetre. p is the middle of the ball here
                    knum = (int) (UTL_GetSizeVector(&bv) / 0.001f);
                    if (knum > 0.0f) {
                        tmp_cls.layer = NULL;
                        tmp_cls.tri = NULL;
                        RwV3dScale(&v3, &bv, 1.0f / knum);
                        p = ball->pp;
                        p.y += 0.021f;
                        if (ball_dbg_disp) {
                            printf("細かく\n");    // finely
                        }
                        sky_time = 0.0f;    // steps without ground under the ball
                        for (k = 0.0f; k < knum; k += 1.0f) {
                            cy = CLS_GetPlayerHeight(&tmp_cls, &p, 1.0f);
                            if (cy + 0.021f > p.y) {
                                p.y = cy + 0.021f;
                                ball->attr = L_GREEN;
                                sky_time = 0.0f;
                            } else if (k > 0.0f) {
                                // the rim behind the ball may still hold it, 30 degrees below its middle or level with it
                                UTL_ResizeVector(&p2, &bv, cosf(DEG2RAD(30.0f)) * 0.021f);
                                RwV3dSub(&p2, &p, &p2);
                                cy = CLS_GetPlayerHeight(&tmp_cls, &p2, 1.0f) - sinf(DEG2RAD(30.0f)) * 0.021f;
                                if (cy + 0.021f > p2.y) {
                                    p.y += cy + 0.021f - p2.y;
                                    ball->attr = L_GREEN;
                                    sky_time = 0.0f;
                                } else {
                                    UTL_ResizeVector(&p2, &bv, cosf(DEG2RAD(0.0f)) * 0.021f);
                                    RwV3dSub(&p2, &p, &p2);
                                    cy = CLS_GetPlayerHeight(&tmp_cls, &p2, 1.0f) - sinf(DEG2RAD(0.0f)) * 0.021f;
                                    if (cy + 0.021f > p2.y) {
                                        p.y += cy + 0.021f - p2.y;
                                        ball->attr = L_GREEN;
                                        sky_time = 0.0f;
                                    } else {
                                        sky_time += 1.0f;
                                    }
                                }
                            } else {
                                sky_time += 1.0f;
                            }
                            RwV3dSub(&v2, &p, &tp);
                            v2.y = 0.0f;
                            if (RwV3dDotProduct(&v2, &bv2) >= 0.0f) {
                                // past the middle: v2 is the nearest point of the far rim
                                UTL_ResizeVector(&v2, &v2, 0.075f);
                                RwV3dAdd(&v2, &v2, &ball->target);
                                f = UTL_GetDistance(&p, &v2);
                                if (f <= 0.021f) {
                                    ball->attr = L_CUP;
                                    break;
                                }
                            }

                            pp = p;
                            RwV3dAdd(&p, &p, &v3);
                        }

                        RwV3dAdd(&p, &p, &v3);
                        ball->p = p;
                        ball->p.y -= 0.021f;
                        if (k < knum) {
                            c1 = v2;
                            RwV3dSub(&v3, &c1, &tp);
                            f = RwV3dDotProduct(&bv2, &v3);
                        } else {
                            f = -1.0f;
                        }
                        if (f > 0.0f) {
                            // bounce off the far rim
                            if (k < knum) {
                                UTL_InitMatrix(&mtx);
                                RwV3dCrossProduct(&axis, &up, &v3);
                                RwV3dScale(&axis, &axis, -1.0f);
                                UTL_NormalVector(&axis, &axis);
                                spd_parallel = RwV3dDotProduct(&bv, &axis);
                                RwV3dScale(&v_parallel, &axis, spd_parallel);
                                RwV3dSub(&v_cross, &bv, &v_parallel);

                                f = 0.075f - UTL_GetDistanceXZ(&ball->target, &p);
                                UTL_InitMatrix(&mtx);
                                RwMatrixRotate(&mtx, &axis, -RAD2DEG(acosf(f / 0.021f)), rwCOMBINEPRECONCAT);
                                SET_VECTOR(&v2, -v_cross.x, 0.0f, -v_cross.z);
                                UTL_Transform(&mtx, &v2, &v2);
                                if (vs + (0.075f - 0.021f) > d) {
                                    RwV3dScale(&v_out2, &v2, 0.9f);

                                    v_out2.x *= 0.5f;
                                    v_out2.y *= 2.0f;
                                    v_out2.z *= 0.5f;
                                    ball->attr = L_CUP;
                                    if (ball_dbg_disp) {
                                        // huchi: the rim. The second one: bounce
                                        printf("huchi_k = %6.4f   v2=(%f %f %f) cross=(%f %f %f) v=(%f %f %f)\n",
                                                f / 0.021f, v2.x, v2.y, v2.z, v_cross.x, v_cross.y, v_cross.z,
                                                ball->velocity.x, ball->velocity.y, ball->velocity.z);
                                        printf("跳ね(%f) （%f）(%f %f %f)\n", f / 0.021f, v2.y, v_out2.x, v_out2.y,
                                                v_out2.z);
                                    }
                                    SET_VECTOR(&v_out, 0.0f, 0.0f, 0.0f);
                                    ball->p.y += 0.005f;
                                }
                            }
                        } else {
                            ball->velocity.y = -9.8f / 30.0f / 30.0f * 0.5f * (sky_time / knum);
                        }
                        v_in.y = 0.0f;
                    }
                }
            }
        }

        f = UTL_GetSizeVector(&v_out) / vs;
        if (f > 1.0f) {
            f = 1.0f;
        }
        RwV3dScale(&ball->velocity, &ball->velocity, 1.0f - f);
        RwV3dAdd(&ball->velocity, &ball->velocity, &v_in);
        RwV3dAdd(&ball->velocity, &ball->velocity, &v_out);
        RwV3dAdd(&ball->velocity, &ball->velocity, &v_out2);
        RwV3dScale(&ball->velocity, &ball->velocity, 0.9f);

        RwV3dCrossProduct(&ball->axis, &up, &ball->prev_v);
        UTL_NormalVector(&ball->axis, &ball->axis);
        ball->rs = UTL_GetSizeVector(&ball->velocity) / (0.021f * 2.0f * M_PI) * 360.0f * 0.9f;
        return 1;
    }
    return 0;
}

/*
================
ball_CountTime
================
*/
void ball_CountTime(Ball *ball)
{
    if (ball->stat == BALL_STAT_STROKE || ball->stat == BALL_STAT_DROPPED) {
        ball->time++;
    }
}

/*
================
BALL_DbgDisp
================
*/
void BALL_DbgDisp(int sw)
{
    ball_dbg_disp = sw;
}

/*
================
BALL_Rotate
================
*/
void BALL_Rotate(Ball *ball, float k)
{
    MagMtx mtx;
    float r;

    if (ball->stat != BALL_STAT_STROKE && ball->stat != BALL_STAT_DROPPED) {
        return;
    }
    UTL_InitMatrix(&mtx);
    r = MAX(-100.0f, MIN(100.0f, ball->rs * k));
    RwMatrixRotate(&mtx, &ball->axis, r, rwCOMBINEPRECONCAT);
    UTL_RotateZXY(&mtx, &ball->r);
    UTL_GetMatrixAngle(&mtx, &ball->r);
}

/*
================
ball_SetRsSynchroV
================
*/
void ball_SetRsSynchroV(Ball *ball)
{
    static MagVec up = { 0.0f, 1.0f, 0.0f };
    MagVec v;

    SET_VECTOR(&v, ball->velocity.x, 0.0f, ball->velocity.z);
    RwV3dCrossProduct(&ball->axis, &up, &v);
    UTL_NormalVector(&ball->axis, &ball->axis);
    ball->rs = UTL_GetSizeVectorXZ(&v) / (0.021f * 2.0f * M_PI) * 360.0f * 0.9f;
}
