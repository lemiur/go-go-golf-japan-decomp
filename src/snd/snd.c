// snd.c -- sound data, sound effects, music and streams, through the drivers on the IOP
//
// ezMidi sends a command to the driver for sound effects and sequences ("music" here), ezBgm to the one for streams ("music
// pcm"). In a command, 0x1000 says that data is the address of a block to send, and 0x8000 that the driver answers with a
// value. A command for a stream has its channel in the lowest digit; the game uses channel 1 only.
//
// Commands for ezMidi, as far as the game shows them: 0x8010 start, 0x100 sound mode, 0x40 the sequences, 0x9050 the
// instruments, 0x1000 play a sequence, 0x1020 stop it, 0x10C0 play a sound, 0x10D0 stop it, 0x90E0 volume of a port, 0x90F0
// expression, pan or pitch of a port.
// For ezBgm: 0x8000 set up a channel, 0x10 end, 0x8020 open a file, 0x30 close it, 0x40 and then 0x50 start it, 0x60 stop it,
// 0x80 volume. What 0x80C0 sets isn't known.

#include "common.h"

static int soundMode = 1;
static int pcmAlive = 0;     // a stream is open
static int pcmActive = 0;    // it is playing
static int lastPlayingMusicIndex = -1;
static SOUND_VOLUME sdvol;
static SOUND_INDEX soundIndex;
static int *useJAMFILE;      // the port of each sequence
static char *pcmFilename[64];
static char filename[64];
static RwBool bOnMusic[64];    // the sequences that are playing

/*
================
SND_InitSystem

Starts the drivers and the sound hardware. The parameters have no effect
================
*/
void SND_InitSystem(int playmode, int mastervol)
{
    playmode = 0;
    mastervol = 0;
    printf("---- SOUND_InitData ----\n");

    sceSifInitRpc(0);
    load_modules();
    ezMidiInit();
    ezBgmInit();
    SDSYS_Init(0x3FFF, 0x3FFF);
    ezMidi(0x8010, 0x4000);
    ezBgm(0x8001, 0x32000);

    sceSifInitIopHeap();

    VAG_InitActive("\\SOUND\\DATA\\GOLFENG2.VGS;1", (u_int *) GSND_vagAddress, NULL, NULL);
}

/*
================
SND_InitData

Replaces the loaded sound data by the set that sdinit describes.
BUG: the tables of sizes are shorter than the 64 bytes that are copied from each
================
*/
void SND_InitData(SOUND_INITDATA_PARAM *sdinit)
{
    INFO_JAMDATA info;
    unsigned int spuaddr;
    static unsigned int hdsaddr = 0;
    static unsigned int bdsaddr = 0;
    static unsigned int sqsaddr = 0;
    static unsigned int vagaddr;    // nothing reads it
    int i;

    SndQueueInit();
    SND_ResetAfterBox();

    SND_CloseMusicPcm();
    SDSYS_Init(0x3FFF, 0x3FFF);

    printf("---- SOUND_InitData ----\n");
    printf("- hdsFilename [%s]\n", sdinit->hdsFilename);
    printf("- bdsFilename [%s]\n", sdinit->bdsFilename);
    printf("- sqsFilename [%s]\n", sdinit->sqsFilename);

    printf("- vgsFilename [%s]\n", sdinit->vgsFilename);

    printf("- pcmFilename [%s]\n", sdinit->pcmFilename[0]);
    printf("- bdsSize     [%d][%d][%d]\n", sdinit->bdsFilesize[0], sdinit->bdsFilesize[1], sdinit->bdsFilesize[2]);
    printf("- hdsSize     [%d][%d][%d]\n", sdinit->hdsFilesize[0], sdinit->hdsFilesize[1], sdinit->hdsFilesize[2]);

    spuaddr = (unsigned int) SDSYS_GetAddr_SPU();    // NOTE: replaced at once in the original
    spuaddr = (unsigned int) SDSYS_ResetAddr_SPU();

    if (hdsaddr) {
        sceSifFreeIopHeap((void *) hdsaddr);
        hdsaddr = 0;
    }
    if (sqsaddr) {
        sceSifFreeIopHeap((void *) sqsaddr);
        sqsaddr = 0;
    }
    if (bdsaddr) {
        sceSifFreeIopHeap((void *) bdsaddr);
        bdsaddr = 0;
    }

    useJAMFILE = sdinit->useJamfile;
    pcmFilename[0] = sdinit->pcmFilename[0];
    pcmFilename[1] = sdinit->pcmFilename[1];
    pcmFilename[2] = sdinit->pcmFilename[2];
    pcmFilename[3] = sdinit->pcmFilename[3];

    hdsaddr = IOP_DataLoad(sdinit->hdsFilename);

    info.hdAddr = hdsaddr;
    strcpy(info.bdName, sdinit->bdsFilename);
    info.spuAddr = spuaddr;
    memcpy(info.hdSize, sdinit->hdsFilesize, sizeof(info.hdSize));
    memcpy(info.bdSize, sdinit->bdsFilesize, sizeof(info.bdSize));

    // NOTE: the original has the names of these two the wrong way round
    printf("- bdsSize     [%d][%d][%d]\n", info.hdSize[0], info.hdSize[1], info.hdSize[2]);
    printf("- hdsSize     [%d][%d][%d]\n", info.bdSize[0], info.bdSize[1], info.bdSize[2]);

    spuaddr += InitJamDataPacket(&info);

    vagaddr = 0;

    sqsaddr = IOP_DataLoad(sdinit->sqsFilename);

    InitSQS(sqsaddr);

    if (sdinit->vgsFilename) {
        VAG_SetAddrSpu((u_int *) spuaddr);
    }

    for (i = 0; sdinit->volJamfile[i] != -1; i++) {
        SND_SetSynthVolume(i, sdinit->volJamfile[i]);
    }

    VAG_CueClear();
    memset(bOnMusic, 0, sizeof(bOnMusic));
}

/*
================
SND_SetSoundMode

Not called, so the mode stays 1
================
*/
void SND_SetSoundMode(int mode)
{
    soundMode = mode;
    ezMidi(0x100, mode);
}

/*
================
SND_GetSoundMode

Not called
================
*/
int SND_GetSoundMode(void)
{
    return soundMode;
}

/*
================
SND_SetSynthVolume
================
*/
void SND_SetSynthVolume(int port, int vol)
{
    sdvol.set = vol;
    sdvol.current = vol;
    sdvol.port = port;
    sdvol.delta = 0;
    sdvol.delta = 0;    // NOTE: twice in the original
    sdvol.after = 0;
    ezMidi(0x90E0, (int) &sdvol);
}

/*
================
SND_FadeSynthVolume

Lets the volume of a port go from curvol to endvol. Not called
================
*/
void SND_FadeSynthVolume(int port, int curvol, int endvol, int delt, int after, int type)
{
    sdvol.set = endvol;
    sdvol.current = curvol;
    sdvol.port = port;
    sdvol.delta = delt;
    sdvol.after = after;
    sdvol.type = type;
    ezMidi(0x90E0, (int) &sdvol);
}

/*
================
SND_SetMidiValue

Not called
================
*/
void SND_SetMidiValue(int port, int value, int category)
{
    sdvol.set = value;
    sdvol.current = value;
    sdvol.port = port;
    sdvol.delta = 0;
    sdvol.after = 0;
    sdvol.type = 0;
    sdvol.chan = 1;
    sdvol.category = category;
    ezMidi(0x90F0, (int) &sdvol);
}

/*
================
SND_FadeMidiValue

Lets a value go from curvol to endvol. category is 0 for the expression (a volume), 1 for the pan and 2 for the pitch bend, by
an enum in the debug info. The callers give the number of a sound effect as port, and category 0
================
*/
void SND_FadeMidiValue(int port, int curvol, int endvol, int delt, int after, int type, int category)
{
    sdvol.set = endvol;
    sdvol.current = curvol;
    sdvol.port = port;
    sdvol.delta = delt;
    sdvol.after = after;
    sdvol.type = type;
    sdvol.chan = 0;
    sdvol.category = category;
    ezMidi(0x90F0, (int) &sdvol);
}

/*
================
SND_PlaySoundParam

Plays sound effect index % 1000 on port index / 1000. A negative velocity or key stands for the usual one
================
*/
void SND_PlaySoundParam(int index, int velocity, int keynumber)
{
    if (keynumber < 0) {
        keynumber = 60;
    }
    if (velocity < 0) {
        velocity = 79;
    }

    soundIndex.index = (unsigned int) index % 1000;
    soundIndex.port = (unsigned int) index / 1000;
    soundIndex.note = keynumber;
    soundIndex.velo = velocity;

    SndQueueSet(1, 0x10C0, (int) &soundIndex, 0);
}

/*
================
SND_PlaySoundParamDirect

The same, but at once: past the queue of commands
================
*/
void SND_PlaySoundParamDirect(int index, int velocity, int keynumber)
{
    printf("INDEX[%d][%d][%d]\n", index, velocity, keynumber);
    if (keynumber < 0) {
        keynumber = 60;
    }
    if (velocity < 0) {
        velocity = 79;
    }

    soundIndex.index = (unsigned int) index % 1000;
    soundIndex.port = (unsigned int) index / 1000;
    soundIndex.note = keynumber;
    soundIndex.velo = velocity;

    ezMidi(0x10C0, (int) &soundIndex);
}

/*
================
SND_PlaySound

Plays a sound effect at the usual volume and pitch
================
*/
void SND_PlaySound(int index)
{
    SND_PlaySoundParam(index, 79, 60);
}

static AFTER_BOX afterBox[16] = { { 0 } };

static int afterBoxCounter = 0;

/*
================
SND_PlaySoundAfter

Has something played after afterflame calls of SND_AfterManage: a sound effect if command is 0, sequence index if it is 1.
The 16 entries are used in turn, so a new request may replace one that still waits
================
*/
void SND_PlaySoundAfter(int command, int index, int afterflame, int velocity, int note)
{
    afterBox[afterBoxCounter].command = command;
    afterBox[afterBoxCounter].index = index;
    afterBox[afterBoxCounter].afterflame = afterflame;
    afterBox[afterBoxCounter].velocity = velocity;
    afterBox[afterBoxCounter].note = note;

    printf("afterBoxCounter[%d]", afterBoxCounter);

    if (++afterBoxCounter >= 16) {
        afterBoxCounter = 0;
    }
}

/*
================
SND_StopSound
================
*/
void SND_StopSound(int index)
{
    soundIndex.index = (unsigned int) index % 1000;
    soundIndex.port = (unsigned int) index / 1000;

    SndQueueSet(1, 0x10D0, (int) &soundIndex, 0);
}

/*
================
SND_PlayMusic

Plays a sequence. loop isn't used
================
*/
void SND_PlayMusic(int index, int loop)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    lastPlayingMusicIndex = index;

    soundIndex.index = index;
    soundIndex.port = useJAMFILE[index];

    SndQueueSet(1, 0x1000, (int) &soundIndex, 1);

    loop = 0;    // NOTE: the original sets it and never uses it

    bOnMusic[index] = TRUE;
}

/*
================
SND_StopMusic

Stops a sequence if it is playing
================
*/
void SND_StopMusic(int index)
{
    if (lastPlayingMusicIndex == index) {
        lastPlayingMusicIndex = -1;
    }

    if (bOnMusic[index] == FALSE) {
        return;
    }

    soundIndex.index = index;
    soundIndex.port = useJAMFILE[index];
    SndQueueSet(1, 0x1020, (int) &soundIndex, 1);

    bOnMusic[index] = FALSE;
}

/*
================
SND_StopMusicLast

Not called
================
*/
void SND_StopMusicLast(void)
{
    if (lastPlayingMusicIndex != -1) {
        SND_StopMusic(lastPlayingMusicIndex);
    }
}

/*
================
SND_GetMusicIndexLast

Not called
================
*/
int SND_GetMusicIndexLast(void)
{
    return lastPlayingMusicIndex;
}

/*
================
SND_CloseMusicPcm

Stops the stream and closes its file
================
*/
void SND_CloseMusicPcm(void)
{
    int cnt = 1;

    if (pcmAlive == 1) {
        printf("CLOSE\n");
        SND_StopMusicPcm(0);

        printf("CLOSE\n");

        ezBgm(cnt | 0x30, 0);

        pcmAlive = 0;
        pcmActive = 0;
    }
}

/*
================
SND_InitMusicPcm

Opens stream index of the loaded set. The driver answers with its size, and with bit 0 set for stereo
================
*/
void SND_InitMusicPcm(int index)
{
    int cnt = 1;
    int info;

    strcpy(filename, pcmFilename[index]);

    MAGSYS_ConvCdFname(filename, 1);

    SND_CloseMusicPcm();

    pcmAlive = 1;
    info = ezBgm(cnt | 0x8020, (int) filename);
    printf("wav:%1d %s %d byte(body)", cnt, filename, info & ~1);
    if ((info & 1) == 0) {
        printf("mono \n");
        ezBgm(cnt | 0x8000, 0x3FC00);
        ezBgm(cnt | 0x80C0, 18);
    } else {
        printf("stereo \n");

        ezBgm(cnt | 0x80C0, 2);
    }
}

/*
================
SND_PlayMusicPcm

Opens a stream and plays it, with volume 0x23FF left and right
================
*/
void SND_PlayMusicPcm(int index)
{
    int cnt = 1;

    SND_InitMusicPcm(index);
    pcmActive = 1;
    printf("PLAY\n");

    ezBgm(cnt | 0x40, 0);
    ezBgm(cnt | 0x80, 0x23FF23FF);
    ezBgm(cnt | 0x50, 0);

    printf("EzBGM start!\n");
}

/*
================
SND_StopMusicPcm

Stops the stream that is playing, whatever index says. Returns 0 if there is none
================
*/
int SND_StopMusicPcm(int index)
{
    int cnt = 1;

    if (pcmActive && pcmAlive) {
        pcmActive = 0;

        printf("STOP\n");

        ezBgm(cnt | 0x80, 0);
        ezBgm(cnt | 0x60, 0);

        return 1;
    } else {
        return 0;
    }
}

/*
================
SND_ResetAfterBox

Drops what SND_PlaySoundAfter has requested
================
*/
void SND_ResetAfterBox(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        afterBox[i].command = 0;
        afterBox[i].index = 0;
        afterBox[i].afterflame = 0;
        afterBox[i].velocity = 0;
        afterBox[i].note = 0;
    }
}

/*
================
SND_AfterManage

Counts the waiting entries down by one and plays those whose time is up
================
*/
void SND_AfterManage(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (afterBox[i].afterflame > 0) {
            afterBox[i].afterflame--;
            if (afterBox[i].afterflame == 0) {
                switch (afterBox[i].command) {
                case 0:
                    SND_PlaySoundParam(afterBox[i].index, afterBox[i].velocity, afterBox[i].note);
                    break;
                case 1:
                    SND_PlayMusic(afterBox[i].index, 1);
                    break;
                }
            }
        }
    }
}

/*
================
SND_Manage

Keeps the sounds going; to be called for every picture
================
*/
void SND_Manage(void)
{
    SndQueueExec();

    SND_AfterManage();

    VAG_Manage();
}

/*
================
QuitSoundSystem

Not called
================
*/
void QuitSoundSystem(void)
{
    int cnt = 0;

    ezBgm(cnt | 0x10, 0);
}
