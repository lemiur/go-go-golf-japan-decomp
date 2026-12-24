// skeleton.c -- the common side of RenderWare's sample framework: hands events and requests on to the program (gmain.c) and to
// the PlayStation 2 side (sky.c)
//
// The names and the shape look like the sample framework that came with RenderWare 3 (guess: that source wasn't at hand). The
// `return;` at the end of void functions is the original's: the jumps are there.

// RULE-EXCEPTION: R25, the original called psPathGetSeparator without a prototype: RsPathGetSeparator takes an int back and
// makes it a char again. The debug info says the same of all ps... functions that are called here, but there the instructions
// don't depend on it. functions.h has the prototype, so the function gets another name while the headers are read
#define psPathGetSeparator psPathGetSeparator_with_prototype
#include "common.h"
#undef psPathGetSeparator

RsGlobalType RsGlobal;

/*
================
RsTimer
================
*/
RwUInt32 RsTimer(void)
{
    return psTimer();
}

/*
================
RsWindowSetText

Nobody calls this, RsErrorMessage or RsWarningMessage
================
*/
void RsWindowSetText(RwChar *text)
{
    psWindowSetText(text);

    return;
}

/*
================
RsErrorMessage
================
*/
void RsErrorMessage(RwChar *text)
{
    psErrorMessage(text);

    return;
}

/*
================
RsWarningMessage
================
*/
void RsWarningMessage(RwChar *text)
{
    psWarningMessage(text);

    return;
}

/*
================
RsPathGetSeparator
================
*/
RwChar RsPathGetSeparator(void)
{
    return psPathGetSeparator();
}

/*
================
RsCameraShowRaster
================
*/
void RsCameraShowRaster(RwCamera *camera)
{
    psCameraShowRaster(camera);

    return;
}

/*
================
RsAlwaysOnTop

Nobody calls it
================
*/
RwBool RsAlwaysOnTop(RwBool AlwaysOnTop)
{
    return psAlwaysOnTop(AlwaysOnTop);
}

/*
================
RsRegisterImageLoader

Lets RenderWare read .png and .bmp images
================
*/
RwBool RsRegisterImageLoader(void)
{
    if (!RwImageRegisterImageFormat("png", RwImageReadPNG, NULL)) {
        return FALSE;
    }

    if (!RwImageRegisterImageFormat("bmp", RwImageReadBMP, NULL)) {
        return FALSE;
    }

    return TRUE;
}

/*
================
RsSetDebug

Nothing to set in this release
================
*/
static RwBool RsSetDebug(void)
{
    return TRUE;
}

/*
================
RsSelectDevice
================
*/
RwBool RsSelectDevice(void)
{
    return psSelectDevice();
}

/*
================
RsEventHandler

Gives an event to the program first. What the program doesn't process is handled here. rsQUITAPP sets RsGlobal.quit in any case,
which nobody reads
================
*/
RsEventStatus RsEventHandler(RsEvent event, void *param)
{
    RsEventStatus result;
    RsEventStatus es;

    es = AppEventHandler(event, param);

    if (event == rsQUITAPP) {
        RsGlobal.quit = TRUE;
    }

    if (es == rsEVENTNOTPROCESSED) {
        switch (event) {
        case rsSELECTDEVICE:
            result = RsSelectDevice() ? rsEVENTPROCESSED : rsEVENTERROR;
            break;
        case rsINITDEBUG:
            result = RsSetDebug() ? rsEVENTPROCESSED : rsEVENTERROR;
            break;
        case rsREGISTERIMAGELOADER:
            result = RsRegisterImageLoader() ? rsEVENTPROCESSED : rsEVENTERROR;
            break;
        case rsRWTERMINATE:
            RsRwTerminate();
            result = rsEVENTPROCESSED;
            break;
        case rsRWINITIALISE:
            result = RsRwInitialise(param) ? rsEVENTPROCESSED : rsEVENTERROR;
            break;
        case rsTERMINATE:
            RsTerminate();
            result = rsEVENTPROCESSED;
            break;
        case rsINITIALISE:
            result = RsInitialise() ? rsEVENTPROCESSED : rsEVENTERROR;
            break;
        default:
            result = es;
            break;
        }
    } else {
        result = es;
    }

    return result;
}

/*
================
RsPathnameDestroy

Nobody calls it
================
*/
void RsPathnameDestroy(RwChar *buffer)
{
    psPathnameDestroy(buffer);

    return;
}

/*
================
RsRwTerminate
================
*/
void RsRwTerminate(void)
{
    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
}

/*
================
RsRwInitialise

Starts RenderWare, with the plug-ins that the program attaches. From then on it reads files with the functions of cdrom.c. Returns
FALSE if a step fails; after one of the first four, RenderWare isn't ended again
================
*/
RwBool RsRwInitialise(void *displayID)
{
    RwEngineOpenParams openParams;
    RwMemoryFunctions func;    // unused in the original as well: the debug info and the stack frame have it

    if (!RwEngineInit(NULL)) {
        return FALSE;
    }

    psInstallFileSystem();

    RsEventHandler(rsINITDEBUG, NULL);

    if (!RsEventHandler(rsPLUGINATTACH, NULL)) {
        return FALSE;
    }

    if (!RsEventHandler(rsINPUTDEVICEATTACH, NULL)) {
        return FALSE;
    }

    openParams.displayID = displayID;

    if (!RwEngineOpen(&openParams)) {
        return FALSE;
    }

    if (!RsEventHandler(rsSELECTDEVICE, displayID)) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }

    RwEngineSetVideoMode(54);

    RpSkySelectDeepZBuffer(TRUE);

    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }

    MAGSYS_RwChgFileInterface(RwOsGetFileInterface());

    RsEventHandler(rsREGISTERIMAGELOADER, NULL);

    psNativeTextureSupport();

    return TRUE;
}

/*
================
RsTerminate
================
*/
void RsTerminate(void)
{
    psTerminate();

    return;
}

/*
================
RsInitialise

The values before the program and psInitialise set theirs
================
*/
RwBool RsInitialise(void)
{
    RwBool result;

    RsGlobal.appName = "RenderWare Application";
    RsGlobal.maximumWidth = 0;
    RsGlobal.maximumHeight = 0;

    RsGlobal.quit = FALSE;

    RsGlobal.keyboard.inputDeviceType = rsKEYBOARD;
    RsGlobal.keyboard.inputEventHandler = NULL;
    RsGlobal.keyboard.used = FALSE;

    RsGlobal.mouse.inputDeviceType = rsMOUSE;
    RsGlobal.mouse.inputEventHandler = NULL;
    RsGlobal.mouse.used = FALSE;

    RsGlobal.pad.inputDeviceType = rsPAD;
    RsGlobal.pad.inputEventHandler = NULL;
    RsGlobal.pad.used = FALSE;

    result = psInitialise();

    return result;
}
