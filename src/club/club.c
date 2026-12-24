// club.c -- the clubs' values
//
// The 14 clubs are 1W, 3W, 4W, 5W, 3I to 9I, PW, SW and the putter (13).

#include "common.h"

static float club_spin_pow_x[14] =
        { 1.0f, 0.95f, 0.9f, 0.9f, 0.85f, 0.8f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.0f, 0.0f, 0.0f };
static float club_straight_spin_pow_y[14] =
        { 0.25f, 0.26f, 0.28f, 0.3f, 0.35f, 0.4f, 0.45f, 0.45f, 0.45f, 0.45f, 0.6f, 0.65f, 0.7f, 0.0f };
static float club_back_spin_pow_y[14] =
        { 0.1f, 0.1f, 0.1f, 0.15f, 0.2f, 0.2f, 0.25f, 0.3f, 0.4f, 0.5f, 0.9f, 0.95f, 1.0f, 0.0f };
static float club_loft[14] =
        { 15.0f, 15.0f, 17.0f, 19.0f, 18.0f, 21.0f, 24.0f, 27.0f, 30.0f, 33.0f, 36.0f, 39.0f, 42.0f, 0.0f };    // degrees
static int club_up_power[14] = { 0, 0, 0, 0, 300, 300, 300, 300, 300, 300, 300, 400, 400, 0 };
static int club_hop_power[14] = { 650, 640, 630, 620, 300, 300, 300, 300, 300, 300, 300, 380, 380, 0 };
static int club_down_power[14] = { 30, 30, 30, 30, 300, 300, 300, 300, 300, 300, 300, 300, 300, 0 };

// one row for each shot_type: straight, draw, fade, high, low. The columns are the values of shot_situation, which isn't the club:
// game_GetClubFromShtSituation. 13 and 14 are played with an iron, 15 is the putter
static float club_speed_tbl[5][16] = {
    {
        60500.0f, 56600.0f, 53900.0f, 51700.0f, 49200.0f, 47200.0f, 45400.0f, 43800.0f, 42400.0f, 41600.0f,
        40900.0f, 32200.0f, 30300.0f, 26200.0f, 16300.0f, 20000.0f
    },
    {
        66400.0f, 62100.0f, 58800.0f, 55700.0f, 53800.0f, 51200.0f, 48000.0f, 45000.0f, 42200.0f, 39700.0f,
        38000.0f, 30700.0f, 28400.0f, 25500.0f, 15600.0f, 20000.0f
    },
    {
        65300.0f, 61200.0f, 57400.0f, 54600.0f, 52600.0f, 50800.0f, 50300.0f, 47200.0f, 44300.0f, 41700.0f,
        39500.0f, 32000.0f, 29400.0f, 26400.0f, 15700.0f, 20000.0f
    },
    {
        58800.0f, 55100.0f, 53100.0f, 50000.0f, 48200.0f, 46800.0f, 45300.0f, 43900.0f, 43700.0f, 43700.0f,
        32100.0f, 25900.0f, 24400.0f, 29200.0f, 17100.0f, 20000.0f
    },
    {
        62600.0f, 58900.0f, 55800.0f, 53400.0f, 51100.0f, 48500.0f, 45500.0f, 42800.0f, 40400.0f, 38300.0f,
        36200.0f, 29700.0f, 27500.0f, 27000.0f, 17100.0f, 20000.0f
    }
};

// one row for each player character: the clubs that he or she is good at
static float club_bonus[7][14] = {
    { 5.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 5.0f, 5.0f, 5.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 10.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 0.0f, 0.0f, 0.0f }
};

/*
================
CLUB_GetSpeed

The speed of a shot with full power
================
*/
float CLUB_GetSpeed(int shot_type, int shot_situation)
{
    return club_speed_tbl[shot_type][shot_situation] / 1000.0f;
}

/*
================
CLUB_GetBonus
================
*/
float CLUB_GetBonus(int player_type, int club)
{
    return club_bonus[player_type][club];
}

/*
================
CLUB_GetLoft
================
*/
float CLUB_GetLoft(int club)
{
    return club_loft[club];
}

/*
================
CLUB_GetUpPower

Nothing calls this, nor the next two
================
*/
int CLUB_GetUpPower(int club)
{
    return club_up_power[club];
}

/*
================
CLUB_GetHopPower
================
*/
int CLUB_GetHopPower(int club)
{
    return club_hop_power[club];
}

/*
================
CLUB_GetDownPower
================
*/
int CLUB_GetDownPower(int club)
{
    return club_down_power[club];
}

/*
================
CLUB_GetSideSpinPower

For draw and fade
================
*/
float CLUB_GetSideSpinPower(int club)
{
    return club_spin_pow_x[club];
}

/*
================
CLUB_GetStraightSpinPower

For straight and low shots
================
*/
float CLUB_GetStraightSpinPower(int club)
{
    return club_straight_spin_pow_y[club];
}

/*
================
CLUB_GetBackSpinPower

For high shots
================
*/
float CLUB_GetBackSpinPower(int club)
{
    return club_back_spin_pow_y[club];
}

/*
================
CLUB_GetClubSetType

Which of the three sets of club models a player character uses
================
*/
int CLUB_GetClubSetType(int plyr_idx)
{
    static int club_set_tbl[7] = { 2, 2, 1, 2, 2, 1, 2 };

    return club_set_tbl[plyr_idx];
}
