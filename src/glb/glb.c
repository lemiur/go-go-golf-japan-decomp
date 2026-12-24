// glb.c -- the globals that belong to no module

#include "common.h"

GlbCommon *GLB_common;     // the data that the opening program and the game share
RpWorld *GLB_world;        // the world that is drawn: the course, once it is loaded
unsigned int GLB_v_cnt;    // counts the vertical blanks
