// gsnd_jik.c -- the commentary (jikkyo)
//
// The clips are in SOUND/DATA/GOLFENG2.VGS and have numbers: 32000 plus the place in the file, counted from 1. GSND_JikkyoRequest
// puts one in the queue. The tables hold the numbers, one table for each kind of remark, and -1 is the end of a list. What
// the clips say isn't in the code.

#include "common.h"

// the clips that speak of "he", and the same of a woman
static int convHe2She[60][2] = {
    { 32102, 32103 },
    { 32119, 32120 },
    { 32121, 32122 },
    { 32124, 32125 },
    { 32134, 32135 },
    { 32152, 32153 },
    { 32163, 32164 },
    { 32165, 32166 },
    { 32168, 32169 },
    { 32171, 32172 },
    { 32216, 32217 },
    { 32258, 32259 },
    { 32261, 32262 },
    { 32263, 32264 },
    { 32265, 32266 },
    { 32267, 32268 },
    { 32271, 32272 },
    { 32273, 32274 },
    { 32278, 32279 },
    { 32280, 32281 },
    { 32282, 32283 },
    { 32285, 32286 },
    { 32287, 32288 },
    { 32289, 32290 },
    { 32291, 32292 },
    { 32293, 32294 },
    { 32295, 32296 },
    { 32297, 32298 },
    { 32299, 32300 },
    { 32302, 32303 },
    { 32304, 32305 },
    { 32306, 32307 },
    { 32308, 32309 },
    { 32310, 32311 },
    { 32313, 32314 },
    { 32315, 32316 },
    { 32318, 32319 },
    { 32320, 32321 },
    { 32322, 32323 },
    { 32327, 32328 },
    { 32330, 32331 },
    { 32333, 32334 },
    { 32335, 32336 },
    { 32337, 32338 },
    { 32341, 32342 },
    { 32343, 32344 },
    { 32345, 32346 },
    { 32347, 32348 },
    { 32349, 32350 },
    { -1, -1 }
};
// the clips of j6_impact and j7_flying, and whether each has been used: see gsnd_JGetIndexCheckTrigger
static CHECK j_checktarget1[] = {
    { 32207, 0 },
    { 32208, 0 },
    { 32209, 0 },
    { 32210, 0 },
    { 32211, 0 },
    { 32212, 0 },
    { 32213, 0 },
    { 32214, 0 },
    { 32215, 0 },
    { 32216, 0 },
    { 32218, 0 },
    { 32219, 0 },
    { 32220, 0 },
    { 32221, 0 },
    { 32222, 0 },
    { 32223, 0 },
    { 32224, 0 },
    { 32225, 0 },
    { 32226, 0 },
    { 32227, 0 },
    { -1, 0 }
};
static CHECK j_checktarget2[] = {
    { 32055, 0 },
    { 32056, 0 },
    { 32057, 0 },
    { 32058, 0 },
    { 32059, 0 },
    { 32060, 0 },
    { 32061, 0 },
    { 32062, 0 },
    { 32063, 0 },
    { 32064, 0 },
    { 32065, 0 },
    { 32066, 0 },
    { 32067, 0 },
    { 32068, 0 },
    { 32069, 0 },
    { 32070, 0 },
    { 32071, 0 },
    { 32072, 0 },
    { 32073, 0 },
    { 32074, 0 },
    { 32075, 0 },
    { 32076, 0 },
    { 32077, 0 },
    { 32078, 0 },
    { 32079, 0 },
    { 32080, 0 },
    { 32081, 0 },
    { 32083, 0 },
    { 32084, 0 },
    { 32085, 0 },
    { 32086, 0 },
    { 32087, 0 },
    { 32088, 0 },
    { 32089, 0 },
    { 32090, 0 },
    { 32091, 0 },
    { 32092, 0 },
    { 32093, 0 },
    { 32094, 0 },
    { 32095, 0 },
    { 32096, 0 },
    { 32097, 0 },
    { 32098, 0 },
    { 32099, 0 },
    { 32100, 0 },
    { 32101, 0 },
    { 32102, 0 },
    { 32104, 0 },
    { 32105, 0 },
    { 32106, 0 },
    { 32107, 0 },
    { 32108, 0 },
    { 32109, 0 },
    { 32110, 0 },
    { 32111, 0 },
    { 32113, 0 },
    { 32114, 0 },
    { 32115, 0 },
    { 32116, 0 },
    { 32117, 0 },
    { 32118, 0 },
    { 32119, 0 },
    { 32121, 0 },
    { 32123, 0 },
    { 32124, 0 },
    { 32126, 0 },
    { 32127, 0 },
    { 32128, 0 },
    { 32129, 0 },
    { 32130, 0 },
    { 32131, 0 },
    { 32132, 0 },
    { 32133, 0 },
    { 32134, 0 },
    { 32136, 0 },
    { 32137, 0 },
    { 32138, 0 },
    { 32139, 0 },
    { 32140, 0 },
    { 32141, 0 },
    { 32142, 0 },
    { -1, 0 }
};
CHECK *j_checktarget[] = { j_checktarget1, j_checktarget2 };
static int j_name[7] = { 32250, 32252, 32251, 32254, 32253, 32255, 32256 };
static int j1_hole[] = {
    32181, 32191, 32192, 32193, 32194, 32195, 32196, 32197, 32198, 32182, 32183, 32184, 32185, 32186, 32187, 32188,
    32189, 32190
};
static int j3_length[] = { 32180, 32179, 32178 };
static int j4_course[] = { -1, 32199, 32200, 32201, 32202 };
static int j5_wind[] = { 32203, 32204, 32205, 32206 };
static int j6_impact[5][4][4] = {    // by the power and the kind of club
    {
        { 32207, 32209, 32210, -1 },
        { 32208, 32207, 32210, -1 },
        { 32209, 32207, 32208, -1 },
        { 32210, 32208, 32209, -1 }
    },
    {
        { 32211, 32215, 32212, -1 },
        { 32212, 32216, 32213, -1 },
        { 32213, 32218, 32214, -1 },
        { 32214, 32219, 32210, -1 }
    },
    {
        { 32215, 32220, 32216, -1 },
        { 32216, 32221, 32218, -1 },
        { 32218, 32222, 32219, -1 },
        { 32219, 32212, 32214, -1 }
    },
    {
        { 32220, 32224, 32221, -1 },
        { 32221, 32225, 32222, -1 },
        { 32222, 32226, 32223, -1 },
        { 32223, 32219, 32227, -1 }
    },
    {
        { 32224, 32220, 32227, -1 },
        { 32225, 32221, 32224, -1 },
        { 32226, 32222, 32225, -1 },
        { 32227, 32223, 32226, -1 }
    }
};
static int j7_flying[9][9][7] = {    // by the type of shot and the wind
    {
        { 32055, 32086, 32127, 32121, 32113, 32117, -1 },
        { 32056, 32097, 32104, 32119, 32142, 32124, -1 },
        { 32057, 32121, 32075, 32085, 32114, 32126, -1 },
        { 32058, 32079, 32076, 32086, 32115, 32127, -1 },
        { 32059, 32140, 32079, 32068, 32077, 32106, -1 },
        { 32060, 32074, 32136, 32069, 32139, 32129, -1 },
        { 32061, 32069, 32088, 32139, 32140, 32130, -1 },
        { 32062, 32081, 32087, 32071, 32131, 32131, -1 },
        { 32063, 32090, 32085, 32081, 32091, 32132, -1 }
    },
    {
        { 32064, 32065, 32067, 32070, -1 },
        { 32065, 32067, 32070, 32071, 32064, -1 },
        { 32066, 32067, 32070, 32071, 32065, -1 },
        { 32067, 32065, 32070, 32071, -1 },
        { 32068, 32070, 32071, 32064, 32067, -1 },
        { 32069, 32071, 32065, 32067, 32070, -1 },
        { 32070, 32069, 32064, 32067, 32071, -1 },
        { 32071, 32072, 32069, 32066, 32064, -1 },
        { 32072, 32071, 32067, 32064, 32065, -1 }
    },
    {
        { 32073, 32070, 32067, 32064, 32065, -1 },
        { 32074, 32075, 32066, 32067, 32064, -1 },
        { 32075, 32064, 32065, 32070, 32067, -1 },
        { 32076, 32074, 32077, 32079, 32080, -1 },
        { 32077, 32079, 32076, 32074, 32073, -1 },
        { 32078, 32079, 32074, 32073, 32071, -1 },
        { 32079, 32078, 32074, 32073, 32069, -1 },
        { 32080, 32081, 32079, 32074, 32073, -1 },
        { 32081, 32080, 32074, 32079, 32073, -1 }
    },
    {
        { 32083, 32087, 32096, 32058, 32119, 32121, -1 },
        { 32084, 32083, 32087, 32100, 32096, -1 },
        { 32085, 32087, 32084, 32083, 32086, -1 },
        { 32086, 32083, 32084, 32087, 32098, -1 },
        { 32087, 32095, 32084, 32083, 32099, -1 },
        { 32088, 32089, 32099, 32100, 32083, -1 },
        { 32089, 32088, 32100, 32099, 32084, -1 },
        { 32090, 32091, 32087, 32084, 32083, -1 },
        { 32091, 32090, 32099, 32100, 32083, -1 }
    },
    {
        { 32092, 32093, 32096, 32086, 32087, -1 },
        { 32093, 32092, 32094, 32096, 32099, -1 },
        { 32094, 32097, 32098, 32093, 32084, -1 },
        { 32095, 32093, 32092, 32100, 32099, -1 },
        { 32096, 32095, 32100, 32097, 32098, -1 },
        { 32097, 32092, 32100, 32115, 32098, -1 },
        { 32098, 32100, 32092, 32093, 32094, -1 },
        { 32099, 32094, 32098, 32093, 32097, -1 },
        { 32100, 32099, 32098, 32093, 32092, -1 }
    },
    {
        { 32101, 32102, 32106, 32109, 32085, -1 },
        { 32102, 32101, 32104, 32107, 32109, -1 },
        { 32104, 32102, 32101, 32109, 32107, -1 },
        { 32105, 32090, 32091, 32106, 32101, -1 },
        { 32106, 32105, 32101, 32090, 32063, -1 },
        { 32107, 32108, 32102, 32101, 32110, -1 },
        { 32108, 32105, 32101, 32106, -1 },
        { 32109, 32104, 32102, 32101, 32107, -1 },
        { 32110, 32109, 32102, 32104, 32101, -1 }
    },
    {
        { 32111, 32091, 32130, 32121, 32110, -1 },
        { 32113, 32111, 32121, 32109, 32091, -1 },
        { 32114, 32090, 32091, 32111, 32118, -1 },
        { 32115, 32115, 32118, 32121, 32111, -1 },
        { 32116, 32090, 32111, 32118, 32119, -1 },
        { 32117, 32118, 32111, 32104, 32121, -1 },
        { 32118, 32111, 32121, 32119, 32117, -1 },
        { 32119, 32121, 32118, 32111, 32104, -1 },
        { 32121, 32111, 32118, 32104, -1 }
    },
    {
        { 32123, 32128, 32130, 32127, 32088, -1 },
        { 32124, 32121, 32123, 32127, 32118, -1 },
        { 32126, 32124, 32123, 32132, 32127, -1 },
        { 32127, 32128, 32123, 32132, 32130, -1 },
        { 32128, 32127, 32123, 32130, 32132, -1 },
        { 32129, 32132, 32123, 32127, 32130, -1 },
        { 32130, 32129, 32123, 32131, 32132, -1 },
        { 32131, 32132, 32123, 32130, 32126, -1 },
        { 32132, 32127, 32123, 32131, 32130, -1 }
    },
    {
        { 32133, 32139, 32129, 32136, 32113, -1 },
        { 32134, 32136, 32140, 32133, 32142, -1 },
        { 32136, 32134, 32139, 32133, 32142, -1 },
        { 32137, 32138, 32133, 32140, 32142, -1 },
        { 32138, 32137, 32140, 32133, 32139, -1 },
        { 32139, 32140, 32136, 32133, 32104, -1 },
        { 32140, 32104, 32133, 32136, -1 },
        { 32141, 32142, 32133, 32137, 32138, -1 },
        { 32142, 32141, 32140, 32133, 32137, -1 }
    }
};
static int j8_specialbound[] = { 32021, 32022, 32023, 32024, 32026 };
static int j8_bound[] = { 32027, 32028, 32029, 32030, 32031, 32032, 32033 };
static int j8_fareway[3][3] = {    // where on the fairway it bounced and where it stops: see gsnd_CheckFarewayPos
    { 32035, 32036, 32037 },
    { 32039, 32040, 32041 },
    { 32043, 32044, 32045 }
};
static int j8_green[3][3] = {    // how far from the pin it bounced and stops
    { 32046, 32047, 32048 },
    { 32049, 32050, 32051 },
    { 32052, 32053, 32054 }
};
static int j9_aproach[5][4] = {
    { 32001, 32002, 32003, 32004 },
    { 32005, 32006, 32007, 32008 },
    { 32009, 32010, 32011, 32012 },
    { 32013, 32014, 32015, 32016 },
    { 32017, 32018, 32019, 32020 }
};
static int j10_patting[5][4] = {
    { 32229, 32230, 32232, 32233 },
    { 32234, 32235, 32236, 32237 },
    { 32238, 32239, 32240, 32241 },
    { 32242, 32243, 32244, 32245 },
    { 32246, 32247, 32248, 32249 }
};
static int j11_cupin[5][4] = {
    { 32149, 32150, 32151, 32152 },
    { 32154, 32155, 32156, 32157 },
    { 32158, 32159, 32160, 32161 },
    { 32162, 32163, 32165, 32167 },
    { 32168, 32170, 32171, 32173 }
};
static int j12_tipin[] = { 32143, 32144, 32145, 32146, 32147, 32148 };
static int j13_result[2][7][5] = {
    {
        { 32257, 32260, 32260, 32260, 32260 },
        { 32258, 32260, 32261, 32263, 32265 },
        { 32267, 32269, 32270, 32271, 32273 },
        { 32275, 32277, 32278, 32280, 32282 },
        { 32284, 32285, 32287, 32289, 32291 },
        { 32293, 32295, 32287, 32297, 32299 },
        { 32301, 32302, 32304, 32306, 32308 }
    },
    {
        { 32310, 32312, 32312, 32312, 32312 },
        { 32312, 32312, 32329, 32329, 32313 },
        { 32312, 32315, 32317, 32317, 32318 },
        { 32320, 32322, 32324, 32324, 32325 },
        { 32326, 32327, 32329, 32329, 32330 },
        { 32332, 32333, 32335, 32337, 32339 },
        { 32340, 32302, 32341, 32343, 32345 }
    }
};
static int j14_line[] = { 32174, 32175, 32176, 32177 };
BOOL JikkyoPlayTbl[3];    // [2]: the remark on where the ball comes down is still to come
static int gsnd_jik_holenum;
static int prevDist_rest;    // the distance to the pin before the shot
static int gPlaynum;         // PlayerData.no of the one who plays

/*
================
JikkyoPlayInit
================
*/
void JikkyoPlayInit(void)
{
    printf("GSND>PLAY_INIT ------------------------ \n");
    SndQueueInit();
    SND_ResetAfterBox();
}

/*
================
gsnd_JikkyoPlayCheckInit
================
*/
void gsnd_JikkyoPlayCheckInit(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        JikkyoPlayTbl[i] = 1;
    }
}

/*
================
gsnd_JGetIndexCheckTrigger

Picks the first clip of the list vagnum that hasn't been used yet, so that the remarks change. When all have been
used, frees all but the first and takes that. mode says which table of j_checktarget the list belongs to
================
*/
int gsnd_JGetIndexCheckTrigger(int *vagnum, int mode)
{
    int i = 0;
    int j = 0;
    int index;

    index = 0;
    while (vagnum[j] != -1) {
        for (i = 0; j_checktarget[mode][i].target != -1 && j_checktarget[mode][i].target != vagnum[j]; i++) {
        }
        printf("---gsnd_JGetIndexCHECKTRIGGER---[%d] j[%d] i[%d]\n", vagnum[j], j, i);
        if (j_checktarget[mode][i].target == -1) {
            printf("---gsnd_JGetIndexCHECKTRIGGER---ERRO...TARGET IS NOTHING\n");
        }

        if (j_checktarget[mode][i].trigger == 0) {
            j_checktarget[mode][i].trigger = 1;
            index = j_checktarget[mode][i].target;
            break;
        }
        j++;
    }

    if (vagnum[j] == -1) {
        j = 1;
        while (vagnum[j] != -1) {
            for (i = 0; j_checktarget[mode][i].target != vagnum[j]; i++) {
            }
            j_checktarget[mode][i].trigger = 0;
            j++;
        }
        index = vagnum[0];
    }

    return index;
}

/*
================
GSND_JikkyoRequest

Puts a clip in the queue. Two of the players are women: for them, the clips of convHe2She are changed. A negative
number is a pause: VAG_Manage counts it up to 0, one with each call, before the next clip is read
================
*/
void GSND_JikkyoRequest(int vagnum)
{
    int i;
    int tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int j = 0;    // counts the requests; nothing reads it

    if (gPlaynum == 2 || gPlaynum == 5) {
        for (i = 0; convHe2She[i][0] != -1; i++) {
            if (convHe2She[i][0] == vagnum) {
                vagnum = convHe2She[i][1];
                break;
            }
        }
    }

    VAG_CueReady(vagnum);
    j++;
}

/*
================
gsnd_JikkyoHole
================
*/
void gsnd_JikkyoHole(int holenum)
{
    int vagnum;

    printf("---gsnd_JikkyoHole--- Hole_Num[%d]\n", holenum);

    vagnum = j1_hole[holenum];
    GSND_JikkyoRequest(vagnum);
}

/*
================
gsnd_JikkyoLength
================
*/
void gsnd_JikkyoLength(int par_count)
{
    printf("[%d]\n", par_count);

    GSND_JikkyoRequest(j3_length[par_count - 3]);
}

// for each hole, the number of its remark in j4_course; 0 is none
static int courseData[3][18] = {
    { 0, 2, 0, 4, 1, 0, 0, 2, 0, 0, 1, 4, 3, 0, 3, 0, 0, 0 },
    { 0, 2, 0, 1, 1, 1, 2, 0, 0, 1, 0, 0, 2, 0, 0, 0, 3, 3 },
    { 4, 3, 2, 1, 0, 0, 4, 1, 2, 3, 2, 0, 3, 1, 0, 2, 0, 0 }
};

/*
================
gsnd_JikkyoCourse
================
*/
void gsnd_JikkyoCourse(int course, int hole)
{
    int vagnum;
    int coursekei;

    printf("---gsnd_JikkyoCourse--- Course_Num[%d]\n", course);

    coursekei = courseData[course][hole];

    if (coursekei) {
        vagnum = j4_course[coursekei];
        GSND_JikkyoRequest(vagnum);
    }
}

static int windChara = 0;

/*
================
gsnd_JikkyoWind

Remarks on the wind at the start of a hole. wind_dir goes from 0 to 7, in steps of 45 degrees.
BUG: the angles above 180 aren't turned into negative ones, so directions 3 to 7 get no remark. The test for 2 and 3
can't be true: the one before it takes the same angles. And the printf has %d for a float
================
*/
void gsnd_JikkyoWind(int wind_dir, float wind_pow)
{
    int vagnum;
    int dir;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float windtheta;
    float theta;

    printf("---GSND_JikkyoWind[%d][%d]---\n", wind_dir, wind_pow);

    windtheta = wind_dir * 45;

    theta = windtheta;
    if (abs((int) theta) < 45) {
        windChara = 0;
    } else if (abs((int) theta) < 135) {
        windChara = 1;
    } else if (abs((int) theta) > 45 && abs((int) theta) < 135) {
        if (abs((int) (windtheta + 90.0f)) > 90) {
            windChara = 2;
        } else {
            windChara = 3;
        }
    } else {
        windChara = -1;
    }

    if (windChara >= 0) {
        vagnum = j5_wind[windChara];
        GSND_JikkyoRequest(vagnum);
    }
}

/*
================
GSND_JikkyoImpact

Remarks on a shot as the ball leaves: on the shot itself, then on its flight if it is a long one that will stop on the
fairway. For the putter, on the line
================
*/
void GSND_JikkyoImpact(Plyr *plyr, float pre_dist, int wind_dir, float wind_pow)
{
    int vagnum;
    int club;
    int attr;
    int clublate;
    int topposi;

    gPlaynum = plyr->pd->no;

    VAG_CueClear();

    gsnd_JikkyoPlayCheckInit();
    JikkyoPlayTbl[1] = 0;

    GSND_JikkyoRequest(-16);    // a pause

    prevDist_rest = (int) pre_dist;
    club = plyr->swing.club;
    attr = plyr->swing.ball.shot_attr;

    switch (club) {
    case CLUB_WOOD_1:
    case CLUB_WOOD_3:
    case CLUB_WOOD_4:
    case CLUB_WOOD_5:
        clublate = 3;
        break;
    case CLUB_IRON_3:
    case CLUB_IRON_4:
    case CLUB_IRON_5:
        clublate = 2;
        break;
    case CLUB_IRON_6:
    case CLUB_IRON_7:
    case CLUB_IRON_8:
    case CLUB_IRON_9:
        clublate = 1;
        break;
    case CLUB_PICTHING_W:
    case CLUB_SAND_W:
        clublate = 0;
        break;
    case CLUB_PUTTER:
        clublate = -1;
        break;
    default:
        clublate = -1;
    }
    if (PLYR_IsOverSwing(&plyr->swing, plyr->swing.frame_trg)) {
        topposi = 0;
    } else if (plyr->swing.power > 0.95f) {
        topposi = 1;
    } else if (plyr->swing.power > 0.85f) {
        topposi = 2;
    } else if (plyr->swing.power > 0.65f) {
        topposi = 3;
    } else {
        topposi = 4;
    }

    if (clublate >= 0) {
        if (plyr->swing.best_shot == 2) {
            vagnum = 32228;
        } else {
            vagnum = gsnd_JGetIndexCheckTrigger(j6_impact[topposi][clublate], 0);
        }

        GSND_JikkyoRequest(vagnum);

        if (prevDist_rest > 200 && plyr->ball.dist > 180.0f && plyr->ball.stop_attr == ATTR_FAIRWAY) {
            gsnd_JikkyoFlying(plyr, 0, wind_dir, wind_pow);
        }
    } else {
        if (club == CLUB_PUTTER) {
            GSND_JikkyoLine(plyr);
        }
    }
}

/*
================
gsnd_JikkyoFlying

Remarks on the flight, by the type of shot and by the wind and its strength. ball only shows up in the printf: the
shot takes its place
================
*/
void gsnd_JikkyoFlying(Plyr *plyr, int ball, int wind_dir, float wind_pow)
{
    int vagnum;
    int shotType;
    int w;
    int windDir;

    printf("---gsnd_JikkyoFlying--- ball[%d]\n", ball);

    if (fabs(plyr->swing.wind_dir) <= 45.0) {
        windDir = 0;
    } else if (fabs(plyr->swing.wind_dir) >= 135.0) {
        windDir = 1;
    } else if (plyr->swing.wind_dir > 0.0f) {
        windDir = 3;
    } else if (plyr->swing.wind_dir < 0.0f) {
        windDir = 2;
    }

    if (wind_pow < 3.0f) {
        w = 0;
    } else if (wind_pow < 11.0f) {
        if (windDir == 1) {
            w = 2;
        } else if (windDir == 0) {
            w = 4;
        } else if (windDir == 2) {
            w = 6;
        } else if (windDir == 3) {
            w = 8;
        } else {
            w = -1;
        }
    } else {
        if (windDir == 1) {
            w = 1;
        } else if (windDir == 0) {
            w = 3;
        } else if (windDir == 2) {
            w = 5;
        } else if (windDir == 3) {
            w = 7;
        } else {
            w = -1;
        }
    }

    shotType = plyr->swing.shot_type;

    switch (shotType) {
    case SHOT_ST:
        ball = 0;
        break;
    case SHOT_DR:
        if (gsnd_jik_holenum % 2) {
            ball = 5;
        } else {
            ball = 6;
        }
        break;
    case SHOT_FD:
        if (gsnd_jik_holenum % 2) {
            ball = 8;
        } else {
            ball = 7;
        }
        break;
    case SHOT_HI:
        if (gsnd_jik_holenum % 2) {
            ball = 1;
        } else {
            ball = 2;
        }
        break;
    case SHOT_LO:
        if (gsnd_jik_holenum % 2) {
            ball = 4;
        } else {
            ball = 3;
        }
        break;
    }

    if (w >= 0) {
        vagnum = gsnd_JGetIndexCheckTrigger(j7_flying[ball][w], 1);
        GSND_JikkyoRequest(vagnum);
    }
}

/*
================
gsnd_JGetIndexSpecialBound

Returns the clip for an unusual bounce, or -1: the first bounce goes up steeply or turns the ball aside, or a later
one takes it far from where it came down
================
*/
int gsnd_JGetIndexSpecialBound(Ball *pBall)
{
    float dist;
    float ref;
    float inc;
    int vagnum = -1;
    MagVec dst_a;
    MagVec dst_b;
    MagVec dst_c;
    MagVec dst_d;

    dst_c = pBall->velocity;
    dst_d = pBall->prev_v;
    dst_c.y = 0.0f;
    dst_d.y = 0.0f;

    UTL_NormalVector(&dst_a, &dst_c);
    UTL_NormalVector(&dst_b, &dst_d);
    dist = UTL_GetDistance(&pBall->drop_p, &pBall->stop_p);
    ref = pBall->velocity.y;
    inc = dst_a.x * dst_b.x + dst_a.z * dst_b.z;

    if (pBall->bound_cnt == 1) {
        if (ref > 0.3f) {
            vagnum = j8_specialbound[2];
        } else if (pBall->attr == ATTR_FAIRWAY || pBall->attr == ATTR_GREENEDGE) {
            if (inc < 0.8f) {
                vagnum = j8_specialbound[4];
            } else if (inc < 0.9f) {
                vagnum = j8_specialbound[3];
            }
        }
    } else {
        if (dist > 30.0f) {
            vagnum = j8_specialbound[1];
        } else if (dist > 20.0f) {
            vagnum = j8_specialbound[0];
        }
    }

    return vagnum;
}

/*
================
gsnd_CheckFarewayPos

Returns on which part of the fairway pos is, seen towards the pin: 0, 1 (the middle) or 2, or -1 if it isn't on the
fairway. Feels its way to both edges in steps of 1
================
*/
int gsnd_CheckFarewayPos(MagVec *pos, Ball *pBall)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int value;    // unused as well
    float katamuki;
    float right = 0.0f;
    float left = 0.0f;
    float wide;
    Cls *tmpcls;
    MagVec tmp;

    tmpcls = NULL;

    if (CLS_GetPointAttrXZ(tmpcls, pos) != ATTR_FAIRWAY) {
        return -1;
    }

    katamuki = -(pBall->target.x / pBall->target.z);

    tmp.x = pos->x;
    tmp.y = pos->y;
    tmp.z = pos->z;
    while (CLS_GetPointAttrXZ(tmpcls, &tmp) == ATTR_FAIRWAY) {
        right += 1.0f;
        tmp.x += 1.0f;
        tmp.z += katamuki;
    }

    tmp.x = pos->x;
    tmp.y = pos->y;
    tmp.z = pos->z;
    while (CLS_GetPointAttrXZ(tmpcls, &tmp) == ATTR_FAIRWAY) {
        left += 1.0f;
        tmp.x -= 1.0f;
        tmp.z -= katamuki;
    }

    wide = left + right;

    if (wide / left > 3.0f) {
        return 0;
    } else if (wide / left > 1.5) {
        return 1;
    } else {
        return 2;
    }
}

/*
================
gsnd_JGetIndexFareway2Fareway

Returns the clip for a ball that bounced and stops on the fairway, or -1
================
*/
int gsnd_JGetIndexFareway2Fareway(Ball *pBall)
{
    int jBoundichi = -1;
    int jTeishiichi = -1;
    int vagnum = -1;

    if (pBall->drop_attr == ATTR_FAIRWAY) {
        jBoundichi = gsnd_CheckFarewayPos(&pBall->drop_p, pBall);
        jTeishiichi = gsnd_CheckFarewayPos(&pBall->stop_p, pBall);
        printf("---gsnd_JGetIndexFareway2Fareway--- drop[%d] stop[%d]\n", jBoundichi, jTeishiichi);
        if (jBoundichi >= 0 && jBoundichi < 3 && jTeishiichi >= 0 && jTeishiichi < 3) {
            vagnum = j8_fareway[jBoundichi][jTeishiichi];
        }
    }
    return vagnum;
}

/*
================
gsnd_JGetIndexGreen2Green

Returns the clip for a ball that stops on the green. BUG: the printf has %d for two floats
================
*/
int gsnd_JGetIndexGreen2Green(Ball *pBall)
{
    int jBoundkyori;
    int jTeishikyori;
    float meterDist1;
    float meterDist2;
    int vagnum = -1;
    MagVec temp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    meterDist1 = UTL_GetDistanceXZ(&pBall->drop_p, &pBall->target);
    meterDist2 = UTL_GetDistanceXZ(&pBall->stop_p, &pBall->target);

    printf("---gsnd_JGetIndexGreen2Green--- meterDist1_bound[%d] meterDist2_teishi[%d]\n", meterDist1, meterDist2);

    if (meterDist1 <= 2.0f) {
        jBoundkyori = 0;
    } else if (meterDist1 <= 5.0f) {
        jBoundkyori = 1;
    } else {
        jBoundkyori = 2;
    }

    if (meterDist2 <= 2.0f) {
        jTeishikyori = 0;
    } else if (meterDist2 <= 5.0f) {
        jTeishikyori = 1;
    } else {
        jTeishikyori = 2;
    }

    vagnum = j8_green[jBoundkyori][jTeishikyori];

    return vagnum;
}

/*
================
GSND_JikkyoBound

Remarks once on a shot that comes down: on an unusual bounce at once, otherwise on the place where the ball will stop
when it is within 3 of it
================
*/
void GSND_JikkyoBound(Ball *pBall, Plyr *plyr)
{
    int vagnum = -1;
    int attr;
    int attr2;

    if (JikkyoPlayTbl[2] == 0) {
        return;
    }

    attr2 = pBall->stop_attr;
    attr = pBall->attr;

    if (pBall->shot_attr == ATTR_GREEN || plyr->swing.club == CLUB_PUTTER) {
        return;
    }

    vagnum = gsnd_JGetIndexSpecialBound(pBall);
    if (vagnum != -1 && pBall->drop_attr != ATTR_GREEN) {
        JikkyoPlayTbl[2] = 0;
    } else if (UTL_GetDistance(&pBall->p, &pBall->stop_p) < 3.0f) {
        JikkyoPlayTbl[2] = 0;

        if (prevDist_rest <= 60.0f) {
            GSND_JikkyoAproach(pBall, plyr);
        } else {
            switch (attr2) {
            case ATTR_FAIRWAY:
                vagnum = gsnd_JGetIndexFareway2Fareway(pBall);
                break;
            case ATTR_GREEN:
            case ATTR_FLAG:
                vagnum = gsnd_JGetIndexGreen2Green(pBall);
                break;
            case ATTR_BRIDGE:
            case ATTR_ROCK:
                vagnum = j8_bound[2];
                break;
            case ATTR_FAIRWAYEDGE:
                break;
            case ATTR_ROUGH:
                if (attr == attr2) {
                    vagnum = j8_bound[1];
                } else {
                    vagnum = j8_bound[0];
                }
                break;
            case ATTR_PONDS:
            case ATTR_PONDB:
            case ATTR_WATER:
                vagnum = j8_bound[3];
                break;
            case ATTR_BUNKER:
                vagnum = j8_bound[4];
                break;
            case ATTR_GREENEDGE:
                vagnum = j8_bound[5];
                break;
            case ATTR_ROAD:
                vagnum = j8_bound[6];
                break;
            default:
                break;
            }
        }
    }

    if (vagnum != -1) {
        GSND_JikkyoRequest(vagnum);
        JikkyoPlayTbl[2] = 0;
    }
}

/*
================
GSND_JikkyoAproach

Remarks on a short shot, by where the ball was hit and by how far from the pin it will stop. Nothing if it misses the
green
================
*/
void GSND_JikkyoAproach(Ball *pBall, Plyr *plyr)
{
    int vagnum;
    float meterDist;
    int dist;
    int ball;
    int attr;
    int y;

    attr = pBall->stop_attr;
    meterDist = UTL_GetDistanceXZ(&pBall->stop_p, &pBall->target);
    y = (int) plyr->swing.hitpos.y;

    if (attr != ATTR_GREEN && attr != ATTR_FLAG) {
        dist = 3;
    } else {
        if (meterDist < 2.0f) {
            dist = 0;
        } else if (meterDist < 5.0f) {
            dist = 1;
        } else {
            dist = 2;
        }
    }

    switch (y) {
    case 1:
    case 2:
        if (gsnd_jik_holenum % 2) {
            ball = 4;
        } else {
            ball = 3;
        }
        break;
    case 0:
        ball = 0;
        break;
    case -2:
    case -1:
        if (gsnd_jik_holenum % 2) {
            ball = 1;
        } else {
            ball = 2;
        }
        break;
    default:
        ball = 0;
    }

    if (dist != 3) {
        vagnum = j9_aproach[ball][dist];
        GSND_JikkyoRequest(vagnum);
    }
}

/*
================
GSND_JikkyoPatting

Remarks before a putt, by the slope of the green and the distance
================
*/
void GSND_JikkyoPatting(Plyr *plyr)
{
    int vagnum;
    float meterDist;
    int keisha;
    int kyori;

    gPlaynum = plyr->pd->no;
    meterDist = plyr->remain;

    if (plyr->swing.GrThetaX < 0.0f) {
        keisha = 3;
    } else if (plyr->swing.GrThetaX > 0.0f) {
        keisha = 4;
    } else if (plyr->swing.GrThetaZ == 0.0f) {
        keisha = 0;
    } else {
        keisha = 0;
    }

    if (fabs(plyr->swing.GrThetaZ) > fabs(plyr->swing.GrThetaX)) {
        if (plyr->swing.GrThetaZ < 0.0f) {
            keisha = 1;
        } else {
            if (plyr->swing.GrThetaZ > 0.0f) {
                keisha = 2;
            } else if (plyr->swing.GrThetaX == 0.0f) {
                keisha = 0;
            }
        }
    }
    if (meterDist < 1.0f) {
        kyori = 0;
    } else if (meterDist < 3.0f) {
        kyori = 1;
    } else if (meterDist < 7.0f) {
        kyori = 2;
    } else {
        kyori = 3;
    }

    vagnum = j10_patting[keisha][kyori];
    GSND_JikkyoRequest(vagnum);
}

/*
================
GSND_JikkyoLine

Remarks on the line of a putt, by the slope of the green. Nothing for less than 2
================
*/
void GSND_JikkyoLine(Plyr *plyr)
{
    int vagnum;
    int keisha;
    int kyori;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int x;
    int z;

    if (plyr->remain < 2.0f) {
        return;
    }

    x = (int) plyr->swing.GrThetaX;
    z = (int) plyr->swing.GrThetaZ;

    if (x < 0) {
        keisha = 2;
    } else if (x > 0) {
        keisha = 3;
    } else if (x == 0) {
        keisha = -1;
    } else {
        keisha = -1;
    }

    if (abs(z) > abs(x)) {
        if (z < 0) {
            keisha = 1;
        } else if (z > 0) {
            keisha = 0;
        } else if (z == 0) {
            keisha = -1;
        }
    }

    if (keisha != -1) {
        vagnum = j14_line[keisha];
        GSND_JikkyoRequest(vagnum);
    }
}

/*
================
GSND_JikkyoCupin

Remarks on a ball that went in, by the slope and the length of the putt. Not a putt: GSND_JikkyoTipin
================
*/
void GSND_JikkyoCupin(Plyr *plyr, int kitei, int score)
{
    int vagnum;
    float meterDist;
    int keisha;
    int kyori;

    printf("---GSND_JikkyoCupin---\n");

    meterDist = plyr->ball.dist;

    if (plyr->swing.GrThetaX < 0.0f) {
        keisha = 3;
    } else if (plyr->swing.GrThetaX > 0.0f) {
        keisha = 4;
    } else if (plyr->swing.GrThetaZ == 0.0f) {
        keisha = 0;
    } else {
        keisha = 0;
    }

    if (fabs(plyr->swing.GrThetaZ) > fabs(plyr->swing.GrThetaX)) {
        if (plyr->swing.GrThetaZ < 0.0f) {
            keisha = 1;
        } else {
            if (plyr->swing.GrThetaZ > 0.0f) {
                keisha = 2;
            } else if (plyr->swing.GrThetaX == 0.0f) {
                keisha = 0;
            }
        }
    }
    if (meterDist < 1.0f) {
        kyori = 0;
    } else if (meterDist < 3.0f) {
        kyori = 1;
    } else if (meterDist < 7.0f) {
        kyori = 2;
    } else {
        kyori = 3;
    }

    if (plyr->swing.ball.shot_attr != ATTR_GREEN) {
        GSND_JikkyoTipin(plyr, 0, kitei, score);
    } else {
        vagnum = j11_cupin[keisha][kyori];
        GSND_JikkyoRequest(-30);    // a pause
        GSND_JikkyoRequest(vagnum);
        printf("---GSND_JikkyoCupin---[%d][%d]END\n", keisha, kyori);
    }
}

/*
================
GSND_JikkyoTipin

Remarks on a shot from outside the green that went in, by the score against par (kitei). A hole in one has its own
================
*/
void GSND_JikkyoTipin(Plyr *plyr, int result, int kitei, int score)
{
    int vagnum;
    int latio;

    printf("---GSND_JikkyoTipin---\n");

    latio = score - kitei + 4;
    if (latio > 5) {
        latio = 5;
    }
    if (score == 1) {
        vagnum = j12_tipin[0];
    } else {
        vagnum = j12_tipin[latio];
    }

    GSND_JikkyoRequest(vagnum);
}

/*
================
GSND_JikkyoResult

Remarks after a hole. late is 1 if it took more than par, and sa is the difference in the score
================
*/
void GSND_JikkyoResult(Plyr *plyr, int holenum, int late, int sa)
{
    int vagnum;
    int holelate;
    int jSa;

    printf("---GSND_JikkyoResult---[%d]\n", holenum);
    gPlaynum = plyr->pd->no;

    switch (holenum) {
    case 0:
    case 1:
    case 2:
        holelate = 0;
        break;
    case 3:
    case 4:
    case 5:
        holelate = 1;
        break;
    case 6:
    case 7:
    case 8:
        holelate = 2;
        break;
    case 9:
    case 10:
    case 11:
        holelate = 3;
        break;
    case 12:
    case 13:
    case 14:
        holelate = 4;
        break;
    case 15:
    case 16:
        holelate = 5;
        break;
    case 17:
        holelate = 6;
        break;
    default:
        holelate = 0;
        break;
    }

    if (sa <= -3) {
        jSa = 0;
    } else if (sa <= -1) {
        jSa = 1;
    } else if (sa == 0) {
        jSa = 2;
    } else if (sa <= 2) {
        jSa = 3;
    } else {
        jSa = 4;
    }

    GSND_JikkyoRequest(j_name[plyr->pd->no]);

    vagnum = j13_result[late][holelate][jSa];
    GSND_JikkyoRequest(vagnum);
}

/*
================
GSND_JikkyoHoleStart

Introduces a hole: its number, par, a remark on the hole and the wind
================
*/
void GSND_JikkyoHoleStart(int coursenum, int holenum, int par, int wind_dir, float wind_pow)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    VAG_CueClear();

    gsnd_jik_holenum = holenum;

    gsnd_JikkyoHole(holenum);

    gsnd_JikkyoLength(par);
    gsnd_JikkyoCourse(coursenum, holenum);
    gsnd_JikkyoWind(wind_dir, wind_pow);
    printf("GSND_Jikkyoholestart_end\n");
}

/*
================
GSND_JikkyoImpactMoment

Empty, and not called
================
*/
void GSND_JikkyoImpactMoment(int holenum, int par_count, int wind_dir, float wind_pow)
{
}

/*
================
JikkyoOn

Not called
================
*/
BOOL JikkyoOn(int no)
{
    return JikkyoPlayTbl[no];
}
