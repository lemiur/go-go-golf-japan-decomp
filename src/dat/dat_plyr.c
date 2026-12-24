// dat_plyr.c -- the seven characters: name, tokui, level, 1 for each of the three courses that they play well, biggame, tokui_club
// (1 driver, 2 irons, 3 putter), and the talent for a straight ball, draw, fade, high and low ball
//
// guess: tokui is the kind of shot that the character is best at, 0 to 4 in the order of the talents: it fits all seven rows.
//
// Only DAT_GetPlyrInitData and DAT_GetPlyrName read this table, and nothing calls them. opening/ has one of its own,
// PlayerInitData0. It differs in the tokui of two characters: 3 and 4 are exchanged.

#include "common.h"

const DatPlyr dat_plyr[7] = {
    { "アラシ", 1, 20, 0, 0, 1, 1, 1, 10, 50, 15, 35, 10 },
    { "シンゴ", 4, 20, 0, 1, 0, 1, 2, 25, 15, 20, 25, 40 },
    { "レイコ", 0, 20, 1, 0, 0, 1, 3, 40, 15, 25, 20, 15 },
    { "リキヤ", 3, 21, 0, 1, 0, 1, 1, 25, 40, 25, 50, 10 },
    { "カンゾー", 2, 21, 0, 1, 0, 1, 2, 25, 5, 45, 20, 40 },
    { "リリィ", 0, 22, 0, 0, 1, 1, 3, 45, 20, 25, 20, 25 },
    { "ウォーレン", 2, 22, 1, 1, 1, 1, 2, 40, 10, 50, 50, 15 }
};
