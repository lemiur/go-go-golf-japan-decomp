// game.h -- what all releases of this game have in common, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Which release it is, its name and its executable, stands in config/game.json; a release under games/ has a file of its own.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_OLDER "the Japanese release"    // what the comments at the places of config/older-tests.csv call it

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence. Compiler 2.96
// rounds an array of such a type up to it: MagVec[9] is 108 bytes and takes 112. 2.9 doesn't.
static __attribute__((unused)) int game_alignment(const char *type)
{
    return type && (!strcmp(type, "MagVec") || !strcmp(type, "MagMtx")) ? 16 : 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL. opening/ was a program of its own, and
// include/opening.h has its versions of the types. tools/extract.py (PROGRAM) makes it: change both.
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    return !strncmp(file, "opening/", 8) && (!strcmp(type, "Option_Data") || !strcmp(type, "PlayerData")) ? "opening.h" : NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL. The debug
// info only records the definition. tools/extract.py (PROGRAM) has the evidence; change both.
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    return !strcmp(variable, "common") && !strncmp(file, "opening/", 8) ? "CommonData" : NULL;
}

// The type that a `void *` of the game points to in this file, or NULL. In game_cam.c every Calg.ptr[0] is the GameInfo that game_DrwInit
// stores there (game_drw.c: game->calg.ptr[0] = game).
static __attribute__((unused)) const char *game_pointee(const char *file, const char *expression)
{
    size_t n = strlen(expression);
    return !strcmp(file, "game/game_cam.c") && n > 8 && !strcmp(expression + n - 8, "->ptr[0]") ? "GameInfo" : NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {"(&((GameInfo *) calg->ptr[0])->cur_plyr->ball)->", "CAM_BALL(calg)->"},
    {"&((GameInfo *) calg->ptr[0])->cur_plyr->ball.", "&CAM_BALL(calg)->"},
    {"&((GameInfo *) calg->ptr[0])->cur_plyr->ball", "CAM_BALL(calg)"},
    {"((GameInfo *) calg->ptr[0])->cur_plyr", "CAM_PLYR(calg)"},
    {"((GameInfo *) calg->ptr[0])", "CAM_GAME(calg)"},
    {NULL, NULL}
};

// Where a source file of the debug records stands under src/, or NULL when it isn't the studio's own. It compiled in two folders:
// golfRW (the game; "../opening/" is a folder next to it, and in the Japanese release one of its own) keeps its names, and kernelRW gets a folder of that name here, because
// its files have none. libpng 1.2.0 and zlib stand in kernelRW too: they are public source and not part of this project.
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    static const char *const public_source[] = {"png", "inf", "adler32", "crc32", "zutil"};
    if (strstr(folder, "/golf/master/golfRW/")) {
        return strncmp(src, "../", 3) ? src : src + 3;
    }
    const char *into = strstr(folder, "/golf/master/opening/") ? "opening/" : "kernelRW/";
    if (src[0] == '/' || (*into == 'k' && !strstr(folder, "/golf/master/kernelRW/"))) {
        return NULL;
    }
    for (size_t i = 0; i < sizeof public_source / sizeof *public_source; i++) {
        if (!strncmp(src, public_source[i], strlen(public_source[i]))) {
            return NULL;
        }
    }
    size_t n = strlen(into) + strlen(src) + 1;
    char *p = malloc(n);
    if (p) {
        snprintf(p, n, "%s%s", into, src);
    }
    return p;
}

// The same, but a file that isn't the studio's keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
