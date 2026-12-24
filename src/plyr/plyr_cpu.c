// plyr_cpu.c -- the temper of a computer player: is he attacking, is he careless
//
// Only plyr_CpuGolferSet is called. Nothing else reads cpu.seriousFlag and cpu.missFlag, which PLYR_CpuGolferInit sets.

#include "common.h"

static void plyr_CpuTypeChange(Plyr *plyr, int sa);
static void plyr_SeriousFlagCheck(Plyr *plyr, Plyr *opp_plyr);
static void plyr_CheckMiss(Plyr *plyr, Plyr *opp_plyr);

// both by PlayerData.PlayerType
char plyr_char_type[7] = { 0, 0, 1, 0, 1, 1 };
char plyr_good_shot[7] = { 1, 4, 0, 3, 2, 0, 3 };

/*
================
plyr_CpuGolferSet

Gives a computer player the habits of his character
================
*/
void plyr_CpuGolferSet(Plyr *plyr)
{
    int j;

    memset(&plyr->cpu, 0, sizeof(plyr->cpu));

    j = plyr->pd->PlayerType;
    plyr->cpu.type = plyr_char_type[j];
    plyr->cpu.pattype = plyr_char_type[j];
    plyr->cpu.goodShot = plyr_good_shot[j];
}

/*
================
PLYR_CpuGolferInit

Not called. guess: for each shot, with sa the difference in the score
================
*/
void PLYR_CpuGolferInit(Plyr *plyr, Plyr *opp_plyr, int sa)
{
    plyr_CpuTypeChange(plyr, sa);
    printf("CpuType %d\n", plyr->cpu.type);

    plyr_SeriousFlagCheck(plyr, opp_plyr);
    printf("CpuSerious %d\n", plyr->cpu.seriousFlag);

    plyr_CheckMiss(plyr, opp_plyr);
    printf("CpuMiss %d\n\n", plyr->cpu.missFlag);

    return;
}

/*
================
plyr_CpuTypeChange

Changes the type when fewer holes are left than strokes between the players.
BUG: j is never set; it was probably meant to be sa
================
*/
static void plyr_CpuTypeChange(Plyr *plyr, int sa)
{
    int i;
    int j;

    i = 17 - plyr->pd->PlayerHole;

    if (j <= 0) {
        j = abs(j);
        if (i < j) {
            plyr->cpu.type = 1;
        }
    } else {
        if (i < j) {
            plyr->cpu.type = 0;
        }
    }

    return;
}

/*
================
plyr_SeriousFlagCheck

Sets a bit in seriousFlag for the reason to take a risk: mostly being behind by some strokes. A lower score is better.
2 and 0x40 come once in a round: IsGoodShot remembers them.
BUG: remain is in metres, not in millimetres, so after the division it is always below 30 and 60 yards
================
*/
static void plyr_SeriousFlagCheck(Plyr *plyr, Plyr *opp_plyr)
{
    char p_score;
    char c_score;
    float remain;

    remain = plyr->remain;
    remain /= 914.0f;
    p_score = opp_plyr->pl_totalScore;
    c_score = plyr->pl_totalScore;

    plyr->cpu.seriousFlag = 0;

    if (plyr->pl_count == 1) {
        if (!(plyr->cpu.IsGoodShot & 2)) {
            if (p_score + 5 <= c_score && plyr->par_count == 3) {
                plyr->cpu.IsGoodShot |= 2;
                plyr->cpu.seriousFlag |= 2;
                return;
            }
        }
    }

    if (plyr->pd->PlayerHole > 8 && !(plyr->cpu.IsGoodShot & 1)) {
        if (p_score - 3 >= c_score && plyr->par_count != 3) {
            plyr->cpu.IsGoodShot |= 1;
            plyr->cpu.seriousFlag |= 0x40;
            return;
        }
    }

    if (plyr->pl_count == 2) {
        if (p_score + 2 <= c_score) {
            plyr->cpu.seriousFlag |= 4;
            return;
        }
    }

    if (plyr->ball.attr == ATTR_PONDB && remain <= 30.0f) {
        if (p_score + 5 <= c_score) {
            plyr->cpu.seriousFlag |= 0x20;
            return;
        }
    }

    if (remain <= 60.0f && p_score + 3 <= c_score) {
        plyr->cpu.seriousFlag |= 1;
    }

    if (p_score + 3 <= c_score) {
        plyr->cpu.seriousFlag |= 0x10;
        return;
    }
    if (p_score + 2 <= c_score) {
        plyr->cpu.seriousFlag |= 8;
        return;
    }
}

/*
================
plyr_CheckMiss

Sets missFlag to the reason why a shot could go wrong: the hole, the score or the ground under the ball.
BUG: the switch overwrites what the tests before it found, unless the ball is out of bounds
================
*/
static void plyr_CheckMiss(Plyr *plyr, Plyr *opp_plyr)
{
    char p_score;
    char c_score;
    float remain;
    int i;

    p_score = opp_plyr->pl_totalScore;
    c_score = plyr->pl_totalScore;

    if (plyr->pd->PlayerHole == 14) {
        if (plyr->pl_count == 1) {
            plyr->cpu.missFlag = 7;
        }
    }

    if (opp_plyr->remain < 2.0f) {
        remain = plyr->remain;
        remain /= 914.0f;
        if (remain < 60.0f) {
            plyr->cpu.missFlag = 8;
        }
    }

    if (plyr->pd->PlayerHole) {
        i = plyr->pd->PlayerHole - 1;
        if (plyr->pd->Score[i] < opp_plyr->pd->Score[i]) {
            if (plyr->pl_count == 1) {
                plyr->cpu.missFlag = 9;
            }
        }
    }

    if (p_score - 3 >= c_score) {
        if (plyr->pl_count == 1) {
            plyr->cpu.missFlag = 9;
        }
    }

    switch (plyr->ball.attr) {
    case ATTR_OB:
    case ATTR_ETCOB:
        break;
    case ATTR_FAIRWAY:
        plyr->cpu.missFlag = 2;
        break;
    case ATTR_FAIRWAYEDGE:
        plyr->cpu.missFlag = 5;
        break;
    case ATTR_ROUGH:
        plyr->cpu.missFlag = 2;
        break;
    case ATTR_PONDS:
    case ATTR_PONDB:
    case ATTR_WATER:
    case ATTR_SEA:
    case ATTR_FALL:
        plyr->cpu.missFlag = 1;
        break;
    case ATTR_BUNKER:
        plyr->cpu.missFlag = 6;
        break;
    case ATTR_GREENEDGE:
        plyr->cpu.missFlag = 1;
        break;
    case ATTR_TEE:
        plyr->cpu.missFlag = 6;
        break;
    case ATTR_ROAD:
    case ATTR_BRIDGE:
        plyr->cpu.missFlag = 6;
        break;
    case ATTR_DIPOT:
        plyr->cpu.missFlag = 3;
        break;
    default:
        plyr->cpu.missFlag = 0;
        break;
    }
}

/*
================
plyr_SetCpuRealTop

Has the backswing stop at the best place. Not called
================
*/
void plyr_SetCpuRealTop(Plyr *plyr)
{
    plyr->swing.frame_trg = plyr->swing.frame_best;
}
