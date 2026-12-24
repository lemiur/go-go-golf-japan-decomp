// snd_que.c -- the queue of commands to the sound drivers. One goes out with each picture

#include "common.h"

static SNDQUEUE queue[2][64] = { { { { 0 } } } };    // by priority: 0 goes first. An entry whose idFunc is IDFUNC_NONE is free
static SNDQUEUE q_tmp;

/*
================
PushQueue

Puts a copy of q0 in the first free entry of q. Returns 0 if there is none
================
*/
static int PushQueue(SNDQUEUE *q, SNDQUEUE *q0)
{
    int i;

    for (i = 0; i < 64; i++, q++) {
        if (q->idFunc == IDFUNC_NONE) {
            *q = *q0;
            return 1;
        }
    }
    return 0;
}

/*
================
PopQueue

Takes the first entry out of q into q0. Returns 0 if q is empty
================
*/
static int PopQueue(SNDQUEUE *q, SNDQUEUE *q0)
{
    int i;

    if (q->idFunc == IDFUNC_NONE) {
        return 0;
    }
    *q0 = *q;
    for (i = 0; i < 63; i++, q++) {
        *q = *(q + 1);
    }
    q->idFunc = IDFUNC_NONE;
    return 1;
}

/*
================
ExecQueue

Sends an entry to its driver: ezMidi, which gets the address of the data, or ezBgm
================
*/
static int ExecQueue(SNDQUEUE *q)
{
    switch (q->idFunc) {
    case IDFUNC_EZMIDI:
        return ezMidi(q->command, (int) q->data);
        break;
    case IDFUNC_EZBGM:
        return ezBgm(q->command, q->status);
        break;
    }
    return 0;
}

/*
================
SndQueueInit

Empties the queues. Only the commands that stop music (0x1020) or a sound (0x10D0) are still sent
================
*/
void SndQueueInit(void)
{
    int i;
    int j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 64; j++) {
            if (queue[i][j].idFunc == IDFUNC_EZMIDI && (queue[i][j].command == 0x1020 || queue[i][j].command == 0x10D0)) {
                q_tmp = queue[i][j];
                ExecQueue(&q_tmp);
                sceGsSyncV(0);
                sceGsSyncV(0);
                sceGsSyncV(0);
                sceGsSyncV(0);
            }
            queue[i][j].idFunc = IDFUNC_NONE;
        }
    }
}

/*
================
SndQueueSet

Puts a command in queue prio. status is the address of its data, of which 16 bytes are copied: the caller may change its
own at once. With IDFUNC_EZBGM, status would be a value instead, but nothing uses that. A full queue drops the command
================
*/
void SndQueueSet(int idFunc, int command, int status, int prio)
{
    SNDQUEUE q;

    if (prio < 0) {
        prio = 0;
    }
    if (prio >= 2) {
        prio = 1;
    }

    q.idFunc = idFunc;
    q.command = command;
    q.status = status;
    memcpy(q.data, (void *) status, sizeof(q.data));

    PushQueue(queue[prio], &q);
}

/*
================
SndQueueExec

Sends the next command, one with each call
================
*/
void SndQueueExec(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (PopQueue(queue[i], &q_tmp)) {
            ExecQueue(&q_tmp);
            break;
        }
    }
}
