// dat.c -- access to the tables of the other dat_*.c files: holes, computer players, the player's characters, tournaments and shot
// points
//
// All but the shot points are const, and the functions return plain pointers to them all the same.

#include "common.h"

/*
================
DAT_GetCorsInitData
================
*/
DatCors *DAT_GetCorsInitData(int course, int hole)
{
    return &dat_cors[course][hole];
}

/*
================
DAT_GetNpcInitData
================
*/
DatNpc *DAT_GetNpcInitData(int no)
{
    return &dat_npc[no];
}

/*
================
DAT_GetPlyrInitData
================
*/
DatPlyr *DAT_GetPlyrInitData(int no)
{
    return &dat_plyr[no];
}

/*
================
DAT_GetTourInitData
================
*/
DatTour *DAT_GetTourInitData(int month, int no)
{
    return &dat_tour[month][no];
}

/*
================
DAT_GetPar
================
*/
u_char DAT_GetPar(int course, int hole)
{
    return dat_cors[course][hole].par;
}

/*
================
DAT_GetWindPow
================
*/
int DAT_GetWindPow(int course, int hole)
{
    return dat_cors[course][hole].wind_pow;
}

/*
================
DAT_GetWindDir

In steps of 45 degrees, 0 to 7
================
*/
int DAT_GetWindDir(int course, int hole)
{
    return dat_cors[course][hole].wind_dir;
}

/*
================
DAT_GetPlyrName
================
*/
u_char *DAT_GetPlyrName(int no)
{
    return dat_plyr[no].strName;
}

/*
================
DAT_GetNpcName
================
*/
u_char *DAT_GetNpcName(int no)
{
    return dat_npc[no].strName;
}

/*
================
DAT_GetShotPntTbl

Returns the hole's list of points that the player can aim at. It ends with an entry of type -1
================
*/
DatSpnt *DAT_GetShotPntTbl(int course, int hole)
{
    return dat_shot_pnt_tbl[course][hole];
}
