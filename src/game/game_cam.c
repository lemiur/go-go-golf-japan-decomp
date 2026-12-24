// game_cam.c -- the cameras of a hole
//
// game_CamSwitch follows the shot and picks a camera by its number in game_calg_func_tbl. CALG_Exec then runs that
// function every frame. A camera sets itself up while calg->mode is 0, says in calg->watch how to look and has the
// zoom in calg->wk[0]. calg->wk_v3 is often just a set of counters.
//
// Only the numbers 0 to 3, 5, 7, 8, 45, 46 and 58 to 64 are ever picked. The names of the others tell when they were
// meant for, and game_SetCalgNo has them as text: I at the impact, F in flight and L for the landing, with the lie
// (Rf, Bk, Fo, Pat) or the shot (Draw, Fade, Stra). guess: FI and FW are irons and woods.
//
// Times are in frames, 30 a second. Lengths written as 830.0f * 0.914f / 1000.0f are thousandths of a yard; 0.914 m is
// a yard. The camXX00 variables are the cameras' settings, a set for each. Many aren't used.

// RULE-EXCEPTION: R25, the original called timeScaleSet without a prototype: game_CamFSmple0 and game_CamFlyNormal pass
// the number as a double in $a0. functions.h has a prototype, so the function gets another name while the headers are read
#define timeScaleSet timeScaleSet_with_prototype
#include "common.h"
#undef timeScaleSet

enum {
    GAME_CAM_PHASE_INIT, GAME_CAM_PHASE_ADDRESS, GAME_CAM_PHASE_IMPACT, GAME_CAM_PHASE_FLY,
    GAME_CAM_PHASE_LAND, GAME_CAM_PHASE_BALLSTOP, GAME_CAM_PHASE_END
};

MagVec dv = { 0.8f, 0.7f, 1.8f };
static MagVec first_pos;
static MagVec last_pos;
static MagVec camera_pos2;
static int first_time;
static int last_time;
static int inner_step;

/*
================
game_CamGetBallDelayPos

Empty, and not called
================
*/
void game_CamGetBallDelayPos(MagVec *pos, float delay_time)
{
}

/*
================
game_CamGetTraceBallDelayPos

BUG: meant to give the position of the ball t frames from now (rounded away from 0), as its callers use it. It never
sets pos, and moves the ball itself to that frame instead
================
*/
void game_CamGetTraceBallDelayPos(MagVec *pos, float t, Ball *ball)
{
    TRC_PlayBall(0, ball->time + (int) (t + SIGN(t) * 0.999f), ball, ball);
}

/*
================
game_CamGetTraceBallVelocity

Empty, and not called
================
*/
void game_CamGetTraceBallVelocity(MagVec *vel, int idx)
{
}

/*
================
game_CamCheckGroundLevel

Returns the height of the ground at p, plus 0.1. Looks for it within 1 above and below p, then 10, then 30, then
everywhere, and at last a little beside p. Returns 50 if there is none
================
*/
float game_CamCheckGroundLevel(MagVec *p)
{
    float high;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec checkPosHigher;
    MagVec checkPosLower;
    Cls tmpCls;

    checkPosHigher = *p;
    checkPosLower = *p;
    checkPosLower.y -= 1.0f;

    checkPosLower.y = MAX(checkPosLower.y, -10.0f);
    checkPosHigher.y += 1.0f;
    tmpCls.tri = NULL;
    tmpCls.layer = NULL;
    if (CLS_HitCheck(&tmpCls, &checkPosHigher, &checkPosLower) == 1) {
        return tmpCls.APos.y + 0.1f;
    }

    checkPosHigher = *p;
    checkPosLower = *p;
    tmpCls.tri = NULL;
    tmpCls.layer = NULL;
    checkPosLower.y -= 10.0f;
    checkPosLower.y = MAX(checkPosLower.y, -10.0f);
    checkPosHigher.y += 10.0f;
    if (CLS_HitCheck(&tmpCls, &checkPosHigher, &checkPosLower) == 1) {
        return tmpCls.APos.y + 0.1f;
    }

    checkPosHigher = *p;
    checkPosLower = *p;
    checkPosLower.y -= 30.0f;
    checkPosLower.y = MAX(checkPosLower.y, -10.0f);
    checkPosHigher.y += 30.0f;
    tmpCls.tri = NULL;
    tmpCls.layer = NULL;
    if (CLS_HitCheck(&tmpCls, &checkPosHigher, &checkPosLower) == 1) {
        return tmpCls.APos.y + 0.1f;
    }

    checkPosHigher = *p;
    checkPosLower = *p;
    checkPosLower.y = -5.0f;
    checkPosHigher.y = 500.0f;
    tmpCls.tri = NULL;
    tmpCls.layer = NULL;
    if (CLS_HitCheck(&tmpCls, &checkPosHigher, &checkPosLower) == 1) {
        return tmpCls.APos.y + 0.1f;
    }

    checkPosHigher = *p;
    checkPosLower = *p;
    checkPosLower.y = -5.0f;
    checkPosHigher.y = 500.0f;
    checkPosLower.x += 0.1f;
    checkPosHigher.x += 0.1f;
    tmpCls.tri = NULL;
    tmpCls.layer = NULL;
    if (CLS_HitCheck(&tmpCls, &checkPosHigher, &checkPosLower) == 1) {
        return tmpCls.APos.y + 0.1f;
    }

    return 50.0f;
}

/*
================
game_CamCheckGroundCamera

Lifts p to 0.7 above game_CamCheckGroundLevel if it is lower
================
*/
void game_CamCheckGroundCamera(MagVec *p)
{
    float high;

    high = game_CamCheckGroundLevel(p);

    high += 0.7f;

    if (p->y < high) {
        p->y = high;
    }
}

/*
================
game_CamAvoidCantWatchTarget

Lifts pos by 0.1 up to 50 times, until nothing is between it and target any more, and then by another 0.2
================
*/
void game_CamAvoidCantWatchTarget(MagVec *pos, MagVec target)
{
    MagVec camCheckPos;
    int loop;

    camCheckPos = target;
    camCheckPos.y += 0.1;
    for (loop = 0; loop < 50; loop++) {
        if (!CLS_HitCheck(NULL, pos, &camCheckPos)) {
            break;
        }
        pos->y += 0.1f;
    }
    if (loop) {
        pos->y += 0.2f;
    }
}

/*
================
game_CamSetView

Looks along the direction of the shot plus theta, from lenP away from pos to lenR away from it.

The z parts have the whole length with the sign of the angle, where game_CamSetView0 has the sine. guess: a bug
================
*/
void game_CamSetView(Calg *calg, float theta, float lenR, float lenP, MagVec *pos, BOOL groundCheck)
{
    MagVec vector;
    MagVec pb;
    MagVec p;
    MagVec rb;
    MagVec t;
    float t0 = CAM_PLYR(calg)->swing.theta + theta;

    if (t0 >= 180.0f) {
        t0 -= 360.0f;
    }
    if (t0 <= -180.0f) {
        t0 += 360.0f;
    }
    SET_VECTOR(&rb, lenR * cosf(DEG2RAD(t0)), 0.0f, -lenR * SIGN(t0));
    SET_VECTOR(&pb, lenP * cosf(DEG2RAD(t0)), 0.0f, -lenP * SIGN(t0));

    vector = *pos;
    RwV3dAdd(&t, pos, &rb);
    RwV3dAdd(&p, pos, &pb);
    if (groundCheck) {
        game_CamCheckGroundCamera(&p);
    }
    calg->watch.t = t;
    calg->watch.p = p;
    UTL_SetDefaultFocus(calg->cam);
    CALG_SetCamByView(calg);
}

/*
================
game_CamSetView0

Looks from the point lenP away from pos, in the direction theta1, to the one lenR away from tgt, in the direction
theta. Both angles count from the direction of the shot: 90 is where the ball goes, 270 is behind it, 0 and 180 are
the sides
================
*/
void game_CamSetView0(Calg *calg, float theta, float theta1, float lenR, float lenP, MagVec *tgt, MagVec *pos,
        BOOL groundCheck)
{
    MagVec pb;
    MagVec p;
    MagVec rb;
    MagVec t;
    float t0 = CAM_PLYR(calg)->swing.theta + theta;
    float t1 = CAM_PLYR(calg)->swing.theta + theta1;

    SET_VECTOR(&rb, lenR * cosf(DEG2RAD(t0)), 0.0f, -lenR * sinf(DEG2RAD(t0)));

    SET_VECTOR(&pb, lenP * cosf(DEG2RAD(t1)), 0.0f, -lenP * sinf(DEG2RAD(t1)));

    RwV3dAdd(&t, tgt, &rb);
    RwV3dAdd(&p, pos, &pb);
    if (groundCheck) {
        game_CamCheckGroundCamera(&p);
    }
    calg->watch.t = t;
    calg->watch.p = p;
    UTL_SetDefaultFocus(calg->cam);
    CALG_SetCamByView(calg);
}

/*
================
game_WatchInDirectedScreen

Not called. Looks as prevWatch does. If the target of nextWatch is then outside a rectangle of the screen, goes over
to nextWatch, with a target between the two
================
*/
void game_WatchInDirectedScreen(Calg *calg, CalgWatch nextWatch, CalgWatch prevWatch, float screen_u, float screen_v,
        float screen_w, float screen_h)
{
    MagVec target2DPos;
    float screenCenterX;
    float screenCenterY;
    float xOfsPercentage;
    float yOfsPercentage;
    float targetOfs;

    screenCenterX = (screen_u + screen_w) / 2.0f;
    screenCenterY = (screen_v + screen_h) / 2.0f;

    calg->watch = prevWatch;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);

    UTL_Trans2D(&target2DPos, &nextWatch.t);

    if (target2DPos.x + 640.0f < screen_u || target2DPos.x + 640.0f > screen_u + screen_w
            || target2DPos.y + 448.0f < screen_v || target2DPos.y + 448.0f > screen_v + screen_h) {
        xOfsPercentage = fabs((target2DPos.x - screenCenterX) / screen_w);
        yOfsPercentage = fabs((target2DPos.y - screenCenterY) / screen_h);
        targetOfs = MAX(xOfsPercentage, yOfsPercentage);
        nextWatch.t.x = (nextWatch.t.x * (targetOfs - 1.0f) + prevWatch.t.x) / targetOfs;

        nextWatch.t.y = (nextWatch.t.y * (targetOfs - 1.0f) + prevWatch.t.y) / targetOfs;

        nextWatch.t.z = (nextWatch.t.z * (targetOfs - 1.0f) + prevWatch.t.z) / targetOfs;
    } else {
        nextWatch = prevWatch;
    }

    calg->watch = nextWatch;
}

float camAD0aa = -2.0f;
float camAD0bb = 0.7f;
float camAD0cc = 0.7f;
float camAD0dd = -5.0f;
float camAD0oo = -0.125f;
float camAD0ee = 20.0f;
float camAD0mm = 0.15f;
float camAD0ff = 0.5f;
float camAD0gg = -5.0f;
float camAD0hh = 0.7f;
float camAD0ii = 0.7f;
float camAD0jj = -9.0f;
float camAD0kk = 50.0f;
float camAD0ll = 0.0f;
float camAD0nn = 10.0f;
float camAD0pp = 1.0f;

/*
================
game_CamAdr

Camera 0, the address. Works out three views for each suggested target: from far behind the ball and above, from close
behind it, and from where the ball will land. game->adrsViewSlct picks one, and a change moves the camera there in 0.6
seconds, or 0.4 on the green
================
*/
void game_CamAdr(Calg *calg)
{
    static int prevSpntSlct;
    static int prevAdrsViewSlct;
    static CalgWatch adrsViewWatch[3][3];
    static int shotPViewStep;
    static BOOL initAdrViewFlg = 0;
    MagVec vecBallToSpnt;
    MagVec vecBallToSpntNormal;
    MagVec vecBallToCup;    // unused in the original as well: the debug info and the stack frame have it
    MagVec vecSpntToCup;    // unused as well
    MagVec vecNormalViewVec;
    MagVec ballStopPos;
    MagVec ballDropPos;
    MagVec tmpVec;    // unused as well
    Plyr *plyr;
    GameInfo *game;
    Cls spntCls;    // unused as well
    int loop;
    float spntPosHeight;

    plyr = CAM_PLYR(calg);
    game = CAM_GAME(calg);

    switch (calg->mode) {
    case 0:
        if (game->phase < GAME_PHASE_PL_INIT) {
            return;
        }

        calg->mode++;
        // fall through
    case 1:
        initAdrViewFlg = 1;
        prevSpntSlct = plyr->spnt_slct;
        shotPViewStep = 0;
        prevAdrsViewSlct = game->adrsViewSlct;

        for (loop = 0; loop < plyr->spnt_num; loop++) {
            ballStopPos = plyr->spnt[loop].swing.ball.stop_p;
            ballDropPos = plyr->spnt[loop].swing.ball.drop_p;

            RwV3dSub(&vecBallToSpnt, &ballStopPos, &plyr->ball.p);

            spntPosHeight = game_CamCheckGroundLevel(&ballStopPos);

            UTL_NormalVector(&vecBallToSpntNormal, &vecBallToSpnt);
            vecNormalViewVec.x = -sinf(DEG2RAD(plyr->spnt[loop].swing.theta));
            vecNormalViewVec.x = (vecNormalViewVec.x + vecBallToSpntNormal.x) / 2.0f;
            vecNormalViewVec.z = -cosf(DEG2RAD(plyr->spnt[loop].swing.theta));
            vecNormalViewVec.z = (vecNormalViewVec.z + vecBallToSpntNormal.z) / 2.0f;
            UTL_MoveVectorSclXZ(&adrsViewWatch[loop][1].p, &vecNormalViewVec, &plyr->ball.p, camAD0aa);

            adrsViewWatch[loop][1].p.y = plyr->ball.p.y + camAD0bb;
            adrsViewWatch[loop][1].t = plyr->ball.p;
            adrsViewWatch[loop][1].t.y = plyr->ball.p.y + camAD0cc;

            UTL_MoveVectorSclXZ(&adrsViewWatch[loop][0].p, &vecBallToSpnt, &plyr->ball.p,
                    UTL_GetSizeVectorXZ(&vecBallToSpnt) * camAD0oo + camAD0dd);

            adrsViewWatch[loop][0].p.y += UTL_GetSizeVectorXZ(&vecBallToSpnt) * camAD0mm + camAD0ee;

            adrsViewWatch[loop][0].t = ballStopPos;
            adrsViewWatch[loop][0].t.y = plyr->ball.p.y + camAD0ff;

            if (plyr->ball.shot_attr == L_GREEN || plyr->ball.shot_attr == L_GREENEDGE
                    || UTL_GetSizeVectorXZ(&vecBallToSpnt) < 30.0f) {
                if (UTL_GetDistance(&plyr->ball.p, &ballStopPos) > UTL_GetDistance(&plyr->ball.p, &ballDropPos)
                        || plyr->ball.shot_attr == L_GREEN || plyr->ball.shot_attr == L_GREENEDGE) {
                    UTL_MoveVectorSclXZ(&adrsViewWatch[loop][2].p, &vecBallToSpnt, &ballStopPos, 2.0f);
                } else {
                    UTL_MoveVectorSclXZ(&adrsViewWatch[loop][2].p, &vecBallToSpnt, &ballDropPos, 3.0f);
                }

                adrsViewWatch[loop][2].t = plyr->ball.p;
            } else {
                UTL_MoveVectorSclXZ(&adrsViewWatch[loop][2].p, &vecBallToSpnt, &plyr->spnt[loop].swing.ball.stop_p,
                        -20.0f);

                adrsViewWatch[loop][2].p.y += 4.0f;

                UTL_MoveVectorSclXZ(&adrsViewWatch[loop][2].t, &vecBallToSpnt, &adrsViewWatch[loop][2].p, 1.0f);

                adrsViewWatch[loop][2].t.y -= 0.01f;
            }
        }
        calg->wk[3] = 0.0f;
        calg->mode++;
        calg->watch.p = adrsViewWatch[0][1].p;
        calg->watch.t = adrsViewWatch[0][1].t;
        break;
    case 2:
        if (prevSpntSlct != plyr->spnt_slct || prevAdrsViewSlct != game->adrsViewSlct) {
            initAdrViewFlg = 0;

            calg->wk_v0 = calg->watch.p;
            calg->wk_v1 = adrsViewWatch[plyr->spnt_slct][game->adrsViewSlct].p;

            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = adrsViewWatch[plyr->spnt_slct][game->adrsViewSlct].t;

            UTL_SetDefaultFocus(calg->cam);
            calg->wk[1] = 1.0f;
            calg->wk[2] = 1.0f;

            calg->timer = 0;
            if (plyr->ball.shot_attr == L_GREEN) {
                calg->wk[3] = 0.4f;
            } else {
                calg->wk[3] = 0.6f;
            }
        }
        prevSpntSlct = plyr->spnt_slct;
        prevAdrsViewSlct = game->adrsViewSlct;
        if (calg->wk[3] > 0.0f && calg->timer < calg->wk[3] * 30.0f) {
            if (plyr->ball.shot_attr == L_GREEN && game->adrsViewSlct == GAME_ADRSVIEW_SHTPOINT) {
                CALG_MoveLinearFromNowWatch(calg);    // the same in both cases
            } else {
                CALG_MoveLinearFromNowWatch(calg);
            }
        }
        break;
    }
    game_CamCheckGroundCamera(&calg->watch.p);
    game_CamCheckGroundCamera(&calg->watch.t);

    calg->wk[0] = camAD0pp;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camBSaa = 170.0f;
float camBSbb = 10.0f;
float camBScc = 2.0f;
float camBSdd = 2.5f;
float camBShh = 1.0f;
float camBSii = -0.2f;
float camBSjj = 0.8f;

/*
================
game_CamBackSwingStart

Camera 1, the start of the back swing. Moves around the player to a place at the side
================
*/
void game_CamBackSwingStart(Calg *calg)
{
    MagVec addVec;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Plyr *plyr;
    Ball *ball;
    MagVec WatchT;

    plyr = CAM_PLYR(calg);
    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->timer = 18;    // 0.6 seconds: the first part of the way is left out

        calg->wk_v0 = calg->watch.p;

        calg->wk[1] = 1.0f;

        WatchT = CAM_PLYR(calg)->p;
        WatchT.x += -sinf(DEG2RAD(CAM_PLYR(calg)->swing.theta)) * -2.0f * sinf(DEG2RAD(CAM_PLYR(calg)->swing.GrThetaZ));

        WatchT.z += -cosf(DEG2RAD(CAM_PLYR(calg)->swing.theta)) * -2.0f * sinf(DEG2RAD(CAM_PLYR(calg)->swing.GrThetaZ));

        game_CamSetView0(calg, camBSaa, camBSbb, camBScc, camBSdd, &WatchT, &CAM_PLYR(calg)->p, 1);

        calg->watch.p.y += camBSii;
        calg->watch.t.y += plyr->p.y - ball->p.y + camBSjj;

        game_CamAvoidCantWatchTarget(&calg->watch.p, ball->p);

        calg->wk_v1 = calg->watch.p;
        calg->wk_v2 = calg->watch.t;
        calg->wk_v3 = calg->watch.t;
        calg->wk[2] = 1.0f;
        calg->wk[3] = 1.0f;
        calg->mode++;
    }
    CALG_MoveRotate(calg);
}

/*
================
game_CamBackSwing

Camera 2, the back swing. Stays where the last camera was
================
*/
void game_CamBackSwing(Calg *calg)
{
    CALG_SetCamByView(calg);
}

/*
================
game_CamDownSwing

Camera 3, the down swing. Lowers the point it looks at, and lets it go along with the ball from its third frame on
================
*/
void game_CamDownSwing(Calg *calg)
{
    Ball *ball;

    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->wk_v1 = calg->watch.p;
        calg->wk_v3 = calg->watch.t;
        calg->wk_v3.y -= 0.5f;
        calg->wk[3] = 0.6f;
        calg->mode++;
    }

    if (calg->wk[3] * 30.0f > calg->timer) {
        CALG_MoveLinearFromNowWatch(calg);
    }

    if (ball->time >= 3) {
        UTL_MoveVectorSclXZ(&calg->watch.t, &ball->velocity, &calg->watch.t, 0.1f);
    }
    CALG_SetCamByView(calg);
}

float camIF0aa = -50.0f;
float camIF0bb = 0.1f;
float camIF0cc = 1.0f;
float camIF0dd = 7.0f;
float camIF0ee = 0.0f;
float camIF0ff = 0.1f;

/*
================
game_CamIFaway0

Camera 4. Close to the ball, at its height
================
*/
void game_CamIFaway0(Calg *calg)
{
    Ball *ball;

    ball = CAM_BALL(calg);
    if (calg->mode == 0) {
        game_CamSetView(calg, camIF0aa, camIF0bb, camIF0cc, &ball->p, 1);
        calg->wk[0] = camIF0dd;
        calg->watch.t.y = ball->p.y + camIF0ee;
        calg->watch.p.y = ball->p.y + camIF0ff;
        calg->mode++;
    }

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

static float camIF1aa = 70.0f;
static float camIF1bb = 290.0f;
static float camIF1cc = 2.0f;
static float camIF1dd = 3.0f;
static float camIF1ee = 1.0f;
static float camIF1ff = 6.0f;
static float camIF1gg = 0.0f;
static float camIF1hh = 1.6f;
static float camIF1ii = 0.6f;
static float camIF1jj = 0.01f;
static float camIF1kk = 0.05f;

/*
================
game_CamIFaway1

Camera 5, the normal camera at the impact. Moves towards the ball.

BUG: RwV3dScale takes its factor three times, so count goes up by 3 each frame and is a different one for x, y and z
================
*/
void game_CamIFaway1(Calg *calg)
{
    static int count;
    MagVec addVec;

    if (calg->mode == 0) {
        calg->wk[0] = camIF1hh;
        calg->mode++;
        count = 0;
    }

    game_CamSetView0(calg, camIF1aa, camIF1bb, camIF1cc, camIF1dd, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);

    RwV3dSub(&addVec, &CAM_BALL(calg)->p, &calg->watch.p);
    UTL_NormalVector(&addVec, &addVec);
    RwV3dScale(&addVec, &addVec, count++ * camIF1jj * 30.0f / 30.0f);    // 30.0f / 25.0f in Europe
    RwV3dAdd(&calg->watch.p, &calg->watch.p, &addVec);

    UTL_SetFocus(calg->cam, calg->wk[0]);
    if (calg->wk[0] < camIF1ff) {
        calg->wk[0] += camIF1gg;
    }
    calg->watch.t.y += camIF1ee;
    calg->watch.p.y -= camIF1ii;
    CALG_SetCamByView(calg);
}

float camIBS0aa = 130.0f;
float camIBS0bb = 1.0f;
float camIBS0cc = 1.0f;
float camIBS0dd = 7.0f;
float camIBS0ee = 0.0f;
float camIBS0ff = 1.0f;

/*
================
game_CamIBestshot0

Camera 6. Looks at the ball from the place where it will be 2 frames after the impact
================
*/
void game_CamIBestshot0(Calg *calg)
{
    Ball *ball;
    Plyr *plyr;

    plyr = CAM_PLYR(calg);
    ball = CAM_BALL(calg);
    if (calg->mode == 0) {
        calg->watch.p = *TRC_PlayPos(plyr->spnt_slct, 2);
        calg->watch.t = ball->p;

        calg->wk[0] = camIBS0dd;
        calg->mode++;
    }

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camIBS1aa = 10.0f;
float camIBS1bb = 0.1f;
float camIBS1cc = 0.05f;
float camIBS1dd = 1.0f;

/*
================
game_CamIBestshot1

Camera 7, a best shot. Flies ahead of the ball and looks back at the place of the shot
================
*/
void game_CamIBestshot1(Calg *calg)
{
    static int count;
    MagVec watchPVec;
    Ball *ball;

    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->wk[0] = camIBS1aa;
        calg->mode++;
        count = 0;
    }

    RwV3dSub(&watchPVec, &ball->p, &ball->shot_p);
    UTL_MoveVectorScl(&calg->watch.p, &watchPVec, &CAM_BALL(calg)->p, camIBS0bb);    // guess: camIBS1bb was meant
    calg->watch.p.y += camIBS1cc;

    calg->watch.t = ball->shot_p;

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camIBS2aa = 1.0f;
float camIBS2bb = 1.0f;
float camIBS2cc = 1.0f;
float camIBS2ee = -1.1f;
float camIBS2ss = 0.8f;
float camIBS2jj = -1.0f;
float camIBS2kk = 40.0f;
float camIBS2ll = 3.0f;
float camIBS2mm = 0.2f;
float camIBS2nn = 10.0f;
float camIBS2oo = 3.0f;
float camIBS2pp = 3.0f;
float camIBS2qq = 10.0f;
float camIBS2rr = 1.0f;

/*
================
game_CamIBestshot2

Camera 8, a best shot from the tee of a par 5. Starts beside the player, goes along the direction of the shot and
rises.

guess: a bug. wk[3] is in seconds, but gets a number of frames here, so the camera covers only a small part of its way
================
*/
void game_CamIBestshot2(Calg *calg)
{
    static MagVec watchPVec;
    static MagVec swingVec;
    Ball *ball;
    Plyr *plyr;

    plyr = CAM_PLYR(calg);
    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->wk[0] = camIBS2aa;

        watchPVec.x = -sinf(DEG2RAD(plyr->swing.theta - 90.0f));
        watchPVec.z = -cosf(DEG2RAD(plyr->swing.theta - 90.0f));
        UTL_MoveVectorScl(&calg->watch.p, &watchPVec, &plyr->p, camIBS2bb);
        swingVec.x = -sinf(DEG2RAD(plyr->swing.theta));
        swingVec.z = -cosf(DEG2RAD(plyr->swing.theta));
        UTL_MoveVectorSclXZ(&calg->watch.p, &swingVec, &calg->watch.p, camIBS2ee);
        if (plyr->pd->no == GOLF_PLAYER_REIKO || plyr->pd->no == GOLF_PLAYER_LILY) {
            calg->watch.p.y = plyr->p.y + camIBS2ss;
        } else {
            calg->watch.p.y = plyr->p.y + camIBS2cc;
        }
        UTL_MoveVectorSclXZ(&calg->watch.t, &watchPVec, &calg->watch.p, camIBS2jj);
        calg->watch.t.y = calg->watch.p.y;

        UTL_MoveVectorSclXZ(&calg->wk_v1, &swingVec, &calg->watch.p, camIBS2kk);
        calg->wk_v1.y = calg->watch.p.y + camIBS2ll;
        UTL_MoveVectorSclXZ(&calg->wk_v3, &watchPVec, &calg->wk_v1, camIBS2jj);
        calg->wk_v3.y = calg->wk_v1.y + camIBS2qq;
        calg->wk[3] = camIBS2mm * 30.0f;
        calg->mode++;
    }

    if (calg->mode == 1 && calg->timer == camIBS2mm * 30.0f) {
        UTL_MoveVectorSclXZ(&calg->wk_v1, &swingVec, &calg->watch.p, camIBS2nn);
        calg->wk_v1.y = calg->watch.p.y + camIBS2oo;
        UTL_MoveVectorSclXZ(&calg->wk_v3, &watchPVec, &calg->wk_v1, camIBS2jj);
        calg->wk_v3.y = calg->wk_v1.y + camIBS2rr;
        calg->wk[3] = camIBS2pp * 30.0f;
        calg->timer = 0;
    }

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_MoveLinearFromNowWatch(calg);
}

/*
================
game_CamIRf0

Camera 9
================
*/
void game_CamIRf0(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 180.0f, -0.83f, 2.0f, &CAM_BALL(calg)->p, 1);
        calg->watch.t = CAM_BALL(calg)->p;
        calg->wk[0] = 5.0f;
        calg->mode++;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIRf1

Camera 10. From where the ball will stop
================
*/
void game_CamIRf1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;
        calg->wk_v3.y = 0.0f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    calg->watch.p = CAM_BALL(calg)->stop_p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIRf2

Camera 11. Looks down more and more
================
*/
void game_CamIRf2(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView0(calg, 270.0f, 190.0f, 0.5f, 0.02f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    calg->wk_v3.y = 0.1f;
    calg->watch.t.y -= calg->wk_v3.y * 1.5f;
    calg->watch.p.y -= calg->wk_v3.y / 3.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIRf3

Camera 12. mode stays 1, so of the five parts only the first ever runs
================
*/
void game_CamIRf3(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 300.0f, 1.0f, 2.0f, &CAM_PLYR(calg)->p, 1);
        calg->wk[0] = 3.0f;
        calg->mode++;
    }
    if (calg->mode < 10) {
        calg->wk_v3.y = 0.1f;
        calg->watch.t.y -= calg->wk_v3.y * 1.5f;
        calg->watch.p.y -= calg->wk_v3.y / 3.0f;
    } else if (calg->mode < 13) {
        game_CamSetView0(calg, 10.0f, 0.3f, 0.5f, 2.0f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
        calg->watch.t.y -= 1.5f;
    } else if (calg->mode < 15) {
        game_CamSetView0(calg, 170.0f, 0.3f, 0.5f, 2.0f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
        calg->watch.t.y -= 1.5f;
    } else if (calg->mode < 17) {
        game_CamSetView0(calg, 50.0f, 0.3f, 0.5f, 2.0f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
        calg->watch.t.y -= 1.5f;
    } else {
        game_CamSetView0(calg, 0.0f, 0.3f, 0.001f, 2.0f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
        calg->watch.t.y -= 1.5f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIBk0

Camera 13
================
*/
void game_CamIBk0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;
        calg->watch.t = CAM_BALL(calg)->shot_p;
        game_CamSetView(calg, 0.0f, -0.83f, 2.0f, &CAM_BALL(calg)->p, 1);
        calg->mode++;
    }
    if (CAM_PLYR(calg)->swing.frame >= CAM_PLYR(calg)->swing.frame_impact) {
        calg->watch.p = *TRC_PlayBall(0, 8, NULL, NULL);
    }
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] += 2.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIBk1

Camera 14. mode stays 1, so the second part never runs
================
*/
void game_CamIBk1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.y = 0.0f;
        calg->wk_v3.x = 320.0f;
        calg->wk_v3.z = 0.3f;
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    if (calg->mode < 10) {
        calg->wk_v3.y += 200.0f;
        calg->wk_v3.z -= 0.05;
    } else if (calg->mode < 18) {
        calg->wk_v3.y -= 200.0f;
        calg->wk_v3.z += 0.025;
    }
    if (calg->wk_v3.x > 270.0f) {
        calg->wk_v3.x -= 1.0f;
    }
    game_CamSetView0(calg, 180.0f, calg->wk_v3.x, calg->wk_v3.y, 2.0f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
    calg->watch.t.y -= calg->wk_v3.z;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIBk2

Camera 15
================
*/
void game_CamIBk2(Calg *calg)
{
    game_CamSetView0(calg, 270.0f, 180.0f, 500.0f, 2.0f, &CAM_PLYR(calg)->p, &CAM_PLYR(calg)->p, 1);
    calg->wk[0] = 2.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
}

/*
================
game_CamIWater0

Camera 16
================
*/
void game_CamIWater0(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 280.0f, -0.83f, 0.0005f, &CAM_BALL(calg)->p, 1);
        calg->watch.t = CAM_BALL(calg)->p;
        calg->wk[0] = 1.4f;
        calg->watch.p.y += 4.0f;
        calg->mode++;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIWater1

Camera 17
================
*/
void game_CamIWater1(Calg *calg)
{
    game_CamSetView(calg, 190.0f, -0.83f, 2.0f, &CAM_PLYR(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] = 1.4f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIFo0

Camera 18
================
*/
void game_CamIFo0(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 0.0f, -830.0f * 0.914f / 1000.0f, 2.0f, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y += 0.5f;
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIFo1

Camera 19. Tilted by 10 degrees, goes a part of the way around the ball
================
*/
void game_CamIFo1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 10.0f;
        calg->wk_v3.x = 300.0f;
        calg->wk_v3.y = 0.13f;
        calg->mode++;
    }
    game_CamSetView0(calg, calg->wk_v3.x - 180.0f, calg->wk_v3.x, 300.0f * 0.914f / 1000.0f, 0.5f,
            &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-10.0f)), cosf(DEG2RAD(-10.0f)), 0.0f);
    calg->watch.p.y += calg->wk_v3.y;
    if (calg->wk_v3.x < 359.0f) {
        calg->wk_v3.x += 2.0f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamIPat0

Camera 20
================
*/
void game_CamIPat0(Calg *calg)
{
    MagVec camCheckPos;    // unused in the original as well: the debug info and the stack frame have it

    if (calg->mode == 0) {
        game_CamSetView(calg, -90.0f, 1.0f * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, 1);
        calg->wk[0] = 2.0f;
        calg->watch.t = CAM_BALL(calg)->p;
        calg->watch.p.y = MAX(calg->watch.p.y, CAM_BALL(calg)->p.y);
        calg->watch.p.y += 0.3f;
        game_CamAvoidCantWatchTarget(&calg->watch.p, CAM_BALL(calg)->p);
        calg->mode++;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIDraw0

Camera 21. From below the highest point of the flight, tilted by 10 degrees
================
*/
void game_CamFIDraw0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 9.0f;
        calg->mode++;
    }
    game_CamSetView0(calg, 180.0f, 270.0f, 500.0f, 0.5f, &CAM_PLYR(calg)->p, &CAM_BALL(calg)->top, 1);
    calg->watch.p.y -= 0.5f;
    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-10.0f)), cosf(DEG2RAD(-10.0f)), 0.0f);
    if (calg->wk[0] > 3.0f) {
        calg->wk[0] -= 0.2f;
    } else if (calg->wk[0] > 1.0f) {
        calg->wk[0] -= 0.02f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIDraw1

Camera 22. Only sets the zoom
================
*/
void game_CamFIDraw1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->mode++;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
}

/*
================
game_CamFIDraw2

Camera 23. mode stays 1, so only the first of the four parts ever runs
================
*/
void game_CamFIDraw2(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 7.0f;
        calg->wk_v3.x = 500.0f;
        calg->mode++;
    }
    if (calg->mode < 30) {
        game_CamSetView0(calg, 80.0f, 90.0f, calg->wk_v3.x / 10.0f, 0.15f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y -= 0.02f;
        calg->wk_v3.x -= 15.0f;
    } else if (calg->mode < 50) {
        game_CamSetView0(calg, 80.0f, 90.0f, calg->wk_v3.x / 10.0f, 0.15f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y -= 0.02f;
        calg->wk_v3.x += 40.0f;
    } else if (calg->mode < 70) {
        game_CamSetView0(calg, 80.0f, 90.0f, calg->wk_v3.x / 10.0f, 0.15f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y -= 0.02f;
        calg->wk_v3.x -= 40.0f;
    } else {
        game_CamSetView0(calg, 80.0f, 90.0f, calg->wk_v3.x / 10.0f, 0.15f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y -= 0.02f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIFade0

Camera 24. mode stays 1, so the second part, upside down, never runs
================
*/
void game_CamFIFade0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;
        calg->mode++;
    }
    if (calg->mode < 30) {
        game_CamSetView(calg, 0.0f, 1.0f, 3.0f, &CAM_BALL(calg)->p, 1);
        calg->wk[0] += 0.2f;
        calg->wk_v3.y = 0.0f;
    } else if (calg->mode < 60) {
        game_CamSetView(calg, 180.0f, 1.0f, 3.0f, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y += calg->wk_v3.y;
        if (calg->wk[0] > 1.0f) {
            calg->wk[0] -= 0.4f;
        }
        calg->wk_v3.y += 0.01;
        SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(180.0f)), cosf(DEG2RAD(180.0f)), 0.0f);
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIFade1

Camera 25. At the highest point of the flight
================
*/
void game_CamFIFade1(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 270.0f, 1.0f, 0.5f, &CAM_BALL(calg)->top, 1);
        calg->wk[0] = 6.0f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIFade2

Camera 26. Near the place where the ball will come down
================
*/
void game_CamFIFade2(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 280.0f, 1.0f, 1.0f, &CAM_BALL(calg)->drop_p, 1);
        calg->watch.t = CAM_BALL(calg)->p;
        calg->wk[0] = 16.0f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFIStra0

Camera 27
================
*/
void game_CamFIStra0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 500.0f;
        calg->wk_v1 = CAM_BALL(calg)->p;
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    if (calg->mode < 50) {
        game_CamSetView0(calg, 270.0f, 270.0f, calg->wk_v3.x / 100.0f, 1.5f, &CAM_BALL(calg)->p, &calg->wk_v1, 1);
        calg->wk_v3.x -= 200.0f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
}

/*
================
game_CamFIStra1

Camera 28. Goes from behind the highest point of the flight to the front of it
================
*/
void game_CamFIStra1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 270.0f;
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    game_CamSetView0(calg, calg->wk_v3.x, calg->wk_v3.x, 5.0f, 0.015f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->top, 1);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    if (calg->wk_v3.x != 90.0f) {
        calg->wk_v3.x += 1.8;
        if (calg->wk_v3.x >= 360.0f) {
            calg->wk_v3.x -= 360.0f;
        } else if (calg->wk_v3.x > 90.0f && calg->wk_v3.x < 270.0f) {
            calg->wk_v3.x = 90.0f;
        }
    }
    if (calg->wk_v3.x > 270.0f) {
        calg->wk[0] += 0.2f;
    } else {
        if (calg->wk[0] > 1.0f) {
            calg->wk[0] -= 0.2f;
        }
    }
}

/*
================
game_CamFIStra2

Camera 29. From the place where the ball will come down
================
*/
void game_CamFIStra2(Calg *calg)
{
    calg->wk[0] = 20.0f;

    game_CamSetView(calg, 0.0f, 0.01f, 0.01f, &CAM_BALL(calg)->drop_p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camFS0aa = 0.5f;
float camFS0bb = 1.0f;
float camFS0cc = 5.0f;
MagVec camFS0dd = { 20.0f, 0.0f, 20.0f };
float camFS0ee = 2.0f;
float camFS0ff = 4.2f;

/*
================
game_CamFSmple0

Camera 61, a best shot in flight. From ahead of the ball it goes in half a second to a place two thirds of the way
along the flight, and stays there. (calg->timer goes up twice a frame, here and in CALG_Exec.)

That place: a line between the ball's places at a third and at two thirds of this camera's time is moved until it is
nearest to the highest point. Its end, moved by camFS0dd in the direction of the flight, is the place
================
*/
void game_CamFSmple0(Calg *calg)
{
    static MagVec cutInCamPVec;
    static MagVec camPVec;
    static MagVec cutInCamP;
    static MagVec startCamP;
    static MagVec endCamP;
    static int camContinueFrame;
    static MagVec camPOfs;
    MagVec p3;
    MagVec tmpVec;
    MagVec tmpVec2;
    MagVec tmpVec3;
    MagVec tmpVec4;
    int t1;
    int t2;
    int t3;
    float theta;
    float loop;
    float dist1;
    float dist2;

    if (calg->mode == 0) {
        camContinueFrame = CAM_GAME(calg)->camLandCamStartTime - CAM_GAME(calg)->camFlyCamStartTime;

        UTL_MoveVectorScl(&cutInCamP, &CAM_BALL(calg)->velocity, &CAM_BALL(calg)->p, camFS0aa);

        t1 = CAM_GAME(calg)->camFlyCamStartTime + camContinueFrame / 3;
        startCamP = *TRC_PlayBall(0, t1, NULL, NULL);

        t2 = CAM_GAME(calg)->camFlyCamStartTime + camContinueFrame * 2 / 3;

        endCamP = *TRC_PlayBall(0, t2, NULL, NULL);

        t3 = CAM_BALL(calg)->top_time;
        p3 = *TRC_PlayBall(0, t3, NULL, NULL);

        RwV3dSub(&camPVec, &endCamP, &startCamP);

        RwV3dSub(&tmpVec, &p3, &startCamP);
        RwV3dCrossProduct(&tmpVec2, &camPVec, &tmpVec);
        RwV3dCrossProduct(&tmpVec3, &tmpVec2, &camPVec);

        UTL_NormalVector(&tmpVec3, &tmpVec3);
        dist2 = 99999.0f;

        for (loop = 0.0f;; loop += 1.0f) {
            RwV3dScale(&tmpVec4, &tmpVec3, loop);
            RwV3dAdd(&tmpVec4, &tmpVec4, &startCamP);
            dist1 = UTL_GetDistance(&tmpVec4, &p3);
            if (dist1 >= dist2) {
                break;
            }
            dist2 = dist1;
        }
        RwV3dScale(&tmpVec3, &tmpVec3, loop - 1.0f);

        RwV3dAdd(&startCamP, &startCamP, &tmpVec3);
        RwV3dAdd(&endCamP, &endCamP, &tmpVec3);

        theta = RAD2DEG(atan2f(camPVec.x, camPVec.z));
        camPOfs.x = cosf(DEG2RAD(theta)) * camFS0dd.x;
        camPOfs.z = sinf(DEG2RAD(theta)) * camFS0dd.z;
        camPOfs.y = camFS0dd.y;
        RwV3dAdd(&endCamP, &endCamP, &camPOfs);
        calg->mode++;

        RwV3dSub(&cutInCamPVec, &endCamP, &cutInCamP);
    }
    switch (calg->mode) {
    case 1:
        // BUG: without a prototype the number is passed as a double in $a0. timeScaleSet expects a float in $f12 and
        // takes what is there
        timeScaleSet(3.0);

        RwV3dScale(&tmpVec, &cutInCamPVec, calg->timer / (camFS0bb * 30.0f));
        RwV3dAdd(&calg->watch.p, &cutInCamP, &tmpVec);
        UTL_MoveVectorScl(&calg->watch.t, &CAM_BALL(calg)->velocity, &CAM_BALL(calg)->p, 0.0f);
        calg->wk[0] = camFS0ee + (camFS0ff - camFS0ee) * (camFS0bb * 30.0f - calg->timer) / (camFS0bb * 30.0f);
        if (calg->timer >= camFS0bb * 30.0f) {
            calg->mode++;
        }
        break;
    case 2:
        // BUG: as above
        timeScaleSet(30.0);

        RwV3dAdd(&calg->watch.p, &calg->watch.p, &camFS0dd);
        calg->watch.p = endCamP;

        UTL_MoveVectorScl(&calg->watch.t, &CAM_BALL(calg)->velocity, &CAM_BALL(calg)->p, camFS0cc);

        calg->wk[0] = camFS0ee;
        break;
    }

    calg->timer++;

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camFBSaa = 1.0f;
float camFBSbb = 0.2f;

/*
================
game_CamFBallSight

Camera 62, a long best shot in flight. Above the ball, a little higher than the flight goes, looking ahead and down
================
*/
void game_CamFBallSight(Calg *calg)
{
    static float camHight;
    static MagVec vecShotPtoTarget;
    Ball *ball;
    Plyr *plyr;

    ball = CAM_BALL(calg);
    plyr = CAM_PLYR(calg);

    if (calg->mode == 0) {
        camHight = plyr->swing.ball.top.y;
        calg->wk[0] = camFBSaa;

        RwV3dSub(&vecShotPtoTarget, &plyr->swing.ball.stop_p, &ball->shot_p);
        calg->mode++;
    }

    calg->watch.p = ball->p;
    calg->watch.p.y = camHight + 1.0f;

    UTL_MoveVectorScl(&calg->watch.t, &vecShotPtoTarget, &ball->p, camFBSbb);

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWDraw0

Camera 30. Moves with the ball from the tee to the highest point and tilts by up to 10 degrees
================
*/
void game_CamFWDraw0(Calg *calg)
{
    static MagVec PBallPos;
    static MagVec P1BallPos;
    static MagVec OBallPos;
    Ball tmpball;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float tmp0;
    float hi;
    MagVec tmpv0;
    MagVec tmpv1;

    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;
        calg->wk_v3.x = 50.0f;
        PBallPos = *TRC_PlayPos(0, CAM_BALL(calg)->top_time);
        P1BallPos = *TRC_PlayPos(0, CAM_BALL(calg)->top_time - 1);
        OBallPos = *TRC_PlayPos(0, 0);
        calg->mode++;
    }
    if (CAM_BALL(calg)->time < CAM_BALL(calg)->top_time) {
        calg->watch.t = CAM_BALL(calg)->p;
        calg->watch.t.y += 0.01f;
        hi = CAM_BALL(calg)->top_time;
        if (hi < 1.0f) {
            hi = 1.0f;
        }
        tmp0 = ((float) CAM_BALL(calg)->top_time - CAM_BALL(calg)->time) / hi;
        RwV3dScale(&tmpv0, &OBallPos, tmp0);
        RwV3dScale(&tmpv1, &PBallPos, 1.0f - tmp0);
        RwV3dAdd(&calg->watch.p, &tmpv0, &tmpv1);
        calg->watch.p.y = calg->watch.t.y;
        game_CamCheckGroundCamera(&calg->watch.p);

        if (CAM_BALL(calg)->time > CAM_BALL(calg)->top_time / 2) {
            tmp0 = CAM_BALL(calg)->time - CAM_BALL(calg)->top_time / 2.0f;
            if (tmp0 > 10.0f) {
                tmp0 = 10.0f;
            }
            SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-tmp0)), cosf(DEG2RAD(-tmp0)), 0.0f);
        }
    } else {
        calg->watch.t = CAM_BALL(calg)->p;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWDraw1

Camera 31. At the highest point of the flight
================
*/
void game_CamFWDraw1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 3.0f;
        game_CamSetView(calg, 270.0f, -1.0f * 0.914f / 1000.0f, 2.0f, &CAM_BALL(calg)->top, 1);
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWDraw2

Camera 32. From the highest point to the place where the ball will come down
================
*/
void game_CamFWDraw2(Calg *calg)
{
    if (calg->mode == 0) {
        calg->watch.t = CAM_BALL(calg)->drop_p;
        calg->watch.p = CAM_BALL(calg)->top;
        calg->mode++;
    }
    UTL_SetFocus(calg->cam, 1.0f);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWDraw3

Camera 33. Near the place where the ball will come down
================
*/
void game_CamFWDraw3(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 0.0f;
        calg->wk[0] = 15.0f;
        calg->mode++;
    }
    calg->wk_v3.x -= 3.0f;
    game_CamSetView0(calg, 270.0f, 0.0f, calg->wk_v3.x * 0.914f / 1000.0f, 1.5f, &CAM_BALL(calg)->p,
            &CAM_BALL(calg)->drop_p, 1);
    UTL_SetFocus(calg->cam, calg->wk[0]);
}

/*
================
game_CamFWDraw4

Camera 34. Near the place where the ball will come down
================
*/
void game_CamFWDraw4(Calg *calg)
{
    MagVec *p;

    if (calg->mode == 0) {
        p = &CAM_BALL(calg)->drop_p;
        SET_VECTOR(&calg->watch.p, p->x + 0.3f, p->y + 1.5f, p->z - 0.5f);
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, 1.0f);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWFade0

Camera 35. In line with the ball, beyond the place where it will stop. Goes away from it and comes back, and tilts by
up to 15 degrees
================
*/
void game_CamFWFade0(Calg *calg)
{
    float tmpf;
    float len;
    MagVec tmpv;

    if (calg->mode == 0) {
        calg->wk[0] = 1.2f;
        calg->wk[2] = 5.0f;
        calg->wk[3] = 0.0f;
        calg->mode++;
    }

    if (CAM_BALL(calg)->time > CAM_BALL(calg)->turn_time) {
        tmpf = CAM_BALL(calg)->time * 15.0f / CAM_BALL(calg)->turn_time;
        if (tmpf > 15.0f) {
            tmpf = 15.0f;
        }
        SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-tmpf)), cosf(DEG2RAD(-tmpf)), 0.0f);
    }

    calg->watch.t = CAM_BALL(calg)->p;

    if (CAM_BALL(calg)->time < CAM_BALL(calg)->turn_time / 2) {
        calg->wk[2] += 600.0f / (CAM_BALL(calg)->turn_time / 2);
    } else if (CAM_BALL(calg)->time < CAM_BALL(calg)->turn_time) {
        calg->wk[2] -= 600.0f / (CAM_BALL(calg)->turn_time / 2);
    } else {
        calg->wk[2] += 50.0f;

        RwV3dSub(&tmpv, &CAM_BALL(calg)->stop_p, &CAM_BALL(calg)->p);
        tmpv.y = 0.0f;
        UTL_NormalVector(&tmpv, &tmpv);
        tmpf = tmpv.x;
        tmpv.x = -tmpv.z;
        tmpv.z = tmpf;
        RwV3dScale(&tmpv, &tmpv, calg->wk[3] * 0.914f / 1000.0f);
        RwV3dAdd(&calg->watch.t, &calg->watch.t, &tmpv);
        calg->wk[3] += 25.0f;
    }

    RwV3dSub(&calg->wk_v2, &CAM_BALL(calg)->stop_p, &CAM_BALL(calg)->p);
    len = UTL_GetSizeVectorXZ(&calg->wk_v2);
    RwV3dScale(&calg->wk_v2, &calg->wk_v2, 1.0f / len);

    RwV3dScale(&tmpv, &calg->wk_v2, calg->wk[2] * 0.914f / 1000.0f);
    RwV3dAdd(&calg->watch.p, &CAM_BALL(calg)->stop_p, &tmpv);
    calg->watch.t.y += 0.01f;
    calg->watch.p.y = calg->watch.t.y;
    game_CamCheckGroundCamera(&calg->watch.p);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWFade1

Camera 36. From near the place where the ball will be 15 frames after it turns, zooming in on that place until then
================
*/
void game_CamFWFade1(Calg *calg)
{
    MagVec vel;
    float theta;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float tmp;
    Ball tmp_ball;

    if (calg->mode == 0) {
        calg->wk[6] = CAM_BALL(calg)->turn_time + 15;
        calg->wk[0] = 1.0f;

        first_pos = *TRC_PlayBall(0, (int) calg->wk[6], NULL, NULL);

        TRC_PlayBall(0, 2, &tmp_ball, CAM_BALL(calg));
        vel = tmp_ball.velocity;
        vel.y = 0.0f;
        UTL_NormalVector(&vel, &vel);
        RwV3dScale(&vel, &vel, 3000.0f * 0.914f / 1000.0f);

        RwV3dAdd(&calg->cam->p, &first_pos, &vel);

        calg->wk[2] = CAM_BALL(calg)->time;
        calg->mode++;
    }
    calg->watch.p = calg->cam->p;
    game_CamCheckGroundCamera(&calg->watch.p);
    if (CAM_BALL(calg)->time < calg->wk[6]) {
        tmp = (CAM_BALL(calg)->time - calg->wk[2]) / (calg->wk[6] - calg->wk[2]);
        if (tmp < 0.0f) {
            tmp = 0.0f;
        }
        calg->wk[0] = (tmp * 1300.0f + 500.0f) / 500.0f;
        calg->watch.t = first_pos;
    } else {
        calg->watch.t = CAM_BALL(calg)->p;
        calg->wk[0] -= 0.006f;
        if (calg->wk[0] < 1.0f) {
            calg->wk[0] = 1.0f;
        }
    }
    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-10.0f)), cosf(DEG2RAD(-10.0f)), 0.0f);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWFade2

Camera 37. inner_step stays 0, so the camera stands still at camera_pos2 and the first part never runs. All that is left
of the two lines with `if (0)` is a jump to the next instruction; an empty `switch` leaves the same
================
*/
void game_CamFWFade2(Calg *calg)
{
    MagVec vel;
    MagVec vel2;
    MagVec rol;
    MagVec tmpv;
    float tmp;
    RwSphere Sphere;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static float accel;

    if (calg->mode == 0) {
        vel = *TRC_PlayBall(0, CAM_BALL(calg)->time, NULL, NULL);
        vel2 = *TRC_PlayBall(0, CAM_BALL(calg)->turn_time, NULL, NULL);
        RwV3dSub(&rol, &vel2, &vel);
        UTL_VectorRotateY(&rol, &rol, -90.0f);
        rol.y = 0.0f;
        UTL_NormalVector(&rol, &rol);
        RwV3dScale(&tmpv, &rol, 8000.0f * 0.914f / 1000.0f);
        RwV3dAdd(&calg->cam->p, &vel, &tmpv);
        RwV3dScale(&tmpv, &rol, 1000.0f * 0.914f / 1000.0f);
        RwV3dAdd(&camera_pos2, &vel2, &tmpv);

        first_time = CAM_BALL(calg)->time + 5;
        first_pos = *TRC_PlayBall(0, first_time, NULL, NULL);
        calg->wk[0] = 3.0f;
        calg->wk[6] = CAM_BALL(calg)->turn_time + 30;
        inner_step = 0;
        accel = 0.0f;
        calg->mode++;
    }

    if (CAM_BALL(calg)->time < calg->wk[6] && inner_step) {
        tmp = (calg->wk[6] - CAM_BALL(calg)->time) / calg->wk[2];
        RwV3dScale(&vel, &calg->cam->p, tmp);
        RwV3dScale(&vel2, &camera_pos2, 1.0f - tmp);
        RwV3dAdd(&calg->watch.p, &vel, &vel2);
    } else {
        calg->watch.p = camera_pos2;
    }
    game_CamCheckGroundCamera(&calg->watch.p);
    if (0) {
        // nothing under this test in the release
    }
    calg->wk[3] += 0.1f;

    calg->watch.t =
            *TRC_PlayBall(0, CAM_BALL(calg)->time + (int) (calg->wk[3] + SIGN(calg->wk[3] * 0.999f)), NULL, NULL);
    if (0) {
        // nothing under this test in the release
    }

    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(20.0f)), cosf(DEG2RAD(20.0f)), 0.0f);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWFade3

Camera 38. Beside the point calg->watch.t, tilted by 20 degrees
================
*/
void game_CamFWFade3(Calg *calg)
{
    static float accel;
    RwSphere Sphere;
    int ctest;

    if (calg->mode == 0) {
        calg->wk[0] = 2.0f;
        inner_step = 0;
        accel = 0.0f;
        calg->wk[3] = 0.8f;

        calg->wk_v2 = CAM_BALL(calg)->velocity;
        calg->wk_v2.y = 0.0f;
        UTL_NormalVector(&calg->wk_v2, &calg->wk_v2);
        UTL_VectorRotateY(&calg->wk_v2, &calg->wk_v2, 135.0f);

        RwV3dScale(&calg->wk_v2, &calg->wk_v2, 500.0f * 0.914f / 1000.0f);
        calg->mode++;
    }

    calg->wk[3] += accel;

    game_CamGetTraceBallDelayPos(&calg->watch.t, calg->wk[3], CAM_BALL(calg));
    RwV3dAdd(&calg->watch.p, &calg->watch.t, &calg->wk_v2);

    Sphere.radius = 1.0f;

    ctest = UTL_IsInScreen(&CAM_BALL(calg)->p, 0.021f);

    switch (inner_step) {
    case 0:
        accel -= 0.01f;
        if (calg->wk[3] < 0.0f && ctest != 3) {
            inner_step++;
        }
        break;
    case 1:
        accel += 0.01f;

        if (calg->wk[3] > 0.0f) {
            accel = 0.0f;
            inner_step++;
        }
        break;
    case 2:
        accel -= 0.01f;
        if (calg->wk[3] < -4.0f && ctest != 3) {
            inner_step++;
        }
        break;
    case 3:
        accel = 0.0f;
        break;
    }
    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(20.0f)), cosf(DEG2RAD(20.0f)), 0.0f);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWFade4

Camera 39. Looks along a part of the flight, lying on its side, and zooms in
================
*/
void game_CamFWFade4(Calg *calg)
{
    static float t_range;
    float length;
    MagVec tmpv0;
    MagVec tmpv1;

    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;

        first_time = CAM_BALL(calg)->time + 5;
        last_time = first_time + 40;

        t_range = (float) last_time - first_time;

        game_CamGetTraceBallDelayPos(&first_pos, 5.0f, CAM_BALL(calg));

        last_pos = *TRC_PlayBall(0, last_time, NULL, NULL);

        RwV3dSub(&calg->wk_v2, &last_pos, &first_pos);
        UTL_NormalVector(&calg->wk_v2, &calg->wk_v2);
        UTL_VectorRotateY(&calg->wk_v2, &calg->wk_v2, -180.0f);

        RwV3dScale(&calg->wk_v2, &calg->wk_v2, 500.0f * 0.914f / 1000.0f);
        RwV3dAdd(&calg->cam->p, &first_pos, &calg->wk_v2);
        calg->mode++;
    }

    length = first_time + 30;
    // This value of length isn't used: it is set again below
    if ((float) CAM_BALL(calg)->time < first_time + 20) {
        // nothing under this test in the release
    } else if (CAM_BALL(calg)->time < length) {
        length = (CAM_BALL(calg)->time - length) / 3.0f + 5.0f;
        if (length < 5.0f) {
            length = 5.0f;
        }
        if (length > 20.0f) {
            length = 20.0f;
        }
    }
    length = ((float) CAM_BALL(calg)->time - first_time) / t_range;
    if (length < 0.0f) {
        length = 0.0f;
    }
    if (length > 1.0f) {
        length = 1.0f;
    }
    RwV3dScale(&tmpv0, &last_pos, length);
    RwV3dScale(&tmpv1, &first_pos, 1.0f - length);
    RwV3dAdd(&calg->watch.t, &tmpv0, &tmpv1);
    calg->watch.p = calg->cam->p;
    if (calg->wk[0] < 2000.0f) {
        calg->wk[0] += 0.016f;
    }
    SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-110.0f)), cosf(DEG2RAD(-110.0f)), 0.0f);
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWStra0

Camera 40. From beside the ball, zooms in and looks lower and lower
================
*/
void game_CamFWStra0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 0.0f;
        calg->wk_v3.y = 800.0f;
        calg->wk[0] = 1.0f;
        calg->mode++;
    }
    game_CamSetView0(calg, 90.0f, 0.0f, calg->wk_v3.y * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p,
            1);
    calg->wk[0] += 0.2f;
    calg->wk_v3.y += 43.0f;
    calg->wk_v3.x += 5.0f;
    calg->watch.t.y -= calg->wk_v3.x / 1000.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWStra1

Camera 41
================
*/
void game_CamFWStra1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 3.4f;
        calg->mode++;
    }
    game_CamSetView(calg, 280.0f, -830.0f * 0.914f / 1000.0f, 2.0f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWStra2

Camera 42. From behind the ball, zooming in
================
*/
void game_CamFWStra2(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 1.0f;
        calg->mode++;
    }
    game_CamSetView0(calg, 180.0f, 180.0f, 1.0f * 0.914f / 1000.0f, 1.5f, &CAM_BALL(calg)->p, &CAM_BALL(calg)->p, 1);
    calg->watch.t.y += 0.1f;
    calg->wk[0] += 0.7f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWStra3

Camera 43. At the highest point of the flight
================
*/
void game_CamFWStra3(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 180.0f, -1.0f * 0.914f / 1000.0f, 0.1f, &CAM_BALL(calg)->top, 1);
        calg->wk[0] = 9.0f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamFWStra4

Camera 44. From below the highest point of the flight
================
*/
void game_CamFWStra4(Calg *calg)
{
    MagVec p;

    if (calg->mode == 0) {
        calg->wk_v3.y = 500.0f;
        calg->wk[0] = 2.0f;
        calg->mode++;
    }
    p = CAM_BALL(calg)->top;
    p.x -= 10.0f;
    p.y -= 10.0f;
    game_CamSetView0(calg, 270.0f, 185.0f, calg->wk_v3.y * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, &p, 1);
    calg->wk_v3.y -= 100.0f;
    calg->watch.p.y -= 0.5f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camFNaa = 0.5f;
float camFNbb = 1.0f;
float camFNcc = 5.0f;
MagVec camFNdd = { 5.0f, 10.0f, 5.0f };
float camFNee = 2.0f;
float camFNff = 4.2f;

/*
================
game_CamFlyNormal

Camera 63, the normal camera in flight. As game_CamFSmple0, but it is at its place from the start, and that place is
lifted until the ball can be seen from it
================
*/
void game_CamFlyNormal(Calg *calg)
{
    static MagVec cutInCamPVec;
    static MagVec camPVec;
    static MagVec cutInCamP;
    static MagVec startCamP;
    static MagVec endCamP;
    static int camContinueFrame;
    static MagVec camPOfs;
    MagVec p3;
    MagVec tmpVec;
    MagVec tmpVec2;
    MagVec tmpVec3;
    MagVec tmpVec4;
    int t1;
    int t2;
    int t3;
    float theta;
    float loop;
    float dist1;
    float dist2;
    Plyr *plyr;

    plyr = CAM_PLYR(calg);

    if (calg->mode == 0) {
        camContinueFrame = CAM_GAME(calg)->camLandCamStartTime - CAM_GAME(calg)->camFlyCamStartTime;

        UTL_MoveVectorScl(&cutInCamP, &CAM_BALL(calg)->velocity, &CAM_BALL(calg)->p, camFNaa);

        t1 = CAM_GAME(calg)->camFlyCamStartTime + camContinueFrame / 3;
        startCamP = *TRC_PlayBall(0, t1, NULL, NULL);

        t2 = CAM_GAME(calg)->camFlyCamStartTime + camContinueFrame * 2 / 3;

        endCamP = *TRC_PlayBall(0, t2, NULL, NULL);

        t3 = CAM_BALL(calg)->top_time;
        p3 = *TRC_PlayBall(0, t3, NULL, NULL);

        RwV3dSub(&camPVec, &endCamP, &startCamP);

        RwV3dSub(&tmpVec, &p3, &startCamP);
        RwV3dCrossProduct(&tmpVec2, &camPVec, &tmpVec);
        RwV3dCrossProduct(&tmpVec3, &tmpVec2, &camPVec);

        UTL_NormalVector(&tmpVec3, &tmpVec3);
        dist2 = 99999.0f;

        for (loop = 0.0f;; loop += 1.0f) {
            RwV3dScale(&tmpVec4, &tmpVec3, loop);
            RwV3dAdd(&tmpVec4, &tmpVec4, &startCamP);
            dist1 = UTL_GetDistance(&tmpVec4, &p3);
            if (dist1 >= dist2) {
                break;
            }
            dist2 = dist1;
        }
        RwV3dScale(&tmpVec3, &tmpVec3, loop - 1.0f);

        RwV3dAdd(&startCamP, &startCamP, &tmpVec3);
        RwV3dAdd(&endCamP, &endCamP, &tmpVec3);

        theta = RAD2DEG(atan2f(camPVec.x, camPVec.z));

        camPOfs.x = cosf(DEG2RAD(theta)) * camFNdd.x;
        camPOfs.z = sinf(DEG2RAD(theta)) * camFNdd.z;
        camPOfs.y = camFNdd.y;

        RwV3dAdd(&endCamP, &endCamP, &camPOfs);

        game_CamAvoidCantWatchTarget(&endCamP, CAM_BALL(calg)->p);
        calg->mode++;

        RwV3dSub(&cutInCamPVec, &endCamP, &cutInCamP);
    }

    switch (calg->mode) {
    case 1:
        // BUG: without a prototype, as in game_CamFSmple0
        timeScaleSet(30.0);

        calg->watch.p = endCamP;

        calg->watch.t = CAM_BALL(calg)->p;

        calg->wk[0] = camFNee;
        break;
    }

    calg->timer++;

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

int camLd0aa = 60;
float camLd0cc = 1.0f;
float camLd0dd = 2.0f;
float camLd0ee = -0.05f;
float camLd0ff = 0.6f;
float camLd0gg = -1.0f;
float camLd0hh = 0.7f;
float kusaOfs = 0.0f;

/*
================
game_CamLand0

Camera 45. Follows the first two bounces of the ball, and moves to where it will stop
================
*/
void game_CamLand0(Calg *calg)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec pb;    // unused as well
    static MagVec target;
    static MagVec distP;
    float t0;    // unused as well
    float len;    // unused as well
    float t1;    // unused as well
    float groundLev;
    float dist;    // unused as well
    Ball *ball;
    Ball *traceBall;
    GameInfo *game;

    game = CAM_GAME(calg);
    ball = CAM_BALL(calg);

    traceBall = &CAM_PLYR(calg)->swing.ball;

    if (calg->mode == 0) {
        calg->mode++;

        groundLev = game_CamCheckGroundLevel(&traceBall->stop_p);

        RwV3dSub(&target, &traceBall->stop_p, &traceBall->drop_p);
        UTL_MoveVectorSclXZ(&calg->wk_v1, &target, &traceBall->stop_p, camLd0gg);
        // BUG: nothing ever sets distP, so this is the ground at the origin
        calg->wk_v1.y = (game_CamCheckGroundLevel(&distP) + traceBall->stop_p.y) / 2.0f + camLd0ff;
        calg->wk[3] = (traceBall->stop_time - ball->time) / 30;
        calg->wk_v3 = traceBall->stop_p;
        calg->timer = 0;
    }

    CALG_MoveLinearFromNowWatch(calg);
    if (ball->bound_cnt < 2) {
        groundLev = game_CamCheckGroundLevel(&ball->p);

        if (ball->velocity.z != 0.0f) {
            target = ball->velocity;
        }
        UTL_MoveVectorSclXZ(&calg->watch.t, &target, &ball->p, camLd0cc);
        calg->watch.t.y = (groundLev + ball->p.y) / 2.0f + camLd0ee;
    }

    calg->watch.p.y = 0.0f;

    game_CamCheckGroundCamera(&calg->watch.p);
    calg->watch.p.y -= camLd0ff;

    UTL_SetFocus(calg->cam, camLd0dd);
    CALG_SetCamByView(calg);
}

float camLNdd = 1.0f;
float camLNgg = -10.0f;
float camLNff = 5.0f;
float camLNcc = 1.0f;
float camLNee = -0.05f;

/*
================
game_CamLandNormal

Camera 64, the normal camera for the landing. Splits the way of the ball where it hits WOOD3D, BRIDGE, ROCK or ETCHARD
(the names of cors/cors.c), if half a second has passed since the last time, and moves behind the end of each part in
turn
================
*/
void game_CamLandNormal(Calg *calg)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec pb;    // unused as well
    static MagVec target;
    static float watchPAarry[40];
    static float watchTAarry[40];
    static float changeCamTimeArray[10];
    static int changeCamNum;
    static int nowCamNo;
    float DropPointArray[40];    // as in the two arrays above, 4 numbers for each point, the last one unused
    float t0;    // unused as well
    float len;    // unused as well
    float t1;    // unused as well
    float groundLev;
    float pGroundLev;
    float dist;    // unused as well
    Ball *ball;
    Ball *traceBall;
    Ball tmpBall;
    GameInfo *game;
    int time;
    int prevBoundTime;
    int specialBoundNum;
    int loop;
    MagVec *tmp;    // unused as well

    game = CAM_GAME(calg);
    ball = CAM_BALL(calg);

    traceBall = &CAM_PLYR(calg)->swing.ball;

    if (calg->mode == 0) {
        calg->mode++;

        prevBoundTime = 0;
        *(MagVec *) &DropPointArray[0] = traceBall->drop_p;

        specialBoundNum = 1;

        changeCamNum = 0;
        nowCamNo = 0;

        // BUG: tmpBall was never set. The value stays if the ball hits nothing and stops within two seconds
        changeCamTimeArray[0] = tmpBall.stop_time - ball->time;

        for (time = traceBall->drop_time + 1;
                time < traceBall->stop_time - 30.0; time++) {
            TRC_PlayBall(0, time, &tmpBall, ball);
            prevBoundTime++;

            if (tmpBall.attr == L_WOOD3D || tmpBall.attr == L_BRIDGE || tmpBall.attr == L_ROCK
                    || tmpBall.attr == L_ETCHARD) {
                if (prevBoundTime > 30.0f / 2.0f) {
                    changeCamTimeArray[changeCamNum] = tmpBall.time - ball->time;
                    changeCamTimeArray[changeCamNum + 1] = traceBall->stop_time - tmpBall.time;

                    changeCamNum++;

                    prevBoundTime = 0;
                    *(MagVec *) &DropPointArray[specialBoundNum * 4] = tmpBall.p;
                    specialBoundNum++;
                    if (specialBoundNum >= 9) {
                        break;
                    }
                }
            }
        }

        *(MagVec *) &DropPointArray[specialBoundNum * 4] = traceBall->stop_p;

        for (loop = 0; loop <= changeCamNum; loop++) {
            groundLev = game_CamCheckGroundLevel((MagVec *) &DropPointArray[(loop + 1) * 4]);

            RwV3dSub(&target, (MagVec *) &DropPointArray[(loop + 1) * 4], (MagVec *) &DropPointArray[loop * 4]);
            UTL_MoveVectorSclXZ((MagVec *) &watchPAarry[loop * 4], &target, (MagVec *) &DropPointArray[(loop + 1) * 4],
                    camLNgg);

            pGroundLev = game_CamCheckGroundLevel((MagVec *) &watchPAarry[loop * 4]);
            ((MagVec *) &watchPAarry[loop * 4])->y = MAX(groundLev, pGroundLev) + camLNff;

            *(MagVec *) &watchTAarry[loop * 4] = *(MagVec *) &DropPointArray[(loop + 1) * 4];

            game_CamAvoidCantWatchTarget((MagVec *) &watchPAarry[loop * 4], *(MagVec *) &watchTAarry[loop * 4]);
        }

        if (changeCamNum == 0) {
            if (traceBall->stop_time - ball->time > 30.0 * 2.0) {
                changeCamTimeArray[0] = (traceBall->stop_time - ball->time) * 2 / 3;
            }
        }

        calg->wk_v1 = *(MagVec *) &watchPAarry[0];
        calg->wk_v3 = *(MagVec *) &watchTAarry[0];
        calg->wk[3] = changeCamTimeArray[0] / 30.0f - 0.2f;
        calg->timer = 0;
    }

    if (nowCamNo < changeCamNum) {
        if (calg->timer >= changeCamTimeArray[nowCamNo]) {
            calg->wk_v1 = *(MagVec *) &watchPAarry[(nowCamNo + 1) * 4];
            calg->wk_v3 = *(MagVec *) &watchTAarry[(nowCamNo + 1) * 4];
            calg->wk[3] = changeCamTimeArray[nowCamNo + 1] / 30.0f - 0.2f;
            nowCamNo++;
            calg->timer = 0;
        }
    }

    CALG_MoveLinearFromNowWatch(calg);

    game_CamCheckGroundCamera(&calg->watch.p);
    UTL_SetFocus(calg->cam, camLNdd);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLFaway0

Camera 46. From the place where the ball will come down, looking back at it
================
*/
void game_CamLFaway0(Calg *calg)
{
    int frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Ball tmpBall;    // unused as well
    MagVec tmpv;
    float length;

    if (calg->mode == 0) {
        calg->wk[0] = 8.0f;
        first_pos = *TRC_PlayBall(0, CAM_BALL(calg)->drop_time - 2, NULL, NULL);
        last_pos = *TRC_PlayBall(0, CAM_BALL(calg)->drop_time - 1, NULL, NULL);
        RwV3dSub(&tmpv, &last_pos, &first_pos);
        length = UTL_GetSizeVectorXZ(&tmpv);
        UTL_ResizeVector(&tmpv, &tmpv, 30.0f * 0.914f / 1000.0f);
        RwV3dAdd(&last_pos, &first_pos, &tmpv);
        calg->mode++;
    }

    calg->watch.p = last_pos;
    calg->watch.t = CAM_BALL(calg)->p;
    if (CAM_BALL(calg)->drop_p.x == CAM_BALL(calg)->p.x && CAM_BALL(calg)->drop_p.y == CAM_BALL(calg)->p.y
            && CAM_BALL(calg)->drop_p.z == CAM_BALL(calg)->p.z) {
        // nothing under this test in the release
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLFaway1

Camera 47
================
*/
void game_CamLFaway1(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 0.0f, -830.0f * 0.914f / 1000.0f, 5.0f, &CAM_BALL(calg)->stop_p, 1);
        calg->wk[0] = 1.6f;
        calg->mode++;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLBk0

Camera 48
================
*/
void game_CamLBk0(Calg *calg)
{
    game_CamSetView(calg, 180.0f, -1.0f * 0.914f / 1000.0f, 0.5f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->watch.p.y += 2.0f;
    calg->wk[0] = 2.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLWood0

Camera 49
================
*/
void game_CamLWood0(Calg *calg)
{
    game_CamSetView(calg, 180.0f, -830.0f * 0.914f / 1000.0f, 1.0f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->drop_p;
    calg->wk[0] = 2.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLWood1

Camera 50. Moves away from the ball
================
*/
void game_CamLWood1(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 1.0f;
        calg->mode++;
    }
    game_CamSetView(calg, 180.0f, -830.0f * 0.914f / 1000.0f, calg->wk_v3.x, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] = 2.0f;
    if (calg->wk_v3.x < 6.0) {
        calg->wk_v3.x += 0.3;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLGreen0

Camera 51. Goes half around the target and the ball
================
*/
void game_CamLGreen0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.x = 0.0f;
        calg->wk[0] = 1.6f;
        calg->mode++;
    }
    if (calg->wk_v3.x < 180.0f) {
        calg->wk_v3.x += 10.0;
        if (calg->wk_v3.x < 90.0f) {
            game_CamSetView(calg, calg->wk_v3.x, -830.0f * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->target, 1);
        } else {
            game_CamSetView(calg, calg->wk_v3.x, -830.0f * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, 1);
        }
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLRf0

Camera 52. Zooms out
================
*/
void game_CamLRf0(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk[0] = 3.6f;
        calg->mode++;
    }
    game_CamSetView(calg, 150.0f, -1.0f * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] -= 0.1f;
    if (calg->wk[0] < 1.0f) {
        calg->wk[0] = 1.0f;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLRf1

Camera 53
================
*/
void game_CamLRf1(Calg *calg)
{
    game_CamSetView(calg, 90.0f, -1.0f * 0.914f / 1000.0f, 3.0f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->watch.p.y += 1.0f;
    calg->wk[0] = 3.6f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLRf2

Camera 54. Zooms out
================
*/
void game_CamLRf2(Calg *calg)
{
    if (calg->mode == 0) {
        game_CamSetView(calg, 180.0f, -1.0f * 0.914f / 1000.0f, 1.5f, &CAM_BALL(calg)->p, 1);
        calg->watch.p.y += 2.0f;
        calg->wk[0] = 4.0f;
        calg->mode++;
    }
    if (calg->wk[0] > 1.0f) {
        calg->wk[0] -= 0.04f;
    }
    calg->watch.t = CAM_BALL(calg)->p;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLWater0

Camera 55
================
*/
void game_CamLWater0(Calg *calg)
{
    game_CamSetView(calg, 50.0f, -0.83f, 0.3f, &CAM_BALL(calg)->p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] = 3.0f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLWater1

Camera 56
================
*/
void game_CamLWater1(Calg *calg)
{
    game_CamSetView(calg, 50.0f, -0.83f, 0.5f, &CAM_BALL(calg)->drop_p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] = 3.0f;
    calg->watch.p.y += 1.5f;
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
    CALG_SetCamByView(calg);
}

/*
================
game_CamLWater2

Camera 57. Goes down and away from the ball
================
*/
void game_CamLWater2(Calg *calg)
{
    if (calg->mode == 0) {
        calg->wk_v3.z = 50.0f;
        calg->wk_v3.x = 0.5f;
        calg->wk_v3.y = 1.5f;
        calg->mode++;
    }
    game_CamSetView(calg, calg->wk_v3.z, -0.83f, calg->wk_v3.x, &CAM_BALL(calg)->drop_p, 1);
    calg->watch.t = CAM_BALL(calg)->p;
    calg->wk[0] = 3.0f;
    calg->watch.p.y += calg->wk_v3.y;
    if (calg->wk_v3.z > 0.0f) {
        calg->wk_v3.z -= 5.0f;
    }
    if (calg->wk_v3.x < 7.0) {
        calg->wk_v3.x += 0.1;
    }
    if (calg->wk_v3.y > -2.0) {
        calg->wk_v3.y -= 0.1;
    }
    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

float camPt0dd = 1.0f;
float camPt0gg = -0.7f;
float camPt0ff = 0.3f;
float camPt0cc = 1.0f;
float camPt0ee = -0.05f;

/*
================
game_CamLPat0

Camera 58, a putt. Behind the ball, looking the further ahead the further the target is, and moving to where that will
be in half a second
================
*/
void game_CamLPat0(Calg *calg)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec pb;    // unused as well
    MagVec camCheckPos;    // unused as well
    static MagVec target;
    float t0;    // unused as well
    float len;    // unused as well
    float t1;    // unused as well
    float groundLev;
    float dist;
    Ball *ball = CAM_BALL(calg);
    Ball traceBall;

    if (calg->mode == 0) {
        calg->mode++;

        groundLev = game_CamCheckGroundLevel(&ball->p);

        if (ball->velocity.z != 0.0f) {
            target = ball->velocity;
        }
        UTL_MoveVectorSclXZ(&calg->watch.p, &target, &ball->p, camPt0gg);

        calg->watch.p.y = MAX(groundLev, game_CamCheckGroundLevel(&calg->watch.p)) + camPt0ff;

        calg->watch.t = ball->p;

        dist = UTL_GetDistanceXZ(&ball->p, &ball->target);
        UTL_MoveVectorSclXZ(&calg->watch.t, &target, &calg->watch.t, dist * 0.1f + camPt0cc);

        calg->watch.t.y = (groundLev + ball->p.y) / 2.0f + camPt0ee;
        game_CamAvoidCantWatchTarget(&calg->watch.p, ball->p);

        calg->wk[0] = camPt0dd;
    }

    if (ball->time + 30.0f / 2.0f < ball->stop_time) {
        TRC_PlayBall(0, (int) (ball->time + 30.0f / 2.0f), &traceBall, ball);
    } else {
        TRC_PlayBall(0, ball->stop_time, &traceBall, ball);
    }

    groundLev = game_CamCheckGroundLevel(&traceBall.p);

    if (traceBall.velocity.z != 0.0f) {
        target = traceBall.velocity;
    }

    UTL_MoveVectorSclXZ(&calg->wk_v1, &target, &traceBall.p, camPt0gg);

    calg->wk_v1.y = MAX(groundLev, game_CamCheckGroundLevel(&calg->wk_v1)) + camPt0ff;

    calg->wk_v3 = traceBall.p;

    dist = UTL_GetDistanceXZ(&traceBall.p, &ball->target);
    UTL_MoveVectorSclXZ(&calg->wk_v3, &target, &calg->wk_v3, dist * 0.1f + camPt0cc);

    calg->wk_v3.y = (groundLev + traceBall.p.y) / 2.0f + camPt0ee;
    game_CamAvoidCantWatchTarget(&calg->wk_v1, traceBall.p);
    calg->timer = 0;
    calg->wk[3] = 0.5f;

    UTL_SetFocus(calg->cam, calg->wk[0]);
    CALG_MoveLinearFromNowWatch(calg);
}

/*
================
game_CamLPat1

Camera 59, the ball falls into the cup. If it has been rolling for a second, puts it back by that second. Goes down
towards the cup
================
*/
void game_CamLPat1(Calg *calg)
{
    float angle;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec watchVec;
    GameInfo *game;
    Ball *ball;

    game = CAM_GAME(calg);
    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->mode++;

        if (ball->time > 30) {
            calg->wk[7] = 1.0f;

            TRC_PlayBall(0, ball->time - 30, ball, ball);    // puts the ball back

            calg->wk_v2 = game->cup_p;
            calg->wk_v3 = game->cup_p;

            RwV3dSub(&watchVec, &ball->p, &game->cup_p);

            UTL_MoveVectorSclXZ(&calg->wk_v0, &watchVec, &game->cup_p, 0.3f);
            calg->wk_v0.y += UTL_GetDistance(&ball->p, &game->cup_p) * 2.0f;
            UTL_MoveVectorSclXZ(&calg->wk_v1, &watchVec, &game->cup_p, 0.3f);
            calg->wk_v1.y += 1.0f;
            calg->wk[3] = 1.6f;

            game->flag_cupin[CAM_PLYR(calg)->no] = 0;
        } else {
            calg->wk_v2 = game->cup_p;
            calg->wk_v3 = game->cup_p;

            calg->watch.p = game->cup_p;
            RwV3dSub(&watchVec, &ball->p, &game->cup_p);
            UTL_MoveVectorSclXZ(&calg->wk_v0, &watchVec, &game->cup_p, 0.3f);
            calg->wk_v0.y += 1.0f;
            calg->wk_v1 = calg->wk_v0;
            calg->wk[3] = 0.0f;
        }
    }

    if (calg->wk[7] == 1.0f && calg->wk[3] * 30.0f < calg->timer) {
        calg->wk[7] = 2.0f;
    }
    UTL_SetFocus(calg->cam, 1.0f);

    CALG_MoveLinear(calg);
}

float camBSTaa = 2.0f;
float camBSTbb = 1.5f;
float camBSTcc = 0.5f;
float camBSTdd = 1.0f;
float camBSTee = 0.5f;

/*
================
game_CamBallStop

Camera 60, the ball has stopped. Goes in a second to a place behind the ball, looking towards the cup, unless the ball
is lost, in the cup or close to it
================
*/
void game_CamBallStop(Calg *calg)
{
    static CalgWatch startWatch;
    static float distPtoD;
    static MagVec startWatchVec;
    static float startWatchTheta;
    static float startZoom;
    static MagVec ballToCupVec;
    static float ballToCupTheta;
    static BOOL cameraMoveFlg;
    float rotTheta;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float distCamToBall;    // unused as well
    float nowPercentage;    // unused as well
    MagVec watchVec;    // unused as well
    GameInfo *game;
    Ball *ball;

    game = CAM_GAME(calg);
    ball = CAM_BALL(calg);

    if (calg->mode == 0) {
        calg->timer = 0;
        startWatch = calg->watch;
        startZoom = calg->wk[0];
        calg->mode++;
        distPtoD = UTL_GetDistanceXZ(&startWatch.p, &startWatch.t);

        RwV3dSub(&startWatchVec, &startWatch.t, &startWatch.p);
        startWatchTheta = UTL_GetRotY(startWatchVec.x, startWatchVec.z);

        RwV3dSub(&ballToCupVec, &game->cup_p, &startWatch.t);
        ballToCupTheta = UTL_GetRotY(ballToCupVec.x, ballToCupVec.z);
        calg->wk_v0 = calg->watch.p;
        UTL_MoveVectorSclXZ(&calg->wk_v1, &ballToCupVec, &ball->p, camBSTbb * -1.0);
        calg->wk_v1.y += camBSTcc;
        calg->wk_v2 = calg->watch.t;
        calg->wk_v3 = ball->p;
        calg->wk_v3.y += camBSTee;
        calg->wk[1] = camBSTdd;
        calg->wk[2] = camBSTdd;
        calg->wk[3] = 1.0f;

        if (game_IsSeriousHazzard(ball->stop_attr) || ball->stop_attr == L_CUP
                || UTL_GetDistanceXZ(&ball->p, &game->cup_p) <= 2.0) {
            cameraMoveFlg = 0;
        } else {
            cameraMoveFlg = 1;
        }
    }

    if (cameraMoveFlg == 1) {
        CALG_MoveRotate(calg);
    } else {
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CamGetFuncTbl

Returns the table of the cameras for CALG_Exec
================
*/
CalgFunc **game_CamGetFuncTbl(void)
{
    static CalgFunc *game_calg_func_tbl[65] = {
        game_CamAdr, game_CamBackSwingStart, game_CamBackSwing, game_CamDownSwing, game_CamIFaway0,
        game_CamIFaway1, game_CamIBestshot0, game_CamIBestshot1, game_CamIBestshot2, game_CamIRf0, game_CamIRf1,
        game_CamIRf2, game_CamIRf3, game_CamIBk0, game_CamIBk1, game_CamIBk2, game_CamIWater0, game_CamIWater1,
        game_CamIFo0, game_CamIFo1, game_CamIPat0, game_CamFIDraw0, game_CamFIDraw1, game_CamFIDraw2,
        game_CamFIFade0, game_CamFIFade1, game_CamFIFade2, game_CamFIStra0, game_CamFIStra1, game_CamFIStra2,
        game_CamFWDraw0, game_CamFWDraw1, game_CamFWDraw2, game_CamFWDraw3, game_CamFWDraw4, game_CamFWFade0,
        game_CamFWFade1, game_CamFWFade2, game_CamFWFade3, game_CamFWFade4, game_CamFWStra0, game_CamFWStra1,
        game_CamFWStra2, game_CamFWStra3, game_CamFWStra4, game_CamLand0, game_CamLFaway0, game_CamLFaway1,
        game_CamLBk0, game_CamLWood0, game_CamLWood1, game_CamLGreen0, game_CamLRf0, game_CamLRf1, game_CamLRf2,
        game_CamLWater0, game_CamLWater1, game_CamLWater2, game_CamLPat0, game_CamLPat1, game_CamBallStop,
        game_CamFSmple0, game_CamFBallSight, game_CamFlyNormal, game_CamLandNormal
    };

    return game_calg_func_tbl;
}

/*
================
game_CamAddressSwitch

Picks the camera from the address to the down swing, and ends that part 0.4 seconds after the impact
================
*/
void game_CamAddressSwitch(GameInfo *game)
{
    PlyrSwing *swing;
    MagVec moveCameraVec;    // unused in the original as well: the debug info and the stack frame have it
    MagVec *tgt_v;
    float distTheta;

    tgt_v = &game->cur_plyr->spnt[game->cur_plyr->spnt_slct].pos;
    distTheta = UTL_GetRotY(tgt_v->x, tgt_v->z);

    if (game->phase < GAME_PHASE_PL_INIT) {
        return;
    }
    swing = &game->cur_plyr->swing;
    switch (game->cam_phase_stat) {
    case 0:
        if (game->phase < GAME_PHASE_BACK_SWING_START) {
            game_SetCalgNo(game, GAME_CAM_ADR);
            break;
        }

        if (game->phase == GAME_PHASE_BACK_SWING_START) {
            game_SetCalgNo(game, GAME_CAM_BACK_SWING_START);
            break;
        }

        if (game->phase == GAME_PHASE_BACK_SWING) {
            game_SetCalgNo(game, GAME_CAM_BACK_SWING);
        }

        if (game->phase == GAME_PHASE_DOWN_SWING) {
            game_SetCalgNo(game, GAME_CAM_DOWN_SWING);
        }

        if (swing->frame > swing->frame_impact + 12.0f) {    // 0.4 seconds
            game->cam_phase_stat = 2;
            swing->frame = swing->frame_impact + 1.0f;
        }
        break;
    default:
        printf("Error  in address_camera_switch  :%d\n", game->cam_phase_stat);
    }
}

/*
================
game_CamImpactSwitch

Picks the camera for the impact: another one for a putt and for some best shots
================
*/
void game_CamImpactSwitch(GameInfo *game)
{
    Ball *ball;
    PlyrSwing *swing;
    Plyr *plyr;

    ball = &game->cur_plyr->ball;
    swing = &game->cur_plyr->swing;
    plyr = game->cur_plyr;

    if (swing->club == CLUB_PUTTER) {
        game_SetCalgNo(game, GAME_CAM_L_PAT_0);
        return;
    }

    if (swing->best_shot == 2 && plyr->pl_count == 0 && plyr->par_count == 5) {
        game_SetCalgNo(game, GAME_CAM_I_BESTSHOT_2);
    } else if (swing->best_shot == 2 && swing->ball.dist >= 100.0f && !(plyr->rand1shot[1] & 1) && !plyr->is_cpu) {
        game_SetCalgNo(game, GAME_CAM_I_BESTSHOT_1);
    } else {
        game_SetCalgNo(game, GAME_CAM_I_FAWAY_1);
    }
}

/*
================
game_CamFlingSwitch

Picks the camera for the flight: another one for best shots, and for those that go 200 or further
================
*/
void game_CamFlingSwitch(GameInfo *game)
{
    Ball *ball;
    PlyrSwing *swing;
    Plyr *plyr;

    plyr = game->cur_plyr;
    ball = &game->cur_plyr->ball;
    swing = &game->cur_plyr->swing;

    if (swing->best_shot == 2 && swing->ball.dist >= 200.0f) {
        game_SetCalgNo(game, GAME_CAM_F_BALL_SIGHT);
    } else if (swing->best_shot == 2) {
        game_SetCalgNo(game, GAME_CAM_F_SMPLE_0);
    } else {
        game_SetCalgNo(game, GAME_CAM_FLY_NORMAL);
    }
}

/*
================
game_CheckLFaway0

Does game_CamLFaway0 suit this landing? After a long best shot, when the grass of game_CamSwitch is drawn, and in one
area of course 1, hole 9
================
*/
BOOL game_CheckLFaway0(GameInfo *game)
{
    Plyr *plyr;
    PlyrSwing *swing;

    plyr = game->cur_plyr;
    swing = &plyr->swing;

    if (swing->best_shot >= 2 && swing->ball.dist >= 100.0f) {
        return 1;
    }

    if (game->kusa_drw) {
        return 1;
    }

    if (game->course == 1 && game->hole == 9
            && ((game->cur_plyr->ball.drop_p.z <= -150.0f && game->cur_plyr->ball.drop_p.z >= -210.0f
            && game->cur_plyr->ball.drop_p.x <= -80.0f && game->cur_plyr->ball.drop_p.x >= -170.0f)
            || (game->cur_plyr->ball.stop_p.z <= -150.0f && game->cur_plyr->ball.stop_p.z >= -210.0f
            && game->cur_plyr->ball.stop_p.x <= -80.0f && game->cur_plyr->ball.stop_p.x >= -170.0f))) {
        return 1;
    }

    return 0;
}

/*
================
game_CamLandingSwitch

Picks the camera for the landing
================
*/
void game_CamLandingSwitch(GameInfo *game)
{
    int h2d;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float dist;
    float distY;
    Ball *ball;
    PlyrSwing *swing;
    Plyr *plyr;
    int land_attr;
    BOOL flgLFaway0;

    ball = &game->cur_plyr->ball;
    swing = &game->cur_plyr->swing;
    plyr = game->cur_plyr;
    land_attr = ball->drop_attr;
    dist = UTL_GetDistanceXZ(&ball->p, &game->cup_p);
    distY = fabs(ball->p.y - game->cup_p.y);

    if ((dist < 0.5 && distY < 1.5f) || game->calg.wk[7] == 1.0f) {
        game_SetCalgNo(game, GAME_CAM_L_PAT_1);
        return;
    }

    if (swing->club == CLUB_PUTTER) {
        game_SetCalgNo(game, GAME_CAM_L_PAT_0);
        return;
    }

    flgLFaway0 = game_CheckLFaway0(game);

    if (flgLFaway0 && game->cam_phase_stat == 0) {
        game_SetCalgNo(game, GAME_CAM_L_FAWAY_0);
        if (ball->time > ball->drop_time - 1) {
            game->cam_phase_stat++;
        }
    } else {
        if (flgLFaway0 && fabs(swing->ball.stop_p.y - swing->ball.drop_p.y) < 2.0
                && swing->ball.drop_attr != L_BRIDGE && game->cam_phase_stat == 1) {
            game_SetCalgNo(game, GAME_CAM_LAND_0);
        } else {
            game_SetCalgNo(game, GAME_CAM_LAND_NORMAL);
        }
    }
}

/*
================
game_CamBallstopSwitch

Picks the camera for the ball that has stopped
================
*/
void game_CamBallstopSwitch(GameInfo *game)
{
    game_SetCalgNo(game, GAME_CAM_BALL_STOP);
}

/*
================
game_CamInit

Starts with the address
================
*/
void game_CamInit(GameInfo *game)
{
    game->cam_phase = GAME_CAM_PHASE_INIT;
    game->calg.ptr[0] = game;

    game_SetCalgNo(game, GAME_CAM_ADR);
}

/*
================
game_CamSwitch

Picks the camera. game->cam_phase is the part of the shot, GAME_CAM_PHASE_...
================
*/
void game_CamSwitch(GameInfo *game)
{
    float remain;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int h2d;
    static int before_play_frame;
    Ball *ball;
    PlyrSwing *swing;
    MagVec target;
    MagVec kusaPos;
    Ball *traceBall;
    Cls tmpCls;

    traceBall = &game->cur_plyr->swing.ball;
    ball = &game->cur_plyr->ball;
    swing = &game->cur_plyr->swing;

    switch (game->cam_phase) {
    case GAME_CAM_PHASE_INIT:
        if (game->phase == GAME_PHASE_BALL_IMAGE) {
            game->cam_phase = GAME_CAM_PHASE_ADDRESS;
            game->cam_phase_stat = 0;
        }
        break;
    case GAME_CAM_PHASE_ADDRESS:
        game_CamAddressSwitch(game);
        if (game->phase == GAME_PHASE_BALL_IMAGE) {
            break;
        }

        if (game->cam_phase_stat == 2) {
            game->cam_phase = GAME_CAM_PHASE_IMPACT;
            game->cam_phase_stat = 0;
        }
        break;
    case GAME_CAM_PHASE_IMPACT:
        game_CamImpactSwitch(game);
        if (swing->frame >= swing->frame_finish) {
            game->cam_phase = GAME_CAM_PHASE_FLY;
            game->cam_phase_stat = 0;

            game->camFlyCamStartTime = ball->time;

            h2d = ball->drop_time - ball->top_time;
            game->camLandCamStartTime = ball->drop_time - h2d / 5;
        } else if (swing->frame > swing->frame_impact + 3.0f && swing->club == CLUB_PUTTER) {
            game->cam_phase = GAME_CAM_PHASE_LAND;
            game->cam_phase_stat = 0;
        }
        break;
    case GAME_CAM_PHASE_FLY:
        game_CamFlingSwitch(game);
        if (ball->time > game->camLandCamStartTime && game->calg.alg_no > 0) {
            game->cam_phase = GAME_CAM_PHASE_LAND;
            game->cam_phase_stat = 0;
            game->calg.wk_watch = game->calg.watch;
            game->calg.wk[7] = 0.0f;

            if ((game->hole == 7 || game->hole == 11 || game->hole == 15) && game->course != 2
                    && swing->ball.dist > 100.0f) {
                RwV3dSub(&target, &traceBall->stop_p, &traceBall->drop_p);
                UTL_MoveVectorSclXZ(&kusaPos, &target, &traceBall->drop_p, kusaOfs);

                tmpCls.layer = NULL;
                tmpCls.tri = NULL;
                CLS_GetPlayerHeight(&tmpCls, &kusaPos, 0.0f);
                if (tmpCls.attr == L_ROUGH) {
                    game->kusa_drw = 1;
                    CORS_SetKusa(&kusaPos);
                }
            }
        }
        break;
    case GAME_CAM_PHASE_LAND:
        game_CamLandingSwitch(game);
        if (ball->stat == BALL_STAT_STOP || ball->stat == BALL_STAT_CUPIN) {
            game->cam_phase = GAME_CAM_PHASE_BALLSTOP;
        }
        break;
    case GAME_CAM_PHASE_BALLSTOP:
        game_CamBallstopSwitch(game);
        break;
    default:
        printf("CmScheduler Erorr !!\n");
    }
}

/*
================
game_SetCalgNo

Changes to camera calg_no.

BUG: calg_name has no entry for game_CamIBestshot2, 8. The cameras from there on get the name of the next one, and
that of game_CamLandNormal, 64, is read from behind the end of the table
================
*/
void game_SetCalgNo(GameInfo *game, int calg_no)
{
    static char *calg_name[69] = {
        "LandNormal", "WatchBall", "PadControl", "Keep", "_", "ADR", "BACK_SWING_START", "BACK_SWING",
        "DOWN_SWING", "I_FAWAY_0", "I_FAWAY_1", "I_BEST_0", "I_BEST_1", "I_RF_0", "I_RF_1", "I_RF_2", "I_RF_3",
        "I_BK_0", "I_BK_1", "I_BK_2", "I_WATER_0", "I_WATER_1", "I_FO_0", "I_FO_1", "I_PAT_0", "F_I_DRAW_0",
        "F_I_DRAW_1", "F_I_DRAW_2", "F_I_FADE_0", "F_I_FADE_1", "F_I_FADE_2", "F_I_STRA_0", "F_I_STRA_1",
        "F_I_STRA_2", "F_W_DRAW_0", "F_W_DRAW_1", "F_W_DRAW_2", "F_W_DRAW_3", "F_W_DRAW_4", "F_W_FADE_0",
        "F_W_FADE_1", "F_W_FADE_2", "F_W_FADE_3", "F_W_FADE_4", "F_W_STRA_0", "F_W_STRA_1", "F_W_STRA_2",
        "F_W_STRA_3", "F_W_STRA_4", "LAND0", "L_FAWAY_0", "L_FAWAY_1", "L_BK_0", "L_WOOD_0", "L_WOOD_1",
        "L_GREEN_0", "L_RF_0", "L_RF_1", "L_RF_2", "L_WATER_0", "L_WATER_1", "L_WATER_2", "L_PAT_0", "L_PAT_1",
        "BALL_STOP", "F_SMPLE_0", "F_BALL_SIGHT", "FLY_NORMAL", "LAND_NORMAL"
    };

    if (game->calg.alg_no != calg_no) {
        game->calg.next_alg_no = calg_no;
        printf("Set Game Cam : %s → %s\n", calg_name[game->calg.alg_no + 5], calg_name[calg_no + 5]);
    }
}
