// snd_iop.c -- calls the driver for sound effects and sequences on the IOP, and loads modules and data there. snd.c has a list
// of the driver's commands

// RULE-EXCEPTION: R25, the original called MAGSYS_LoadIrx without a prototype: load_modules passes it a 0 and a NULL behind
// the name, as sceSifLoadModule takes them, while the function in kernelRW/cdrom.c has one parameter. functions.h has its
// prototype, so the function gets another name while the headers are read
#define MAGSYS_LoadIrx MAGSYS_LoadIrx_with_prototype
#include "common.h"
#undef MAGSYS_LoadIrx

static int snd_Sleep = 0;    // 1: ezMidi sends only a few commands
static EZMIDI_BANK gBank;
static char gFilename[64];
static INFO_JAMDATA gInfo;
static u_int sbuff[64];
static sceSifClientData gCd;
static sceSifDmaData transData;

/*
================
ezMidiInit

Connects to the driver (RPC number 0x12346), and waits until it is there
================
*/
int ezMidiInit(void)
{
    int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int cid;    // unused as well
    char *cp;    // unused as well

    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&gCd, 0x12346, 0) < 0) {
            printf("error: sceSifBindRpc \n");
            while (1) {
            }
        }
        i = 10000;
        while (i--) {
        }
        if (gCd.serve) {
            break;
        }
    }
    return 1;
}

/*
================
ezMidi

Sends a command to the driver, with a short wait before and after, and returns its answer. If the command has 0x1000, data
is the address of 256 bytes to send
================
*/
int ezMidi(int command, int data)
{
    int i, rsize = 0;

    if (snd_Sleep) {
        switch (command) {
        case 0x100:
        case 0x8010:
        case 0x8090:
        case 0x8110:
        case 0x9080:
            break;
        default:
            return -1;
            break;
        }
    }

    i = 100000;
    while (i--) {
    }

    FlushCache(0);

    if (command & 0x8000) {
        rsize = 256;
    }
    if (command & 0x1000) {
        sceSifCallRpc(&gCd, command, 0, (void *) data, 256, sbuff, rsize, NULL, NULL);
    } else {
        sbuff[0] = data;
        sceSifCallRpc(&gCd, command, 0, sbuff, 16, sbuff, rsize, NULL, NULL);
    }

    i = 100000;
    while (i--) {
    }
    return sbuff[0];
}

/*
================
ezTransToIOP

Copies size bytes to IOP memory and waits for the end. Not called.
BUG: tests did for a failure only after the wait
================
*/
int ezTransToIOP(void *iopAddr, void *eeAddr, int size)
{
    unsigned int did;

    transData.data = (unsigned int) eeAddr;
    transData.addr = (unsigned int) iopAddr;
    transData.size = size;
    transData.mode = 0;

    FlushCache(0);

    did = sceSifSetDma(&transData, 1);
    while (sceSifDmaStat(did) >= 0) {
    }
    printf("send data completed \n");
    if (did == 0) {
        return -1;
    }
    return 0;
}

/*
================
load_modules

Loads the sound library and the drivers. A module that is missing ends the program
================
*/
void load_modules(void)
{
    if (MAGSYS_LoadIrx("libsd.irx", 0, NULL) < 0) {
        printf("loading libsd.irx failed\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("sdrdrv.irx", 0, NULL) < 0) {
        printf("loading sdrdrv.irx failed\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("modmidi.irx", 0, NULL) < 0) {
        printf("loading modmidi.irx failed\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("modhsyn.irx", 0, NULL) < 0) {
        printf("loading modhsyn.irx failed\n");
        exit(0);
    }
    if (MAGSYS_LoadIrx("modmsin.irx", 0, NULL) < 0) {
        printf("loading modmsin.irx failed\n");
        exit(0);
    }

    if (MAGSYS_LoadIrx("cslsys.irx", 0, NULL) < 0) {
        printf("loading cslsys.irx failed\n");
        exit(0);
    }

    if (MAGSYS_LoadIrx("cslstr.irx", 0, NULL) < 0) {
        printf("loading cslstr.irx failed\n");
        exit(0);
    }

    return;
}

/*
================
InitJamData

Hands the driver an instrument bank whose header and samples are both in IOP memory. Not called
================
*/
int InitJamData(int hdsaddr, int bdsaddr, int spuaddr)
{
    int retspuaddr;

    gBank.hdAddr = hdsaddr;
    gBank.bdAddr = bdsaddr;
    gBank.spuAddr = spuaddr;
    FlushCache(0);

    retspuaddr = ezMidi(0x9050, (int) &gBank);

    ezMidi(0xA1, 0x840);

    ezMidi(0xB1, 0x100);

    return retspuaddr;
}

/*
================
InitJamDataPacket

Hands the driver the headers of the instruments; it reads the samples from the file itself and puts them in SPU memory.
Returns what the driver answers, which SND_InitData takes for the size there
================
*/
int InitJamDataPacket(INFO_JAMDATA *info)
{
    int retspuaddr;
    int size;

    printf("---- InitJamDataPacket ----\n");
    printf("-- bdsFilename [%s]\n", info->bdName);
    printf("-- hdsAddr     [%d]\n", info->hdAddr);
    printf("-- spuAddr     [%d]\n", info->spuAddr);
    printf("-- bdsSize     [%d][%d][%d]\n", info->bdSize[0], info->bdSize[1], info->bdSize[2]);
    // NOTE: the original has bdSize twice here, and again below
    printf("-- hdsSize     [%d][%d][%d]\n", info->hdSize[0], info->bdSize[1], info->bdSize[2]);

    gInfo.hdAddr = info->hdAddr;
    strcpy(gInfo.bdName, info->bdName);
    gInfo.spuAddr = info->spuAddr;
    memcpy(gInfo.hdSize, info->hdSize, sizeof(gInfo.hdSize));
    memcpy(gInfo.bdSize, info->bdSize, sizeof(gInfo.bdSize));

    printf("--- bdsSize     [%d][%d][%d]\n", gInfo.bdSize[0], gInfo.bdSize[1], gInfo.bdSize[2]);
    printf("--- hdsSize     [%d][%d][%d]\n", gInfo.hdSize[0], gInfo.bdSize[1], gInfo.bdSize[2]);

    FlushCache(0);

    strcpy(gFilename, info->bdName);
    MAGSYS_ConvCdFname(gFilename, 1);
    while ((size = ezMidi(0x9080, (int) gFilename)) == -1) {
    }
    if (size == -1) {    // NOTE: never true behind that loop
        snd_Sleep = 1;
        return -1;
    } else {
        snd_Sleep = 0;
    }

    retspuaddr = ezMidi(0x9050, (int) &gInfo);

    ezMidi(0xB1, 0x100);

    return retspuaddr;
}

/*
================
InitSQS

Hands the driver the sequences in IOP memory
================
*/
int InitSQS(int sqsaddr)
{
    FlushCache(0);

    ezMidi(0xA0, 0x3010);

    ezMidi(0xB0, 25);

    ezMidi(0x40, sqsaddr);

    return 0;
}

/*
================
IOP_DataLoad

Loads a file into IOP memory and returns the address, or 0xFFFFFFFF. The caller frees it. The driver tells the size
================
*/
u_int IOP_DataLoad(char *filename)
{
    int i;
    int size;
    int *loadaddr;

    strcpy(gFilename, filename);
    MAGSYS_ConvCdFname(gFilename, 1);
    while ((size = ezMidi(0x9080, (int) gFilename)) == -1) {
    }

    printf("allocate IOP heap memory - ");
    loadaddr = sceSifAllocIopHeap(size);
    if ((int) loadaddr < 0) {
        printf("\nCan't alloc heap \n");
        return 0xFFFFFFFF;
    }
    printf("alloced 0x%x  ", loadaddr);

    i = sceSifLoadIopHeap(filename, loadaddr);
    printf("alloced 0x%x  ", i);
    if (i < 0) {
        printf("\nCan't load file to iop heap \n");
        return 0xFFFFFFFF;
    }
    printf("- data loaded 0x%x \n", loadaddr);

    return (u_int) loadaddr;
}
