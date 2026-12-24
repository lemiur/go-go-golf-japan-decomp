// game_dbg.c -- tests of the game's author. Nothing calls these functions

#include "common.h"

/*
================
game_Debug

Does nothing in the release
================
*/
void game_Debug(GameInfo *game)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagMtx mtx;    // unused as well
}

/*
================
game_DbgNextCourse

Goes to the hole that next_course and next_hole ask for (-1: none), or else to the hole after this one
================
*/
void game_DbgNextCourse(GameInfo *game)
{
    if (game->next_course != -1) {
        game->course = game->next_course;
        game->hole = game->next_hole;
        game->next_hole = game->next_course = -1;
    } else {
        game->hole++;
    }
}

/*
================
game_DrwDatShotPnt

Does nothing in the release
================
*/
void game_DrwDatShotPnt(GameInfo *game)
{
}

/*
================
game_DrwDbgCameraSelect

Prints the four values of cameraSel, and which of them is selected
================
*/
void game_DrwDbgCameraSelect(int *cameraSel, int nowSel)
{
    // the kinds of ground from ATTR_OB to ATTR_ROCK. 24 is ATTR_ETCHARD, not a sky
    static char *strRieName[25] = {
        "L_OB", "L_FAIRWAY", "L_FAIRWAYEDGE", "L_ROUGH", "L_PONDS", "L_PONDB", "L_BUNKER",
        "L_GREEN", "L_GREENEDGE", "L_TEE", "L_FLAG", "L_TREE", "L_ROAD", "L_WOOD", "L_WOOD3D",
        "L_PIN", "L_DIPOT", "L_CUP", "L_WATER", "L_FOREST", "L_SEA", "L_BRIDGE", "L_FALL",
        "L_ROCK", "L_SKY"
    };
    static char *strClubName[14] = {
        "CLUB_WOOD_1", "CLUB_WOOD_3", "CLUB_WOOD_4", "CLUB_WOOD_5",
        "CLUB_IRON_3", "CLUB_IRON_4", "CLUB_IRON_5", "CLUB_IRON_6", "CLUB_IRON_7", "CLUB_IRON_8", "CLUB_IRON_9",
        "CLUB_PICTHING_W", "CLUB_SAND_W", "CLUB_PUTTER"
    };
    static char *strBallTypeName[3] = { "FADE_BALL", "STRAIGHT", "DRAW_BALL" };    // for -1, 0 and 1
    static char *strNowSelName[4] = { "impactRie", "flyClub", "flyBallType", "flyLandRie" };

    printf("impRie:%s,FlyClub:%s,FlyBall:%s,landRie:%s**nowSel:%s\n",
            strRieName[cameraSel[0]], strClubName[cameraSel[1]], strBallTypeName[cameraSel[2] + 1], strRieName[cameraSel[3]],
            strNowSelName[nowSel]);
}
