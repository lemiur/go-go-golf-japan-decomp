// dpt.c -- the last 20 divots on each hole of the three courses
//
// Not used: nothing calls these functions. guess: dipot is the Japanese way to say divot.

#include "common.h"

static Dpt dipot_c1[18];
static Dpt dipot_c2[18];
static Dpt dipot_c3[18];
static int dpt_course;
static int dpt_hole;

/*
================
DPT_Init

Forgets all divots
================
*/
void DPT_Init(void)
{
    int i;

    for (i = 0; i < 18; i++) {
        memset(&dipot_c1[i], 0, sizeof(dipot_c1[i]));
        memset(&dipot_c2[i], 0, sizeof(dipot_c2[i]));
        memset(&dipot_c3[i], 0, sizeof(dipot_c3[i]));
    }
}

/*
================
DPT_SetCurHole
================
*/
void DPT_SetCurHole(int course, int hole)
{
    dpt_course = course;
    dpt_hole = hole;
}

/*
================
DPT_Set

Puts a divot at the front of the current hole's list. The oldest of the 20 is lost
================
*/
void DPT_Set(int x, int z)
{
    Dpt *dipot;
    int i;

    switch (dpt_course) {
    case 0:
        dipot = dipot_c1;
        break;
    case 1:
        dipot = dipot_c2;
        break;
    case 2:
        dipot = dipot_c3;
        break;
    }

    for (i = 19; i > 0; i--) {
        dipot[dpt_hole].point[i] = dipot[dpt_hole].point[i - 1];
    }

    dipot[dpt_hole].point[0].x = x;
    dipot[dpt_hole].point[0].z = z;
}

/*
================
DPT_Check

Returns 1 if there is a divot at this place, else 0. The list ends at a point 0, 0

BUG: always looks at the first hole of the first course, and makes that the current one
================
*/
int DPT_Check(int x, int z)
{
    int i;
    int absx;
    int absz;
    int dipotx;
    int dipotz;
    Dpt *dipot;

    dpt_course = 0;
    dpt_hole = 0;

    switch (dpt_course) {
    case 0:
        dipot = dipot_c1;
        break;
    case 1:
        dipot = dipot_c2;
        break;
    case 2:
        dipot = dipot_c3;
        break;
    }

    for (i = 0; i < 20; i++) {
        dipotx = dipot[dpt_hole].point[i].x;
        dipotz = dipot[dpt_hole].point[i].z;
        if (dipotx == 0 && dipotz == 0) {
            return 0;
        }
        absx = abs(dipotx - x);
        absz = abs(dipotz - z);
        // the distances are whole numbers, so both have to be 0
        if (absx < 0.05f && absz < 0.075f) {
            return 1;
        }
    }

    return 0;
}
