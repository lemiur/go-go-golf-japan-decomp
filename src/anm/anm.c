// anm.c -- plays the animations of the players' models, through RenderWare's animation plug-in
//
// There are 24 objects, three for each of eight players: the model (0 to 7), its translucent copy (8 to 15) and the one for the
// shadow (16 to 23). anm_play_tod_work says which sequence an object plays and how far it is; endflg is set at the sequence's end.

#include "common.h"

RwInt32 anm_num_sequences = 0;
static RwChar *anm_sequences[128];
RwChar anm_name[24][12][16];
HOBJECTDATA anm_hobject[24];
TodWork anm_play_tod_work[24];
BOOL ANM_obj_disp_flg[24];
BOOL ANM_obj_disp_flg2[24];
static RpClump *aclump;

/*
================
anm_ClumpAddSequence

data is the clump
================
*/
static RpAnimSequence *anm_ClumpAddSequence(RpAnimSequence *animSequence, void *data)
{
    RpAnimClumpAddSequence(data, RpAnimSequenceGetName(animSequence), NULL, NULL);

    return animSequence;
}

/*
================
anm_ClumpForAllFramesAddSequencesCallBack
================
*/
static RwFrame *anm_ClumpForAllFramesAddSequencesCallBack(RwFrame *frame, void *data)
{
    RpAnimFrameForAllSequences(frame, anm_ClumpAddSequence, data);
    RwFrameForAllChildren(frame, anm_ClumpForAllFramesAddSequencesCallBack, data);
    return frame;
}

/*
================
ANM_ClumpForAllFramesAddSequences

Makes the sequences of the clump's frames known to the clump
================
*/
RpClump *ANM_ClumpForAllFramesAddSequences(RpClump *clump)
{
    if (clump) {
        RwFrameForAllChildren(RpClumpGetFrame(clump), anm_ClumpForAllFramesAddSequencesCallBack, clump);
        return clump;
    }
    return NULL;
}

/*
================
anm_InitBlendSequenceCallBack
================
*/
static RwFrame *anm_InitBlendSequenceCallBack(RwFrame *frame, void *data)
{
    RpAnimSequence *endAnimSequence;
    RpAnimSequence *rotSeq;
    RpAnimSequence *transSeq;
    RwChar *dstSeqName;
    RwChar *blendSeqName;

    dstSeqName = ((RwChar **) data)[0];
    blendSeqName = ((RwChar **) data)[1];

    rotSeq = RpAnimFrameGetRotationSequence(frame, blendSeqName);
    if (rotSeq) {
        RpQuat quat;

        RtQuatConvertFromMatrix(&quat, RwFrameGetMatrix(frame));
        RpAnimSequenceSetRotateKey(rotSeq, 0, &quat);

        endAnimSequence = RpAnimFrameGetRotationSequence(frame, dstSeqName);
        if (endAnimSequence) {
            RpRotateKey *rotKey;

            rotKey = RpAnimSequenceGetRotateKey(endAnimSequence, 0);
            RpAnimSequenceSetRotateKey(rotSeq, 1, rotKey);
        } else {
            RpQuat quat;

            RtQuatConvertFromMatrix(&quat, RwFrameGetMatrix(frame));
            RpAnimSequenceSetRotateKey(rotSeq, 1, &quat);
        }
    }

    transSeq = RpAnimFrameGetTranslationSequence(frame, blendSeqName);
    if (transSeq) {
        RpAnimSequenceSetTranslateKey(transSeq, 0, &RwFrameGetMatrix(frame)->pos);

        endAnimSequence = RpAnimFrameGetTranslationSequence(frame, dstSeqName);
        if (endAnimSequence) {
            RpTranslateKey *transKey;

            transKey = RpAnimSequenceGetTranslateKey(endAnimSequence, 0);
            RpAnimSequenceSetTranslateKey(transSeq, 1, transKey);
        } else {
            RpAnimSequenceSetTranslateKey(transSeq, 1, &RwFrameGetMatrix(frame)->pos);
        }
    }

    RwFrameForAllChildren(frame, anm_InitBlendSequenceCallBack, data);

    return frame;
}

/*
================
ANM_InitializeBlendSequence
================
*/
void ANM_InitializeBlendSequence(RpClump *clump, RwChar *dstSeqName, RwChar *blendSeqName)
{
    RwChar *names[2];

    names[0] = dstSeqName;
    names[1] = blendSeqName;
    RwFrameForAllChildren(RpClumpGetFrame(clump), anm_InitBlendSequenceCallBack, names);
}

/*
================
anm_ClumpCreateBlendSequenceCallBack
================
*/
static RwFrame *anm_ClumpCreateBlendSequenceCallBack(RwFrame *frame, void *data)
{
    RpAnimSequence *rotSeq;
    RpAnimSequence *transSeq;

    rotSeq = RpAnimSequenceCreate("blend", rpROTATE, 2, 1);
    transSeq = RpAnimSequenceCreate("blend", rpTRANSLATE, 2, 1);

    RpAnimFrameAddSequence(frame, rotSeq);
    RpAnimSequenceSetInterpolator(rotSeq, 0, 0, 1, 1.0f);
    RpAnimFrameAddSequence(frame, transSeq);
    RpAnimSequenceSetInterpolator(transSeq, 0, 0, 1, 1.0f);
    RwFrameForAllChildren(frame, anm_ClumpCreateBlendSequenceCallBack, NULL);

    return frame;
}

/*
================
ANM_ClumpCreateBlendSequence

Gives every frame a rotation and a translation of one second with the name "blend". Nothing calls it
================
*/
RpClump *ANM_ClumpCreateBlendSequence(RpClump *clump)
{
    RwFrameForAllChildren(RpClumpGetFrame(clump), anm_ClumpCreateBlendSequenceCallBack, NULL);
    return clump;
}

/*
================
anm_BlendSequenceDestroy

data is the frame
================
*/
static RpAnimSequence *anm_BlendSequenceDestroy(RpAnimSequence *animsequence, void *data)
{
    if (!rwstrcmp(RpAnimSequenceGetName(animsequence), "blend")) {
        RpAnimFrameRemoveSequence(data, animsequence);
        RpAnimSequenceDestroy(animsequence);
    }
    return animsequence;
}

/*
================
anm_ClumpDestroyBlendSequenceCallBack
================
*/
static RwFrame *anm_ClumpDestroyBlendSequenceCallBack(RwFrame *frame, void *data)
{
    RpAnimFrameForAllSequences(frame, anm_BlendSequenceDestroy, frame);
    RwFrameForAllChildren(frame, anm_ClumpDestroyBlendSequenceCallBack, NULL);
    return frame;
}

/*
================
ANM_ClumpDestroyBlendSequence

Nothing calls it
================
*/
RpClump *ANM_ClumpDestroyBlendSequence(RpClump *clump)
{
    if (RpAnimClumpRemoveSequence(clump, "blend")) {
        RwFrameForAllChildren(RpClumpGetFrame(clump), anm_ClumpDestroyBlendSequenceCallBack, NULL);
    }

    return clump;
}

/*
================
anm_StopAnimsCallBack
================
*/
static RpAnimClumpSequence *anm_StopAnimsCallBack(RpAnimClumpSequence *animClumpSequence, RwBool active, void *data)
{
    if (active && data) {
        RpAnimClumpStopSequence(data, RpAnimClumpSequenceGetName(animClumpSequence));
    } else {
        return NULL;
    }
    return animClumpSequence;
}

/*
================
ANM_ClumpStopAllSequences

Nothing calls it
================
*/
RpClump *ANM_ClumpStopAllSequences(RpClump *clump)
{
    if (clump) {
        RpAnimClumpForAllSequences(clump, anm_StopAnimsCallBack, clump);
    }
    return clump;
}

/*
================
anm_BranchSequenceCallBack

RenderWare calls it at the end of a sequence. data is the object's TodWork
================
*/
static RpClump *anm_BranchSequenceCallBack(RpClump *clump, RpAnimClumpSequence *animClumpSeq, RwReal pos, void *data)
{
    TodWork *TodWorkPointer;

    TodWorkPointer = data;
    RpAnimClumpStopSequence(clump, TodWorkPointer->mstring);
    TodWorkPointer->endflg = 1;
    return clump;
}

/*
================
anm_SequenceListCreateCallBack

Keeps a copy of the sequence's name in anm_sequences and sets the function for its end. data is the object's TodWork
================
*/
static RpAnimClumpSequence *anm_SequenceListCreateCallBack(RpAnimClumpSequence *animClumpSequence, RwBool active,
        void *data)
{
    static RwChar s[256];    // unused in the original as well: the debug info lists it

    if (anm_num_sequences < 128) {
        RwChar *name;

        name = RpAnimClumpSequenceGetName(animClumpSequence);
        if (rwstrcmp(name, "blend")) {
            int mt;
            RwInt32 len;
            RwChar *s;

            len = rwstrlen(name) + 1;
            mt = MEM_SetType2(MAGSYS_MEMTYPE_ANM);
            s = RwMalloc(len);
            MEM_SetType2(mt);
            rwstrcpy(s, name);
            anm_sequences[anm_num_sequences++] = s;
            animClumpSequence->fpAnimClumpSeqCB = anm_BranchSequenceCallBack;
            animClumpSequence->callBackData = data;
        }
        return animClumpSequence;
    }
    return NULL;
}

/*
================
ANM_SequenceListCreate

Prepares the clump for playing as object number count, and lists the names of its sequences in anm_name, which nothing reads
================
*/
void ANM_SequenceListCreate(RpClump *clump, int count)
{
    RpAnimClumpForAllSequences(clump, anm_SequenceListCreateCallBack, &anm_play_tod_work[count]);
    rwstrcpy(anm_name[count][anm_num_sequences], "end");
    while (anm_num_sequences--) {
        // BUG: the names always go to object 0; only the "end" goes to the right one
        rwstrcpy(anm_name[0][anm_num_sequences], anm_sequences[anm_num_sequences]);
        RwFree(anm_sequences[anm_num_sequences]);
    }
    anm_num_sequences = 0;
}

/*
================
anm_SequenceAddClumpCallBack2

data is the clump
================
*/
static RpAnimSequence *anm_SequenceAddClumpCallBack2(RpAnimSequence *animSequence, void *data)
{
    RpAnimClumpAddSequence(data, RpAnimSequenceGetName(animSequence), NULL, NULL);

    return animSequence;
}

/*
================
anm_SequenceAddClumpCallBack
================
*/
static RwFrame *anm_SequenceAddClumpCallBack(RwFrame *frame, void *data)
{
    RpAnimFrameForAllSequences(frame, anm_SequenceAddClumpCallBack2, aclump);
    RwFrameForAllChildren(frame, anm_SequenceAddClumpCallBack, data);
    return frame;
}

/*
================
ANM_SequenceAddClump

Makes the sequences of sclump's frames known to dclump. Nothing calls it
================
*/
void ANM_SequenceAddClump(RpClump *dclump, RpClump *sclump)
{
    aclump = dclump;
    printf("ANM_SequenceAddClump dest %x source %x\n", dclump, sclump);
    RpAnimClumpAddSequence(dclump, "ready_a", NULL, NULL);
    ANM_ClumpForAllFramesAddSequences(sclump);
    RwFrameForAllChildren(RpClumpGetFrame(sclump), anm_SequenceAddClumpCallBack, sclump);
}

/*
================
anm_TodGetPlayTodIdx

Returns the object's own number if it plays the sequence mname, else -1
================
*/
int anm_TodGetPlayTodIdx(int nTmdIndex, RwChar *mname)
{
    if (!rwstrcmp(anm_play_tod_work[nTmdIndex].mstring, mname)) {
        return nTmdIndex;
    }
    return -1;
}

/*
================
ANM_TodIsEnded3
================
*/
BOOL ANM_TodIsEnded3(int nIdx)
{
    TodWork *TodWorkPointer = &anm_play_tod_work[nIdx];

    return TodWorkPointer->endflg;
}

/*
================
ANM_TodIsEnded

The same, and forgets a sequence that has ended, so that ANM_TodPlay starts it anew. Nothing calls it
================
*/
BOOL ANM_TodIsEnded(int nIdx)
{
    TodWork *TodWorkPointer = &anm_play_tod_work[nIdx];

    if (TodWorkPointer->endflg) {
        TodWorkPointer->mstring = "dummy";
    }
    return TodWorkPointer->endflg;
}

/*
================
ANM_TodRequestFrameNo

Nothing calls it
================
*/
float ANM_TodRequestFrameNo(int nIdx)
{
    return anm_play_tod_work[nIdx].CurrentFrame;
}

/*
================
anm_TodCheckCallBack

Does nothing in the release
================
*/
RpAnimClumpSequence *anm_TodCheckCallBack(RpAnimClumpSequence *animClumpSequence, RwBool active, void *data)
{
    int i;

    i = 0;

    return animClumpSequence;
}

/*
================
ANM_TodPlay
================
*/
int ANM_TodPlay(int nTmdIndex, RwChar *mname)
{
    TodWork *TodWorkPointer;
    RpClump *clump;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    TodWorkPointer = &anm_play_tod_work[nTmdIndex];
    if (anm_TodGetPlayTodIdx(nTmdIndex, mname) == -1) {
        clump = anm_hobject[nTmdIndex].Clumps;
        if (!clump) {
            // nothing under this test in the release
        }

        RpAnimClumpStopSequence(clump, TodWorkPointer->mstring);
        RpAnimClumpStartSequence(clump, mname, TRUE, 0, 0.0f);
        RpAnimClumpForAllSequences(clump, anm_TodCheckCallBack, TodWorkPointer);
        TodWorkPointer->CurrentFrame = 0.0f;
        TodWorkPointer->mstring = mname;
        TodWorkPointer->TmdIndex = nTmdIndex;
        TodWorkPointer->endflg = 0;
    } else {
        clump = anm_hobject[nTmdIndex].Clumps;
        if (!clump) {
            // nothing under this test in the release
        }

        RpAnimClumpAddTime(clump, 1.0f / 60.0f);
    }
    TodWorkPointer->CurrentFrame++;

    return nTmdIndex;
}

/*
================
ANM_TodPlayFrame
================
*/
int ANM_TodPlayFrame(int nTmdIndex, RwChar *mname, float nFrameNo)
{
    TodWork *TodWorkPointer;
    RpClump *clump;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    TodWorkPointer = &anm_play_tod_work[nTmdIndex];
    clump = anm_hobject[nTmdIndex].Clumps;
    if (!clump) {
        // nothing under this test in the release
    }

    RpAnimClumpStopSequence(clump, TodWorkPointer->mstring);
    RpAnimClumpStartSequence(clump, mname, TRUE, 0, nFrameNo / 60.0f);
    RpAnimClumpForAllSequences(clump, anm_TodCheckCallBack, TodWorkPointer);
    TodWorkPointer->CurrentFrame = nFrameNo;
    TodWorkPointer->mstring = mname;
    TodWorkPointer->TmdIndex = nTmdIndex;
    TodWorkPointer->endflg = 0;

    return nTmdIndex;
}

/*
================
ANM_IsTodPlay
================
*/
int ANM_IsTodPlay(int nTmdIndex)
{
    return ANM_obj_disp_flg[nTmdIndex];
}

/*
================
ANM_ShowObject
================
*/
void ANM_ShowObject(int nTmdIndex)
{
    ANM_obj_disp_flg[nTmdIndex] = 1;
}

/*
================
ANM_HideObject
================
*/
void ANM_HideObject(int nTmdIndex)
{
    ANM_obj_disp_flg[nTmdIndex] = ANM_obj_disp_flg2[nTmdIndex] = 0;
}

/*
================
ANM_GetHObject
================
*/
HOBJECTDATA *ANM_GetHObject(int nTmdIndex)
{
    return &anm_hobject[nTmdIndex];
}

/*
================
ANM_ClearObjCoord

Does nothing in the release
================
*/
void ANM_ClearObjCoord(void)
{
}

/*
================
ANM_InitManTod

Sets all objects to playing nothing
================
*/
void ANM_InitManTod(void)
{
    int i;
    TodWork *p;

    ANM_ClearObjCoord();
    for (i = 0; i < 24; i++) {
        p = &anm_play_tod_work[i];
        p->mstring = "dummy";
        p->TmdIndex = i;
        p->endflg = 0;
    }
}
