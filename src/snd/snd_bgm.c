// snd_bgm.c -- calls the driver for streams on the IOP. snd.c has a list of its commands

#include "common.h"

static u_int sbuff[16];
static sceSifClientData gCd;

/*
================
ezBgmInit

Connects to the driver (RPC number 0x12345), and waits until it is there
================
*/
int ezBgmInit(void)
{
    int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int cid;    // unused as well
    char *cp;    // unused as well

    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&gCd, 0x12345, 0) < 0) {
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
ezBgm

Sends a command to the driver after a short wait and returns its answer. For 0x8020, open a file, data is the address of
the name
================
*/
int ezBgm(int command, int data)
{
    int i, rsize = 0;

    for (i = 0; i < 50000; i++) {
    }

    rsize = 64;

    if ((command & 0xFFF0) == 0x8020) {
        printf("-------------a[%s]\n", data);
        printf(" bgmfunc %x, %x, %x, %x\n", ((int *) data)[0], ((int *) data)[1], ((int *) data)[2], ((int *) data)[3]);

        sceSifCallRpc(&gCd, command, 0, (void *) data, 64, sbuff, rsize, NULL, NULL);
    } else {
        printf("-------------b\n");
        sbuff[0] = data;
        sceSifCallRpc(&gCd, command, 0, sbuff, 16, sbuff, rsize, NULL, NULL);
    }

    return sbuff[0];
}
