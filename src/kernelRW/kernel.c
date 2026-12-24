// kernel.c -- the start of the program: sets up the machine, loads the modules for the other processor, and runs the opening and
// the game by turns
//
// They are two programs in one: each says with SetExecModule which one follows, and common is the memory that both use to hand
// things over. There was room for two more, bootprog and resultmain, which are empty. Nobody calls the functions with scePP and
// Kanji in their names, except for KanjiFntPrint.

#include "common.h"

// a timer register and the constants for the screen and the pads, with the names of Sony's manuals and headers
#define T1_MODE  ((volatile u_int *) 0x10000810)

#define SCE_GS_INTERLACE      1
#define SCE_GS_NTSC           2
#define SCE_GS_FRAME          1
#define SCE_GS_PSMCT32        0
#define SCE_GS_PSMZ24         49
#define SCE_GS_DEPTH_GREATER  3
#define SCE_GS_CLEAR          1
#define scePadStateFindCTP1   2
#define scePadStateStable     6

static int ProgramID = 1;
int disp_frame = 0;
unsigned char scepad[8][32];
u_long128 pad_dma_buf[2][16];
static sceGsDBuff db;
int common[16384];

/*
================
bootprog

SetExecModule(0) would run it
================
*/
void bootprog(void)
{
}

/*
================
resultmain

SetExecModule(3) would run it
================
*/
void resultmain(void)
{
}

/*
================
scePP13_Sync
================
*/
void scePP13_Sync(void)
{
}

/*
================
scePP15_Sync
================
*/
void scePP15_Sync(void)
{
}

/*
================
scePP1_Kick

Sends a chain of DMA tags to the vector unit 1
================
*/
void scePP1_Kick(void *addr)
{
    sceDmaChan *chVif1 = sceDmaGetChan(1);

    chVif1->chcr.TTE = 1;
    sceDmaSend(chVif1, addr);
}

/*
================
scePP3_Kick

Sends qwc quadwords from addr to the graphics chip. A DMA tag can take 0xFFFF of them, so there are two tags for more
================
*/
void scePP3_Kick(u_int *addr, int qwc)
{
    static sceDmaTag tag[2][5];
    static int tid = 0;
    sceDmaTag *tp;
    sceDmaChan *chGif;

    chGif = sceDmaGetChan(2);

    // the tags of the last call may still be in use
    tid = 1 - tid;
    if (qwc > 0xFFFF) {
        tp = tag[tid];
        sceDmaAddRef(&tp, 0xFFFF, addr);
        sceDmaAddRef(&tp, qwc - 0xFFFF, addr + 0xFFFF * 4);
        sceDmaAddEnd(&tp, 0, NULL);
    } else {
        tp = tag[tid];
        sceDmaAddRef(&tp, qwc, addr);
        sceDmaAddEnd(&tp, 0, NULL);
    }

    FlushCache(0);

    sceDmaSync(chGif, 0, 0);

    sceDmaSend(chGif, &tag[tid]);
}

/*
================
InitCommonData

Clears the memory that the programs share
================
*/
void InitCommonData(void)
{
    u_int i;
    u_char *cleanp;
    u_int cleanSize;

    cleanp = (u_char *) common;

    cleanSize = sizeof(common);
    for (i = 0; i < cleanSize; i++) {
        cleanp[i] = 0;
    }
}

/*
================
MAGSYS_GetCommonBuf
================
*/
int *MAGSYS_GetCommonBuf(void)
{
    return common;
}

/*
================
init_config_system

Resets the vector units, the path to the screen and the DMA
================
*/
void init_config_system(void)
{
    sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetPath();

    sceDmaReset(1);
}

/*
================
SetExecModule

Says which program main runs next: 1 is the opening, 2 the game
================
*/
void SetExecModule(int ProgID)
{
    ProgramID = ProgID;
}

/*
================
PadRead

Reads both pads and returns their buttons, pressed ones as 1. Those of the second pad are in both halves
================
*/
u_int PadRead(void)
{
    u_int button;
    u_int tmp;
    int i;
    int state;

    for (i = 0; i < 2; i++) {
        scePadRead(i, 0, scepad[i]);
    }
    button = 0;
    state = scePadGetState(0, 0);
    if (state == scePadStateFindCTP1 || (state == scePadStateStable && scepad[0][0] == 0)) {
        tmp = scepad[0][3] | (scepad[0][2] << 8);
        tmp ^= 0xFFFF;
        button |= tmp;
    }
    state = scePadGetState(1, 0);
    if (state == scePadStateFindCTP1 || (state == scePadStateStable && scepad[1][0] == 0)) {
        tmp = scepad[1][3] | (scepad[1][2] << 8);
        tmp ^= 0xFFFF;
        button |= tmp << 16;    // NOTE: and once more below, where the first pad's buttons are
        button |= tmp;
    }

    return button;
}

/*
================
main

Never gets to its end. A module that is missing ends the program
================
*/
int main(void)
{
    void *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *p2;    // unused as well
    char tmp[128];    // unused as well
    int club;    // unused as well
    int attr;    // unused as well
    int prevDist_rest;    // unused as well
    float pre_dist;    // unused as well
    float ball;    // unused as well

    MEM_Init();

    sceSifInitRpc(0);

    // starts the other processor again, with the modules on the disc
    sceCdInit(0);

    while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP153.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);

    sceCdInit(0);
    sceFsReset();

    sceCdDiskReady(0);

    if (MAGSYS_LoadIrx("sio2man.irx") < 0) {
        printf("Can't load module sio2man\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("padman.irx") < 0) {
        printf("Can't load module padman\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("mcman.irx") < 0) {
        printf("Can't load module padman\n");    // BUG: the wrong name, here and for mcserv
        exit(0);
    }
    if (MAGSYS_LoadIrx("mcserv.irx") < 0) {
        printf("Can't load module padman\n");
        exit(0);
    }

    InitCommonData();

    init_config_system();

    *T1_MODE = 0x83;    // counts the lines of the picture

    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    sceGsSetDefDBuff(&db, SCE_GS_PSMCT32, 640, 224, SCE_GS_DEPTH_GREATER, SCE_GS_PSMZ24, SCE_GS_CLEAR);

    // both buffers are cleared to a dark blue
    db.clear0.rgbaq.R = 0;
    db.clear0.rgbaq.G = 0;
    db.clear0.rgbaq.B = 32;
    db.clear1.rgbaq.R = 0;
    db.clear1.rgbaq.G = 0;
    db.clear1.rgbaq.B = 32;

    scePadInit(0);
    scePadPortOpen(0, 0, pad_dma_buf[0]);
    scePadPortOpen(1, 0, pad_dma_buf[1]);

    MAGSYS_InitFileSystem();
    GSND_InitSystem(0, 127);

    while (1) {
        switch (ProgramID) {
        case 0:
            bootprog();
            break;
        case 1:
            openingmain();
            break;
        case 2:
            playmain();
            break;
        case 3:
            resultmain();
            break;
        }
    }
    exit(0);
}

/*
================
InitKanjiFont

This and the next four do nothing. It has no return statement either; plyr.c still calls KanjiFntPrint
================
*/
short InitKanjiFont(short dbp)
{
}

/*
================
KanjiFntPrint
================
*/
void KanjiFntPrint(char *format, ...)
{
}

/*
================
KanjiSize
================
*/
void KanjiSize(int width, int height, int array)
{
}

/*
================
KanjiLocale
================
*/
void KanjiLocale(int x, int y)
{
}

/*
================
KanjiFlush
================
*/
void KanjiFlush(void)
{
}
