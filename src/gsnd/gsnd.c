// gsnd.c -- the game's side of the sound: its data files, effects, music and the players' voices
//
// The number of a sound effect is its bank * 1000 plus its place there. sename has the names of many of them as text.
// Bank 0 is the shot and the ball, 2 menus and voices, 3 the crowd and the birds; bank 1 has no names. opening/ loads
// another file, in which the numbers mean other sounds. Sequences are the driver's music files and have numbers of their own.

#include "common.h"

#define SHHN_SQS "cdrom0:/sound/jamdata/golfplay.sqs"    // our name. The sequences for golfshhn: the course's own
#define SHHN_VGS NULL                                    // our name. No commentary there

static int gsnd_sound_flag[5] = { 0 };
static char *pcmFileName[] =
        { "cdrom0:/sound/data/play1.int", "cdrom0:/sound/data/play2.int", "cdrom0:/sound/data/play3.int" };
static int sizeBDS2[] = { 215856, 0 };
static int sizeHDS2[] = { 5424, 0 };
// the volume of each bank, -1 at the end, and for each sequence the bank that it plays
static int volJamfile2[] = { 254, -1 };
static int useJamfile2[] = { 0 };
static int sizeBDS1[] = { 1377280, 847280, 781744, 304400, 0 };
static int sizeHDS1[] = { 19696, 9808, 8448, 1760, 0 };
static int volJamfile1[] = { 255, 255, 255, 255, -1 };
static int useJamfile1[] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2 };
// the sequence for a shot, by the place where the club met the ball and by the power: see GSND_PlayShotAfter
short ImpactSETbl[][3] = {
    { 9, 10, 11 },
    { 3, 4, 5 },
    { 12, 13, 14 },
    { 0, 1, 2 },
    { 6, 7, 8 }
};

/*
================
GSND_InitSystem
================
*/
void GSND_InitSystem(int mode, int mastervol)
{
    SND_InitSystem(mode, mastervol);
}

/*
================
GSND_InitData

Loads the sound data for a stage: 0 is the course, 1 the menus of opening/
================
*/
void GSND_InitData(int stage)
{
    SOUND_INITDATA_PARAM sdinit;
    char sqsFname[128];
    char bdsFname[128];
    char hdsFname[128];
    char vgsFname[128];

    printf("GSND> Init Data...\n");

    switch (stage) {
    case 0:
        strcpy(hdsFname, "cdrom0:/sound/jamdata/golfplay.hds");
        MAGSYS_ConvCdFname(hdsFname, 1);
        sdinit.hdsFilename = hdsFname;
        printf("GSND> Hds...(%s)(%s)\n", hdsFname, sdinit.hdsFilename);

        strcpy(bdsFname, "cdrom0:/sound/jamdata/golfplay.bds");
        MAGSYS_ConvCdFname(bdsFname, 1);
        sdinit.bdsFilename = bdsFname;
        printf("GSND> Bds...(%s)(%s)\n", bdsFname, sdinit.bdsFilename);

        strcpy(sqsFname, "cdrom0:/sound/jamdata/golfplay.sqs");
        MAGSYS_ConvCdFname(sqsFname, 1);
        sdinit.sqsFilename = sqsFname;
        printf("GSND> Sqs...(%s)(%s)\n", sqsFname, sdinit.sqsFilename);

        strcpy(vgsFname, "\\SOUND\\DATA\\GOLFENG2.VGS;1");
        sdinit.vgsFilename = vgsFname;

        sdinit.useJamfile = useJamfile1;
        sdinit.volJamfile = volJamfile1;
        sdinit.pcmFilename[0] = pcmFileName[0];
        sdinit.pcmFilename[1] = pcmFileName[1];
        sdinit.pcmFilename[2] = pcmFileName[2];
        sdinit.bdsFilesize = sizeBDS1;
        sdinit.hdsFilesize = sizeHDS1;
        break;
    case 1:
        strcpy(hdsFname, "cdrom0:/sound/jamdata/golfshhn.hds");
        MAGSYS_ConvCdFname(hdsFname, 1);
        sdinit.hdsFilename = hdsFname;
        printf("GSND> Hds...(%s)(%s)\n", hdsFname, sdinit.hdsFilename);

        strcpy(bdsFname, "cdrom0:/sound/jamdata/golfshhn.bds");
        MAGSYS_ConvCdFname(bdsFname, 1);
        sdinit.bdsFilename = bdsFname;
        printf("GSND> Bds...(%s)(%s)\n", bdsFname, sdinit.bdsFilename);

        if (SHHN_SQS) {
            strcpy(sqsFname, SHHN_SQS);
            MAGSYS_ConvCdFname(sqsFname, 1);
            sdinit.sqsFilename = sqsFname;
            printf("GSND> Sqs...(%s)(%s)\n", sqsFname, sdinit.sqsFilename);
        } else {
            sdinit.sqsFilename = NULL;
        }

        if (SHHN_VGS) {
            strcpy(vgsFname, SHHN_VGS);
            sdinit.vgsFilename = vgsFname;
        } else {
            sdinit.vgsFilename = NULL;
        }

        sdinit.useJamfile = useJamfile2;
        sdinit.volJamfile = volJamfile2;
        sdinit.pcmFilename[0] = pcmFileName[0];
        sdinit.pcmFilename[1] = pcmFileName[1];
        sdinit.pcmFilename[2] = pcmFileName[2];
        sdinit.bdsFilesize = sizeBDS2;
        sdinit.hdsFilesize = sizeHDS2;
        break;
    }
    SND_InitData(&sdinit);
    printf("GSND> InitData...End\n");
}

/*
================
GSND_PlaySe
================
*/
void GSND_PlaySe(int index)
{
    if (index < 0) {
        return;
    }

    SND_PlaySound(index);
}

/*
================
GSND_PlaySeParam

A negative velocity or key stands for the usual one
================
*/
void GSND_PlaySeParam(int index, int velocity, int keynumber)
{
    if (keynumber < 0) {
        keynumber = 60;
    }
    if (velocity < 0) {
        velocity = 79;
    }
    SND_PlaySoundParam(index, velocity, keynumber);
}

/*
================
GSND_PauseSe

With sw set, stops the sounds that go on by themselves. It doesn't start them again. Not called
================
*/
void GSND_PauseSe(int sw)
{
    if (sw) {
        GSND_StopSe(SS_FLYFAR);
        GSND_StopSe(SS_KOROKORO);
        GSND_StopSe(SS_FUCHI);
    }
}

/*
================
GSND_StopSe
================
*/
void GSND_StopSe(int index)
{
    SND_StopSound(index);
}

/*
================
GSND_PlaySequence

loop isn't used in the end: see SND_PlayMusic
================
*/
void GSND_PlaySequence(int index, int loop)
{
    SND_PlayMusic(index, loop);
}

/*
================
GSND_StopSequence

Not called
================
*/
void GSND_StopSequence(int index)
{
    int port;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    SND_StopMusic(index);
}

int previndex = 0;    // nothing uses it

/*
================
GSND_StopBgm

Each of the three courses has its own stream. There is no file for course 3 (PCM_SHUHEN_TITTLE)
================
*/
void GSND_StopBgm(int coursenum)
{
    int index;

    switch (coursenum) {
    case 0:
        index = PCM_HOLE1;
        break;
    case 1:
        index = PCM_HOLE2;
        break;
    case 2:
        index = PCM_HOLE3;
        break;
    case 3:
        index = PCM_SHUHEN_TITTLE;
        break;
    default:
        index = PCM_HOLE1;
        break;
    }

    SND_StopMusicPcm(index);
}

/*
================
GSND_PlayBgm
================
*/
void GSND_PlayBgm(int coursenum)
{
    int index;

    switch (coursenum) {
    case 0:
        index = PCM_HOLE1;
        break;
    case 1:
        index = PCM_HOLE2;
        break;
    case 2:
        index = PCM_HOLE3;
        break;
    case 3:
        index = PCM_SHUHEN_TITTLE;
        break;
    default:
        index = PCM_HOLE1;
        break;
    }

    SND_PlayMusicPcm(index);
}

/*
================
GSND_PlayHolePre

On course 0, starts the birds and sets their volume to go from 0 to 0. hole isn't used
================
*/
void GSND_PlayHolePre(int course, int hole)
{
    switch (course) {
    case 0:
        GSND_PlaySeParam(SS_BIRDS, 127, 60);
        SND_FadeMidiValue(SS_BIRDS, 0, 0, 1, 0, 0, 0);
        break;
    case 1:
        break;
    case 2:
        break;
    }
}

/*
================
GSND_PlayHolePost
================
*/
void GSND_PlayHolePost(int course, int hole)
{
    switch (course) {
    case 0:
        GSND_StopSe(SS_BIRDS);
        break;
    case 1:
        break;
    case 2:
        break;
    }
}

/*
================
GSND_Term

Leaves a hole: stops the birds and drops all sounds that wait
================
*/
void GSND_Term(int course, int hole)
{
    switch (course) {
    case 0:
        GSND_StopSe(SS_BIRDS);
        break;
    case 1:
        break;
    case 2:
        break;
    }

    SndQueueInit();
    SND_ResetAfterBox();
}

/*
================
GSND_PlaySwing

The sound of the club in the air, by the power. frame isn't used
================
*/
void GSND_PlaySwing(int frame, float power)
{
    if (power > 0.9f) {
        GSND_PlaySe(SS_SWING_L);
    } else if (power > 0.7f) {
        GSND_PlaySe(SS_SWING_M);
    } else {
        GSND_PlaySe(SS_SWING_S);
    }
}

/*
================
GSND_PlayShotAfter

Has a sequence played after the shot, chosen by the place where the club met the ball and by the power, if the ball goes
further than 70.
BUG: power is an int and loses its fraction, so topposi is only ever 0 or 2
================
*/
void GSND_PlayShotAfter(Plyr *plyr)
{
    int index;
    int x;
    int y;
    int club;
    int power;
    int topposi;
    int ball;
    float dist;

    x = (int) plyr->swing.hitpos.x;
    y = (int) plyr->swing.hitpos.y;
    club = plyr->swing.club;
    power = (int) plyr->swing.power;
    switch (x) {
    case -2:
    case -1:
        ball = 0;
        break;
    case 1:
    case 2:
        ball = 2;
        break;
    case 0:
        switch (y) {
        case -2:
        case -1:
            ball = 4;
            break;
        case 1:
        case 2:
            ball = 1;
            break;
        case 0:
            ball = 3;
            break;
        }
    }
    if (power >= 0.99f) {
        topposi = 0;
    } else if (power >= 0.9f) {
        topposi = 0;
    } else if (power > 0.8f) {
        topposi = 1;
    } else if (power > 0.7f) {
        topposi = 1;
    } else {
        topposi = 2;
    }

    if (plyr->ball.shot_attr == L_BUNKER) {
        GSND_PlaySeParam(SS_BUNKER_SHOT, 127, 60);
    }

    if (club != CLUB_PUTTER) {
        dist = (int) UTL_GetDistance(&plyr->ball.shot_p, &plyr->ball.stop_p);

        if (dist > 70.0f) {
            index = ImpactSETbl[ball][topposi];
            SND_PlaySoundAfter(1, index, 4, 0, 0);    // 1: index is a sequence
        }
    }
}

// for each player: when the shot is decided, as the downswing starts and at the impact. -1: silent
static int PlyrVoice[7][3] = {
    { 2016, 2017, 2018 },    // Arashi
    { -1, 2025, 2026 },      // Shingo
    { 2029, 2030, 2031 },    // Reiko
    { -1, 2021, 2022 },      // Rikiya
    { -1, 2019, 2020 },      // Kanzo
    { -1, 2027, -1 },        // Lily
    { -1, 2023, 2024 }       // Warren
};

/*
================
GSND_PlayPlyrVoice

Says what the player has to say at a point of the swing (see PlyrVoice). Nothing for the putter
================
*/
void GSND_PlayPlyrVoice(Plyr *plyr, int timing)
{
    int index;

    if (plyr->swing.club == CLUB_PUTTER) {
        return;
    }

    if (timing >= 0 && timing < 3) {
        index = PlyrVoice[plyr->pd->no][timing];
        if (timing == GSND_VOICE_TIMING_IMPACT) {
            GSND_StopSe(PlyrVoice[plyr->pd->no][GSND_VOICE_TIMING_SWING]);
        }
        GSND_PlaySe(index);
    }
}

/*
================
GSND_BallStop

Stops the sound of the rolling ball and lets the birds fade from 127 to 0
================
*/
void GSND_BallStop(void)
{
    GSND_StopSe(SS_KOROKORO);

    SND_FadeMidiValue(SS_BIRDS, 127, 0, 1, 50, 0, 0);
}

/*
================
GSND_Manage

Keeps the sounds going; main/main.c calls it for every picture
================
*/
void GSND_Manage(void)
{
    SND_Manage();
}

static int ctgnum[] = { VABFILE1_NUM, 1000, 2032, 3008 };

char *sename[4][39] = {
    {
        "SS_BACKSWING_M", "SS_BACKSWING_L", "SS_SWING_L", "SS_SWING_M", "SS_SWING_S", "SS_1W_L", "SS_1W_M",
        "SS_1W_S", "SS_5I_L", "SS_5I_M", "SS_5I_S", "SS_9I_L", "SS_9I_M", "SS_9I_S", "SS_PATTING", "SS_KOROKORO",
        "SS_FUCHI", "SS_CHUCKDAN_HIGH", "SS_ROUGH", "SS_BANKER1", "SS_WATER1", "SS_ROCK", "SS_ASPHALT", "SS_MIKI",
        "SS_LEAF", "SS_PIN", "SS_SPINNEARL", "SS_SPINNEARH", "SS_SPIN", "SS_FLYNEAR", "SS_FLYLOW", "SS_FLYHIGH",
        "SS_FLYGO", "SS_FLYFAR", "SS_FLYCOME", "SS_DROP", "SS_FLYCOME2", "SS_IMPACT", NULL
    },
    { NULL },
    {
        "SS_ENTER", "SS_CHOICE_CLUB", "SS_CHANGE_TOP", "SS_CHANGE_DIRECT", "SS_TAMASUGI", "SS_SCROLL_UP",
        "SS_SCROLL_DOWN", "SS_TOPPOSI", "SS_OVERSWING", "SS_POPUP_IN", "SS_POPUP_OUT", "SS_POPUP", "SS_CAMERA"
    },
    {
        "SS_ZAWAMEKI", "SS_NICESHOT", "SS_NORMSHOT", "SS_ZANNEN", "SS_HARDBLOW", "SS_NORMBLOW", "SS_SOFTBLOW",
        "SS_BIRDS"
    }
};

static int prev_ctg_no = 0;

static int prev_se_no = 0;

/*
================
GSND_DebugSeMenu

Plays any sound effect with the pad: left and right change the bank, up and down the sound, circle plays it. Not
called.
BUG: ctgnum counts banks 2 and 3 from 0 instead of from 2000 and 3000, so the numbers run far past the end of sename
================
*/
void GSND_DebugSeMenu(void)
{
    int se_no = 0;
    int ctg_no = 0;

    while (1) {
        IPT_Exec();
        if (IPT_dbg_pad2->btn_r & 0x2000) {
            if (++ctg_no >= 4) {
                ctg_no = 0;
            }
            se_no = 0;
        } else if (IPT_dbg_pad2->btn_r & 0x8000) {
            if (--ctg_no < 0) {
                ctg_no = 3;
            }
            se_no = 0;
        }

        if (IPT_dbg_pad2->btn_r & 0x1000) {
            if (++se_no == ctgnum[ctg_no]) {
                se_no = 0;
            }
        } else if (IPT_dbg_pad2->btn_r & 0x4000) {
            if (--se_no < 0) {
                se_no = ctgnum[ctg_no] - 1;
            }
        }

        if (IPT_dbg_pad2->btn_r & 0x20) {
            GSND_PlaySe(ctg_no * 1000 + se_no);
        }

        if (prev_ctg_no != ctg_no || prev_se_no != se_no) {
            printf("sename[%s]\n", sename[ctg_no][se_no]);
        }

        prev_ctg_no = ctg_no;
        prev_se_no = se_no;

        SndQueueExec();
        UTL_WaitVSync(1);
    }
}

/*
================
GSND_ResetSoundFlag
================
*/
void GSND_ResetSoundFlag(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        gsnd_sound_flag[i] = 0;
    }
}

/*
================
GSND_SetSoundFlag

Not called, so the flags stay 0
================
*/
void GSND_SetSoundFlag(int idx, int val)
{
    gsnd_sound_flag[idx] = val;
}

/*
================
GSND_GetSoundFlag
================
*/
int GSND_GetSoundFlag(int idx)
{
    return gsnd_sound_flag[idx];
}
