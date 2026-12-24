// snd_apcm.c -- a test program that plays two files as a stereo stream. The game calls nothing of it
//
// guess: Sony's example EzADPCM, by its texts, with main renamed to bbmain.

#include "common.h"

static char gFilename[2][64];
static unsigned int sbuf[16];
static sceSifClientData cd;

/*
================
ezAdpcm_RPCinit

Connects to the driver (RPC number 0x12345), and waits until it is there
================
*/
int ezAdpcm_RPCinit(void)
{
    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&cd, 0x12345, 0) < 0) {
            printf("error: sceSifBindRpc \n");
            return -1;
        }
        if (cd.serve) {
            break;
        }
    }
    return 0;
}

/*
================
ezAdpcm_RPC

Sends a command to the driver and returns its answer. For 0x8020, open a file, data is the address of the name
================
*/
int ezAdpcm_RPC(int command, int data)
{
    int rsize = 64;

    if ((command & 0xFFF0) == 0x8020) {
        sceSifCallRpc(&cd, command, 0, (void *) data, 64, sbuf, rsize, NULL, NULL);
    } else {
        sbuf[0] = data;
        sceSifCallRpc(&cd, command, 0, sbuf, 16, sbuf, rsize, NULL, NULL);
    }

    return sbuf[0];
}

/*
================
init_adpcm
================
*/
int init_adpcm(void)
{
    int info;

    if (ezAdpcm_RPCinit() < 0) {
        return -1;
    }
    ezAdpcm_RPC(0x7FF0, 0);
    ezAdpcm_RPC(0xD0, 0x3FFF3FFF);
    ezAdpcm_RPC(0xD1, 0x3FFF3FFF);

    info = ezAdpcm_RPC(0x8020, (int) gFilename[0]);
    printf("  VB:%1d %s  %d byte(body)\n", 0, gFilename[0], info);

    info = ezAdpcm_RPC(0x8021, (int) gFilename[1]);
    printf("  VB:%1d %s  %d byte(body)\n", 1, gFilename[1], info);

    ezAdpcm_RPC(0x8000, 0x7A000);

    ezAdpcm_RPC(0x80, 22);
    ezAdpcm_RPC(0x81, 23);
    ezAdpcm_RPC(0xB0, 0x3FFF3FFF);

    return 0;
}

/*
================
bbmain

The two arguments are the files for the left and the right side
================
*/
int bbmain(int argc, char **argv)
{
    u_long128 pad_dma_buf[16];

    load_modules();

    scePadInit(0);
    scePadPortOpen(0, 0, pad_dma_buf);

    printf("EzADPCM initialize ...\n");

    if (argc != 3) {
        printf("\n\nusage: %s <L-ch file>.vb <R-ch file>.vb\n\n", argv[0]);
        return 0;
    }

    strcpy(gFilename[0], argv[1]);
    strcpy(gFilename[1], argv[2]);

    init_adpcm();

    printf("EzADPCM initialize ... done\n");

    printf("EzADPCM finished...\n");
    return 0;
}
