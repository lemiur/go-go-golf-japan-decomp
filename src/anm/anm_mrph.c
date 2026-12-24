// anm_mrph.c -- plays changes of shape of the models, through RenderWare's morph plug-in. Nothing in the game calls it
//
// mwork has the state of 24 objects, by the same numbers as anm_play_tod_work in anm.c. An object's number is that of its interpolator, too.

#include "common.h"

MORPH_WORK mwork[24];

/*
================
anm_MrphCallBack

RenderWare calls it at the end of an interpolation. With revrse set the way back follows: the two targets change places
================
*/
static RwReal anm_MrphCallBack(RpAtomic *atomic, RwReal position)
{
    int cur;
    RpGeometry *geo;
    RpMorphInterpolator *inter;

    cur = RpMorphAtomicGetCurrentInterpolator(atomic);
    if (cur >= 0 && cur < 24) {
        if (mwork[cur].revrse && !mwork[cur].nowrev) {
            geo = RpAtomicGetGeometry(atomic);
            inter = RpMorphAtomicGetInterpolator(atomic, cur);
            RpMorphGeometrySetInterpolator(geo, cur, inter->endMorphTarget, inter->startMorphTarget, inter->recipTime);

            return 0.0f;
        } else {
            mwork[cur].endflg = TRUE;
            return position;
        }
    } else {
        printf("undefined object number %d\n", cur);
        return 0.0f;
    }
}

/*
================
ANM_MrphClearData
================
*/
void ANM_MrphClearData(void)
{
    int i;
    MORPH_WORK *mw;

    for (i = 0; i < 24; i++) {
        mw = &mwork[i];
        mw->clump = NULL;
        mw->atomic = NULL;
        mw->inter = NULL;
        mw->target = 0;
        mw->revrse = FALSE;
        mw->nowrev = FALSE;
        mw->endflg = FALSE;
    }
}

/*
================
anm_MrphInitialCB

data points to the object's number. BUG: geo is never set; the interpolators are made for whatever is in its place on the stack
================
*/
RpAtomic *anm_MrphInitialCB(RpAtomic *atomic, void *data)
{
    int nTmdIndex;
    MORPH_WORK *mpointer;
    RpGeometry *geo;
    RpMorphInterpolator *inter;    // unused in the original as well: the debug info and the stack frame have it

    nTmdIndex = *(int *) data;
    mpointer = &mwork[nTmdIndex];
    mpointer->atomic = atomic;

    RpMorphGeometryCreateInterpolators(geo, nTmdIndex + 1);
    RpMorphGeometrySetInterpolator(geo, nTmdIndex, 0, 1, 1.0f);
    RpMorphGeometrySetNextInterpolator(geo, nTmdIndex, nTmdIndex);
    RpMorphAtomicSetCurrentInterpolator(atomic, nTmdIndex);
    RpMorphGeometrySetCallBack(geo, anm_MrphCallBack);
    mpointer->inter = RpMorphAtomicGetInterpolator(atomic, nTmdIndex);
    RpMorphAtomicSetTime(atomic, 0.0f);

    return atomic;
}

/*
================
ANM_MrphInitializeWork
================
*/
void ANM_MrphInitializeWork(int nTmdIndex, RpClump *clump)
{
    MORPH_WORK *mp;

    mp = &mwork[nTmdIndex];
    mp->clump = clump;
    mp->target = 0;
    mp->revrse = FALSE;
    mp->endflg = FALSE;
    RpClumpForAllAtomics(clump, anm_MrphInitialCB, &nTmdIndex);
}

/*
================
ANM_MrphGetPlayIdx

Returns the object's own number if it goes to this target, else -1
================
*/
int ANM_MrphGetPlayIdx(int nTmdIndex, int target)
{
    if (mwork[nTmdIndex].target == target) {
        return nTmdIndex;
    } else {
        return -1;
    }
}

/*
================
ANM_MrphGetPlayingID

Returns the target that the object goes to
================
*/
int ANM_MrphGetPlayingID(int nTmdIndex)
{
    return mwork[nTmdIndex].target;
}

/*
================
ANM_MrphPlay

Goes one field further towards target, or starts on the way there, from the last one's end, if the object goes to another one
================
*/
void ANM_MrphPlay(int nTmdIndex, int target, RwReal time)
{
    MORPH_WORK *mworkpointer;
    RpGeometry *geo;

    mworkpointer = &mwork[nTmdIndex];
    if (ANM_MrphGetPlayIdx(nTmdIndex, target) == -1) {
        geo = RpAtomicGetGeometry(mworkpointer->atomic);
        RpMorphGeometrySetInterpolator(geo, nTmdIndex, mworkpointer->inter->endMorphTarget, target, time);

        mworkpointer->target = target;
        mworkpointer->revrse = FALSE;
        mworkpointer->endflg = FALSE;
        RpMorphAtomicSetTime(mworkpointer->atomic, 0.0f);
    } else {
        RpMorphAtomicAddTime(mworkpointer->atomic, 1.0f / 60.0f);
    }
}

/*
================
ANM_MrphPlayTime

Shows the object on its way to target at the time ttime
================
*/
void ANM_MrphPlayTime(int nTmdIndex, int target, RwReal time, RwReal ttime)
{
    MORPH_WORK *mworkpointer;
    RpGeometry *geo;

    mworkpointer = &mwork[nTmdIndex];

    geo = RpAtomicGetGeometry(mworkpointer->atomic);
    RpMorphGeometrySetInterpolator(geo, nTmdIndex, mworkpointer->inter->endMorphTarget, target, time);
    mworkpointer->target = target;
    mworkpointer->revrse = FALSE;
    mworkpointer->endflg = FALSE;
    RpMorphAtomicSetTime(mworkpointer->atomic, ttime);
}

/*
================
ANM_MrphPlayReverse

The same as ANM_MrphPlay: neither of them sets revrse
================
*/
void ANM_MrphPlayReverse(int nTmdIndex, int target, RwReal time)
{
    MORPH_WORK *mworkpointer;
    RpGeometry *geo;

    mworkpointer = &mwork[nTmdIndex];
    if (ANM_MrphGetPlayIdx(nTmdIndex, target) == -1) {
        geo = RpAtomicGetGeometry(mworkpointer->atomic);
        RpMorphGeometrySetInterpolator(geo, nTmdIndex, mworkpointer->inter->endMorphTarget, target, time);

        mworkpointer->target = target;
        mworkpointer->revrse = FALSE;
        mworkpointer->endflg = FALSE;
        RpMorphAtomicSetTime(mworkpointer->atomic, 0.0f);
    } else {
        RpMorphAtomicAddTime(mworkpointer->atomic, 1.0f / 60.0f);
    }
}

/*
================
ANM_MrphIsEnd3
================
*/
BOOL ANM_MrphIsEnd3(int nIdx)
{
    return mwork[nIdx].endflg;
}

/*
================
ANM_MrphIsEnd

Sets the object back to the start first
================
*/
BOOL ANM_MrphIsEnd(int nIdx)
{
    RpMorphAtomicSetTime(mwork[nIdx].atomic, 0.0f);
    return mwork[nIdx].endflg;
}
