// rnd.c -- random numbers

#include "common.h"

static unsigned long rnd_seed[3];

/*
================
RND_Init

Starts one of the three generators and throws its first 100 numbers away
================
*/
void RND_Init(int type, unsigned long seed)
{
    int i;

    rnd_seed[type] = seed;
    for (i = 0; i < 100; i++) {
        RND_Generate(type);
    }
}

/*
================
RND_Generate

Returns 31 random bits: a linear congruential generator on 64 bits, whose halves change places after each step
================
*/
int RND_Generate(int type)
{
    unsigned long hi;
    unsigned long lo;

    hi = rnd_seed[type] * 23 + 0x12345678;
    lo = (hi >> 32) & 0xFFFFFFFF;
    hi = (hi << 32) & 0xFFFFFFFF00000000;
    rnd_seed[type] = hi | lo;

    return rnd_seed[type] & 0x7FFFFFFF;
}
