// snd_rsd.c -- the sound hardware (SPU2), reached from here through the IOP's sound library
//
// The arguments of sceSdRemote are 1, a function, a register and a value. Functions: 0x8000 start the library, 0x8010
// set a parameter, 0x8030 set switches, 0x8040 read switches, 0x8050 set an address, 0x8070 set a core attribute, 0x80D0
// start a transfer, 0x80F0 ask for its state, 0x8130 set an effect. A register has the core (0 or 1) in bit 0 and the voice
// above it.

#include "common.h"

static RSD_SYS rsd;    // sPointer: the next free place in SPU memory

/*
================
SDSYS_TransData

Copies size bytes from IOP memory to saddr in SPU memory and waits for the end. Returns saddr
================
*/
u_int *SDSYS_TransData(u_int *maddr, u_int *saddr, u_int size)
{
    sceSdRemote(1, 0x80D0, 0, 0, maddr, saddr, size);

    sceSdRemote(1, 0x80F0, 0, 1);

    rsd.sPointer = (u_int *) ((int) rsd.sPointer + size);

    return saddr;
}

/*
================
SDSYS_Init

Starts the library, sets the volume and puts each core's effect work area at the end of SPU memory
================
*/
void SDSYS_Init(int masterVoll, int masterVolr)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);

    for (i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8010, i | 0x980, masterVoll);
        sceSdRemote(1, 0x8010, i | 0xA80, masterVolr);

        sceSdRemote(1, 0x8050, i | 0x1D00, 0x1FFFFF - 0x20000 * i);
    }

    SDSYS_SetEffect_Master(0, 5, 0, 0, 10, 20);
    SDSYS_SetEffect_Master(1, 5, 0, 0, 10, 20);

    rsd.sPointer = (u_int *) 0x5010;    // the library uses the memory below
}

/*
================
SDSYS_SetEffect_Master

Chooses a core's effect, turns it on and sends all 24 voices through it
================
*/
void SDSYS_SetEffect_Master(int core, int type, int depthl, int depthr, int delay, int feedback)
{
    sceSdEffectAttr r_attr;

    r_attr.mode = type | 0x100;
    r_attr.depth_L = depthl;
    r_attr.depth_R = depthr;
    r_attr.delay = delay;
    r_attr.feedback = feedback;
    sceSdRemote(1, 0x8130, core, &r_attr);

    sceSdRemote(1, 0x8070, core | 2, 1);

    sceSdRemote(1, 0x8030, core | 0x1900, 0xFFFFFF);
    sceSdRemote(1, 0x8030, core | 0x1B00, 0xFFFFFF);
}

/*
================
SDSYS_SetEffectReturn

Not called
================
*/
void SDSYS_SetEffectReturn(int core, int retdepthl, int retdepthr)
{
    sceSdRemote(1, 0x8010, core | 0xB80, retdepthl);
    sceSdRemote(1, 0x8010, core | 0xC80, retdepthr);
}

/*
================
SDSYS_SwitchEffect_Channel

Puts a voice into the core's effect mix (1) or direct mix, left and right. The register gets just this voice's bit, so the
others leave that mix
================
*/
void SDSYS_SwitchEffect_Channel(int core, int chan, int switchl, int switchr)
{
    int vmixl;
    int vmixr;

    if (switchl == 1) {
        vmixl = 0x1900;
    } else {
        vmixl = 0x1800;
    }
    if (switchr == 1) {
        vmixr = 0x1B00;
    } else {
        vmixr = 0x1A00;
    }

    sceSdRemote(1, 0x8030, core | vmixl, 1 << chan);
    sceSdRemote(1, 0x8030, core | vmixr, 1 << chan);
}

/*
================
SDSYS_SetVoice
================
*/
void SDSYS_SetVoice(int core, int chan, int lvol, int rvol, int pitch)
{
    sceSdRemote(1, 0x8010, (chan << 1) | core, lvol);
    sceSdRemote(1, 0x8010, (chan << 1) | core | 0x100, rvol);
    sceSdRemote(1, 0x8010, (chan << 1) | core | 0x200, pitch);
}

/*
================
SDSYS_GetAddr_SPU
================
*/
u_int *SDSYS_GetAddr_SPU(void)
{
    return rsd.sPointer;
}

/*
================
SDSYS_ResetAddr_SPU
================
*/
u_int *SDSYS_ResetAddr_SPU(void)
{
    rsd.sPointer = (u_int *) 0x5010;

    return rsd.sPointer;
}

/*
================
SDSYS_Trigger

Starts a voice at address saddr
================
*/
int SDSYS_Trigger(int core, int chan, u_int saddr)
{
    sceSdRemote(1, 0x8050, (chan << 1) | core | 0x2040, saddr);

    sceSdRemote(1, 0x8030, core | 0x1500, 1 << chan);

    return 0;
}

/*
================
change2bit

Returns data as text, the lowest bits digits of it in groups of four. Not called
================
*/
char *change2bit(u_int data, int bits)
{
    static char b[160];
    int i;
    int j;

    if (bits > 128) {
        bits = 128;
    }
    for (j = 0, i = bits - 1; i >= 0; i--, j++) {
        if ((data >> i) & 1) {
            b[j] = '1';
        } else {
            b[j] = '0';
        }
        if (i % 4 == 0 && i != bits && i != 0) {
            b[++j] = ' ';
        }
    }
    b[j] = '\0';
    return b;
}

/*
================
SDSYS_Quit

Stops all 24 voices of core 0. Not called
================
*/
void SDSYS_Quit(void)
{
    sceSdRemote(1, 0x8030, 0x1600, 0xFFFFFF);
}
