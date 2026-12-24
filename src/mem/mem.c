// mem.c -- the memory of the game: allocates blocks from the 28.5 MB that start at 0x360000
//
// There are two layers. Below, the mem_Dyn functions keep two lists in the order of the addresses: MEM_use_top has the blocks in
// use, MEM_empty_top the free ones. A MemStatLink of mem_stat describes a block; one with size 0 isn't used. Above, MEM_info has
// an entry with two types for each block that MEM_Alloc gave out. Its adr is the block's MemStatLink, not its address, as long as
// its size is 0, and that is always so: the code for blocks of another kind never runs. Sizes are multiples of 16.
//
// The types say what a block is for and allow MEM_FreeAll to free blocks by type. MEM_DispInfo has their names.
//
// In block mode, between MEM_BlockModeStart and MEM_BlockModeEnd, requests of less than 4 KB are cut from one large block and get
// no entry. Only the last of these can change its size or be freed.

#include "common.h"

static int mem_FindMemInfo(void *adr);
static void mem_DynInit(void);
static MemStatLink *mem_DynAlloc(int size);
static MemStatLink *mem_DynReAlloc(MemStatLink *u, int size);
static MemStatLink *mem_DynSizeReduce(MemStatLink *u, int size);
static int mem_DynFree(MemStatLink *u);
static void mem_DynUnLink(MemStatLink *p, MemStatLink **top);
static void mem_DynLink(MemStatLink *p, MemStatLink **top);

MemMng MEM_info[5000];
MemStatLink *MEM_use_top;
MemStatLink *MEM_empty_top;
int MEM_mng_max;
int MEM_cur_idx;
static int mem_type;
static int mem_type2;
static void *mem_cb_adr;
static MemCbFunc *mem_cb_func;
static MemCbFunc *mem_bor_cb_func;
MemStatLink mem_stat[5000];
static char *mem_blk;
static int mem_blk_ofst;
static int mem_blk_pre_ofst;
static int mem_blk_size;

/*
================
MEM_Init
================
*/
void MEM_Init(void)
{
    int i;

    for (i = 0; i < 5000; i++) {
        MEM_info[i].type = MEM_info[i].type2 = -1;
        MEM_info[i].adr = NULL;
        MEM_info[i].size = 0;
    }
    mem_DynInit();
    mem_type = mem_type2 = 0;
    mem_cb_func = MEM_CbFunc;
    mem_cb_adr = NULL;
    mem_bor_cb_func = MEM_BORCbFunc;
    mem_blk = NULL;
    MEM_mng_max = 0;
    MEM_cur_idx = 0;
}

/*
================
MEM_Alloc

With a negative type or type2 the block gets the type set by MEM_SetType or MEM_SetType2. Returns NULL when there is no memory
left, and in block mode also when the large block is full
================
*/
void *MEM_Alloc(int type, int type2, int size)
{
    void *adr;
    int i;

    if (size == 0) {
        return NULL;
    }
    if (mem_blk && size < 4096) {
        i = 0;
        if (size >= 16) {
            i = 15;
        } else if (size >= 4) {
            i = 3;
        }
        mem_blk_ofst = (mem_blk_ofst + i) & ~i;
        if (mem_blk_ofst + size > mem_blk_size) {
            return NULL;
        }
        mem_blk_pre_ofst = mem_blk_ofst;
        mem_blk_ofst += size;
        adr = mem_blk + mem_blk_pre_ofst;
        return adr;
    }
    if (type < 0) {
        type = mem_type;
    }
    if (type2 < 0) {
        type2 = mem_type2;
    }
    adr = NULL;
    for (i = 0; i <= MEM_mng_max; i++) {
        if (!MEM_info[i].adr) {
            break;
        }
    }
    if (i == MEM_mng_max) {
        MEM_mng_max++;
    }
    if (i < MEM_mng_max) {
        size = (size + 15) & ~15;
        MEM_info[i].type = type;
        MEM_info[i].type2 = type2;
        MEM_info[i].size = size;
        MEM_cur_idx = i;
        if (0) {
            // nothing under this test in the release
        }

        MEM_info[i].adr = mem_DynAlloc(size);
        MEM_info[i].size = 0;
        if (!MEM_info[i].adr) {
            MEM_info[i].type = MEM_info[i].type2 = -1;
        } else {
            adr = ((MemStatLink *) MEM_info[i].adr)->adr;
        }

        if (adr == mem_cb_adr && mem_cb_func) {
            mem_cb_func(&MEM_info[i]);
        }
    }

    return adr;
}

/*
================
MEM_ReAlloc

Changes the size of a block and returns its new address, or NULL. With a size of 0 it returns NULL and leaves the block as it is.
In block mode, size bytes are copied even if the block was smaller. BUG: with adr NULL, a new block gets size bytes from address 0
================
*/
void *MEM_ReAlloc(void *adr, int size)
{
    int i;
    int dyn;
    int old_size;
    MemStatLink *nsp;
    void *np;

    if (size == 0) {
        return NULL;
    }
    i = mem_FindMemInfo(adr);
    if (i < 0) {
        if (mem_blk) {
            if (adr == mem_blk + mem_blk_pre_ofst) {
                if (mem_blk_pre_ofst + size > mem_blk_size) {
                    return NULL;
                }
                mem_blk_ofst = mem_blk_pre_ofst + size;
                return adr;
            } else {
                i = 0;
                if (size >= 16) {
                    i = 15;
                } else if (size >= 4) {
                    i = 3;
                }
                mem_blk_ofst = (mem_blk_ofst + i) & ~i;
                if (mem_blk_ofst + size > mem_blk_size) {
                    return NULL;
                }
                mem_blk_pre_ofst = mem_blk_ofst;
                mem_blk_ofst += size;
                memmove(mem_blk + mem_blk_pre_ofst, adr, size);
                return mem_blk + mem_blk_pre_ofst;
            }
        } else {
            np = MEM_Alloc(-1, -1, size);
            if (np) {
                memmove(np, adr, size);
                return np;
            }
        }
    } else {
        old_size = MEM_info[i].size;
        if (old_size == 0) {
            old_size = ((MemStatLink *) MEM_info[i].adr)->size;
            dyn = 1;
        } else {
            dyn = 0;
        }

        size = (size + 15) & ~15;
        if (old_size == size) {
            if (dyn) {
                return ((MemStatLink *) MEM_info[i].adr)->adr;
            } else {
                return MEM_info[i].adr;
            }
        }
        if (old_size > size) {
            if (dyn) {
                mem_DynSizeReduce(MEM_info[i].adr, size);
            } else {
                MEM_info[i].size = size;
            }

            return ((MemStatLink *) MEM_info[i].adr)->adr;
        }
        if (dyn) {
            if (!mem_DynReAlloc(MEM_info[i].adr, size)) {
                nsp = mem_DynAlloc(size);
                if (nsp) {
                    np = nsp->adr;
                    if (np != adr) {
                        memmove(np, adr, MIN(size, old_size));
                    }
                } else {
                    return NULL;
                }
                mem_DynFree(MEM_info[i].adr);
                MEM_info[i].adr = nsp;
            } else {
                np = ((MemStatLink *) MEM_info[i].adr)->adr;
            }
        } else {
            MEM_info[i].size = size;
            np = MEM_info[i].adr;
        }
        if (np == mem_cb_adr && mem_cb_func) {
            mem_cb_func(&MEM_info[i]);
        }

        return np;
    }
    printf("Realloc failed --- adr = %x, size = %x\n", adr, size);

    return NULL;
}

/*
================
MEM_Free

Always returns 0
================
*/
int MEM_Free(void *adr)
{
    int i;
    char *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (!adr) {
        return 0;
    }
    if (mem_blk) {
        if (adr == mem_blk + mem_blk_pre_ofst) {
            mem_blk_ofst = mem_blk_pre_ofst;

            return 0;
        }
    }
    i = mem_FindMemInfo(adr);
    if (i >= 0) {
        if (adr == mem_cb_adr && mem_cb_func) {
            mem_cb_func(&MEM_info[i]);
        }

        if (MEM_info[i].size == 0) {
            mem_DynFree(MEM_info[i].adr);
        }
        MEM_info[i].type = MEM_info[i].type2 = -1;
        MEM_info[i].adr = NULL;
        MEM_info[i].size = 0;
        if (i + 1 == MEM_mng_max) {
            MEM_mng_max--;
        }

        return 0;
    }

    return 0;
}

/*
================
MEM_Term

Was to free all blocks. BUG: passes the address of the MemStatLink instead of the block's, so MEM_Free doesn't find it. Nothing
calls it
================
*/
void MEM_Term(void)
{
    int i;

    for (i = 0; i < MEM_mng_max; i++) {
        if (MEM_info[i].adr) {
            MEM_Free(MEM_info[i].adr);
        }
    }
}

/*
================
mem_FindMemInfo

Returns the number of the entry for the block at adr, or -1. Starts at the entry that was allocated last
================
*/
static int mem_FindMemInfo(void *adr)
{
    int i;

    for (i = MEM_cur_idx; i >= 0; i--) {
        if (MEM_info[i].adr) {
            if (MEM_info[i].size == 0) {
                if (adr == ((MemStatLink *) MEM_info[i].adr)->adr) {
                    break;
                }
            } else if (adr == MEM_info[i].adr) {
                break;
            }
        }
    }
    if (i < 0) {
        for (i = MEM_cur_idx + 1; i < MEM_mng_max; i++) {
            if (MEM_info[i].adr) {
                if (MEM_info[i].size == 0) {
                    if (adr == ((MemStatLink *) MEM_info[i].adr)->adr) {
                        break;
                    }
                } else if (adr == MEM_info[i].adr) {
                    break;
                }
            }
        }
    }
    if (i < MEM_mng_max) {
        return i;
    }
    return -1;
}

/*
================
mem_DynInit
================
*/
static void mem_DynInit(void)
{
    int i;

    for (i = 0; i < 5000; i++) {
        mem_stat[i].size = 0;
    }
    MEM_use_top = NULL;
    MEM_empty_top = mem_stat;
    MEM_empty_top->adr = (void *) 0x360000;
    MEM_empty_top->size = 0x1C80000;
    MEM_empty_top->next = NULL;
}

/*
================
mem_DynAlloc

Cuts a block from the start of a free one and returns it, or NULL. Takes the first free block that is large enough, or a later
one that is smaller than that and less than a quarter larger than needed. Searches 1000 free blocks at most, and only one half
of the memory if there is a block in it. For blocks of 512 KB and more the search begins at the end of the memory
================
*/
static MemStatLink *mem_DynAlloc(int size)
{
    MemStatLink *e;
    MemStatLink *best_e;
    int i;
    char *adr;

    if (!MEM_empty_top) {
        return NULL;
    }
    size = (size + 15) & ~15;

    if (size < 512 * 1024) {
        e = MEM_empty_top;
        best_e = NULL;
        for (i = 0; i < 1000; i++) {
            if (!e) {
                break;
            }
            if (best_e && (int) e->adr > 0x360000 + 0x1C80000 / 2) {
                break;
            }
            if (e->size >= size) {
                if (e->size == size) {
                    best_e = e;
                    break;
                } else if (!best_e) {
                    best_e = e;
                } else if (e->size < best_e->size && e->size < size * 5 / 4) {
                    best_e = e;
                }
            }
            e = e->next;
        }
    } else {
        e = MEM_empty_top;
        while (e->next) {
            e = e->next;
        }
        best_e = NULL;
        for (i = 0; i < 1000; i++) {
            if (!e) {
                break;
            }
            if (best_e && (int) e->adr < 0x360000 + 0x1C80000 / 2) {
                break;
            }
            if (e->size >= size) {
                if (e->size == size) {
                    best_e = e;
                    break;
                } else if (!best_e) {
                    best_e = e;
                } else if (e->size < best_e->size && e->size < size * 5 / 4) {
                    best_e = e;
                }
            }
            e = e->prev;
        }
    }

    if (!best_e) {
        return NULL;
    }
    e = best_e;
    adr = e->adr;

    for (i = 0; i < 5000; i++) {
        if (mem_stat[i].size == 0) {
            break;
        }
    }
    if (i >= 5000) {
        return NULL;
    }

    e->size -= size;

    if (e->size == 0) {
        mem_DynUnLink(e, &MEM_empty_top);
    } else {
        e->adr = (void *) ((int) e->adr + size);
    }

    mem_stat[i].adr = adr;
    mem_stat[i].size = size;
    mem_DynLink(&mem_stat[i], &MEM_use_top);

    return &mem_stat[i];
}

/*
================
mem_DynReAlloc

Changes the size of a block where it is, with the free block that follows it. Returns NULL if that can't be done
================
*/
static MemStatLink *mem_DynReAlloc(MemStatLink *u, int size)
{
    MemStatLink *e;
    int just;
    void *new_p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int d;

    if (!u) {
        return NULL;
    }
    e = MEM_empty_top;
    just = 0;
    while (e) {
        if (e->adr > u->adr) {
            break;
        }
        e = e->next;
    }
    // BUG: e is NULL when no free block follows
    if ((int) e->adr == (int) u->adr + u->size) {
        just = 1;
    }
    if (u->size > size) {
        if (just) {
            e->adr = (void *) ((int) e->adr - (u->size - size));
            e->size += u->size - size;
        } else {
            mem_DynSizeReduce(u, size);
        }
    } else {
        d = size - u->size;
        if (just && d <= e->size) {
            e->adr = (void *) ((int) e->adr + d);
            e->size -= d;
            u->size = size;
            if (e->size == 0) {
                mem_DynUnLink(e, &MEM_empty_top);
            }
        } else {
            return NULL;
        }
    }
    return u;
}

/*
================
mem_DynSizeReduce

Makes a block smaller. The rest becomes a free block of its own, even in front of another one. Returns NULL if there is nothing
to do or no MemStatLink left
================
*/
static MemStatLink *mem_DynSizeReduce(MemStatLink *u, int size)
{
    MemStatLink *e;
    int d;
    int i;

    if (!u) {
        return NULL;
    }
    d = u->size - size;
    if (d <= 0) {
        return NULL;
    }
    e = MEM_empty_top;
    while (e) {
        if ((int) e->adr >= (int) u->adr + u->size) {
            break;
        }
        e = e->next;
    }

    for (i = 0; i < 5000; i++) {
        if (mem_stat[i].size == 0) {
            break;
        }
    }
    if (i >= 5000) {
        return NULL;
    }
    u->size -= d;
    mem_stat[i].prev = e->prev;    // BUG: e is NULL when no free block follows
    mem_stat[i].next = e;
    if (!e->prev) {
        MEM_empty_top = &mem_stat[i];
    } else {
        e->prev->next = &mem_stat[i];
    }
    e->prev = &mem_stat[i];
    mem_stat[i].size = d;
    mem_stat[i].adr = (void *) ((int) u->adr + u->size);

    return u;
}

/*
================
mem_DynFree

Frees a block and joins it with the free blocks before and after it. Returns 0, or -1 without a block
================
*/
static int mem_DynFree(MemStatLink *u)
{
    MemStatLink *prev;
    int flag;

    if (!u) {
        return -1;
    }
    mem_DynUnLink(u, &MEM_use_top);
    mem_DynLink(u, &MEM_empty_top);
    flag = 0;

    if (u->prev) {
        if ((int) u->prev->adr + u->prev->size == (int) u->adr) {
            u->prev->size += u->size;
            flag = 1;
        }
    }

    if (u->next) {
        if ((int) u->adr + u->size == (int) u->next->adr) {
            if (!flag) {
                u->next->size += u->size;
                u->next->adr = u->adr;
                flag = 1;
            } else {
                prev = u->prev;
                u->size = 0;
                mem_DynUnLink(u, &MEM_empty_top);
                prev->size += prev->next->size;
                prev->next->size = 0;
                mem_DynUnLink(prev->next, &MEM_empty_top);
                return 0;
            }
        }
    }
    if (flag) {
        u->size = 0;
        mem_DynUnLink(u, &MEM_empty_top);
    }
    return 0;
}

/*
================
mem_DynUnLink

Takes a block out of a list
================
*/
static void mem_DynUnLink(MemStatLink *p, MemStatLink **top)
{
    MemStatLink *prev;
    MemStatLink *next;

    prev = p->prev;
    next = p->next;
    if (!prev) {
        *top = next;
        if (next) {
            next->prev = NULL;
        }
    } else {
        prev->next = next;
        if (next) {
            next->prev = prev;
        }
    }
    p->prev = p->next = NULL;
}

/*
================
mem_DynLink

Puts a block into a list
================
*/
static void mem_DynLink(MemStatLink *p, MemStatLink **top)
{
    MemStatLink *prev;
    MemStatLink *next;
    int pos;

    pos = 1;
    if (!*top) {
        pos = 0;
    } else if ((*top)->adr > p->adr) {
        pos = 0;
    }
    if (pos == 0) {
        if (*top) {
            (*top)->prev = p;
        }
        p->prev = NULL;
        p->next = *top;
        *top = p;
    } else {
        prev = *top;
        if (prev->next) {
            while (prev->next->adr < p->adr) {
                prev = prev->next;
                if (!prev->next) {
                    break;
                }
            }
        }
        if (!prev->next) {
            prev->next = p;
            p->prev = prev;
            p->next = NULL;
        } else {
            next = prev->next;
            p->next = next;
            p->prev = prev;
            prev->next = p;
            next->prev = p;
        }
    }
}

/*
================
MEM_GetMemMngAdr
================
*/
MemMng *MEM_GetMemMngAdr(int idx)
{
    return &MEM_info[idx];
}

/*
================
MEM_IdxGetFree

Returns the size of free block number idx, or 0 if there aren't so many
================
*/
int MEM_IdxGetFree(int idx)
{
    int i;
    MemStatLink *p;

    p = MEM_empty_top;
    for (i = 0; i < idx; i++) {
        if (!p) {
            return 0;
        } else {
            p = p->next;
        }
    }
    if (!p) {
        return 0;
    } else {
        return p->size;
    }
}

/*
================
MEM_GetFree

Returns the size of all free blocks together
================
*/
int MEM_GetFree(void)
{
    int size;
    MemStatLink *p;

    p = MEM_empty_top;
    size = 0;
    while (p) {
        size += p->size;
        p = p->next;
    }
    return size;
}

/*
================
MEM_GetMaxFree

Returns the size of the largest free block
================
*/
int MEM_GetMaxFree(void)
{
    int maxsize;
    MemStatLink *p;

    p = MEM_empty_top;
    maxsize = 0;
    while (p) {
        if (maxsize < p->size) {
            maxsize = p->size;
        }
        p = p->next;
    }
    return maxsize;
}

/*
================
MEM_SetType

Sets the type for the blocks to come and returns the one before
================
*/
int MEM_SetType(int type)
{
    int old_type;

    old_type = mem_type;
    mem_type = type;

    return old_type;
}

/*
================
MEM_SetType2

The same for the second type
================
*/
int MEM_SetType2(int type)
{
    int old_type;

    old_type = mem_type2;
    mem_type2 = type;

    return old_type;
}

/*
================
MEM_FreeAll

Frees the blocks with these types and returns their number. A negative type stands for all of them. Also ends the block mode
================
*/
int MEM_FreeAll(int type, int type2)
{
    int i;
    int n;
    int max;

    n = 0;
    max = 0;
    for (i = 0; i < MEM_mng_max; i++) {
        if (MEM_info[i].adr) {
            if ((type < 0 || MEM_info[i].type == type) && (type2 < 0 || MEM_info[i].type2 == type2)) {
                if (MEM_info[i].size == 0) {
                    MEM_Free(((MemStatLink *) MEM_info[i].adr)->adr);
                } else {
                    MEM_Free(MEM_info[i].adr);
                }
                n++;
            } else {
                max = i;
            }
        }
    }

    MEM_mng_max = max + 1;
    mem_blk = NULL;
    return n;
}

/*
================
MEM_CbFunc

The callback until MEM_SetCbFunc sets another
================
*/
void MEM_CbFunc(MemMng *MEM_info)
{
    printf("/ / / / malloc cb : (%x) / / / /\n", MEM_info);
}

/*
================
MEM_SetCbFunc

Sets the function that is called when a block is allocated, moved or freed at the address given to MEM_SetCbPtr
================
*/
void MEM_SetCbFunc(MemCbFunc *func)
{
    mem_cb_func = func;
}

/*
================
MEM_SetCbPtr
================
*/
void MEM_SetCbPtr(void *ptr)
{
    mem_cb_adr = ptr;
}

/*
================
MEM_BORCbFunc

MEM_Init puts it into mem_bor_cb_func, but nothing calls it from there: there is no check for overruns
================
*/
void MEM_BORCbFunc(MemMng *MEM_info)
{
    printf("/ / / / buffer over run : (%x) / / / /\n", MEM_info);
}

/*
================
MEM_SetBORCbFunc
================
*/
void MEM_SetBORCbFunc(MemCbFunc *func)
{
    mem_bor_cb_func = func;
}

/*
================
MEM_BlockModeStart

Returns the large block, or NULL if the block mode was on already or there is no memory left
================
*/
void *MEM_BlockModeStart(int type, int type2, int size)
{
    if (mem_blk) {
        return NULL;
    }
    mem_blk = MEM_Alloc(type, type2, size);
    mem_blk_ofst = 15;
    mem_blk_pre_ofst = 15;
    mem_blk_size = size;
    printf("<<< start : blk = %x >>>\n", mem_blk);
    return mem_blk;
}

/*
================
MEM_BlockModeEnd

Makes the large block as small as possible and keeps it. Returns -1 if the block mode wasn't on, else 0
================
*/
int MEM_BlockModeEnd(void)
{
    if (!mem_blk) {
        return -1;
    }
    printf("<<< end   : blk = %x >>>\n", mem_blk + mem_blk_ofst);
    MEM_ReAlloc(mem_blk, mem_blk_ofst);
    mem_blk = NULL;
    return 0;
}

/*
================
MEM_DispInfo

Prints the size of the blocks with these types (negative: any), with detail also a line for each block. The empty loops give
the prints time to get through
================
*/
void MEM_DispInfo(int type, int type2, int size, int detail)
{
    int i;
    int s;
    int sum;
    unsigned long j;
    char *str1;
    char *str2;
    static char *mem_type_str[91] = {
        "NONE", "CD", "TEX", "RW", "PATH", "STX", "SPR_MDUL", "REPLAY", "ANM", "TRANS_MAN", "TRANS_CLUB",
        "LAY_DATA", "LGT", "TRC", "TEX_BSP", "TEX_CLUMP", "DMY_FILE_LIST", "CORS_CLS", "CORS_DATA", "CORS_TREE",
        "ATTACH_CHARA", "CHARA_TEX_CHANGE", "ANM_LIST", "ATTACH_CLUB", "CHARA_INIT", "CORS_PAK", "TREE_ANIM",
        "RW_INIT", "FIRST_WORLD", "CLOUD_DISP", "ATTR_DISP", "RVX", "CAM", "DBG_FONT", "CD_HEAP", "BALL", "CUBE",
        "WORLD_RENDER", "DRW_BALL", "DRW_PLAYER", "DRW_IMAGE", "DRW_SPNT", "VULD", "TREE_DISP", "CHARA_BLOCK",
        "CLUB_BLOCK", "CORS_BLOCK", "STX_HEAD", "STX_COMP", "STX_COMP2", "STX_EXT", "STX_ETC", "STX_IMAGE1",
        "STX_PIXEL", "STX_PAL", "STX_RASTER", "STX_RASTER_SET", "STX_IMAGE2", "STX_IMAGE3", "MRGFILE", "SET_STX",
        "ADD_STX", "LENZ_FLARE", "TREE_CLONE", "STX_FILE", "???", "???", "???", "???", "???", "???", "???", "???",
        "???", "???", "???", "???", "???", "???", "???", "???", "???", "???", "???", "???", "???", "???", "???",
        "???", "???", "???"
    };

    sum = 0;
    for (i = 0; i < MEM_mng_max; i++) {
        if (MEM_info[i].adr) {
            s = MEM_info[i].size;
            if (s == 0) {
                s = ((MemStatLink *) MEM_info[i].adr)->size;
            }
            // BUG: the size of the entry is always 0, and s is meant. No harm: every call passes size 0
            if ((type < 0 || MEM_info[i].type == type) && (type2 < 0 || MEM_info[i].type2 == type2)
                    && MEM_info[i].size >= size) {
                sum += s;
                if (detail) {
                    printf("%4d: adr(%8x) size(%8x) type(%3d) type2(%3d)\n", i, MEM_info[i].adr, s, MEM_info[i].type,
                            MEM_info[i].type2);
                    for (j = 0; j < 100000; j++) {
                    }
                }
            }
        }
    }
    if (type < 0) {
        str1 = "";
    } else {
        str1 = mem_type_str[type];
    }
    if (type2 < 0) {
        str2 = "---";
    } else {
        str2 = mem_type_str[type2];
    }
    if (detail) {
        for (j = 0; j < 10000000; j++) {
        }
        printf("  \n");
        printf("------------------------------------------------------------\n");
        printf("  \nTotal = %8x  (Type=%2d <%s> Type2=%2d <%s>)\n", sum, type, str1, type2, str2);
        printf("------------------------------------------------------------\n");
        printf("  \n\n");
        for (j = 0; j < 10000000; j++) {
        }
    } else if (sum > 0) {
        printf("------------------------------------------------------------\n");
        printf("  Total = %8x  (Type=%2d <%s> Type2=%2d <%s>)\n", sum, type, str1, type2, str2);
    }
}
