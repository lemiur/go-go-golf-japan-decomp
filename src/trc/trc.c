// trc.c -- records where the balls go, frame by frame, so that a flight can be shown again
//
// trc_pos_data has room for the positions of 5 flights, trc_ball_data for one flight with more about the ball. Both hold
// 1500 frames of each.

#include "common.h"

MagVec *trc_pos_data[5];
TrcBallData *trc_ball_data[1];

/*
================
TRC_RecPos

Records the ball's position in a frame. Does nothing after frame 1499
================
*/
void TRC_RecPos(int idx, int frame, MagVec *p)
{
    if (idx < 0) {
        idx = 0;
        printf("TRC_RecPos Minus idx!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (idx < 5) {
        if (frame < 0) {
            frame = 0;
            printf("TRC_RecPos Minus frame!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        }
        if (frame < 1500) {
            trc_pos_data[idx][frame] = *p;
        }
    } else {
        printf("TRC_RecPos MAX_OVER_ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
}

/*
================
TRC_PlayPos

Returns the ball's position in a frame
================
*/
MagVec *TRC_PlayPos(int idx, int frame)
{
    if (idx < 0) {
        idx = 0;
        printf("TRC_PlayPos Minus idx!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (idx >= 5) {
        idx = 4;
        printf("TRC_PlayPos MAX_OVER_ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (frame < 0) {
        frame = 0;
        printf("TRC_PlayPos Minus frame!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (frame >= 1500) {
        frame = 1499;
    }

    return &trc_pos_data[idx][frame];
}

/*
================
TRC_RecBall

Records the ball's state in a frame. Does nothing after frame 1499
================
*/
void TRC_RecBall(int idx, int frame, Ball *ball)
{
    TrcBallData *trc;

    if (idx < 1) {
        if (frame < 1500) {
            trc = &trc_ball_data[idx][frame];
            trc->p = ball->p;
            trc->bound_cnt = ball->bound_cnt;
            trc->attr = ball->attr;
            trc->axis = ball->axis;
            trc->rs = ball->rs;
            trc->velocity = ball->velocity;
        }
    } else {
        printf("TRC_RecBall MAX_OVER_ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
}

/*
================
TRC_PlayBall

Returns the ball's position in a frame. Also makes dst a copy of src with the recorded state of that frame, unless one of
them is NULL. BUG: unlike the others it doesn't look for a frame below 0
================
*/
MagVec *TRC_PlayBall(int idx, int frame, Ball *dst, Ball *src)
{
    TrcBallData *trc;

    if (idx >= 1) {
        idx = 0;
        printf("TRC_PlayBall MAX_OVER_ERROR!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (frame >= 1500) {
        frame = 1499;
    }
    trc = &trc_ball_data[idx][frame];
    if (dst && src) {
        *dst = *src;

        dst->p = trc->p;
        dst->bound_cnt = trc->bound_cnt;
        dst->attr = trc->attr;
        dst->axis = trc->axis;
        dst->rs = trc->rs;
        dst->velocity = trc->velocity;

        dst->time = frame;
        dst->stat = dst->bound_cnt == 0 ? BALL_STAT_STROKE : BALL_STAT_DROPPED;
        if (frame == 0) {
            dst->pp = dst->p;
            dst->pre_attr = L_TEE;
        } else {
            dst->pp = (trc - 1)->p;
            dst->pre_attr = (trc - 1)->attr;
        }
    }

    return &trc->p;
}

/*
================
TRC_InitMdul

Puts the tables into buf, or allocates them if it is NULL. A position gets 16 bytes of room, though a MagVec takes 12
================
*/
void TRC_InitMdul(void *buf)
{
    int i;
    int s;
    void *old_buf;

    if (buf) {
        old_buf = buf;
        s = 1500 * 16;
        for (i = 0; i < 5; i++) {
            trc_pos_data[i] = buf;
            buf = (char *) buf + s;
        }
        s = 1500 * sizeof(TrcBallData);
        for (i = 0; i < 1; i++) {
            trc_ball_data[i] = buf;
            buf = (char *) buf + s;
        }
        if ((char *) buf - (char *) old_buf > 0x32000) {
            // nothing under this test in the release. The game uses the buffer behind this size for other things
        }
    } else {
        MEM_SetType(MAGSYS_MEMTYPE_TRC);
        for (i = 0; i < 5; i++) {
            trc_pos_data[i] = MEM_Alloc(-1, -1, 1500 * 16);
        }
        for (i = 0; i < 1; i++) {
            trc_ball_data[i] = MEM_Alloc(-1, -1, 1500 * sizeof(TrcBallData));
        }
        MEM_SetType(MAGSYS_MEMTYPE_NONE);
    }
}

/*
================
TRC_TermMdul

Frees the tables that TRC_InitMdul has allocated. The game calls it too, although it gave TRC_InitMdul a buffer
================
*/
void TRC_TermMdul(void)
{
    int i;

    for (i = 0; i >= 0; i--) {
        MEM_Free(trc_ball_data[i]);
    }
    for (i = 4; i >= 0; i--) {
        MEM_Free(trc_pos_data[i]);
    }
}
