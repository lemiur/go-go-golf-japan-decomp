// plyr.c -- the golfers: the motion of the swing, where they stand, their mistakes and their record
//
// swing.frame is the frame of the swing's motion that is shown. swing.motion_type is 0 on level ground, 1 to 3 on a slope and 5
// for the putter.
// The tables game_frame_swing_... are by charMotionType, which is 1 for the two women (Reiko and Lily), and by the motion.

#include "common.h"

static int plyr_JyukuExpUp(Plyr *plyr);

static float plyr_count = 0.0f;    // nothing uses these three
static int plyr_down_flg = 0;
static int plyr_start_hole = 1;
static RwChar *plyr_SwingTodArray[] = {
    "shot_a", "shot_b", "shot_c", "shot_d", "shot_a", "shot_f", "ready_a", "ready_b", "ready_c", "ready_d",
    "ready_a", "ready_f", NULL
};
float game_frame_swing_impact[2][11] = {
    { 62.0f, 60.9f, 63.3f, 58.0f, 62.0f, 60.0f, 999.0f, 999.0f, 999.0f, 999.0f, 999.0f },
    { 62.0f, 60.1f, 61.9f, 59.0f, 62.0f, 60.0f, 999.0f, 999.0f, 999.0f, 999.0f, 999.0f }
};
float game_frame_swing_max[2][11] = {
    { 42.0f, 40.0f, 41.0f, 41.0f, 42.0f, 36.0f, 42.0f, 42.0f, 999.0f, 999.0f, 999.0f },
    { 42.0f, 40.0f, 41.0f, 41.0f, 42.0f, 36.0f, 42.0f, 42.0f, 999.0f, 999.0f, 999.0f }
};
float game_frame_swing_finish[3][11] = {
    { 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 80.0f, 999.0f, 999.0f, 999.0f, 999.0f, 999.0f },
    { 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 80.0f, 999.0f, 999.0f, 999.0f, 999.0f, 999.0f }
};
// for each motion and frame of the backswing, the frame of the downswing with the club in the same place. -1: none.
// BUG: 52.02f in the third row should be 62.02f, by the numbers beside it
float game_down_swing_tbl[6][55] = {
    {
        61.5f, 61.5f, 61.5f, 61.4f, 61.4f, 61.3f, 61.14f, 60.98f, 60.82f, 60.66f, 60.5f, 60.36f, 60.22f, 60.08f,
        59.94f, 59.8f, 59.64f, 59.48f, 59.32f, 59.16f, 59.0f, 58.6f, 58.2f, 57.8f, 57.4f, 57.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    },
    {
        60.7f, 60.7f, 60.7f, 60.7f, 60.7f, 60.7f, 60.6f, 60.5f, 60.4f, 60.3f, 60.2f, 60.08f, 59.96f, 59.84f,
        59.72f, 59.6f, 59.44f, 59.28f, 59.12f, 58.96f, 58.8f, 58.58f, 58.36f, 58.14f, 57.92f, 57.7f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    },
    {
        62.9f, 62.9f, 62.9f, 62.9f, 62.9f, 62.9f, 62.82f, 62.74f, 62.66f, 62.58f, 62.5f, 62.38f, 62.26f, 62.14f,
        52.02f, 61.9f, 61.68f, 61.46f, 61.24f, 61.02f, 60.8f, 60.54f, 60.28f, 60.02f, 59.76f, 59.5f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    },
    {
        61.7f, 61.7f, 61.7f, 61.7f, 61.7f, 61.7f, 61.6f, 61.5f, 61.4f, 61.3f, 61.2f, 61.1f, 61.0f, 60.9f, 60.8f,
        60.7f, 60.56f, 60.42f, 60.28f, 60.14f, 60.0f, 59.76f, 59.52f, 59.28f, 59.04f, 58.8f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    },
    {
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    },
    {
        58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 58.0f, 57.2f, 56.4f, 55.6f, 54.8f,
        54.0f, 53.2f, 52.4f, 51.6f, 50.8f, 51.0f, 50.2f, 49.4f, 48.6f, 47.8f, 47.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f
    }
};
// how long the parts of the swing take, in seconds, and how far a frame may go
float backSwingMotionTime = 0.8f;
float backSwingTopMotionTime = 0.4f;
float downSwingMotionTime = 0.2f;
float downSwingMotionTimePutter = 0.3f;
float backSwingTopMotionStep = -0.1f;
float backSwingTopMotionStepPutter = -0.2f;
float downSwingMotionStepMaxPutter = 1.5f;
float downSwingMotionStepMax = 1.8f;
static Ball plyr_BallBak;

/*
================
PLYR_SwingMotion

Moves the swing on by one picture of the game, of which there are 30 a second. Returns 1 when the backswing has run out.
NOTE: the start of a phase looks for the putter twice, so backSwingTopMotionStep is never used
================
*/
BOOL PLYR_SwingMotion(Plyr *plyr)
{
    PlyrSwing *swing;
    int ret = 0;
    float downSwingFrame;

    swing = &plyr->swing;

    if (swing->swing_phase_stat == 0) {
        swing->swing_phase_stat = 1;
        swing->timer = 0;
        switch (swing->swing_phase) {
        case SWING_PHASE_BACKSWING:
            swing->swing_image_alpha = 0.0f;
            swing->swing_frame_step = swing->frame_best / 30.0f / backSwingMotionTime;
            break;
        case SWING_PHASE_BACKSWING_TOP:
            swing->swing_image_alpha = 0.0f;
            downSwingFrame = plyr_GetDownSwingStartFrame(swing);
            if (downSwingFrame != -1.0f && swing->club == CLUB_PUTTER) {
                swing->frame = downSwingFrame;
                swing->swing_frame_skip = TRUE;
                if (swing->club == CLUB_PUTTER) {
                    swing->swing_frame_step = backSwingTopMotionStepPutter;
                } else {
                    swing->swing_frame_step = backSwingTopMotionStep;
                }
            } else {
                if (swing->club == CLUB_PUTTER) {
                    swing->swing_frame_step = (swing->frame_impact - swing->frame)
                            / ((downSwingMotionTimePutter + backSwingTopMotionTime) * 30.0f);

                    if (swing->swing_frame_step > downSwingMotionStepMaxPutter) {
                        swing->swing_frame_step = downSwingMotionStepMaxPutter;
                    }
                } else {
                    swing->swing_frame_step = (swing->frame_impact - swing->frame)
                            / ((downSwingMotionTime + backSwingTopMotionTime) * 30.0f);
                    if (swing->swing_frame_step > downSwingMotionStepMax) {
                        swing->swing_frame_step = downSwingMotionStepMax;
                    }
                }
                swing->swing_frame_skip = FALSE;
            }
            break;
        case SWING_PHASE_DOWNSWING:
            if (!swing->swing_frame_skip) {
                break;
            }
            if (swing->club == CLUB_PUTTER) {
                swing->swing_frame_step = (swing->frame_impact - swing->frame) / (downSwingMotionTimePutter * 30.0f);
            } else {
                swing->swing_frame_step = (swing->frame_impact - swing->frame) / (downSwingMotionTime * 30.0f);
            }
            break;
        case SWING_PHASE_FOLLOWTHROW:
            break;
        }
    }

    PLYR_NowFrameMove(plyr, swing->swing_frame_step * 30.0f / 60.0f);
    PLYR_VirtualPlayMotion(plyr->pd->no, swing->frame, swing->motion_type);

    swing->timer++;

    swing->swing_image_alpha += 10.0f;
    if (swing->swing_image_alpha > 180.0f) {
        swing->swing_image_alpha = 180.0f;
    }

    switch (swing->swing_phase) {
    case SWING_PHASE_BACKSWING:
        if (swing->frame >= swing->frame_max + 3.0f) {
            ret = 1;
        }
        break;
    case SWING_PHASE_BACKSWING_TOP:
        if (swing->timer >= backSwingTopMotionTime * 30.0f) {
            swing->swing_phase = SWING_PHASE_DOWNSWING;
            swing->swing_phase_stat = 0;
        }
        break;
    case SWING_PHASE_DOWNSWING:
        if (PLYR_ChkSwingFrame(swing, swing->frame_impact)) {
            swing->swing_phase = SWING_PHASE_FOLLOWTHROW;
            swing->swing_phase_stat = 0;
        }
        break;
    case SWING_PHASE_FOLLOWTHROW:
        break;
    }

    return ret;
}

/*
================
plyr_GetDownSwingStartFrame

Returns the frame in which the downswing has the club where it is now in the backswing, or -1
================
*/
float plyr_GetDownSwingStartFrame(PlyrSwing *swing)
{
    int frameInt;
    float frameFloat;
    float downSwingFrame;
    float fr1;
    float fr2;

    if (swing->frame >= 53.0f) {
        return -1.0f;
    }

    frameInt = (int) swing->frame;
    frameFloat = swing->frame - frameInt;

    fr1 = game_down_swing_tbl[swing->motion_type][frameInt];
    fr2 = game_down_swing_tbl[swing->motion_type][frameInt + 1];
    if (fr1 != -1.0f && fr2 != -1.0f) {
        downSwingFrame = (1.0f - frameFloat) * fr1 + fr2 * frameFloat;
    } else {
        downSwingFrame = -1.0f;
    }
    return downSwingFrame;
}

/*
================
PLYR_VirtualPlayMotion

Puts player nTmdIndex into a frame of a swing motion. Returns whether the motion is over.
BUG: only the first 8 places of FrameCache start with -1. There are 7 players, so it does no harm. And it keeps only
the whole number of the frame, so a frame with a fraction is always set again
================
*/
BOOL PLYR_VirtualPlayMotion(int nTmdIndex, float FrameNo, int type)
{
    static int FrameCache[24] = { -1, -1, -1, -1, -1, -1, -1, -1 };

    if (FrameCache[nTmdIndex] != FrameNo) {
        FrameCache[nTmdIndex] = (int) FrameNo;
        ANM_TodPlayFrame(nTmdIndex, plyr_SwingTodArray[type], FrameNo);
    }
    return ANM_TodIsEnded3(nTmdIndex);
}

/*
================
PLYR_GetPlayerDir

Changes an angle into one of 8 directions. Not called
================
*/
int PLYR_GetPlayerDir(float theta)
{
    int dir;

    theta = 360.0f - theta;
    if (theta < 22.0f) {
        dir = 0;
    } else if (theta < 67.0f) {
        dir = 1;
    } else if (theta < 112.0f) {
        dir = 2;
    } else if (theta < 157.0f) {
        dir = 3;
    } else if (theta < 202.0f) {
        dir = 4;
    } else if (theta < 247.0f) {
        dir = 5;
    } else if (theta < 292.0f) {
        dir = 6;
    } else if (theta < 337.0f) {
        dir = 7;
    } else {
        dir = 0;
    }
    return dir;
}

/*
================
plyr_DrawGroundInfo

Prints the ground under the player: its kind and the slope sideways and in depth. Not called.
BUG: str lacks WOOD3D, so the names from PIN on stand one place too early
================
*/
static void plyr_DrawGroundInfo(Plyr *plyr, int attr)
{
    float tyz;
    float tyx;
    static char *str[30] = {
        "OB", "FAW", "FED", "ROUGH", "PONDS", "PONDB", "BUNKER", "GRN", "GED", "TEE", "FLAG", "TREE", "ROAD",
        "WOOD", "PIN", "DIPOT", "CUP", "WATER", "FOREST", "SEA", "BRIDGE", "FALL", "ROCK", "OB"
    };

    KanjiFntPrint("地形：%s\n", str[attr]);
    tyz = plyr->swing.GrThetaZ;
    tyx = plyr->swing.GrThetaX;
    KanjiFntPrint("横%3d\n奥%3d\n", (int) tyx, (int) tyz);
}

/*
================
PLYR_UpSwingMotion

The backswing alone, in 39 frames. Returns whether it is over. Not called
================
*/
BOOL PLYR_UpSwingMotion(Plyr *plyr)
{
    float step;
    BOOL flag = FALSE;

    step = plyr->swing.frame_best / 39.0f;
    plyr->swing.frame += step;

    PLYR_VirtualPlayMotion(plyr->pd->no, plyr->swing.frame, plyr->swing.motion_type);
    plyr->playing_motion = plyr->swing.motion_type;

    if (plyr->swing.frame >= plyr->swing.frame_max + 3.0f) {
        flag = TRUE;
    }

    return flag;
}

/*
================
PLYR_MotionRepeat

Plays a motion over and over, at half its speed
================
*/
void PLYR_MotionRepeat(Plyr *plyr, int type)
{
    ANM_TodPlayFrame(plyr->pd->no, plyr_SwingTodArray[type], plyr->swing.frame);
    if (ANM_TodIsEnded3(plyr->pd->no)) {
        PLYR_NowFrameSet(plyr, 0.0f);
    }
    PLYR_NowFrameMove(plyr, 0.5f);
    plyr->playing_motion = type;
}

/*
================
PLYR_DataCheck

Counts a shot in the player's record when the ball has stopped, and lets him gain experience. Returns the shot type he
has become better at, or -1. DriverDistance is in yards
================
*/
int PLYR_DataCheck(Plyr *plyr)
{
    int club;
    char par;
    int shot_attr;
    int stop_attr;
    int res;

    res = -1;
    shot_attr = plyr->ball.shot_attr;
    stop_attr = plyr->ball.stop_attr;

    club = plyr->swing.club;
    switch (club) {
    case CLUB_WOOD_1:
        if (plyr->driver_first && plyr->pl_count == 0) {
            plyr->pd->DriverDistance += plyr->ball.dist / 0.914f;
            plyr->pd->DriverNum++;
        }
        plyr->pd->Shotnum++;
        break;
    case CLUB_PUTTER:
        if (shot_attr == L_GREEN) {
            plyr->pd->PatNum++;
        }
        break;
    default:
        plyr->pd->Shotnum++;
        break;
    }

    if (shot_attr != L_GREEN && (stop_attr == L_GREEN || stop_attr == L_CUP)) {
        par = plyr->par_count;
        par -= plyr->pl_count;
        if (par >= 3) {
            plyr->pd->ParOnNum++;
        }
    }

    if (!plyr->is_cpu) {
        if (plyr_GrowUpCheck(plyr, stop_attr)) {
            res = plyr_JyukuExpUp(plyr);
        }
    }

    plyr->driver_first = 0;
    return res;
}

/*
================
PLYR_NowFrameMove

Moves the swing on by val, counted for 60 frames a second
================
*/
void PLYR_NowFrameMove(Plyr *plyr, float val)
{
    plyr->swing.pre_frame = plyr->swing.frame;
    plyr->swing.frame += val * 60.0f / 30.0f;

    if (plyr->swing.frame < 0.0f) {
        plyr->swing.frame = 0.0f;
    }
}

/*
================
PLYR_NowFrameSet
================
*/
void PLYR_NowFrameSet(Plyr *plyr, float frame)
{
    plyr->swing.frame = plyr->swing.pre_frame = frame;
    if (plyr->swing.frame < 0.0f) {
        plyr->swing.frame = 0.0f;
        printf("Error in PLYR_NowFrameSet \n");
    }
}

/*
================
PLYR_NowFrameGet

Not called
================
*/
int PLYR_NowFrameGet(Plyr *plyr)
{
    return (int) plyr->swing.frame;
}

/*
================
PLYR_TodPlayFrame

Shows a frame of the swing: the present one, the best end of the backswing or the impact
================
*/
void PLYR_TodPlayFrame(Plyr *plyr, int mode)
{
    float t;

    switch (mode) {
    case 0:
        t = plyr->swing.frame;
        break;
    case 1:
        t = plyr->swing.frame_best;
        break;
    case 2:
        t = plyr->swing.frame_impact;
        break;
    default:
        printf("PLYR_TodPlayFrame: mode ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        t = plyr->swing.frame;
        break;
    }
    ANM_TodPlayFrame(plyr->pd->no, plyr_SwingTodArray[plyr->swing.motion_type], t);
}

/*
================
PLYR_TodPlayFrame2

Not called
================
*/
void PLYR_TodPlayFrame2(Plyr *plyr, int motion_type, int frame)
{
    ANM_TodPlayFrame(plyr->pd->no, plyr_SwingTodArray[motion_type], frame);
}

/*
================
PLYR_TodPlayFrame3

PLYR_TodPlayFrame with another player's model. Not called
================
*/
void PLYR_TodPlayFrame3(Plyr *plyr, int plyr_idx, int mode)
{
    float t;

    switch (mode) {
    case 0:
        t = plyr->swing.frame;
        break;
    case 1:
        t = plyr->swing.frame_best;
        break;
    case 2:
        t = plyr->swing.frame_impact;
        break;
    default:
        printf("PLYR_TodPlayFrame: mode ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        t = plyr->swing.frame;
        break;
    }
    ANM_TodPlayFrame(plyr_idx, plyr_SwingTodArray[plyr->swing.motion_type], t);
}

/*
================
PLYR_TodPlayFrameCpu

Not called
================
*/
void PLYR_TodPlayFrameCpu(Plyr *plyr)
{
    ANM_TodPlayFrame(plyr->pd->no, plyr_SwingTodArray[plyr->swing.motion_type], plyr->swing.frame);
}

/*
================
PLYR_TodPlay
================
*/
void PLYR_TodPlay(int tmd, int ary_idx)
{
    ANM_TodPlay(tmd, plyr_SwingTodArray[ary_idx]);
}

/*
================
PLYR_ChkMotionType

Picks the motion of the swing by the slope under the feet (toes up, left foot down, toes down) and sets its frames
================
*/
void PLYR_ChkMotionType(PlyrSwing *swing, int plyrNo)
{
    float x;
    float z;
    int type;
    int charMotionType;

    x = swing->GrThetaX;
    z = swing->GrThetaZ;
    if (swing->club == CLUB_PUTTER) {
        type = 5;
        printf("motion_type : パター\n");
    } else if (x <= -10.0f) {
        type = 2;
        printf("motion_type : 爪先上がり（%f）\n", x);
    } else if (z <= -3.0f) {
        type = 1;
        printf("motion_type : 左足下がり（%f）\n", z);
    } else if (x >= 3.0f) {
        type = 3;
        printf("motion_type : 爪先下がり（%f）\n", x);
    } else {
        type = 0;
        printf("motion_type : ノーマル\n");
    }

    switch (plyrNo) {
    case GOLF_PLAYER_ARASHI:
    case GOLF_PLAYER_SHINGO:
    case GOLF_PLAYER_RIKIYA:
    case GOLF_PLAYER_KANZO:
    case GOLF_PLAYER_WARREN:
        charMotionType = 0;
        break;
    case GOLF_PLAYER_REIKO:
    case GOLF_PLAYER_LILY:
        charMotionType = 1;
        break;
    default:
        charMotionType = 0;
        break;
    }

    swing->motion_type = type;
    swing->frame_impact = game_frame_swing_impact[charMotionType][type];
    swing->frame_max = game_frame_swing_max[charMotionType][type];
    swing->frame_finish = game_frame_swing_finish[charMotionType][type];
}

/*
================
PLYR_IsOverSwing

Always 0, so no swing counts as an overswing
================
*/
BOOL PLYR_IsOverSwing(PlyrSwing *swing, float frame)
{
    return FALSE;
}

/*
================
PLYR_SetOverSwingPenalty

After an overswing, has the club meet the ball in a wrong place, one of five by chance, with a spin to match. Never
happens: see PLYR_IsOverSwing
================
*/
void PLYR_SetOverSwingPenalty(PlyrSwing *swing)
{
    int num;
    BallIpc *ipc;

    if (!PLYR_IsOverSwing(swing, swing->frame_trg) || swing->best_shot != 0) {
        return;
    }

    swing->overswing = 1;
    ipc = &swing->ipc;

    do {
        num = RND_Generate(0) % 6;
    } while (num == 0);
    num--;

    switch (num) {
    case 0:
        swing->hitpos.x = 2.0f;
        SET_VECTOR(&ipc->axis, 0.0f, 1.0f, 0.0f);
        ipc->rs = RND_Generate(0) % 300 + 600;
        printf("OVER OVER OVER!!\n");
        break;
    case 1:
        swing->hitpos.x = -2.0f;
        SET_VECTOR(&ipc->axis, 0.0f, -1.0f, 0.0f);
        ipc->rs = RND_Generate(0) % 300 + 600;
        printf("OVER OVER OVER!!\n");
        break;
    case 2:
        swing->hitpos.y = 2.0f;
        SET_VECTOR(&ipc->axis, -2.0f, 1.0f, 0.0f);
        ipc->rs = RND_Generate(0) % 300 + 600;
        printf("OVER OVER OVER!!\n");
        break;
    case 3:
        swing->hitpos.y = 2.0f;
        SET_VECTOR(&ipc->axis, 2.0f, 1.0f, 0.0f);
        ipc->rs = RND_Generate(0) % 300 + 600;
        printf("OVER OVER OVER!!\n");
        break;
    case 4:
        swing->hitpos.y = -2.0f;
        SET_VECTOR(&ipc->axis, 1.0f, 0.0f, 0.0f);
        ipc->rs = RND_Generate(0) % 300 + 600;
        printf("OVER OVER OVER!!\n");
        break;
    default:
        printf("Error in PLYR_OverSwingCheck!!\n");
        break;
    }
}

/*
================
plyr_GetRotateAdjust

How much of the spin is left by the ground the ball lies on
================
*/
float plyr_GetRotateAdjust(int shot_attr, int club)
{
    float k;

    k = 1.0f;

    switch (shot_attr) {
    case L_TEE:
        break;
    case L_FAIRWAY:
        break;
    case L_GREENEDGE:
        k *= 0.9f;
        break;
    case L_FAIRWAYEDGE:
        k *= 0.85f;
        break;
    default:
        k *= 0.4f;
        break;
    }
    return k;
}

/*
================
PLYR_ShtRotateDataSet

Sets the spin of the ball: axis and degrees a frame. A putt rolls, so it turns once in the ball's circumference, and
a little more
================
*/
void PLYR_ShtRotateDataSet(PlyrSwing *swing)
{
    BallIpc *ipc;
    float k;
    float spinAdjust;

    ipc = &swing->ipc;
    if (swing->club == CLUB_PUTTER) {
        SET_VECTOR(&ipc->axis, -1.0f, 0.0f, 0.0f);
        ipc->rs = UTL_GetSizeVector(&ipc->first_v) * 360.0f / (0.021f * 2.0f * M_PI);
        ipc->rs *= 1.1f;
    } else {
        if (swing->overswing) {
            return;
        }

        switch (swing->shot_type) {
        case BALL_STRAIGHT:
            SET_VECTOR(&ipc->axis, 1.0f, 0.0f, 0.0f);
            ipc->rs = 2000.0f;
            break;
        case BALL_DRAW:
            SET_VECTOR(&ipc->axis, 1.0f, 2.0f, 0.0f);
            ipc->rs = 1000.0f;
            break;
        case BALL_FADE:
            SET_VECTOR(&ipc->axis, 1.0f, -2.0f, 0.0f);
            ipc->rs = 1000.0f;
            break;
        case BALL_HIGH:
            SET_VECTOR(&ipc->axis, 1.0f, 0.0f, 0.0f);
            ipc->rs = 3000.0f;
            break;
        case BALL_LOW:
            SET_VECTOR(&ipc->axis, 1.0f, 0.0f, 0.0f);
            ipc->rs = 2000.0f;
            break;
        default:
            SET_VECTOR(&ipc->axis, 1.0f, 0.0f, 0.0f);
            ipc->rs = 0.0f;
            break;
        }
        if (swing->shot_type == BALL_DRAW || swing->shot_type == BALL_FADE) {
            k = CLUB_GetSideSpinPower(swing->club);
        } else if (swing->shot_type == BALL_HIGH) {
            k = CLUB_GetBackSpinPower(swing->club);
        } else if (swing->shot_type == BALL_STRAIGHT) {
            k = CLUB_GetStraightSpinPower(swing->club);
        } else if (swing->shot_type == BALL_LOW) {
            k = CLUB_GetStraightSpinPower(swing->club);
        } else {
            k = 0.0f;
        }
        ipc->rs *= swing->power * swing->power * k;

        spinAdjust = plyr_GetRotateAdjust(swing->ball.shot_attr, swing->club);
        ipc->rs *= spinAdjust;
    }
}

/*
================
PLYR_HoleOut

Enters the hole in the player's record. pl_totalScore is against par
================
*/
void PLYR_HoleOut(Plyr *plyr)
{
    int result;

    printf("Player Hole Out !!\n");
    result = plyr->pl_count - plyr->par_count;

    plyr->pd->Score[plyr->hole] = plyr->pl_count;

    plyr->pl_totalScore += result;
    plyr->pd->Status = PLYR_HOLE_OUT;
    plyr->pd->Holenum++;
    plyr->remain = 0.0f;
}

/*
================
PLYR_MatchPointDataSet

Match play: enters who has won the hole. NOTE: main_CheckCommonPlayer makes everybody Kanzo by PlayerType, so both
entries would go to one player
================
*/
void PLYR_MatchPointDataSet(int hole, Plyr *plyr1, Plyr *plyr2)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u_char p1;
    u_char p2;

    p1 = plyr1->pd->PlayerType;
    p2 = plyr2->pd->PlayerType;

    printf("Type P1:%d  P2:%d\n", p1, p2);
    if (plyr1->pd->Score[hole] < plyr2->pd->Score[hole]) {
        GLB_common->Player[p1].UpDown[hole] = 1;
        GLB_common->Player[p2].UpDown[hole] = -1;
    } else if (plyr1->pd->Score[hole] > plyr2->pd->Score[hole]) {
        GLB_common->Player[p1].UpDown[hole] = -1;
        GLB_common->Player[p2].UpDown[hole] = 1;
    } else {
        GLB_common->Player[p1].UpDown[hole] = 0;
        GLB_common->Player[p2].UpDown[hole] = 0;
    }

    printf("End of plyr_MatchPointDataSet!!\n");
}

/*
================
plyr_JyukuExpUp

Adds experience for the type of the shot, less and less of it the more there is. Returns the shot type if that made a
whole point more, else -1. BUG: for an unknown type, pt stays NULL and is used
================
*/
static int plyr_JyukuExpUp(Plyr *plyr)
{
    BallAbirity *pt;
    u_char pno = 0;    // never read
    int tama;
    int ret;
    int old_exp;

    tama = plyr->swing.shot_type;

    switch (tama) {
    case BALL_STRAIGHT:
        pt = &plyr->pd->Straight;
        break;
    case BALL_DRAW:
        pt = &plyr->pd->Draw;
        break;
    case BALL_FADE:
        pt = &plyr->pd->Fade;
        break;
    case BALL_HIGH:
        pt = &plyr->pd->High;
        break;
    case BALL_LOW:
        pt = &plyr->pd->Low;
        break;
    default:
        pt = NULL;
    }
    ret = tama;
    old_exp = (int) pt->JyukuExp;

    if (pt->JyukuExp >= 100.0) {
        ret = 0;
    } else if (pt->JyukuExp >= 85.0) {
        pt->JyukuExp += 0.1;
    } else if (pt->JyukuExp >= 70.0) {
        pt->JyukuExp += 0.3;
    } else {
        pt->JyukuExp += 1.0;
    }

    if (pt->JyukuExp > 100.0f) {
        pt->JyukuExp = 100.0f;
    }

    if ((int) pt->JyukuExp > old_exp) {
        return ret;
    } else {
        return -1;
    }
}

/*
================
plyr_GrowUpCheck

Returns whether the shot was good enough to learn from: on the green, or on the fairway, with strokes to spare against
par
================
*/
int plyr_GrowUpCheck(Plyr *plyr, int attr)
{
    u_char hole;    // never read
    u_char kitei;
    u_char score;

    hole = plyr->pd->PlayerHole;

    kitei = plyr->par_count;

    score = plyr->pl_count;

    switch (attr) {
    case L_GREEN:
    case L_CUP:
        if (kitei - score >= 3) {
            return 1;
        }
        break;
    case L_FAIRWAY:
        if (kitei - score >= 4) {
            return 1;
        }
        break;
    }

    return 0;
}

/*
================
PLYR_GetDistanceBonus

Returns what talent (Soshitsu) and experience (JyukuExp) add to a type of shot
================
*/
float PLYR_GetDistanceBonus(Plyr *plyr, int shot_type)
{
    float bonus = 0.0f;
    BallAbirity ability;

    switch (shot_type) {
    case BALL_STRAIGHT:
        ability = plyr->pd->Straight;
        break;
    case BALL_DRAW:
        ability = plyr->pd->Draw;
        break;
    case BALL_FADE:
        ability = plyr->pd->Fade;
        break;
    case BALL_HIGH:
        ability = plyr->pd->High;
        break;
    case BALL_LOW:
        ability = plyr->pd->Low;
        break;
    default:
        printf("Error in GetDistance!!\n");
    }

    bonus = ability.Soshitsu * ability.JyukuExp / 100.0f;

    return bonus;
}

/*
================
PLYR_SetMatrix

Makes the matrix of the player's model: at plyr_pos, turned to the shot and tilted with the slope
================
*/
void PLYR_SetMatrix(Plyr *plyr, MagMtx *mtx, int motion_type)
{
    PlyrSwing *swing;
    MagVec v;
    float sun_angle;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float rx;    // unused as well
    float ry;    // unused as well
    int type;    // unused as well

    swing = &plyr->swing;
    v = swing->plyr_pos;
    v.y -= 0.005f;
    UTL_Translate(mtx, &v);

    UTL_RotateY(mtx, swing->ry + 90.0f);

    if (motion_type == swing->motion_type) {
        UTL_RotateX(mtx, plyr->r.x);
        UTL_RotateZ(mtx, plyr->r.z);
    } else {
        UTL_RotateX(mtx, swing->GrThetaX);
        UTL_RotateZ(mtx, swing->GrThetaZ);
    }
}

/*
================
PLYR_SetPos

Puts the player where his swing has him stand, on the ground
================
*/
void PLYR_SetPos(Plyr *plyr)
{
    MagMtx mtx;
    MagVec p;
    PlyrSwing *swing;
    Cls tmp_cls;

    UTL_InitMatrix(&mtx);
    PLYR_SetMatrix(plyr, &mtx, plyr->spnt[plyr->spnt_slct].swing.motion_type);
    SET_VECTOR(&p, 0.0f, 0.0f, 0.0f);
    UTL_Transform(&mtx, &plyr->p, &p);
    tmp_cls.layer = NULL;
    tmp_cls.tri = NULL;
    plyr->p.y = CLS_GetPlayerHeight(&tmp_cls, &plyr->p, 1.0f);
    plyr->attr = tmp_cls.attr;
    swing = &plyr->swing;
    plyr->r.x = swing->GrThetaX;
    plyr->r.y = swing->ry;
    plyr->r.z = swing->GrThetaZ;
}

/*
================
PLYR_GetTexConvTbl
================
*/
TexConvTbl *PLYR_GetTexConvTbl(int plyr_idx)
{
    return plyr_texconv_tbl[plyr_idx];
}

/*
================
PLYR_ChkSwingFrame

Returns whether the swing has just reached frame val
================
*/
int PLYR_ChkSwingFrame(PlyrSwing *swing, float val)
{
    if (swing->pre_frame < val && swing->frame >= val) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
PLYR_ChkSwingFrameBySwingSpeed

Returns whether the swing reaches frame val with its next step
================
*/
int PLYR_ChkSwingFrameBySwingSpeed(PlyrSwing *swing, float val)
{
    float frame_step;

    frame_step = frame_step = swing->swing_frame_step;    // NOTE: the original stores it twice

    if (swing->pre_frame <= val - frame_step && val - frame_step < swing->frame) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
PLYR_GetGroundTheta

Finds where the player stands for a ball at ball_p (swing->plyr_pos) and the slope there, in degrees: GrThetaX from
his feet to the ball, GrThetaZ from foot to foot. On a slope the distance to the ball is corrected twice
================
*/
void PLYR_GetGroundTheta(Plyr *plyr, PlyrSwing *swing, MagVec *ball_p)
{
    MagVec x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec z;    // unused as well
    float ofst;
    float k;
    MagMtx mtx;
    MagVec norm;
    MagVec v;
    MagVec v2;
    MagVec up;
    Cls tmp_cls;
    int i;

    for (i = 0; i < 3; i++) {
        if (i == 0) {
            ofst = PLYR_GetBallOfstZ(swing, plyr->pd->no);
            SET_VECTOR(&v, ofst, 0.0f, 0.0f);
        } else {
            k = MAX(0.8f, -ofst / UTL_GetDistance(&swing->plyr_pos, ball_p));
            ofst *= k;
            SET_VECTOR(&v, ofst, 0.0f, 0.0f);
        }
        UTL_VectorRotateY(&v, &v, swing->ry);
        RwV3dAdd(&v, &v, ball_p);

        tmp_cls.tri = NULL;
        tmp_cls.layer = NULL;
        CLS_GetPlayerHeight(&tmp_cls, &v, 1.0f);
        swing->plyr_pos = tmp_cls.APos;
    }

    UTL_InitMatrix(&mtx);
    UTL_RotateY(&mtx, -(swing->ry + 90.0f));

    v = *ball_p;
    v.y += 0.021f;    // the radius of the ball
    RwV3dSub(&v, &v, &swing->plyr_pos);
    UTL_NormalVector(&v, &v);
    SET_VECTOR(&up, 0.0f, 1.0f, 0.0f);
    RwV3dCrossProduct(&v2, &v, &up);
    RwV3dCrossProduct(&norm, &v2, &v);

    UTL_Transform(&mtx, &norm, &norm);

    swing->GrThetaX = RAD2DEG(atan2f(norm.z, norm.y));
    UTL_Transform(&mtx, &norm, &tmp_cls.Normal);
    swing->GrThetaZ = -RAD2DEG(atan2f(norm.x, norm.y));
}

/*
================
PLYR_GetBallOfstZ

Returns how far the ball lies from the player, as a negative number, by his set of clubs, his motion and the club
================
*/
float PLYR_GetBallOfstZ(PlyrSwing *swing, int no)
{
    int type;
    float z;

    type = CLUB_GetClubSetType(no);
    z = 0.0f;
    if (type == 0) {
        if (swing->motion_type == 2) {
            if (swing->club <= CLUB_WOOD_5) {
                z = -1.2136f;
            } else {
                z = -1.0828f;
            }
        } else {
            if (swing->club <= CLUB_WOOD_5) {
                z = -0.9077f;
            } else if (swing->club < CLUB_PUTTER) {
                z = -0.7769f;
            } else {
                z = -0.5187f;
            }
        }
    } else if (type == 1) {
        if (swing->motion_type == 2) {
            if (swing->club <= CLUB_WOOD_5) {
                z = -1.2136f;
            } else {
                z = -1.0828f;
            }
        } else {
            if (swing->club <= CLUB_WOOD_5) {
                z = -0.9077f;
            } else if (swing->club < CLUB_PUTTER) {
                z = -0.7769f;
            } else {
                z = -0.5187f;
            }
        }
    } else if (type == 2) {
        if (swing->motion_type == 2) {
            if (swing->club <= CLUB_WOOD_5) {
                z = -1.2186f;
            } else {
                z = -1.1409f;
            }
        } else {
            if (swing->club <= CLUB_WOOD_5) {
                z = -0.917f;
            } else if (swing->club < CLUB_PUTTER) {
                z = -0.8393f;
            } else {
                z = -0.5708f;
            }
        }
    }
    return z;
}
