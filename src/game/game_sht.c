// game_sht.c -- works out shots: the points that the player can aim at, and the club, the power and the direction that take
// the ball there. It does so by trying: game_ShtSimulate plays a shot to its end without drawing it
//
// shot_situation (SHOT_SITUATION_...) has the clubs' numbers up to the sand wedge. Two short shots and the putter follow. L_SKY as
// a kind of ground is none: the ball is in the air. There are 30
// frames a second.

#include "common.h"

// nothing reads this
float game_ball_swing_level[] = {
    0.0f, 0.063f, 0.091f, 0.161f, 0.216f, 0.3f, 0.383f, 0.48f, 0.631f, 0.772f, 0.88f, 0.955f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
};

/*
================
game_ShtSetIpcData

Works out from a swing the speed and the spin that the ball starts with. impactPos.x is how far the swing went wrong, and turns
the shot aside
================
*/
void game_ShtSetIpcData(Plyr *plyr, PlyrSwing *swing)
{
    BallIpc *ipc;
    MagMtx mtx;
    MagVec v;
    MagVec v2;

    game_SetImpactSpeed(&swing->ball, plyr, swing);
    ipc = &swing->ipc;
    ipc->hitpos = swing->hitpos;
    ipc->club_loft = CLUB_GetLoft(swing->club) * M_PI / 180.0;
    ipc->theta = swing->theta;
    ipc->power = swing->power;
    ipc->impact_spd = swing->impact_spd;

    ipc->rnd.x = ipc->rnd.y = ipc->rnd.z = 0.0f;

    SET_VECTOR(&v, 0.0f, 0.0f, -swing->impact_spd);
    UTL_InitMatrix(&mtx);
    if (swing->club == CLUB_PUTTER) {
        UTL_RotateY(&mtx, swing->ry + swing->impactPos.x * 10.0f);
    } else {
        UTL_RotateY(&mtx, swing->ry + swing->impactPos.x * 15.0f);
    }
    UTL_RotateX(&mtx, swing->Loft + swing->LoftPlus);
    UTL_Transform(&mtx, &ipc->first_v, &v);

    ipc->first_v.x *= swing->bonus / 100.0f + 1.0f;
    ipc->first_v.z *= swing->bonus / 100.0f + 1.0f;

    if (swing->club == CLUB_PUTTER) {
        // only the part of the speed that goes along the ground
        v2 = ipc->first_v;
        v2.y -= 0.005f;
        CLS_GetPlayerHeight(&swing->ball.hit, &swing->ball.p, 0.0f);
        RwV3dCrossProduct(&v, &swing->ball.hit.Normal, &v2);
        RwV3dCrossProduct(&ipc->first_v, &v, &swing->ball.hit.Normal);
    }

    PLYR_ShtRotateDataSet(swing);
}

/*
================
game_CalcWindPower

Nothing calls this
================
*/
static void game_CalcWindPower(GameInfo *game, Ball *ball)
{
    float pow;

    pow = game->wind_pow * 1000.0f / 5.2 / 30.0;
    ball->wind_vec.x *= pow;
    ball->wind_vec.y *= pow;
    ball->wind_vec.z *= pow;
}

/*
================
game_CanShot

Returns 1 if nothing stands in the way of a shot that starts at yAngle degrees, for the first dist metres: neither the slope
grThetaZ nor anything 5 degrees above or below that line. The leaves of a tree don't count
================
*/
BOOL game_CanShot(MagVec *shotP, MagVec *vecToDistXZ, float yAngle, float dist, float grThetaZ)
{
    MagVec checkPoint;
    Cls cls;

    if (grThetaZ + 2.0f >= yAngle) {
        return 0;
    }

    UTL_MoveVectorSclXZ(&checkPoint, vecToDistXZ, shotP, dist);
    checkPoint.y += tanf(DEG2RAD(yAngle - 5.0f)) * dist;
    cls.tri = NULL;
    cls.layer = NULL;
    if (CLS_HitCheck(&cls, shotP, &checkPoint) == 1) {
        if (cls.attr != L_WOOD) {
            return 0;
        }
    }
    UTL_MoveVectorSclXZ(&checkPoint, vecToDistXZ, shotP, dist);
    checkPoint.y += tanf(DEG2RAD(yAngle + 5.0f)) * dist;
    cls.tri = NULL;
    cls.layer = NULL;
    if (CLS_HitCheck(&cls, shotP, &checkPoint) == 1) {
        if (cls.attr != L_WOOD) {
            return 0;
        }
    }

    return 1;
}

/*
================
game_SetBestDriveShot

Returns the shot_situation of the longest club for a shot from cur_pos to dist_pos, by the ground and by what stands in the way.
If only the sand wedge gets over that, LoftPlus says how much higher than usual it has to go.
BUG: the first loop passes loft in place of shotAngle, so it tries the same angle again and again, and never sets a LoftPlus
other than 0
================
*/
int game_SetBestDriveShot(PlyrSpnt *spnt, MagVec *cur_pos, MagVec *dist_pos)
{
    int attr;
    int shot_situation;
    float xzDist;
    float yDist;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float shotAngle;
    float angle;    // unused as well
    MagVec checkPoint;    // unused as well
    MagVec vecCurToDist;
    int loop;
    float loft;
    Cls cls;    // unused as well
    PlyrSpnt tmpSpnt;
    PlyrSwing *swing;

    swing = &spnt->swing;

    attr = swing->ball.shot_attr;
    shot_situation = SHOT_SITUATION_W1FULL;

    switch (attr) {
    case L_TEE:
        shot_situation = SHOT_SITUATION_W1FULL;
        break;
    case L_GREEN:
    case L_GREENEDGE:
        shot_situation = SHOT_SITUATION_PUTTER25Y;
        printf("bestDrShot:putter\n");
        return shot_situation;
    case L_FAIRWAY:
        shot_situation = SHOT_SITUATION_W3FULL;
        break;
    case L_FAIRWAYEDGE:
        shot_situation = SHOT_SITUATION_I3FULL;
        break;
    default:
        shot_situation = SHOT_SITUATION_I5FULL;
        break;
    }

    RwV3dSub(&vecCurToDist, dist_pos, cur_pos);
    xzDist = UTL_GetDistanceXZ(cur_pos, dist_pos) / 2.0f;
    xzDist = MIN(xzDist, 60.0f);

    tmpSpnt = *spnt;
    tmpSpnt.swing.club = shot_situation;
    game_SetShotType(&tmpSpnt);
    loft = tmpSpnt.swing.Loft;

    for (shotAngle = loft; shotAngle > 3.0f; shotAngle -= 1.0) {
        if (game_CanShot(cur_pos, &vecCurToDist, loft, xzDist, swing->GrThetaZ) == 1) {
            break;
        }
    }

    if (shotAngle > 3.0f) {
        swing->LoftPlus = shotAngle - loft;

        return shot_situation;
    }

    for (loop = shot_situation; loop < CLUB_MAX; loop++) {
        tmpSpnt.swing.club = loop;
        game_SetShotType(&tmpSpnt);
        loft = tmpSpnt.swing.Loft;
        if (game_CanShot(cur_pos, &vecCurToDist, loft, xzDist, swing->GrThetaZ) == 1) {
            break;
        }
    }
    if (loop < CLUB_PUTTER) {
        return loop;
    }

    tmpSpnt.swing.club = CLUB_SAND_W;
    game_SetShotType(&tmpSpnt);
    loft = tmpSpnt.swing.Loft;

    for (shotAngle = loft; shotAngle < 80.0f; shotAngle += 1.0f) {
        if (game_CanShot(cur_pos, &vecCurToDist, shotAngle, xzDist, swing->GrThetaZ) == 1) {
            break;
        }
    }

    if (shotAngle < 80.0f) {
        swing->LoftPlus = shotAngle - loft;

        return 12;
    }

    return 12;
}

/*
================
game_GetClubFromShtSituation
================
*/
int game_GetClubFromShtSituation(int shot_situation, int shot_type)
{
    int club;

    switch (shot_situation) {
    case SHOT_SITUATION_W1FULL:
        club = CLUB_WOOD_1;
        break;
    case SHOT_SITUATION_W3FULL:
        club = CLUB_WOOD_3;
        break;
    case SHOT_SITUATION_W4FULL:
        club = CLUB_WOOD_4;
        break;
    case SHOT_SITUATION_W5FULL:
        club = CLUB_WOOD_5;
        break;
    case SHOT_SITUATION_I3FULL:
        club = CLUB_IRON_3;
        break;
    case SHOT_SITUATION_I4FULL:
        club = CLUB_IRON_4;
        break;
    case SHOT_SITUATION_I5FULL:
        club = CLUB_IRON_5;
        break;
    case SHOT_SITUATION_I6FULL:
        club = CLUB_IRON_6;
        break;
    case SHOT_SITUATION_I7FULL:
        club = CLUB_IRON_7;
        break;
    case SHOT_SITUATION_I8FULL:
        club = CLUB_IRON_8;
        break;
    case SHOT_SITUATION_I9FULL:
        club = CLUB_IRON_9;
        break;
    case SHOT_SITUATION_PWFULL:
        club = CLUB_PICTHING_W;
        break;
    case SHOT_SITUATION_SWFULL:
        club = CLUB_SAND_W;
        break;
    case SHOT_SITUATION__60Y:
    case SHOT_SITUATION_28Y:
        if (shot_type == BALL_HIGH) {
            club = CLUB_SAND_W;
        } else if (shot_type == BALL_LOW) {
            club = CLUB_IRON_6;
        } else {
            club = CLUB_PICTHING_W;
        }
        break;
    case SHOT_SITUATION_PUTTER25Y:
        club = CLUB_PUTTER;
        break;
    default:
        club = CLUB_IRON_5;
        printf("game_GetClubFromShtSituation situation Err!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    return club;
}

/*
================
game_SetBestClub

Looks for the shortest club that reaches the point with full power, one try in each call. Returns 1 when it is found. shotReach
is 1 for the situations that reach it, -1 for those that don't, and 0 for the ones between max_shot and min_shot that aren't tried
yet. datSpntType 0 means that the ball has to come down at the point, otherwise it has to stop there
================
*/
BOOL game_SetBestClub(Plyr *plyr, PlyrSpnt *spnt, BOOL initFlg, int datSpntType)
{
    PlyrSwing *swing;
    MagVec tgt_v;
    int loop;
    static int max_shot;
    static int min_shot;
    static int shotReach[17];
    float resultDist;

    swing = &spnt->swing;
    if (initFlg) {
        max_shot = swing->best_drive_shot;
        printf("SetBestClub:bestDrShot:%d\n", max_shot);
        if (swing->ball.shot_attr == L_GREEN || swing->ball.shot_attr == L_GREENEDGE) {
            min_shot = SHOT_SITUATION_MAX;
            shotReach[SHOT_SITUATION_MAX] = -1;
            shotReach[min_shot] = -1;
        } else {
            min_shot = SHOT_SITUATION_PUTTER25Y;
            shotReach[SHOT_SITUATION_PUTTER25Y] = -1;
            shotReach[SHOT_SITUATION_MAX] = -1;
        }

        for (loop = 0; loop <= max_shot; loop++) {
            shotReach[loop] = 1;
        }
        for (; loop < min_shot; loop++) {
            shotReach[loop] = 0;
        }
    }
    swing->shot_situation = (min_shot + max_shot) / 2;
    swing->club = game_GetClubFromShtSituation(swing->shot_situation, swing->shot_type);

    if (shotReach[swing->shot_situation]) {
        for (loop = SHOT_SITUATION_MAX; loop >= 0; loop--) {
            if (shotReach[loop] == 1) {
                break;
            }
        }

        swing->shot_situation = loop;
        swing->club = game_GetClubFromShtSituation(swing->shot_situation, swing->shot_type);

        if (swing->club == CLUB_PUTTER) {
            spnt->type = BALL_STRAIGHT;
        }
        RwV3dSub(&tgt_v, &spnt->pos, &plyr->ball.p);
        spnt->dist = UTL_GetSizeVectorXZ(&tgt_v);

        PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
        game_SetShotType(spnt);
        game_SetImpactBonus(plyr, &spnt->swing);
        spnt->swing.ball = plyr->ball;
        game_ShtSimulate(plyr, &spnt->swing, 0, -1);
        printf("SetBestClub:best_shot=%d\n", swing->shot_situation);
        if (swing->ball.shot_attr == L_GREEN && swing->club != CLUB_PUTTER) {
            printf("aaa\n");
        }
        return 1;
    }

    RwV3dSub(&tgt_v, &spnt->pos, &plyr->ball.p);
    spnt->dist = UTL_GetSizeVectorXZ(&tgt_v);

    PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
    game_SetShotType(spnt);
    game_SetImpactBonus(plyr, &spnt->swing);
    spnt->swing.ball = plyr->ball;
    spnt->swing.power = 1.0f;
    game_ShtSimulate(plyr, &spnt->swing, 0, -1);

    if (datSpntType == 0) {
        resultDist = UTL_GetDistance(&spnt->swing.ball.drop_p, &swing->ball.shot_p);
    } else {
        resultDist = spnt->swing.ball.dist;
    }

    if (resultDist >= spnt->dist || spnt->swing.ball.stop_attr == L_CUP) {
        max_shot = swing->shot_situation;
        for (loop = 0; loop <= max_shot; loop++) {
            shotReach[loop] = 1;
        }
    } else {
        min_shot = swing->shot_situation;
        for (loop = min_shot; loop < SHOT_SITUATION_MAX; loop++) {
            shotReach[loop] = -1;
        }
    }
    return 0;
}

/*
================
game_SetBestPower

Looks for the power and the direction that bring the ball closest to the point, one try in each call and 15 at most. With
initFlg it only starts the search. Returns 0 while it goes on, 1 when the shot is found, and -1 or -2 when the best one ends in a
hazard or a serious one. With exactClcFlg 0 it is content with a hundredth of the distance.

Where the point lies between the results of two tries, the next one is halfway between them, otherwise k and ry correct the last
one. diff_min is the best result so far: a distance to the point, negative if the ball ended in a hazard.
BUG: in the first try loop is 0, and pow[-1] is read if the ball hit the cup before
================
*/
int game_SetBestPower(Plyr *plyr, PlyrSpnt *spnt, BOOL initFlg, int datSpntType, BOOL exactClcFlg)
{
    PlyrSwing *swing;
    MagVec tgt_v;
    MagVec v;
    float diff;
    static float k;
    static float ry;
    static float resultTheta = 0.0f;
    static float diff_min;
    static float tgt_ry;
    static PlyrSwing swing_min;
    static float pow[16];
    static float dst[16];
    static float resultThetaData[16];
    static float theta[16];
    static float searchPowMax;
    static float searchPowMin;
    static float searchDistMax;
    static float searchDistMin;
    static int loop;
    static int tryCounter;
    MagVec *resultPoint;
    float resultDist;
    int tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Cls spnt_cls;

    spnt_cls.tri = NULL;
    spnt_cls.layer = NULL;
    CLS_GetPlayerHeight(&spnt_cls, &spnt->pos, 0.0f);
    swing = &spnt->swing;
    RwV3dSub(&tgt_v, &spnt->pos, &swing->ball.shot_p);
    tgt_ry = UTL_GetRotY(tgt_v.x, tgt_v.z);

    if (initFlg) {
        k = 0.5f;
        tryCounter = 14;
        diff_min = -9999999.0f;

        loop = 0;
        ry = 0.0f;
        return 0;
    }

    if (swing->ball.cupHitFlg == 1) {
        swing->power = pow[loop - 1] - 0.01;
    } else if (loop >= 4) {
        if ((dst[loop - 2] <= spnt->dist && spnt->dist <= dst[loop - 1])
                || (dst[loop - 1] <= spnt->dist && spnt->dist <= dst[loop - 2])) {
            swing->power = (pow[loop - 2] + pow[loop - 1]) / 2.0f;
        } else if ((dst[loop - 3] <= spnt->dist && spnt->dist <= dst[loop - 1])
                || (dst[loop - 1] <= spnt->dist && spnt->dist <= dst[loop - 3])) {
            swing->power = (pow[loop - 3] + pow[loop - 1]) / 2.0f;
        } else {
            swing->power *= k;
        }
    } else if (loop >= 3) {
        if ((dst[loop - 2] <= spnt->dist && spnt->dist <= dst[loop - 1])
                || (dst[loop - 1] <= spnt->dist && spnt->dist <= dst[loop - 2])) {
            swing->power = (pow[loop - 2] + pow[loop - 1]) / 2.0f;
        } else {
            swing->power *= k;
        }
    } else {
        swing->power *= k;
    }

    if (swing->power > 1.0f) {
        swing->power = 1.0f;
    }

    if (swing->power < 0.001f) {
        swing->power = 0.001f;
    }

    if (loop >= 4) {
        if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 2])
                || (resultThetaData[loop - 2] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
            swing->theta = (theta[loop - 2] + theta[loop - 1]) / 2.0f;
        } else if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 3])
                || (resultThetaData[loop - 3] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
            swing->theta = (theta[loop - 3] + theta[loop - 1]) / 2.0f;
        } else {
            swing->theta -= ry;
        }
    } else if (loop >= 3) {
        if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 2])
                || (resultThetaData[loop - 2] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
            swing->theta = (theta[loop - 2] + theta[loop - 1]) / 2.0f;
        } else {
            if (fabs(ry) < 1.0) {
                if (ry > 0.0f) {
                    ry = 1.0f;
                } else {
                    ry = -1.0f;
                }
            }
            swing->theta -= ry;
        }
    } else if (loop > 0) {
        if (fabs(ry) < 1.0) {
            if (ry > 0.0f) {
                ry = 1.0f;
            } else {
                ry = -1.0f;
            }
        }
        swing->theta -= ry;
    }

    if (swing->theta > 360.0f) {
        swing->theta -= 360.0f;
    }
    PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
    game_SetShotType(spnt);

    swing->ball = plyr->ball;

    game_ShtSimulate(plyr, swing, exactClcFlg, spnt->no);

    if (datSpntType == 0) {
        resultPoint = &swing->ball.drop_p;
        resultDist = UTL_GetDistance(resultPoint, &swing->ball.shot_p);
    } else {
        resultPoint = &swing->ball.stop_p;
        resultDist = UTL_GetDistance(resultPoint, &swing->ball.shot_p);
    }

    diff = UTL_GetDistance(resultPoint, &spnt->pos);

    if (swing->ball.stop_attr == L_CUP) {
        diff = 0.0f;
    } else if (game_IsSeriousHazzard(swing->ball.stop_attr)) {
        diff = -999999.0f;
    } else if (game_IsHazzard(swing->ball.stop_attr) && swing->ball.stop_attr != spnt_cls.attr) {
        diff *= -1.0f;
    }

    if ((diff_min < 0.0f && diff >= 0.0f) || (diff_min >= 0.0f && diff >= 0.0f && diff < diff_min)
            || (diff_min < 0.0f && diff < 0.0f && diff > diff_min)) {
        diff_min = diff;
        swing_min = *swing;
    }

    if (swing->ball.dist != 0.0f) {
        k = spnt->dist / resultDist;
    } else {
        k = 100.0f;
    }

    RwV3dSub(&v, resultPoint, &swing->ball.shot_p);

    resultTheta = UTL_GetRotY(v.x, v.z);
    if (resultTheta - tgt_ry < -180.0f) {
        resultTheta += 360.0f;
    }
    if (resultTheta - tgt_ry > 180.0f) {
        resultTheta -= 360.0f;
    }

    ry = resultTheta - tgt_ry;

    pow[loop] = swing->power;
    dst[loop] = resultDist;
    theta[loop] = swing->theta;
    resultThetaData[loop] = resultTheta;
    loop++;

    tryCounter--;

    if (exactClcFlg == 0) {
        if (diff_min >= 0.0f && spnt->dist / 100.0f >= diff_min) {
            tryCounter = -1;
        }
    }

    if (tryCounter >= 0 && swing->ball.stop_attr != L_CUP) {
        return 0;
    }

    *swing = swing_min;
    if (swing->ball.shot_attr == L_GREEN) {
        if (swing->power > 1.0f) {
            swing->power = 1.0f;
        }
    }
    swing->ball = plyr->ball;
    game_ShtSimulate(plyr, swing, 1, spnt->no);

    if (game_IsSeriousHazzard(swing->ball.stop_attr)) {
        return -2;
    }
    if (game_IsHazzard(swing->ball.stop_attr) && swing->ball.stop_attr != spnt_cls.attr) {
        return -1;
    }

    return 1;
}

/*
================
game_SetBestPowerPutting

The same for a putt, with 100 tries at most. patOverFlg says whether the ball went past the cup or touched it.
BUG: in the first try loop is 0, so patOverFlg[-1] and pow[-1] are read
================
*/
int game_SetBestPowerPutting(Plyr *plyr, PlyrSpnt *spnt, BOOL initFlg)
{
    PlyrSwing *swing;
    MagVec tgt_v;
    MagVec v;
    MagVec ballToCup;
    MagVec shotPointToCup;
    float diff;
    static float k;
    static float ry;
    static float resultTheta = 0.0f;
    static float diff_min;
    static float tgt_ry;
    static PlyrSwing swing_min;
    static float pow[101];
    static float dst[101];
    static float resultThetaData[101];
    static float theta[101];
    static float searchPowMax;
    static float searchPowMin;
    static float searchDistMax;
    static float searchDistMin;
    static int loop;
    static int tryCounter;
    static BOOL patOverFlg[101];
    MagVec *resultPoint;
    float resultDist;
    int tmp;
    Cls spnt_cls;

    spnt_cls.tri = NULL;
    spnt_cls.layer = NULL;
    CLS_GetPlayerHeight(&spnt_cls, &spnt->pos, 0.0f);

    swing = &spnt->swing;
    RwV3dSub(&tgt_v, &spnt->pos, &swing->ball.shot_p);
    tgt_ry = UTL_GetRotY(tgt_v.x, tgt_v.z);

    if (initFlg) {
        k = 0.3f;
        tryCounter = 99;
        diff_min = -9999999.0f;

        loop = 0;
        ry = 0.0f;
        return 0;
    }

    if (loop >= 4) {
        if (patOverFlg[loop - 2] != patOverFlg[loop - 1]) {
            swing->power = (pow[loop - 2] + pow[loop - 1]) / 2.0f;
        } else if (patOverFlg[loop - 3] != patOverFlg[loop - 1]) {
            swing->power = (pow[loop - 3] + pow[loop - 1]) / 2.0f;
        } else {
            if (patOverFlg[loop - 1]) {
                swing->power = pow[loop - 1] - 0.01f;
            } else {
                swing->power = pow[loop - 1] + 0.01f;
            }
        }
    } else if (loop >= 3) {
        if (patOverFlg[loop - 2] != patOverFlg[loop - 1]) {
            swing->power = (pow[loop - 2] + pow[loop - 1]) / 2.0f;
        } else {
            if (patOverFlg[loop - 1]) {
                swing->power = pow[loop - 1] - 0.01f;
            } else {
                swing->power = pow[loop - 1] + 0.01f;
            }
        }
    } else {
        if (patOverFlg[loop - 1]) {
            swing->power = pow[loop - 1] - 0.01f;
        } else {
            swing->power = pow[loop - 1] + 0.01f;
        }
    }

    if (swing->power > 1.0f) {
        swing->power = 1.0f;
    }

    if (swing->power < 0.001f) {
        swing->power = 0.001f;
    }

    if (swing->ball.cupHitFlg != 1 || swing->club != CLUB_PUTTER) {
        if (loop >= 4) {
            if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 2])
                    || (resultThetaData[loop - 2] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
                swing->theta = (theta[loop - 2] + theta[loop - 1]) / 2.0f;
            } else if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 3])
                    || (resultThetaData[loop - 3] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
                swing->theta = (theta[loop - 3] + theta[loop - 1]) / 2.0f;
            } else {
                swing->theta -= ry;
            }
        } else if (loop >= 3) {
            if ((resultThetaData[loop - 1] < tgt_ry && tgt_ry < resultThetaData[loop - 2])
                    || (resultThetaData[loop - 2] < tgt_ry && tgt_ry < resultThetaData[loop - 1])) {
                swing->theta = (theta[loop - 2] + theta[loop - 1]) / 2.0f;
            } else {
                if (fabs(ry) < 1.0) {
                    if (ry > 0.0f) {
                        ry = 1.0f;
                    } else {
                        ry = -1.0f;
                    }
                }
                swing->theta -= ry;
            }
        } else if (loop > 0) {
            if (fabs(ry) < 1.0) {
                if (ry > 0.0f) {
                    ry = 1.0f;
                } else {
                    ry = -1.0f;
                }
            }
            swing->theta -= ry;
        }
    }
    if (swing->theta > 360.0f) {
        swing->theta -= 360.0f;
    }
    PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
    game_SetShotType(spnt);

    swing->ball = plyr->ball;

    game_ShtSimulate(plyr, swing, 3, spnt->no);

    resultPoint = &swing->ball.stop_p;
    resultDist = UTL_GetDistance(resultPoint, &swing->ball.shot_p);

    diff = UTL_GetDistance(resultPoint, &spnt->pos);

    if (swing->ball.stop_attr == L_CUP) {
        diff = 0.0f;
    } else if (game_IsSeriousHazzard(swing->ball.stop_attr)) {
        diff = -999999.0f;
    } else if (game_IsHazzard(swing->ball.stop_attr) && swing->ball.stop_attr != spnt_cls.attr) {
        diff *= -1.0f;
    }

    if ((diff_min < 0.0f && diff >= 0.0f) || (diff_min >= 0.0f && diff >= 0.0f && diff < diff_min)
            || (diff_min < 0.0f && diff < 0.0f && diff > diff_min)) {
        diff_min = diff;
        swing_min = *swing;
    }

    if (swing->ball.dist != 0.0f) {
        k = spnt->dist / resultDist;
    } else {
        k = 100.0f;
    }

    patOverFlg[loop] = swing->ball.cupHitFlg;

    // from the first moment on where the cup is behind the ball
    for (tmp = 0; tmp <= swing->ball.stop_time; tmp++) {
        v = *TRC_PlayPos(spnt->no, tmp);
        RwV3dSub(&ballToCup, &swing->ball.target, &v);
        RwV3dSub(&shotPointToCup, &swing->ball.target, &swing->ball.shot_p);
        if (ballToCup.x * shotPointToCup.x + ballToCup.z * shotPointToCup.z < 0.0f) {
            patOverFlg[loop] = 1;
            break;
        }
    }

    RwV3dSub(&v, &v, &swing->ball.shot_p);

    resultTheta = UTL_GetRotY(v.x, v.z);
    if (resultTheta - tgt_ry < -180.0f) {
        resultTheta += 360.0f;
    }
    if (resultTheta - tgt_ry > 180.0f) {
        resultTheta -= 360.0f;
    }

    ry = resultTheta - tgt_ry;

    pow[loop] = swing->power;
    dst[loop] = resultDist;
    theta[loop] = swing->theta;
    resultThetaData[loop] = resultTheta;
    loop++;

    tryCounter--;

    if (tryCounter >= 0 && swing->ball.stop_attr != L_CUP) {
        return 0;
    }

    *swing = swing_min;
    if (swing->ball.shot_attr == L_GREEN) {
        if (swing->power > 1.0f) {
            swing->power = 1.0f;
        }
    }
    swing->ball = plyr->ball;
    game_ShtSimulate(plyr, swing, 1, spnt->no);

    if (game_IsSeriousHazzard(swing->ball.stop_attr)) {
        return -2;
    }
    if (game_IsHazzard(swing->ball.stop_attr) && swing->ball.stop_attr != spnt_cls.attr) {
        return -1;
    }

    return 1;
}

/*
================
game_SetShotPointNotPenalty

Looks for any shot that doesn't end in a serious hazard: less and less power, and directions to both sides of the cup in steps of
10 degrees.
BUG: the directions go into plyr->swing, but the shot that is tried is spnt->swing, so its direction stays the same
================
*/
void game_SetShotPointNotPenalty(Plyr *plyr, PlyrSpnt *spnt)
{
    float power;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    PlyrSwing *swing;
    MagVec nowPosToCupVec;
    float nowPosToCupTheta;
    int loop;

    swing = &spnt->swing;

    RwV3dSub(&nowPosToCupVec, &plyr->ball.target, &plyr->ball.p);
    nowPosToCupTheta = UTL_GetRotY(nowPosToCupVec.x, nowPosToCupVec.z);

    for (swing->power = 1.0f; swing->power >= 0.2f; swing->power -= 0.2f) {
        for (loop = 0; loop < 36; loop++) {
            if (loop % 2 == 0) {
                plyr->swing.theta = nowPosToCupTheta + loop / 2 * 10.0f;
            } else {
                plyr->swing.theta = nowPosToCupTheta - (loop / 2 + 1) * 10.0f;
            }
            plyr->swing.theta = UTL_Adj180(plyr->swing.theta);
            game_ShtSimulate(plyr, swing, 1, spnt->no);
            if (!game_IsSeriousHazzard(swing->ball.stop_attr)) {
                break;
            }
        }
        if (loop < 36) {
            break;
        }
    }
}

/*
================
game_SetShotType

Where the club hits the ball, and what that does to the angle and the direction of the shot
================
*/
void game_SetShotType(PlyrSpnt *spnt)
{
    PlyrSwing *swing;
    float rx;
    float ry;
    float rx2;

    swing = &spnt->swing;
    swing->shot_type = spnt->type;
    rx = ry = 0.0f;
    rx2 = 1.0f;
    switch (spnt->type) {
    case BALL_STRAIGHT:
        swing->hitpos.x = 0.0f;
        swing->hitpos.y = 0.0f;
        break;
    case BALL_DRAW:
        swing->hitpos.x = 1.0f;
        swing->hitpos.y = 0.0f;
        ry = 10.5f;
        break;
    case BALL_FADE:
        swing->hitpos.x = -1.0f;
        swing->hitpos.y = 0.0f;
        ry = -10.5f;
        break;
    case BALL_HIGH:
        swing->hitpos.x = 0.0f;
        swing->hitpos.y = -2.0f;
        if (swing->club < CLUB_IRON_9) {
            rx = -8.0f;
            rx2 = 1.0f;
        }
        break;
    case BALL_LOW:
        swing->hitpos.x = 0.0f;
        swing->hitpos.y = 2.0f;
        rx = 2.0f;
        rx2 = 0.7f;
        break;
    default:
        swing->hitpos.x = 0.0f;
        swing->hitpos.y = 0.0f;
        break;
    }

    swing->Loft = CLUB_GetLoft(swing->club) * 0.95f * rx2 - rx;
    if (swing->club != CLUB_PUTTER && swing->Loft < 3.0f) {
        swing->Loft = 3.0f;
    }

    swing->ry = swing->theta - ry;
}

/*
================
game_GetPowerAdjust

How much of the power is left on this ground. Woods lose the most, and nothing is lost on the tee
================
*/
static float game_GetPowerAdjust(Ball *ball, int club)
{
    float k;
    char bound;

    bound = ball->buried;    // never used
    k = 1.0f;
    switch (ball->shot_attr) {
    case L_TEE:
        break;
    case L_FAIRWAY:
        if (club == CLUB_WOOD_1) {
            k *= 0.98f;
        }
        break;
    case L_GREENEDGE:
        k *= 0.9f;
        if (club <= CLUB_WOOD_1) {
            k *= 0.85f;
        }
        break;
    case L_FAIRWAYEDGE:
        if (club <= CLUB_WOOD_1) {
            k *= 0.85f;
        } else if (club < CLUB_IRON_3) {
            k *= 0.9f;
        }
        break;
    default:
        if (club <= CLUB_WOOD_1) {
            k *= 0.5f;
        } else if (club < CLUB_IRON_3) {
            k *= 0.6f;
        } else if (club < CLUB_IRON_5) {
            k *= 0.9f;
        } else if (club < CLUB_PICTHING_W) {
            k *= 0.95f;
        }
        break;
    }
    return k;
}

/*
================
game_ShtSimulate

Plays a shot until the ball stops. endflag 0 is a rough try: the ball meets nothing while it rises, and once it is slow or ten
seconds have passed, it is put where 1.25 seconds more would take it. 1 plays the whole shot, 2 stops it after one second, and 3
after seven. rec_idx 0 or more records the ball's path under that number, -2 records the whole ball, and -1 nothing
================
*/
void game_ShtSimulate(Plyr *plyr, PlyrSwing *swing, int endflag, int rec_idx)
{
    Ball *ball;
    int rising_no_cls;
    MagVec tempVec;
    int count = 0;    // counted, but never read

    ball = &swing->ball;
    game_ShtSetIpcData(plyr, swing);

    BALL_InitShot(ball, &swing->ipc);

    rising_no_cls = endflag == 0;

    if (rec_idx >= 0) {
        TRC_RecPos(rec_idx, ball->time, &ball->p);
    } else if (rec_idx == -2) {
        TRC_RecBall(0, ball->time, ball);
    }

    while (ball->stat != BALL_STAT_STOP) {
        BALL_Move(ball, rising_no_cls);
        if (rec_idx >= 0) {
            TRC_RecPos(rec_idx, ball->time, &ball->p);
        } else if (rec_idx == -2) {
            TRC_RecBall(0, ball->time, ball);
        }
        count++;

        if (endflag == 0) {
            if ((ball->stat == BALL_STAT_DROPPED && ball->attr != L_SKY && ball->attr != L_PIN
                    && UTL_GetSizeVector(&ball->velocity) < 2.0f / 30.0f)
                    || ball->time > 300.0f) {
                RwV3dScale(&tempVec, &ball->velocity, 1.25f * 30.0f);
                RwV3dAdd(&ball->p, &ball->p, &tempVec);
                CLS_GetPlayerHeight(&ball->hit, &ball->p, 0.0f);
                ball->stat = BALL_STAT_STOP;
                BALL_Stop(ball);
            } else if (ball->attr == L_CUP && ball->p.y < ball->target.y) {
                ball->stat = BALL_STAT_STOP;
                BALL_Stop(ball);
            }
        } else if (endflag == 2) {
            if (ball->time > 30.0f) {
                ball->stat = BALL_STAT_STOP;
                BALL_Stop(ball);
            }
        } else if (endflag == 3) {
            if (ball->time > 210.0f) {
                ball->stat = BALL_STAT_STOP;
                BALL_Stop(ball);
            }
        }
    }
}

/*
================
game_SetImpactSpeed

The speed of the ball when the club has hit it, in metres a frame
================
*/
void game_SetImpactSpeed(Ball *ball, Plyr *plyr, PlyrSwing *swing)
{
    float speed;

    speed = swing->power;

    if (speed == 0.0f) {
        speed = 0.05f;
    }
    if (swing->club == CLUB_PUTTER) {
        speed += 0.2f;
        speed *= speed;
        if (speed > 1.0f) {
            speed = 1.0f;
        }
    }
    speed *= CLUB_GetSpeed(swing->shot_type, swing->shot_situation);
    speed *= game_GetPowerAdjust(ball, swing->club);
    if (speed == 0.0f) {
        speed = 0.05f;
    }
    swing->impact_spd = speed / 30.0f;
}

enum { SHT_MAKE_PNT_LIST_CAN_SHOT, SHT_MAKE_PNT_LIST_SET_BEST_CLUB, SHT_MAKE_PNT_LIST_SET_BEST_POWER };

/*
================
game_ShtMakePntList

Makes the player's list of up to three points to aim at, from the table of the hole in dat/dat_spnt.c. It does one step in each
call and returns 1 when the list is ready. prog_step 0 takes the next point of the table, 1 looks for its club, and 2 for its
power.

A point is taken if it can be reached, or if the ball lies in the point's allAbleArea; it isn't offered from its disableArea. Of
the points that don't fit, the best one is kept, and used if there is no other.
BUG: the -1.0f in bestSpnt.dist, meant to keep the first of them, is overwritten by the copy behind it
================
*/
BOOL game_ShtMakePntList(GameInfo *game, BOOL initFlg)
{
    Plyr *plyr;
    MagVec cur_pos;
    MagVec temp;
    static float distance;    // set, but never read
    static float is;    // the same
    static PlyrSpnt *spnt;
    static DatSpnt *dat_spnt;
    static int datSpntIdx;
    static int bestDrvClub;
    static int prog_step;
    static PlyrSpnt bestSpnt;
    static DatSpnt *bestDatSpnt;
    static int bestDatSpntIdx;
    static BOOL allDatSpntReaded = 0;
    static BOOL aimCupFlg;
    int bestPowerRet;
    float resultDistance;

    plyr = game->cur_plyr;
    cur_pos = plyr->ball.p;

    if (initFlg) {
        plyr->spnt_num = 0;
        dat_spnt = DAT_GetShotPntTbl(game->course, game->hole);
        SET_VECTOR(&temp, dat_spnt->x, 0.0f, dat_spnt->z);
        temp.y = CLS_GetPlayerHeight(NULL, &temp, 0.0f);
        datSpntIdx = 0;
        bestSpnt.dist = 99999.0f;

        allDatSpntReaded = 0;
        return 0;
    }

    switch (prog_step) {
    case SHT_MAKE_PNT_LIST_CAN_SHOT:
        spnt = &plyr->spnt[plyr->spnt_num];

        if (dat_spnt->disableArea[0][0] != 9999.0f) {
            if (dat_spnt->disableArea[0][0] <= plyr->ball.p.x && plyr->ball.p.x <= dat_spnt->disableArea[0][1]
                    && dat_spnt->disableArea[1][0] * -1.0f >= plyr->ball.p.z
                    && dat_spnt->disableArea[1][1] * -1.0f <= plyr->ball.p.z) {
                break;
            }
        }

        // 6: only if there is no other point
        if (dat_spnt->restStrk == 6 && plyr->spnt_num) {
            break;
        }

        spnt->no = plyr->spnt_num;
        spnt->datSpntIdx = datSpntIdx;

        if (dat_spnt->type == BALL_SATISFACTION) {
            spnt->type = game_GetSatisfactBallType(plyr);
        } else {
            spnt->type = dat_spnt->type;
        }

        if (dat_spnt->x == 9999.0f) {    // the cup itself
            spnt->pos = game->cup_p;
            aimCupFlg = 1;
        } else {
            // from yards to metres
            SET_VECTOR(&spnt->pos, dat_spnt->x * 0.914f, 0.0f, -(dat_spnt->z * 0.914f));
            spnt->pos.y = CLS_GetPlayerHeight(NULL, &spnt->pos, 0.0f);
            aimCupFlg = 0;
        }
        RwV3dSub(&temp, &spnt->pos, &cur_pos);
        spnt->swing.ry = spnt->swing.theta = UTL_GetRotY(temp.x, temp.z);
        PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
        spnt->swing.ball = plyr->ball;
        spnt->swing.best_drive_shot = game_SetBestDriveShot(spnt, &cur_pos, &spnt->pos);
        spnt->swing.shot_situation = spnt->swing.best_drive_shot;
        spnt->swing.club = game_GetClubFromShtSituation(spnt->swing.shot_situation, spnt->type);
        spnt->restStrk = dat_spnt->restStrk;
        spnt->dist = UTL_GetSizeVectorXZ(&temp);
        game_SetShotType(spnt);
        game_SetImpactBonus(plyr, &spnt->swing);
        PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
        spnt->swing.power = 1.0f;
        game_ShtSimulate(game->cur_plyr, &spnt->swing, 0, -1);

        if (dat_spnt->shotPointType == 0) {
            resultDistance = UTL_GetDistance(&spnt->swing.ball.drop_p, &spnt->swing.ball.shot_p);
        } else {
            resultDistance = spnt->swing.ball.dist;
        }

        if (resultDistance >= spnt->dist
                || (dat_spnt->allAbleArea[0][0] <= plyr->ball.p.x && plyr->ball.p.x <= dat_spnt->allAbleArea[0][1]
                && dat_spnt->allAbleArea[1][0] * -1.0f >= plyr->ball.p.z
                && dat_spnt->allAbleArea[1][1] * -1.0f <= plyr->ball.p.z)) {
            distance = resultDistance;
            is = spnt->swing.impact_spd;
            prog_step = SHT_MAKE_PNT_LIST_SET_BEST_CLUB;
            game_SetBestClub(plyr, spnt, 1, dat_spnt->shotPointType);

            return 0;
        } else {
            // nothing under this test in the release
        }

        if (spnt->dist <= bestSpnt.dist) {
            bestSpnt = *spnt;
            bestDatSpnt = dat_spnt;
            bestDatSpntIdx = datSpntIdx;
        }
        break;
    case SHT_MAKE_PNT_LIST_SET_BEST_CLUB:
        if (game_SetBestClub(plyr, spnt, 0, dat_spnt->shotPointType)) {
            prog_step = SHT_MAKE_PNT_LIST_SET_BEST_POWER;
            game_SetBestPower(plyr, spnt, 1, dat_spnt->shotPointType, aimCupFlg);
        }

        return 0;
    case SHT_MAKE_PNT_LIST_SET_BEST_POWER:
        bestPowerRet = game_SetBestPower(plyr, spnt, 0, dat_spnt->shotPointType, aimCupFlg);

        if (bestPowerRet == 1 || (allDatSpntReaded == 1 && bestPowerRet)) {
            if (bestPowerRet == -2) {
                game_SetShotPointNotPenalty(plyr, spnt);
            }

            PLYR_ChkMotionType(&spnt->swing, plyr->no);

            PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);

            spnt->swing.img_pow = spnt->swing.power;
            spnt->swing.frame_best = game_ShtPowerToSwingFrame(spnt->swing.frame_max, spnt->swing.img_pow);

            prog_step = SHT_MAKE_PNT_LIST_CAN_SHOT;
            if (++plyr->spnt_num >= 3) {
                return 1;
            }
            break;
        } else if (bestPowerRet < 0) {
            prog_step = SHT_MAKE_PNT_LIST_CAN_SHOT;

            if (bestPowerRet == -1) {
                if (bestSpnt.dist >= 0.0f) {
                    bestSpnt.dist = -1.0f;
                    bestSpnt = *spnt;
                    bestDatSpnt = dat_spnt;
                    bestDatSpntIdx = datSpntIdx;
                }
            }
            break;
        } else {
            return 0;
        }
    }
    dat_spnt++;
    datSpntIdx++;

    if (dat_spnt->type == BALL_EOS || allDatSpntReaded == 1) {
        if (plyr->spnt_num == 0) {
            *spnt = bestSpnt;
            dat_spnt = bestDatSpnt;
            datSpntIdx = bestDatSpntIdx;
            distance = resultDistance;
            is = spnt->swing.impact_spd;

            allDatSpntReaded = 1;
            prog_step = SHT_MAKE_PNT_LIST_SET_BEST_CLUB;

            game_SetBestClub(plyr, spnt, 1, 1);
            return 0;
        }
        return 1;
    }
    return 0;
}

enum { PAT_MAKE_LIST_INIT, PAT_MAKE_PNT_LIST_SET_BEST_CLUB, PAT_MAKE_PNT_LIST_SET_BEST_POWER };

/*
================
game_PatMakePntList

The same on the green, where the cup is the only point to aim at
================
*/
BOOL game_PatMakePntList(GameInfo *game, BOOL initFlg)
{
    static int prog_step;
    static PlyrSpnt *spnt;
    Plyr *plyr;
    MagVec cur_pos;
    MagVec temp;
    int t0;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int randNum;    // unused as well
    int club;    // unused as well
    int i;    // unused as well
    DatSpnt *dat_spnt;    // unused as well
    float d;    // unused as well
    int bestPowerRet;

    plyr = game->cur_plyr;
    cur_pos = plyr->ball.p;

    if (initFlg) {
        prog_step = PAT_MAKE_LIST_INIT;
        plyr->spnt_num = 0;
    }

    switch (prog_step) {
    case PAT_MAKE_LIST_INIT:
        spnt = &plyr->spnt[plyr->spnt_num];
        spnt->swing.club = CLUB_PUTTER;
        spnt->swing.shot_situation = SHOT_SITUATION_PUTTER25Y;
        spnt->pos = game->cup_p;
        spnt->type = BALL_STRAIGHT;
        RwV3dSub(&temp, &spnt->pos, &cur_pos);
        spnt->swing.ry = spnt->swing.theta = UTL_GetRotY(temp.x, temp.z);
        PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
        spnt->swing.ball = plyr->ball;
        spnt->swing.best_drive_shot = game_SetBestDriveShot(spnt, &cur_pos, &spnt->pos);
        game_SetBestClub(plyr, spnt, 1, 1);
        prog_step = PAT_MAKE_PNT_LIST_SET_BEST_CLUB;
        break;
    case PAT_MAKE_PNT_LIST_SET_BEST_CLUB:
        if (game_SetBestClub(plyr, spnt, 0, 1)) {
            prog_step = PAT_MAKE_PNT_LIST_SET_BEST_POWER;
            game_SetBestPowerPutting(plyr, spnt, 1);
        }
        return 0;
    case PAT_MAKE_PNT_LIST_SET_BEST_POWER:
        bestPowerRet = game_SetBestPowerPutting(plyr, spnt, 0);
        if (bestPowerRet == 1 || bestPowerRet == -1 || bestPowerRet == -2) {
            PLYR_ChkMotionType(&spnt->swing, plyr->no);
            PLYR_GetGroundTheta(plyr, &spnt->swing, &plyr->ball.p);
            spnt->swing.img_pow = spnt->swing.power;
            spnt->swing.frame_best = game_ShtPowerToSwingFrame(spnt->swing.frame_max, spnt->swing.img_pow);

            plyr->spnt_num++;

            return 1;
        }
        break;
    }

    return 0;
}

/*
================
game_ShtSetTurnTime

Half the time to the highest point
================
*/
void game_ShtSetTurnTime(Ball *ball)
{
    ball->turn_time = ball->top_time / 2;
}

/*
================
game_SetImpactBonus

What the player adds to the shot, in percent.
BUG: with the putter bonus has no value, but is added all the same
================
*/
void game_SetImpactBonus(Plyr *plyr, PlyrSwing *swing)
{
    float bonus;
    float clubBonus;

    clubBonus = CLUB_GetBonus(plyr->pd->PlayerType, swing->club);
    if (swing->club != CLUB_PUTTER) {
        bonus = PLYR_GetDistanceBonus(plyr, swing->shot_type);
    }

    swing->bonus = bonus + clubBonus;
}

/*
================
game_GetSatisfactBallType

Returns the shot type that the player is best at
================
*/
int game_GetSatisfactBallType(Plyr *plyr)
{
    int loop;
    int maxBallType;
    float maxBonus = -1.0f;
    float bonus;

    for (loop = 0; loop < BALL_TYPE_MAX; loop++) {
        bonus = PLYR_GetDistanceBonus(plyr, loop);
        if (bonus > maxBonus) {
            maxBonus = bonus;
            maxBallType = loop;
        }
    }
    return maxBallType;
}

/*
================
game_SwingFrameToShtPower

The power, 0.001 to 1, that belongs to a frame of the backswing. It begins to grow at two fifths of the swing
================
*/
float game_SwingFrameToShtPower(float swingFrameMax, float swingFrame)
{
    float power;
    float base_frame;

    if (swingFrame > swingFrameMax) {
        return 1.0f;
    }

    base_frame = swingFrameMax * 0.4f;

    if (swingFrame < base_frame) {
        power = 0.001f;
    } else {
        power = (swingFrame - base_frame) * 0.999f / (swingFrameMax - base_frame) + 0.001f;
    }

    if (power > 1.0f) {
        power = 1.0f;
    }

    return power;
}

/*
================
game_ShtPowerToSwingFrame

The other way round
================
*/
float game_ShtPowerToSwingFrame(float swingFrameMax, float shotPower)
{
    float swingFrame;
    float base_frame;

    if (shotPower > 1.0f) {
        return swingFrameMax + 1.0f;
    }
    base_frame = swingFrameMax * 0.4f;

    if (shotPower < 0.001f) {
        swingFrame = base_frame / 2.0f;
    } else {
        swingFrame = base_frame + (swingFrameMax - base_frame) * (shotPower - 0.001f) / 0.999f;
    }

    if (swingFrame > swingFrameMax) {
        swingFrame = swingFrameMax;
    }

    return swingFrame;
}
