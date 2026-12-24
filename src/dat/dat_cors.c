// dat_cors.c -- the 18 holes of the three courses: length in yards, par, and the wind
//
// wind_dir is one of eight directions, wind_pow the strength. game_WindMake adds a random part to both.
// BUG: the lengths of the third course don't belong to its holes: they don't fit the pars, and the shot points in dat_spnt.c
// agree with the pars. Nothing in the game reads the length

#include "common.h"

const DatCors dat_cors[][18] = {
    {
        { 339, 4, 0, 2 },
        { 406, 4, 1, 3 },
        { 157, 3, 6, 3 },
        { 447, 5, 2, 4 },
        { 348, 4, 6, 3 },
        { 431, 4, 6, 4 },
        { 222, 3, 2, 2 },
        { 514, 5, 1, 3 },
        { 502, 5, 4, 0 },
        { 355, 4, 2, 3 },
        { 191, 3, 7, 5 },
        { 446, 4, 3, 0 },
        { 344, 4, 0, 1 },
        { 375, 4, 5, 4 },
        { 610, 5, 4, 0 },
        { 214, 3, 3, 1 },
        { 531, 5, 0, 0 },
        { 470, 5, 4, 3 }
    },
    {
        { 421, 4, 0, 3 },
        { 400, 4, 5, 0 },
        { 352, 4, 1, 3 },
        { 341, 4, 2, 4 },
        { 397, 4, 6, 2 },
        { 548, 5, 4, 1 },
        { 300, 3, 1, 3 },
        { 355, 4, 3, 1 },
        { 359, 4, 4, 6 },
        { 420, 4, 7, 1 },
        { 194, 3, 1, 0 },
        { 156, 3, 2, 8 },
        { 539, 5, 6, 1 },
        { 410, 4, 2, 2 },
        { 334, 4, 3, 0 },
        { 225, 3, 4, 1 },
        { 572, 5, 3, 8 },
        { 518, 5, 0, 5 }
    },
    {
        { 334, 4, 7, 2 },
        { 514, 3, 6, 1 },
        { 159, 4, 3, 0 },
        { 432, 5, 1, 3 },
        { 502, 4, 1, 1 },
        { 464, 3, 5, 3 },
        { 205, 5, 3, 1 },
        { 568, 4, 0, 5 },
        { 404, 5, 5, 5 },
        { 408, 4, 6, 3 },
        { 225, 4, 3, 0 },
        { 475, 4, 7, 1 },
        { 411, 5, 5, 1 },
        { 388, 4, 6, 1 },
        { 464, 3, 1, 3 },
        { 226, 4, 2, 1 },
        { 514, 4, 7, 1 },
        { 379, 4, 3, 0 }
    }
};
