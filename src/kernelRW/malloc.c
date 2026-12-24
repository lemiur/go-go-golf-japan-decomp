// malloc.c -- the C library's memory functions, on top of the game's own memory manager (mem/mem.c)
//
// The -1 for both types stands for the types that MEM_SetType and MEM_SetType2 set last.

#include "common.h"

/*
================
malloc

Stops the program when there is no memory left, after a list of what holds it: every block, then the total of each type
================
*/
void *malloc(size_t __size)
{
    void *__ptr;
    void *bt_p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int s;    // unused as well

    if (__size == 0) {
        printf("    malloc - size 0\n");
        for (;;) {
            ;
        }
    }
    __ptr = MEM_Alloc(-1, -1, __size);
    if (!__ptr) {
        printf("\n\n\n\n\n\n\n\n\n\n\n\n< < < < < < < < malloc error > > > > > > > > > > \n\n\n\n");
        MEM_DispInfo(-1, -1, 0, 1);
        printf("\n\n\n\n\n");
        for (i = 0; i < MAGSYS_MEMTYPE_NUM; i++) {
            MEM_DispInfo(i, -1, 0, 0);
        }
        printf("Mem Free = %x\n", MEM_GetFree());
        printf("Max Free = %x\n", MEM_GetMaxFree());
        printf("\n\n\n\n\n");
        for (;;) {
            ;
        }
    }
    return __ptr;
}

/*
================
free
================
*/
void free(void *__ptr)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    MEM_Free(__ptr);
}

/*
================
realloc

Stops the program when it fails, and also with a size of 0: MEM_ReAlloc returns NULL then
================
*/
void *realloc(void *__r, size_t __size)
{
    void *__ptr;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    __ptr = MEM_ReAlloc(__r, __size);
    if (!__ptr) {
        printf("\n\n\n\n\n\n\n\n\n\n\n\n< < < < < < < < realloc error > > > > > > > > > > \n\n\n\n");
        MEM_DispInfo(-1, -1, 0, 1);
        printf("\n\n\n\n\n");
        for (;;) {
            ;
        }
    }
    return __ptr;
}

/*
================
calloc

Unlike the others, this doesn't check whether there was memory left
================
*/
void *calloc(size_t __nmemb, size_t __size)
{
    void *__ptr;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    __ptr = MEM_Alloc(-1, -1, __nmemb * __size);
    memset(__ptr, 0, __nmemb * __size);

    return __ptr;
}
