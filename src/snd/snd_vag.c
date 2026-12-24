// snd_vag.c -- voice clips: read from the disc to the IOP, sent on to SPU memory and played one after the other
//
// The file has the clips end to end. For each clip, the map (gsnd/gsnd_vgd.c) has the number of bytes from its start to
// the end of the file, so avaddr[0] - avaddr[i] is where clip i starts and avaddr[i] - avaddr[i + 1] is its size. The map
// ends with 0. A clip's number, vagnum, is 32000 plus its place counted from 1.
//
// A clip goes through three queues: VAGCMD_LOAD to be read, VAGCMD_TRANSE to be sent, VAGCMD_PLAY to be played. In an
// entry, vagnum is the clip; -9999 ends the queue, and any other negative number is counted up to 0 before the queue goes
// on. SPU memory from startaddr on is a ring: sPointer is where the next clip goes, prevsaddr the clip that is playing.

#include "common.h"

static void vag_PutCueDrive(VAG_CUE vgc, int command);
static int vag_CueDrive(int command);
static void ActiveTriggerSys_Auto(void);

static int flgLoad = 1;       // a clip may be read
static int flgTranse = 0;     // one waits in IOP memory to be sent
static int flgPlay = 1;       // the next one may be played
static int flgVagLock = 1;    // nothing has been requested
static VAG_SYS vag;
static u_int *startaddr;
static u_int *prevsaddr;
static int SND_vagSleep;      // stops everything, but nothing sets it

/*
================
vag_LoadDataActive

Starts reading the sectors that a clip lies in into the IOP's buffer. maddr isn't used
================
*/
void vag_LoadDataActive(u_int *maddr, int vagnum)
{
    u_int startsector;
    u_int endsector;
    u_int nsector;
    int *loadaddr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int dummy;
    sceCdRMode rmode;

    dummy = (int) maddr;    // NOTE: the original sets it and never uses it
    rmode.trycount = 2;
    rmode.spindlctrl = 1;
    rmode.datapattern = 0;

    startsector = vag.rbase + (vag.avaddr[0] - vag.avaddr[vagnum % 32000 - 1]) / 2048;
    endsector = (vag.avaddr[0] - vag.avaddr[vagnum % 32000]) / 2048 + vag.rbase + 1;
    nsector = endsector - startsector;

    sceCdReadIOPm(startsector, nsector, vag.maddr, &rmode);
}

/*
================
vag_TransData

Sends a clip to SPU memory and returns where it went
================
*/
u_int *vag_TransData(u_int *maddr, u_int size)
{
    u_int *saddr;

    saddr = vag.sPointer;

    SDSYS_TransData(maddr, saddr, size);

    vag.sPointer = (u_int *) ((int) vag.sPointer + size);

    return saddr;
}

/*
================
VAG_InitActive

Finds the file of the clips and allocates IOP memory for the longest one. That memory takes the place of maddr. Without a
filename it does nothing
================
*/
void VAG_InitActive(char *filename, u_int *avaddr, u_int *maddr, u_int *saddr)
{
    sceCdlFILE fp;
    int res = -1;
    int errcnt = 0;
    int *loadaddr;
    int i;
    u_int startsector;
    u_int endsector;
    u_int nsector;
    u_int tmpsector;

    if (filename == NULL) {
        return;
    }

    SND_vagSleep = 0;

    while (res == -1 || res == 0) {
        res = sceCdSearchFile(&fp, filename);
        if (errcnt++ < 10) {
            // nothing under this test in the release
        } else {
            // nothing under this test in the release
        }
    }

    vag.rbase = fp.lsn;

    vag.cue[VAGCMD_LOAD][0].vagnum = -9999;
    vag.cue[VAGCMD_TRANSE][0].vagnum = -9999;
    vag.cue[VAGCMD_PLAY][0].vagnum = -9999;

    vag.tcounter = 0;

    vag.sPointer = saddr;
    startaddr = saddr;
    prevsaddr = saddr;

    vag.avaddr = avaddr;

    vag.maddr = maddr;

    tmpsector = 0;
    for (i = 0; vag.avaddr[i + 1]; i++) {    // BUG: stops before the last clip, so the buffer is too small if that is the longest
        startsector = (vag.avaddr[0] - vag.avaddr[i]) / 2048;
        endsector = (vag.avaddr[0] - vag.avaddr[i + 1]) / 2048 + 1;
        nsector = endsector - startsector;
        if (tmpsector < nsector) {
            tmpsector = nsector;
        }
    }

    loadaddr = sceSifAllocIopHeap(tmpsector * 2048);
    vag.maddr = (u_int *) loadaddr;

    VAG_SetActiveParam(1, 23, 2048, 0x33FF, 0x33FF);
    SDSYS_SwitchEffect_Channel(1, 23, 1, 1);
}

/*
================
VAG_SetAddrSpu

Sets where the clips go in SPU memory, behind the other sound data
================
*/
void VAG_SetAddrSpu(u_int *saddr)
{
    vag.sPointer = saddr;
    startaddr = saddr;
    prevsaddr = saddr;
}

/*
================
VAG_InitData

Sends a whole file of clips to SPU memory, for VAG_Trigger. vaddr is its map; saddr isn't used. Not called.
BUG: it sets the number of files back to 0 first, so there is only ever one
================
*/
int VAG_InitData(u_int *maddr, u_int *saddr, u_int *vaddr)
{
    int i;

    vag.fcounter = 0;

    saddr = vag_TransData(maddr, vaddr[0]);

    vag.sbase[vag.fcounter] = saddr;

    vag.vaddr[vag.fcounter] = vaddr;

    for (i = 0; vaddr[i]; i++) {
    }

    vag.fcounter++;

    return 0;
}

/*
================
VAG_SetActiveParam

The voice that plays the clips, its pitch (4096 for 48 kHz) and its volume
================
*/
void VAG_SetActiveParam(int core, int chan, int freq, int lvol, int rvol)
{
    vag.act.core = core;
    vag.act.chan = chan;
    vag.act.freq = freq;
    vag.act.lvol = lvol;
    vag.act.rvol = rvol;
}

/*
================
VAG_CueReady

Requests a clip, or a pause with a negative number
================
*/
int VAG_CueReady(int vagnum)
{
    VAG_CUE vgc;

    flgVagLock = 0;

    vgc.vagnum = vagnum;
    vag_PutCueDrive(vgc, VAGCMD_LOAD);

    return 0;
}

/*
================
vag_PutCueDrive

Puts an entry at the end of queue command. If it is full, the entry replaces the last one. A vagnum of 0 is left out
================
*/
static void vag_PutCueDrive(VAG_CUE vgc, int command)
{
    int i;

    if (vgc.vagnum == 0) {
        return;
    }

    for (i = 0; i < 32 && vag.cue[command][i].vagnum != -9999; i++) {
    }

    if (i == 32) {
        i--;
    }

    vag.cue[command][i] = vgc;

    if (i < 31) {
        vag.cue[command][i + 1].vagnum = -9999;
    }
}

/*
================
VAG_CueCheck

Returns the number of entries in queue command. Not called
================
*/
int VAG_CueCheck(int command)
{
    int i;

    if (SND_vagSleep) {
        return 0;
    }

    for (i = 0; i < 32 && vag.cue[command][i].vagnum != -9999; i++) {
    }
    return i;
}

/*
================
VAG_CheckPlaying

Returns a bit for each queue that isn't empty: 1 for VAGCMD_LOAD, 2 for VAGCMD_TRANSE, 4 for VAGCMD_PLAY
================
*/
int VAG_CheckPlaying(void)
{
    int i;
    int j;
    int value;

    value = 0;

    if (SND_vagSleep) {
        return 0;
    }

    for (j = 0; j < VAGCMD_MAX; j++) {
        for (i = 0; i < 32 && vag.cue[j][i].vagnum != -9999; i++) {
        }
        if (i) {
            i = 1;
        }
        value |= i << j;
    }
    return value;
}

/*
================
VAG_CueReplace

Puts clip new in the place of the first old among the clips that wait to be read, or in that of entry cue if that comes
first and isn't negative. Returns -1 if it finds neither. Not called
================
*/
int VAG_CueReplace(int new, int old, int cue)
{
    int i;

    if (new == 0) {
        return -1;
    }

    for (i = 0; i < 32 && vag.cue[VAGCMD_LOAD][i].vagnum != old && (cue < 0 || i < cue); i++) {
    }

    if (i == 32) {
        return -1;
    }

    vag.cue[VAGCMD_LOAD][i].vagnum = new;

    return 0;
}

/*
================
VAG_CueInsert

The same, but new goes in front of the entry. The last entry is lost if the queue is full. Not called
================
*/
int VAG_CueInsert(int new, int old, int cue)
{
    int i;
    int tmpcnt;

    if (new == 0) {
        return -1;
    }

    for (i = 0; i < 32 && vag.cue[VAGCMD_LOAD][i].vagnum != old && (cue < 0 || i < cue); i++) {
    }

    if (i == 32) {
        return -1;
    }

    tmpcnt = i;

    for (i = 30; i >= tmpcnt; i--) {
        vag.cue[VAGCMD_LOAD][i + 1] = vag.cue[VAGCMD_LOAD][i];
    }

    vag.cue[VAGCMD_LOAD][31].vagnum = -9999;

    vag.cue[VAGCMD_LOAD][tmpcnt].vagnum = new;

    return 0;
}

/*
================
VAG_CueTrigger

Lets the next clip play at once. Not called
================
*/
int VAG_CueTrigger(void)
{
    flgPlay = 1;

    return 0;
}

/*
================
VAG_CueTrigger_Auto

Not called, and nothing reads tcounter
================
*/
int VAG_CueTrigger_Auto(int cnt)
{
    vag.tcounter = cnt;

    return 0;
}

/*
================
VAG_CueClear

Empties the queues. A clip that is playing goes on
================
*/
int VAG_CueClear(void)
{
    int i;

    flgVagLock = 1;
    flgLoad = 1;
    flgTranse = 0;
    flgPlay = 0;

    for (i = 0; i < 32; i++) {
        vag.cue[VAGCMD_LOAD][i].vagnum = -9999;
        vag.cue[VAGCMD_TRANSE][i].vagnum = -9999;
        vag.cue[VAGCMD_PLAY][i].vagnum = -9999;
    }

    return 0;
}

/*
================
VAG_Trigger

Plays a clip of a file that VAG_InitData sent: file vagnum / 1000. Not called.
BUG: the place in the file isn't taken modulo 1000, so this is right for file 0 only
================
*/
int VAG_Trigger(int vagnum, int core, int chan)
{
    int id;
    u_int *saddr;

    id = vagnum / 1000;

    if (id >= 32) {
        return -1;
    }

    saddr = (u_int *) ((int) vag.sbase[id] + vag.vaddr[id][0] - vag.vaddr[id][vagnum]);

    SDSYS_Trigger(core, chan, (u_int) saddr);
    return 0;
}

/*
================
VAG_Manage

Keeps the queues going; SND_Manage calls it for every picture
================
*/
void VAG_Manage(void)
{
    int x;

    if (SND_vagSleep) {
        return;
    }

    if (vag.maddr == NULL) {
        return;
    }

    ActiveTriggerSys_Auto();

    if (flgLoad && !sceCdSync(1)) {
        if (vag_CueDrive(VAGCMD_LOAD)) {
            flgLoad = 0;
        }
    }

    if (flgLoad == 0) {
        x = sceCdSync(1);

        if (x == 0 && flgPlay) {
            flgTranse = 1;
        }
    }

    if (flgTranse) {
        if (vag_CueDrive(VAGCMD_TRANSE)) {
            flgTranse = 0;
            flgLoad = 1;
        }
    }

    if (flgPlay) {
        if (vag_CueDrive(VAGCMD_PLAY)) {
            flgPlay = 0;
        }
    }
}

/*
================
vag_CueDrive

Does what the first entry of queue command asks for and moves it on to the next queue. Returns 1 if it did
================
*/
static int vag_CueDrive(int command)
{
    static int wait_check_counter = 0;
    int i;
    int size;
    u_int *saddr;
    u_int tmpaddr;

    if (flgVagLock) {
        return 0;
    }

    if (vag.cue[command][0].vagnum >= 0) {
        switch (command) {
        case VAGCMD_LOAD:
            // guess: 0x80E1 asks whether the stream driver is busy with the disc. After 100 times, gives up
            if (ezBgm(0x80E1, 0)) {
                wait_check_counter++;
                if (wait_check_counter > 100) {
                    VAG_CueClear();
                    wait_check_counter = 0;
                }
                return 0;
            }

            vag_LoadDataActive(vag.maddr, vag.cue[command][0].vagnum);
            vag_PutCueDrive(vag.cue[command][0], VAGCMD_TRANSE);
            break;
        case VAGCMD_TRANSE:
            size = vag.avaddr[vag.cue[command][0].vagnum % 32000 - 1] - vag.avaddr[vag.cue[command][0].vagnum % 32000];

            // no room before the clip that is playing. BUG: it compares the size with what is filled from startaddr on, not with
            // the room up to prevsaddr, as the European release does
            if ((int) vag.sPointer - (int) startaddr < size && (int) vag.sPointer < (int) prevsaddr) {
                return 0;
            }

            // back to the start as soon as there is room
            if ((int) prevsaddr - (int) startaddr > size && (int) vag.sPointer > (int) prevsaddr) {
                vag.sPointer = startaddr;
            }

            // reading started at a sector, the clip starts somewhere in it
            tmpaddr = (vag.avaddr[0] - vag.avaddr[vag.cue[command][0].vagnum % 32000 - 1]) % 2048;

            saddr = vag_TransData((u_int *) ((int) vag.maddr + tmpaddr), size);

            vag.cue[command][0].saddr = saddr;
            vag_PutCueDrive(vag.cue[command][0], VAGCMD_PLAY);
            break;
        case VAGCMD_PLAY:
            saddr = vag.cue[command][0].saddr;

            SDSYS_SetVoice(vag.act.core, vag.act.chan, vag.act.lvol, vag.act.rvol, vag.act.freq);
            SDSYS_Trigger(vag.act.core, vag.act.chan, (u_int) saddr);
            if (prevsaddr) {
                // nothing under this test in the release
            }

            prevsaddr = saddr;
            break;
        }

        for (i = 0; i < 31; i++) {
            vag.cue[command][i] = vag.cue[command][i + 1];
        }
        vag.cue[command][31].vagnum = -9999;

        return 1;
    } else if (vag.cue[command][0].vagnum == -9999) {
        return 0;
    } else if (vag.cue[command][0].vagnum < 0) {
        if (++vag.cue[command][0].vagnum == 0) {
            for (i = 0; i < 31; i++) {
                vag.cue[command][i] = vag.cue[command][i + 1];
            }
            vag.cue[command][31].vagnum = -9999;
        }
    }
    return 0;
}

/*
================
ActiveTriggerSys_Auto

Lets the next clip play once the voice has reached the end of the current one and 30 calls have passed
================
*/
static void ActiveTriggerSys_Auto(void)
{
    int i;
    static int previ;
    static int cnt = 0;

    i = sceSdRemote(1, 0x8040, 0x1701);    // which voices of core 1 have reached their end
    if (i != previ) {
        previ = i;
    }

    i &= 0x800000;    // voice 23

    if (i == 0) {
        cnt = 30;
    } else if (cnt > 0) {
        cnt--;
    }

    if (cnt == 0) {
        flgPlay = 1;
    }
}

/*
================
VAG_QuitSystem

Stops all 24 voices of core 0, though the clips play on core 1. Not called
================
*/
void VAG_QuitSystem(void)
{
    sceSdRemote(1, 0x8030, 0x1600, 0xFFFFFF);
    return;
}
