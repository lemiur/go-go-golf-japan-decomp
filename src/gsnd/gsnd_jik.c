// gsnd_jik.c -- the commentary (jikkyo)
//
// The clips are in SOUND/DATA/GOLFENG2.VGS and have numbers: 32000 plus the place in the file, counted from 1. GSND_JikkyoRequest
// puts one in the queue. The tables hold the numbers, one table for each kind of remark, and -1 is the end of a list. What
// the clips say isn't in the code.

#include "common.h"

enum { JK_PAT, JK_IMPACT, JK_BOUND, JK_NUM };

// the clips that speak of "he", and the same of a woman
static int convHe2She[60][2] = {
    { VAG_BLFLY62H, VAG_BLFLY62S },
    { VAG_BLFLY78H, VAG_BLFLY78S },
    { VAG_BLFLY79H, VAG_BLFLY79S },
    { VAG_BLFLY82H, VAG_BLFLY82S },
    { VAG_BLFLY92H, VAG_BLFLY92S },
    { VAG_CUPIN14H, VAG_CUPIN14S },
    { VAG_CUPIN42H, VAG_CUPIN42S },
    { VAG_CUPIN43H, VAG_CUPIN43S },
    { VAG_CUPIN51H, VAG_CUPIN51S },
    { VAG_CUPIN53H, VAG_CUPIN53S },
    { VAG_IMPACT32H, VAG_IMPACT32S },
    { VAG_RESLT21H, VAG_RESLT21S },
    { VAG_RESLT23H, VAG_RESLT23S },
    { VAG_RESLT24H, VAG_RESLT24S },
    { VAG_RESLT25H, VAG_RESLT25S },
    { VAG_RESLT31H, VAG_RESLT31S },
    { VAG_RESLT34H, VAG_RESLT34S },
    { VAG_RESLT35H, VAG_RESLT35S },
    { VAG_RESLT43H, VAG_RESLT43S },
    { VAG_RESLT44H, VAG_RESLT44S },
    { VAG_RESLT45H, VAG_RESLT45S },
    { VAG_RESLT52H, VAG_RESLT52S },
    { VAG_RESLT53H, VAG_RESLT53S },
    { VAG_RESLT54H, VAG_RESLT54S },
    { VAG_RESLT55H, VAG_RESLT55S },
    { VAG_RESLT61H, VAG_RESLT61S },
    { VAG_RESLT62H, VAG_RESLT62S },
    { VAG_RESLT64H, VAG_RESLT64S },
    { VAG_RESLT65H, VAG_RESLT65S },
    { VAG_RESLT72H, VAG_RESLT72S },
    { VAG_RESLT73H, VAG_RESLT73S },
    { VAG_RESLT74H, VAG_RESLT74S },
    { VAG_RESLT75H, VAG_RESLT75S },
    { VAG_RESLT81H, VAG_RESLT81S },
    { VAG_RESLT95H, VAG_RESLT95S },
    { VAG_RESLTA2H, VAG_RESLTA2S },
    { VAG_RESLTA5H, VAG_RESLTA5S },
    { VAG_RESLTB1H, VAG_RESLTB1S },
    { VAG_RESLTB2H, VAG_RESLTB2S },
    { VAG_RESLTC2H, VAG_RESLTC2S },
    { VAG_RESLTC5H, VAG_RESLTC5S },
    { VAG_RESLTD2H, VAG_RESLTD2S },
    { VAG_RESLTD3H, VAG_RESLTD3S },
    { VAG_RESLTD4H, VAG_RESLTD4S },
    { VAG_RESLTE3H, VAG_RESLTE3S },
    { VAG_RESLTE4H, VAG_RESLTE4S },
    { VAG_RESLTE5H, VAG_RESLTE5S },
    { VAG_RESLTF1H, VAG_RESLTF1S },
    { VAG_RESLTF2H, VAG_RESLTF2S },
    { -1, -1 }
};
// the clips of j6_impact and j7_flying, and whether each has been used: see gsnd_JGetIndexCheckTrigger
static CHECK j_checktarget1[] = {
    { VAG_IMPACT11, 0 },
    { VAG_IMPACT12, 0 },
    { VAG_IMPACT13, 0 },
    { VAG_IMPACT14, 0 },
    { VAG_IMPACT21, 0 },
    { VAG_IMPACT22, 0 },
    { VAG_IMPACT23, 0 },
    { VAG_IMPACT24, 0 },
    { VAG_IMPACT31, 0 },
    { VAG_IMPACT32H, 0 },
    { VAG_IMPACT33, 0 },
    { VAG_IMPACT34, 0 },
    { VAG_IMPACT41, 0 },
    { VAG_IMPACT42, 0 },
    { VAG_IMPACT43, 0 },
    { VAG_IMPACT44, 0 },
    { VAG_IMPACT51, 0 },
    { VAG_IMPACT52, 0 },
    { VAG_IMPACT53, 0 },
    { VAG_IMPACT54, 0 },
    { -1, 0 }
};
static CHECK j_checktarget2[] = {
    { VAG_BLFLY11, 0 },
    { VAG_BLFLY12, 0 },
    { VAG_BLFLY13, 0 },
    { VAG_BLFLY14, 0 },
    { VAG_BLFLY15, 0 },
    { VAG_BLFLY16, 0 },
    { VAG_BLFLY17, 0 },
    { VAG_BLFLY18, 0 },
    { VAG_BLFLY19, 0 },
    { VAG_BLFLY21, 0 },
    { VAG_BLFLY22, 0 },
    { VAG_BLFLY23, 0 },
    { VAG_BLFLY24, 0 },
    { VAG_BLFLY25, 0 },
    { VAG_BLFLY26, 0 },
    { VAG_BLFLY27, 0 },
    { VAG_BLFLY28, 0 },
    { VAG_BLFLY29, 0 },
    { VAG_BLFLY31, 0 },
    { VAG_BLFLY32, 0 },
    { VAG_BLFLY33, 0 },
    { VAG_BLFLY34, 0 },
    { VAG_BLFLY35, 0 },
    { VAG_BLFLY36, 0 },
    { VAG_BLFLY37, 0 },
    { VAG_BLFLY38, 0 },
    { VAG_BLFLY39, 0 },
    { VAG_BLFLY41, 0 },
    { VAG_BLFLY42, 0 },
    { VAG_BLFLY43, 0 },
    { VAG_BLFLY44, 0 },
    { VAG_BLFLY45, 0 },
    { VAG_BLFLY46, 0 },
    { VAG_BLFLY47, 0 },
    { VAG_BLFLY48, 0 },
    { VAG_BLFLY49, 0 },
    { VAG_BLFLY51, 0 },
    { VAG_BLFLY52, 0 },
    { VAG_BLFLY53, 0 },
    { VAG_BLFLY54, 0 },
    { VAG_BLFLY55, 0 },
    { VAG_BLFLY56, 0 },
    { VAG_BLFLY57, 0 },
    { VAG_BLFLY58, 0 },
    { VAG_BLFLY59, 0 },
    { VAG_BLFLY61, 0 },
    { VAG_BLFLY62H, 0 },
    { VAG_BLFLY63, 0 },
    { VAG_BLFLY64, 0 },
    { VAG_BLFLY65, 0 },
    { VAG_BLFLY66, 0 },
    { VAG_BLFLY67, 0 },
    { VAG_BLFLY68, 0 },
    { VAG_BLFLY69, 0 },
    { VAG_BLFLY71, 0 },
    { VAG_BLFLY72, 0 },
    { VAG_BLFLY73, 0 },
    { VAG_BLFLY74, 0 },
    { VAG_BLFLY75, 0 },
    { VAG_BLFLY76, 0 },
    { VAG_BLFLY77, 0 },
    { VAG_BLFLY78H, 0 },
    { VAG_BLFLY79H, 0 },
    { VAG_BLFLY81, 0 },
    { VAG_BLFLY82H, 0 },
    { VAG_BLFLY83, 0 },
    { VAG_BLFLY84, 0 },
    { VAG_BLFLY85, 0 },
    { VAG_BLFLY86, 0 },
    { VAG_BLFLY87, 0 },
    { VAG_BLFLY88, 0 },
    { VAG_BLFLY89, 0 },
    { VAG_BLFLY91, 0 },
    { VAG_BLFLY92H, 0 },
    { VAG_BLFLY93, 0 },
    { VAG_BLFLY94, 0 },
    { VAG_BLFLY95, 0 },
    { VAG_BLFLY96, 0 },
    { VAG_BLFLY97, 0 },
    { VAG_BLFLY98, 0 },
    { VAG_BLFLY99, 0 },
    { -1, 0 }
};
CHECK *j_checktarget[] = { j_checktarget1, j_checktarget2 };

enum { J_CHECK_IMPACT, J_CHECK_FLYING };

static int j_name[7] = {
    VAG_PLAYR1, VAG_PLAYR3, VAG_PLAYR2, VAG_PLAYR5, VAG_PLAYR4, VAG_PLAYR6, VAG_PLAYR7
};
static int j1_hole[] = {
    VAG_HOPEN1, VAG_HOPEN2, VAG_HOPEN3, VAG_HOPEN4, VAG_HOPEN5, VAG_HOPEN6, VAG_HOPEN7, VAG_HOPEN8, VAG_HOPEN9,
    VAG_HOPEN10, VAG_HOPEN11, VAG_HOPEN12, VAG_HOPEN13, VAG_HOPEN14, VAG_HOPEN15, VAG_HOPEN16, VAG_HOPEN17,
    VAG_HOPEN18
};
static int j3_length[] = { VAG_HLENG3, VAG_HLENG2, VAG_HLENG1 };
static int j4_course[] = { -1, VAG_HTYPE1, VAG_HTYPE2, VAG_HTYPE3, VAG_HTYPE4 };
static int j5_wind[] = { VAG_HWIND1, VAG_HWIND2, VAG_HWIND3, VAG_HWIND4 };
static int j6_impact[5][4][4] = {    // by the power and the kind of club
    {
        { VAG_IMPACT11, VAG_IMPACT13, VAG_IMPACT14, -1 },
        { VAG_IMPACT12, VAG_IMPACT11, VAG_IMPACT14, -1 },
        { VAG_IMPACT13, VAG_IMPACT11, VAG_IMPACT12, -1 },
        { VAG_IMPACT14, VAG_IMPACT12, VAG_IMPACT13, -1 }
    },
    {
        { VAG_IMPACT21, VAG_IMPACT31, VAG_IMPACT22, -1 },
        { VAG_IMPACT22, VAG_IMPACT32H, VAG_IMPACT23, -1 },
        { VAG_IMPACT23, VAG_IMPACT33, VAG_IMPACT24, -1 },
        { VAG_IMPACT24, VAG_IMPACT34, VAG_IMPACT14, -1 }
    },
    {
        { VAG_IMPACT31, VAG_IMPACT41, VAG_IMPACT32H, -1 },
        { VAG_IMPACT32H, VAG_IMPACT42, VAG_IMPACT33, -1 },
        { VAG_IMPACT33, VAG_IMPACT43, VAG_IMPACT34, -1 },
        { VAG_IMPACT34, VAG_IMPACT22, VAG_IMPACT24, -1 }
    },
    {
        { VAG_IMPACT41, VAG_IMPACT51, VAG_IMPACT42, -1 },
        { VAG_IMPACT42, VAG_IMPACT52, VAG_IMPACT43, -1 },
        { VAG_IMPACT43, VAG_IMPACT53, VAG_IMPACT44, -1 },
        { VAG_IMPACT44, VAG_IMPACT34, VAG_IMPACT54, -1 }
    },
    {
        { VAG_IMPACT51, VAG_IMPACT41, VAG_IMPACT54, -1 },
        { VAG_IMPACT52, VAG_IMPACT42, VAG_IMPACT51, -1 },
        { VAG_IMPACT53, VAG_IMPACT43, VAG_IMPACT52, -1 },
        { VAG_IMPACT54, VAG_IMPACT44, VAG_IMPACT53, -1 }
    }
};
static int j7_flying[9][9][7] = {    // by the type of shot and the wind
    {
        { VAG_BLFLY11, VAG_BLFLY44, VAG_BLFLY84, VAG_BLFLY79H, VAG_BLFLY72, VAG_BLFLY76, -1 },
        { VAG_BLFLY12, VAG_BLFLY56, VAG_BLFLY63, VAG_BLFLY78H, VAG_BLFLY99, VAG_BLFLY82H, -1 },
        { VAG_BLFLY13, VAG_BLFLY79H, VAG_BLFLY33, VAG_BLFLY43, VAG_BLFLY73, VAG_BLFLY83, -1 },
        { VAG_BLFLY14, VAG_BLFLY37, VAG_BLFLY34, VAG_BLFLY44, VAG_BLFLY74, VAG_BLFLY84, -1 },
        { VAG_BLFLY15, VAG_BLFLY97, VAG_BLFLY37, VAG_BLFLY25, VAG_BLFLY35, VAG_BLFLY65, -1 },
        { VAG_BLFLY16, VAG_BLFLY32, VAG_BLFLY93, VAG_BLFLY26, VAG_BLFLY96, VAG_BLFLY86, -1 },
        { VAG_BLFLY17, VAG_BLFLY26, VAG_BLFLY46, VAG_BLFLY96, VAG_BLFLY97, VAG_BLFLY87, -1 },
        { VAG_BLFLY18, VAG_BLFLY39, VAG_BLFLY45, VAG_BLFLY28, VAG_BLFLY88, VAG_BLFLY88, -1 },
        { VAG_BLFLY19, VAG_BLFLY48, VAG_BLFLY43, VAG_BLFLY39, VAG_BLFLY49, VAG_BLFLY89, -1 }
    },
    {
        { VAG_BLFLY21, VAG_BLFLY22, VAG_BLFLY24, VAG_BLFLY27, -1 },
        { VAG_BLFLY22, VAG_BLFLY24, VAG_BLFLY27, VAG_BLFLY28, VAG_BLFLY21, -1 },
        { VAG_BLFLY23, VAG_BLFLY24, VAG_BLFLY27, VAG_BLFLY28, VAG_BLFLY22, -1 },
        { VAG_BLFLY24, VAG_BLFLY22, VAG_BLFLY27, VAG_BLFLY28, -1 },
        { VAG_BLFLY25, VAG_BLFLY27, VAG_BLFLY28, VAG_BLFLY21, VAG_BLFLY24, -1 },
        { VAG_BLFLY26, VAG_BLFLY28, VAG_BLFLY22, VAG_BLFLY24, VAG_BLFLY27, -1 },
        { VAG_BLFLY27, VAG_BLFLY26, VAG_BLFLY21, VAG_BLFLY24, VAG_BLFLY28, -1 },
        { VAG_BLFLY28, VAG_BLFLY29, VAG_BLFLY26, VAG_BLFLY23, VAG_BLFLY21, -1 },
        { VAG_BLFLY29, VAG_BLFLY28, VAG_BLFLY24, VAG_BLFLY21, VAG_BLFLY22, -1 }
    },
    {
        { VAG_BLFLY31, VAG_BLFLY27, VAG_BLFLY24, VAG_BLFLY21, VAG_BLFLY22, -1 },
        { VAG_BLFLY32, VAG_BLFLY33, VAG_BLFLY23, VAG_BLFLY24, VAG_BLFLY21, -1 },
        { VAG_BLFLY33, VAG_BLFLY21, VAG_BLFLY22, VAG_BLFLY27, VAG_BLFLY24, -1 },
        { VAG_BLFLY34, VAG_BLFLY32, VAG_BLFLY35, VAG_BLFLY37, VAG_BLFLY38, -1 },
        { VAG_BLFLY35, VAG_BLFLY37, VAG_BLFLY34, VAG_BLFLY32, VAG_BLFLY31, -1 },
        { VAG_BLFLY36, VAG_BLFLY37, VAG_BLFLY32, VAG_BLFLY31, VAG_BLFLY28, -1 },
        { VAG_BLFLY37, VAG_BLFLY36, VAG_BLFLY32, VAG_BLFLY31, VAG_BLFLY26, -1 },
        { VAG_BLFLY38, VAG_BLFLY39, VAG_BLFLY37, VAG_BLFLY32, VAG_BLFLY31, -1 },
        { VAG_BLFLY39, VAG_BLFLY38, VAG_BLFLY32, VAG_BLFLY37, VAG_BLFLY31, -1 }
    },
    {
        { VAG_BLFLY41, VAG_BLFLY45, VAG_BLFLY55, VAG_BLFLY14, VAG_BLFLY78H, VAG_BLFLY79H, -1 },
        { VAG_BLFLY42, VAG_BLFLY41, VAG_BLFLY45, VAG_BLFLY59, VAG_BLFLY55, -1 },
        { VAG_BLFLY43, VAG_BLFLY45, VAG_BLFLY42, VAG_BLFLY41, VAG_BLFLY44, -1 },
        { VAG_BLFLY44, VAG_BLFLY41, VAG_BLFLY42, VAG_BLFLY45, VAG_BLFLY57, -1 },
        { VAG_BLFLY45, VAG_BLFLY54, VAG_BLFLY42, VAG_BLFLY41, VAG_BLFLY58, -1 },
        { VAG_BLFLY46, VAG_BLFLY47, VAG_BLFLY58, VAG_BLFLY59, VAG_BLFLY41, -1 },
        { VAG_BLFLY47, VAG_BLFLY46, VAG_BLFLY59, VAG_BLFLY58, VAG_BLFLY42, -1 },
        { VAG_BLFLY48, VAG_BLFLY49, VAG_BLFLY45, VAG_BLFLY42, VAG_BLFLY41, -1 },
        { VAG_BLFLY49, VAG_BLFLY48, VAG_BLFLY58, VAG_BLFLY59, VAG_BLFLY41, -1 }
    },
    {
        { VAG_BLFLY51, VAG_BLFLY52, VAG_BLFLY55, VAG_BLFLY44, VAG_BLFLY45, -1 },
        { VAG_BLFLY52, VAG_BLFLY51, VAG_BLFLY53, VAG_BLFLY55, VAG_BLFLY58, -1 },
        { VAG_BLFLY53, VAG_BLFLY56, VAG_BLFLY57, VAG_BLFLY52, VAG_BLFLY42, -1 },
        { VAG_BLFLY54, VAG_BLFLY52, VAG_BLFLY51, VAG_BLFLY59, VAG_BLFLY58, -1 },
        { VAG_BLFLY55, VAG_BLFLY54, VAG_BLFLY59, VAG_BLFLY56, VAG_BLFLY57, -1 },
        { VAG_BLFLY56, VAG_BLFLY51, VAG_BLFLY59, VAG_BLFLY74, VAG_BLFLY57, -1 },
        { VAG_BLFLY57, VAG_BLFLY59, VAG_BLFLY51, VAG_BLFLY52, VAG_BLFLY53, -1 },
        { VAG_BLFLY58, VAG_BLFLY53, VAG_BLFLY57, VAG_BLFLY52, VAG_BLFLY56, -1 },
        { VAG_BLFLY59, VAG_BLFLY58, VAG_BLFLY57, VAG_BLFLY52, VAG_BLFLY51, -1 }
    },
    {
        { VAG_BLFLY61, VAG_BLFLY62H, VAG_BLFLY65, VAG_BLFLY68, VAG_BLFLY43, -1 },
        { VAG_BLFLY62H, VAG_BLFLY61, VAG_BLFLY63, VAG_BLFLY66, VAG_BLFLY68, -1 },
        { VAG_BLFLY63, VAG_BLFLY62H, VAG_BLFLY61, VAG_BLFLY68, VAG_BLFLY66, -1 },
        { VAG_BLFLY64, VAG_BLFLY48, VAG_BLFLY49, VAG_BLFLY65, VAG_BLFLY61, -1 },
        { VAG_BLFLY65, VAG_BLFLY64, VAG_BLFLY61, VAG_BLFLY48, VAG_BLFLY19, -1 },
        { VAG_BLFLY66, VAG_BLFLY67, VAG_BLFLY62H, VAG_BLFLY61, VAG_BLFLY69, -1 },
        { VAG_BLFLY67, VAG_BLFLY64, VAG_BLFLY61, VAG_BLFLY65, -1 },
        { VAG_BLFLY68, VAG_BLFLY63, VAG_BLFLY62H, VAG_BLFLY61, VAG_BLFLY66, -1 },
        { VAG_BLFLY69, VAG_BLFLY68, VAG_BLFLY62H, VAG_BLFLY63, VAG_BLFLY61, -1 }
    },
    {
        { VAG_BLFLY71, VAG_BLFLY49, VAG_BLFLY87, VAG_BLFLY79H, VAG_BLFLY69, -1 },
        { VAG_BLFLY72, VAG_BLFLY71, VAG_BLFLY79H, VAG_BLFLY68, VAG_BLFLY49, -1 },
        { VAG_BLFLY73, VAG_BLFLY48, VAG_BLFLY49, VAG_BLFLY71, VAG_BLFLY77, -1 },
        { VAG_BLFLY74, VAG_BLFLY74, VAG_BLFLY77, VAG_BLFLY79H, VAG_BLFLY71, -1 },
        { VAG_BLFLY75, VAG_BLFLY48, VAG_BLFLY71, VAG_BLFLY77, VAG_BLFLY78H, -1 },
        { VAG_BLFLY76, VAG_BLFLY77, VAG_BLFLY71, VAG_BLFLY63, VAG_BLFLY79H, -1 },
        { VAG_BLFLY77, VAG_BLFLY71, VAG_BLFLY79H, VAG_BLFLY78H, VAG_BLFLY76, -1 },
        { VAG_BLFLY78H, VAG_BLFLY79H, VAG_BLFLY77, VAG_BLFLY71, VAG_BLFLY63, -1 },
        { VAG_BLFLY79H, VAG_BLFLY71, VAG_BLFLY77, VAG_BLFLY63, -1 }
    },
    {
        { VAG_BLFLY81, VAG_BLFLY85, VAG_BLFLY87, VAG_BLFLY84, VAG_BLFLY46, -1 },
        { VAG_BLFLY82H, VAG_BLFLY79H, VAG_BLFLY81, VAG_BLFLY84, VAG_BLFLY77, -1 },
        { VAG_BLFLY83, VAG_BLFLY82H, VAG_BLFLY81, VAG_BLFLY89, VAG_BLFLY84, -1 },
        { VAG_BLFLY84, VAG_BLFLY85, VAG_BLFLY81, VAG_BLFLY89, VAG_BLFLY87, -1 },
        { VAG_BLFLY85, VAG_BLFLY84, VAG_BLFLY81, VAG_BLFLY87, VAG_BLFLY89, -1 },
        { VAG_BLFLY86, VAG_BLFLY89, VAG_BLFLY81, VAG_BLFLY84, VAG_BLFLY87, -1 },
        { VAG_BLFLY87, VAG_BLFLY86, VAG_BLFLY81, VAG_BLFLY88, VAG_BLFLY89, -1 },
        { VAG_BLFLY88, VAG_BLFLY89, VAG_BLFLY81, VAG_BLFLY87, VAG_BLFLY83, -1 },
        { VAG_BLFLY89, VAG_BLFLY84, VAG_BLFLY81, VAG_BLFLY88, VAG_BLFLY87, -1 }
    },
    {
        { VAG_BLFLY91, VAG_BLFLY96, VAG_BLFLY86, VAG_BLFLY93, VAG_BLFLY72, -1 },
        { VAG_BLFLY92H, VAG_BLFLY93, VAG_BLFLY97, VAG_BLFLY91, VAG_BLFLY99, -1 },
        { VAG_BLFLY93, VAG_BLFLY92H, VAG_BLFLY96, VAG_BLFLY91, VAG_BLFLY99, -1 },
        { VAG_BLFLY94, VAG_BLFLY95, VAG_BLFLY91, VAG_BLFLY97, VAG_BLFLY99, -1 },
        { VAG_BLFLY95, VAG_BLFLY94, VAG_BLFLY97, VAG_BLFLY91, VAG_BLFLY96, -1 },
        { VAG_BLFLY96, VAG_BLFLY97, VAG_BLFLY93, VAG_BLFLY91, VAG_BLFLY63, -1 },
        { VAG_BLFLY97, VAG_BLFLY63, VAG_BLFLY91, VAG_BLFLY93, -1 },
        { VAG_BLFLY98, VAG_BLFLY99, VAG_BLFLY91, VAG_BLFLY94, VAG_BLFLY95, -1 },
        { VAG_BLFLY99, VAG_BLFLY98, VAG_BLFLY97, VAG_BLFLY91, VAG_BLFLY94, -1 }
    }
};
static int j8_specialbound[] = { VAG_BLBND01, VAG_BLBND02, VAG_BLBND04, VAG_BLBND05, VAG_BLBND06 };
static int j8_bound[] = {
    VAG_BLBND07, VAG_BLBND08, VAG_BLBND09, VAG_BLBND10, VAG_BLBND11, VAG_BLBND12, VAG_BLBND13
};
static int j8_fareway[3][3] = {    // where on the fairway it bounced and where it stops: see gsnd_CheckFarewayPos
    { VAG_BLBND15, VAG_BLBND16, VAG_BLBND17 },
    { VAG_BLBND19, VAG_BLBND20, VAG_BLBND21 },
    { VAG_BLBND23, VAG_BLBND24, VAG_BLBND25 }
};
static int j8_green[3][3] = {    // how far from the pin it bounced and stops
    { VAG_BLBND26, VAG_BLBND27, VAG_BLBND28 },
    { VAG_BLBND29, VAG_BLBND30, VAG_BLBND31 },
    { VAG_BLBND32, VAG_BLBND33, VAG_BLBND34 }
};
static int j9_aproach[5][4] = {
    { VAG_APROC11, VAG_APROC12, VAG_APROC13, VAG_APROC14 },
    { VAG_APROC21, VAG_APROC22, VAG_APROC23, VAG_APROC24 },
    { VAG_APROC31, VAG_APROC32, VAG_APROC33, VAG_APROC34 },
    { VAG_APROC41, VAG_APROC42, VAG_APROC43, VAG_APROC44 },
    { VAG_APROC51, VAG_APROC52, VAG_APROC53, VAG_APROC54 }
};
static int j10_patting[5][4] = {
    { VAG_PATTN11, VAG_PATTN12, VAG_PATTN13, VAG_PATTN14 },
    { VAG_PATTN21, VAG_PATTN22, VAG_PATTN23, VAG_PATTN24 },
    { VAG_PATTN31, VAG_PATTN32, VAG_PATTN33, VAG_PATTN34 },
    { VAG_PATTN41, VAG_PATTN42, VAG_PATTN43, VAG_PATTN44 },
    { VAG_PATTN51, VAG_PATTN52, VAG_PATTN53, VAG_PATTN54 }
};
static int j11_cupin[5][4] = {
    { VAG_CUPIN11, VAG_CUPIN12, VAG_CUPIN13, VAG_CUPIN14H },
    { VAG_CUPIN21, VAG_CUPIN22, VAG_CUPIN23, VAG_CUPIN24 },
    { VAG_CUPIN31, VAG_CUPIN32, VAG_CUPIN33, VAG_CUPIN34 },
    { VAG_CUPIN41, VAG_CUPIN42H, VAG_CUPIN43H, VAG_CUPIN44 },
    { VAG_CUPIN51H, VAG_CUPIN52, VAG_CUPIN53H, VAG_CUPIN54 }
};
static int j12_tipin[] = { VAG_CHIPN1, VAG_CHIPN2, VAG_CHIPN3, VAG_CHIPN4, VAG_CHIPN5, VAG_CHIPN6 };
static int j13_result[2][7][5] = {
    {
        { VAG_RESLT11, VAG_RESLT22, VAG_RESLT22, VAG_RESLT22, VAG_RESLT22 },
        { VAG_RESLT21H, VAG_RESLT22, VAG_RESLT23H, VAG_RESLT24H, VAG_RESLT25H },
        { VAG_RESLT31H, VAG_RESLT32, VAG_RESLT33, VAG_RESLT34H, VAG_RESLT35H },
        { VAG_RESLT41, VAG_RESLT42, VAG_RESLT43H, VAG_RESLT44H, VAG_RESLT45H },
        { VAG_RESLT51, VAG_RESLT52H, VAG_RESLT53H, VAG_RESLT54H, VAG_RESLT55H },
        { VAG_RESLT61H, VAG_RESLT62H, VAG_RESLT53H, VAG_RESLT64H, VAG_RESLT65H },
        { VAG_RESLT71, VAG_RESLT72H, VAG_RESLT73H, VAG_RESLT74H, VAG_RESLT75H }
    },
    {
        { VAG_RESLT81H, VAG_RESLT91, VAG_RESLT91, VAG_RESLT91, VAG_RESLT91 },
        { VAG_RESLT91, VAG_RESLT91, VAG_RESLTC3, VAG_RESLTC3, VAG_RESLT95H },
        { VAG_RESLT91, VAG_RESLTA2H, VAG_RESLTA3, VAG_RESLTA3, VAG_RESLTA5H },
        { VAG_RESLTB1H, VAG_RESLTB2H, VAG_RESLTB3, VAG_RESLTB3, VAG_RESLTB5 },
        { VAG_RESLTC1, VAG_RESLTC2H, VAG_RESLTC3, VAG_RESLTC3, VAG_RESLTC5H },
        { VAG_RESLTD1, VAG_RESLTD2H, VAG_RESLTD3H, VAG_RESLTD4H, VAG_RESLTD5 },
        { VAG_RESLTE1, VAG_RESLT72H, VAG_RESLTE3H, VAG_RESLTE4H, VAG_RESLTE5H }
    }
};
static int j14_line[] = { VAG_GLINE1, VAG_GLINE2, VAG_GLINE3, VAG_GLINE4 };
BOOL JikkyoPlayTbl[JK_NUM];    // [2]: the remark on where the ball comes down is still to come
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

    for (i = 0; i < JK_NUM; i++) {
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

    if (gPlaynum == GOLF_PLAYER_REIKO || gPlaynum == GOLF_PLAYER_LILY) {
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

enum { J_WIND_FOLLOW, J_WIND_AGAINST, J_WIND_RIGHT, J_WIND_LEFT };

static int windChara = J_WIND_FOLLOW;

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
        windChara = J_WIND_FOLLOW;
    } else if (abs((int) theta) < 135) {
        windChara = J_WIND_AGAINST;
    } else if (abs((int) theta) > 45 && abs((int) theta) < 135) {
        if (abs((int) (windtheta + 90.0f)) > 90) {
            windChara = J_WIND_RIGHT;
        } else {
            windChara = J_WIND_LEFT;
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
    JikkyoPlayTbl[JK_IMPACT] = 0;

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
            vagnum = gsnd_JGetIndexCheckTrigger(j6_impact[topposi][clublate], J_CHECK_IMPACT);
        }

        GSND_JikkyoRequest(vagnum);

        if (prevDist_rest > 200 && plyr->ball.dist > 180.0f && plyr->ball.stop_attr == L_FAIRWAY) {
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
        windDir = J_WIND_FOLLOW;
    } else if (fabs(plyr->swing.wind_dir) >= 135.0) {
        windDir = J_WIND_AGAINST;
    } else if (plyr->swing.wind_dir > 0.0f) {
        windDir = J_WIND_LEFT;
    } else if (plyr->swing.wind_dir < 0.0f) {
        windDir = J_WIND_RIGHT;
    }

    if (wind_pow < 3.0f) {
        w = 0;
    } else if (wind_pow < 11.0f) {
        if (windDir == J_WIND_AGAINST) {
            w = 2;
        } else if (windDir == J_WIND_FOLLOW) {
            w = 4;
        } else if (windDir == J_WIND_RIGHT) {
            w = 6;
        } else if (windDir == J_WIND_LEFT) {
            w = 8;
        } else {
            w = -1;
        }
    } else {
        if (windDir == J_WIND_AGAINST) {
            w = 1;
        } else if (windDir == J_WIND_FOLLOW) {
            w = 3;
        } else if (windDir == J_WIND_RIGHT) {
            w = 5;
        } else if (windDir == J_WIND_LEFT) {
            w = 7;
        } else {
            w = -1;
        }
    }

    shotType = plyr->swing.shot_type;

    switch (shotType) {
    case BALL_STRAIGHT:
        ball = 0;
        break;
    case BALL_DRAW:
        if (gsnd_jik_holenum % 2) {
            ball = 5;
        } else {
            ball = 6;
        }
        break;
    case BALL_FADE:
        if (gsnd_jik_holenum % 2) {
            ball = 8;
        } else {
            ball = 7;
        }
        break;
    case BALL_HIGH:
        if (gsnd_jik_holenum % 2) {
            ball = 1;
        } else {
            ball = 2;
        }
        break;
    case BALL_LOW:
        if (gsnd_jik_holenum % 2) {
            ball = 4;
        } else {
            ball = 3;
        }
        break;
    }

    if (w >= 0) {
        vagnum = gsnd_JGetIndexCheckTrigger(j7_flying[ball][w], J_CHECK_FLYING);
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
        } else if (pBall->attr == L_FAIRWAY || pBall->attr == L_GREENEDGE) {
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

    if (CLS_GetPointAttrXZ(tmpcls, pos) != L_FAIRWAY) {
        return -1;
    }

    katamuki = -(pBall->target.x / pBall->target.z);

    tmp.x = pos->x;
    tmp.y = pos->y;
    tmp.z = pos->z;
    while (CLS_GetPointAttrXZ(tmpcls, &tmp) == L_FAIRWAY) {
        right += 1.0f;
        tmp.x += 1.0f;
        tmp.z += katamuki;
    }

    tmp.x = pos->x;
    tmp.y = pos->y;
    tmp.z = pos->z;
    while (CLS_GetPointAttrXZ(tmpcls, &tmp) == L_FAIRWAY) {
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

    if (pBall->drop_attr == L_FAIRWAY) {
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

    if (JikkyoPlayTbl[JK_BOUND] == 0) {
        return;
    }

    attr2 = pBall->stop_attr;
    attr = pBall->attr;

    if (pBall->shot_attr == L_GREEN || plyr->swing.club == CLUB_PUTTER) {
        return;
    }

    vagnum = gsnd_JGetIndexSpecialBound(pBall);
    if (vagnum != -1 && pBall->drop_attr != L_GREEN) {
        JikkyoPlayTbl[JK_BOUND] = 0;
    } else if (UTL_GetDistance(&pBall->p, &pBall->stop_p) < 3.0f) {
        JikkyoPlayTbl[JK_BOUND] = 0;

        if (prevDist_rest <= 60.0f) {
            GSND_JikkyoAproach(pBall, plyr);
        } else {
            switch (attr2) {
            case L_FAIRWAY:
                vagnum = gsnd_JGetIndexFareway2Fareway(pBall);
                break;
            case L_GREEN:
            case L_FLAG:
                vagnum = gsnd_JGetIndexGreen2Green(pBall);
                break;
            case L_BRIDGE:
            case L_ROCK:
                vagnum = j8_bound[2];
                break;
            case L_FAIRWAYEDGE:
                break;
            case L_ROUGH:
                if (attr == attr2) {
                    vagnum = j8_bound[1];
                } else {
                    vagnum = j8_bound[0];
                }
                break;
            case L_PONDS:
            case L_PONDB:
            case L_WATER:
                vagnum = j8_bound[3];
                break;
            case L_BUNKER:
                vagnum = j8_bound[4];
                break;
            case L_GREENEDGE:
                vagnum = j8_bound[5];
                break;
            case L_ROAD:
                vagnum = j8_bound[6];
                break;
            default:
                break;
            }
        }
    }

    if (vagnum != -1) {
        GSND_JikkyoRequest(vagnum);
        JikkyoPlayTbl[JK_BOUND] = 0;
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

    if (attr != L_GREEN && attr != L_FLAG) {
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

    if (plyr->swing.ball.shot_attr != L_GREEN) {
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
