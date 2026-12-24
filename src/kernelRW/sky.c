// sky.c -- the PlayStation 2 side of RenderWare's sample framework (skeleton.c is the common side), and start and end of
// RenderWare
//
// The names (ps..., rs..., bugWorkAround) and the shape look like the sample framework that came with RenderWare 3 (guess:
// that source wasn't at hand). The `return;` at the end of void functions is the original's: the jumps are there.

#include "common.h"

static int skyTimerHandlerHid = -1;
static unsigned long sweHighCount;
static RwMemoryFunctions bugWorkAround;

/*
================
psWindowSetText

The PlayStation 2 has no window, so this and the next two do nothing
================
*/
void psWindowSetText(RwChar *text)
{
    return;
}

/*
================
psErrorMessage
================
*/
void psErrorMessage(RwChar *message)
{
    return;
}

/*
================
psWarningMessage
================
*/
void psWarningMessage(RwChar *message)
{
    return;
}

/*
================
psCameraShowRaster

Shows the camera's picture without waiting for the vertical blank
================
*/
void psCameraShowRaster(RwCamera *camera)
{
    RwCameraShowRaster(camera, NULL, rwRASTERFLIPDONTWAIT);

    return;
}

/*
================
psDebugMessageHandler

Nobody installs it: the text of RenderWare's debug messages goes nowhere. In the original, 17 lines without code follow the test.
All that shows the test is a jump to the next instruction. An empty `switch (type)` would leave the same
================
*/
void psDebugMessageHandler(RwDebugType type, RwChar *str)
{
    if (0) {
        // nothing under this test in the release
    }
    return;
}

/*
================
TimerHandler

Counts the overflows of timer 0, which has 16 bits, in the upper bits of sweHighCount
================
*/
static int TimerHandler(int ca)
{
    if (ca == INTC_TIM0 && (*T0_MODE & 0x800)) {
        *T0_MODE |= 0x800;    // writing the overflow flag clears it
        sweHighCount += 0x10000;
    }
    return 0;
}

/*
================
psTimer

The time since RWInit in 1/256,000 of a second. Both halves are read twice: if the timer overflowed between the first two, the
second pair is used
================
*/
RwUInt32 psTimer(void)
{
    unsigned long high0;
    unsigned long low0;
    unsigned long high1;
    unsigned long low1;

    high0 = sweHighCount;
    low0 = *T0_COUNT;
    high1 = sweHighCount;
    low1 = *T0_COUNT;

    if (high0 == high1) {
        return ((low0 & 0xFFFF) | high0) / 36;
    } else {
        return ((low1 & 0xFFFF) | high1) / 36;
    }
}

/*
================
psPathnameCreate

Returns a copy of a path with / for \. psPathnameDestroy frees it. Nobody calls it
================
*/
RwChar *psPathnameCreate(RwChar *pathname)
{
    if (pathname) {
        char *dstBuffer;

        dstBuffer = RwOsGetMemoryInterface()->rwmalloc(rwstrlen(pathname) + 1);

        if (dstBuffer) {
            char *charToConvert;

            strcpy(dstBuffer, pathname);

            while ((charToConvert = rwstrchr(dstBuffer, '\\'))) {
                *charToConvert = '/';
            }
        }

        return dstBuffer;
    }
    return NULL;
}

/*
================
psPathnameDestroy
================
*/
void psPathnameDestroy(RwChar *pathname)
{
    if (pathname) {
        RwOsGetMemoryInterface()->rwfree(pathname);
    }
}

/*
================
psPathGetSeparator
================
*/
RwChar psPathGetSeparator(void)
{
    return '/';
}

/*
================
psInitialise

The size before RWInit asks for the video mode. 224 lines are half an NTSC picture
================
*/
RwBool psInitialise(void)
{
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 224;

    return TRUE;
}

/*
================
psTerminate
================
*/
void psTerminate(void)
{
    return;
}

/*
================
psAlwaysOnTop
================
*/
RwBool psAlwaysOnTop(RwBool AlwaysOnTop)
{
    return TRUE;
}

/*
================
psSelectDevice
================
*/
RwBool psSelectDevice(void)
{
    return TRUE;
}

/*
================
private_malloc

Memory that starts at a multiple of 64. The address that malloc returned and the size stand in the two words before it
================
*/
static void *private_malloc(size_t s)
{
    void *newMem;
    void *alignedMem;

    newMem = malloc(s + 64);
    if (newMem) {
        alignedMem = (void *) (((int) newMem + 64) & 0xFFFFFFC0);

        ((void **) alignedMem)[-1] = newMem;
        ((RwUInt32 *) alignedMem)[-2] = s;
    } else {
        alignedMem = NULL;
    }

    return alignedMem;
}

/*
================
private_free
================
*/
static void private_free(void *alignedMem)
{
    free(((void **) alignedMem)[-1]);

    return;
}

/*
================
private_realloc

Always moves the memory, even to make it smaller
================
*/
static void *private_realloc(void *oldMem, size_t newSize)
{
    void *newMem;

    newMem = private_malloc(newSize);
    if (newMem) {
        RwUInt32 oldSize = ((RwUInt32 *) oldMem)[-2];

        if (oldSize < newSize) {
            memcpy(newMem, oldMem, oldSize);
        } else {
            memcpy(newMem, oldMem, newSize);
        }

        private_free(oldMem);
    }

    return newMem;
}

/*
================
private_calloc
================
*/
static void *private_calloc(size_t a, size_t b)
{
    size_t realSize = a * b;
    void *newMem;

    newMem = private_malloc(realSize);
    if (newMem) {
        memset(newMem, 0, realSize);
    }

    return newMem;
}

/*
================
psGetMemoryFunctions

Returns NULL, so RenderWare gets its default functions although the table is filled in. Nobody calls it
================
*/
RwMemoryFunctions *psGetMemoryFunctions(void)
{
    bugWorkAround.rwmalloc = private_malloc;
    bugWorkAround.rwfree = private_free;
    bugWorkAround.rwrealloc = private_realloc;
    bugWorkAround.rwcalloc = private_calloc;

    return NULL;
}

/*
================
psInstallFileSystem
================
*/
RwBool psInstallFileSystem(void)
{
    return FALSE;
}

/*
================
psNativeTextureSupport
================
*/
RwBool psNativeTextureSupport(void)
{
    return TRUE;
}

/*
================
RWInit

Starts timer 0 and RenderWare. Returns 0 when that fails. There is no return statement at the end: the result is what
RsEventHandler says about rsCAMERASIZE
================
*/
int RWInit(void)
{
    skyTimerHandlerHid = AddIntcHandler(INTC_TIM0, TimerHandler, 0);

    sweHighCount = 0;
    *T0_COUNT = 0;
    *T0_COMP = 0;
    *T0_HOLD = 0;
    *T0_MODE = 0x281;    // counts, with an interrupt at every overflow, a 16th of the bus clock: 9,216,000 per second
    EnableIntc(INTC_TIM0);

    if (!RsEventHandler(rsINITIALISE, NULL)) {
        return 0;
    }

    if (!RsEventHandler(rsRWINITIALISE, NULL)) {
        RsEventHandler(rsTERMINATE, NULL);
        return 0;
    }

    // the block is the original's: the debug info has a record at its end
    {
        RwVideoMode videoMode;

        RwEngineGetVideoModeInfo(&videoMode, RwEngineGetCurrentVideoMode());

        RsGlobal.maximumWidth = videoMode.width;
        RsGlobal.maximumHeight = videoMode.height;
    }

    RsEventHandler(rsCAMERASIZE, NULL);
}

/*
================
MemInfoCallBack

Nobody uses it. It has no return statement, so its result is undefined
================
*/
static void *MemInfoCallBack(void *addr, size_t size, RwUInt32 allocateID)
{
}

/*
================
RWEnd2

Ends RenderWare by events. Nobody calls it: the game uses RWEnd
================
*/
void RWEnd2(void)
{
    RsEventHandler(rsRWTERMINATE, NULL);

    RsEventHandler(rsTERMINATE, NULL);
    DisableIntc(INTC_TIM0);
    RemoveIntcHandler(INTC_TIM0, skyTimerHandlerHid);
}

/*
================
RWEnd
================
*/
void RWEnd(void)
{
    RsRwTerminate();
    DisableIntc(INTC_TIM0);
    RemoveIntcHandler(INTC_TIM0, skyTimerHandlerHid);
}
