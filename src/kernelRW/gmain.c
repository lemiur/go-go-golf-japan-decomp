// gmain.c -- the program's side of RenderWare's sample framework: what happens at its events, and its world and lights
//
// The names and the shape look like the sample framework that came with RenderWare 3 (guess: that source wasn't at hand). In this
// release the game makes its own worlds, cameras and lights, so little of this has something to do.

// RULE-EXCEPTION: R25, the original called RwFrameRotateX and RwFrameRotateY without a prototype: in lightReset the angles go to
// them as doubles. functions.h has the prototypes, so the functions get other names while the headers are read
#define RwFrameRotateX RwFrameRotateX_with_prototype
#define RwFrameRotateY RwFrameRotateY_with_prototype
#include "common.h"
#undef RwFrameRotateX
#undef RwFrameRotateY

RpLight *direct = NULL;
RpLight *ambient = NULL;
static RwUInt32 LastTime;
static RwUInt32 CurrentTime;

/*
================
lightReset

Puts the directional light in the middle of the world, turned down by 45 degrees and round to the back
================
*/
static void lightReset(void)
{
    RwV3d off;
    RwV3d scale;
    RwFrame *frame;

    if (Scene.world && direct) {
        RwV3dAddMacro(&off, &RpWorldGetBBox(Scene.world)->inf,
                &RpWorldGetBBox(Scene.world)->sup);
        RwV3dScaleMacro(&off, &off, 0.5f);
        frame = RpLightGetFrame(direct);
        if (frame) {
            RwFrameSetIdentity(frame);
            RwFrameRotateX(frame, 45.0f, rwCOMBINEPOSTCONCAT);
            RwFrameRotateY(frame, 180.0f, rwCOMBINEPOSTCONCAT);
            scale.x = scale.y = scale.z = 1.5f;
            RwFrameScale(frame, &scale, rwCOMBINEPOSTCONCAT);
            RwFrameTranslate(frame, &off, rwCOMBINEPOSTCONCAT);
        }
    }
}

/*
================
_destroyClumpCB

For RpWorldForAllClumps
================
*/
static RpClump *_destroyClumpCB(RpClump *c, void *data)
{
    RpWorldRemoveClump(Scene.world, c);
    RpClumpDestroy(c);

    return c;
}

/*
================
_destroyLightCB

For RpWorldForAllLights
================
*/
static RpLight *_destroyLightCB(RpLight *l, void *data)
{
    RwFrame *frame;

    frame = RpLightGetFrame(l);
    if (frame) {
        RwFrameDestroy(frame);
    }
    RpWorldRemoveLight(Scene.world, l);
    RpLightDestroy(l);

    return l;
}

/*
================
_worldInit

Puts the lights and the camera into the world. The only call is in the part of _initialise3D that can't be reached
================
*/
static void _worldInit(void)
{
    RwV3d off;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwV3d org;    // unused as well
    RwV3d *worg;    // unused as well
    RwBBox *bb;    // unused as well
    RwFrame *rf;    // unused as well

    if (direct) {
        RpWorldAddLight(Scene.world, direct);
    }

    if (ambient) {
        RpWorldAddLight(Scene.world, ambient);
    }
    lightReset();

    RpWorldAddCamera(Scene.world, Scene.camera);
    RwFrameTranslate(RwCameraGetFrame(Scene.camera), RpWorldGetOrigin(Scene.world), rwCOMBINEREPLACE);
}

/*
================
_doAnimCB

Nobody uses it
================
*/
static RpClump *_doAnimCB(RpClump *clump, void *data)
{
    return clump;
}

/*
================
_initialise3D

Starts RenderWare. The rest, a camera, a world and two lights, is switched off by a `return;`: the game makes its own
================
*/
static RwBool _initialise3D(void *param)
{
    if (RsRwInitialise(param)) {
        Scene.world = NULL;
        Scene.camera = NULL;
        Scene.camera2 = NULL;
        Scene.handle = param;

        RwResourcesSetArenaSize(0x400000);

        return;    // without a value: the result is that of RwResourcesSetArenaSize

        // can't be reached
        Scene.camera = RwCameraCreate();
        if (!Scene.camera) {
            return FALSE;
        }
        RwCameraSetFrame(Scene.camera, RwFrameCreate());
        RwCameraSetRaster(Scene.camera, RwRasterCreate(RsGlobal.maximumWidth, RsGlobal.maximumHeight, 0, rwRASTERTYPECAMERA));
        RwCameraSetZRaster(Scene.camera, RwRasterCreate(RsGlobal.maximumWidth, RsGlobal.maximumHeight, 0, rwRASTERTYPEZBUFFER));

        RwCameraSetFarClipPlane(Scene.camera, 700.0f);
        RwCameraSetNearClipPlane(Scene.camera, 0.1f);

        Scene.world = WorldCreate();
        if (!Scene.world) {
            CameraDestroy(Scene.camera);
            Scene.camera = NULL;
            return FALSE;
        }

        if ((direct = RpLightCreate(rpLIGHTDIRECTIONAL))) {
            RwFrame *frame = RwFrameCreate();

            RpLightSetFrame(direct, frame);
            RpLightSetFlags(direct, rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD);
        }
        if ((ambient = RpLightCreate(rpLIGHTAMBIENT))) {
            RwRGBAReal darkGrey = { 0.25f, 0.25f, 0.25f, 1.0f };

            RpLightSetFlags(ambient, rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD);
            RpLightSetColor(ambient, &darkGrey);
        }

        _worldInit();

        return TRUE;
    }

    return FALSE;
}

/*
================
_terminate3D

Destroys the world with everything in it, and the camera, and ends RenderWare
================
*/
static void _terminate3D(void)
{
    RpWorldForAllClumps(Scene.world, _destroyClumpCB, NULL);
    RpWorldForAllLights(Scene.world, _destroyLightCB, NULL);

    RpWorldRemoveCamera(Scene.world, Scene.camera);

    if (Scene.world) {
        RpWorldDestroy(Scene.world);
        Scene.world = NULL;
    }

    CameraDestroy(Scene.camera);
    Scene.camera = NULL;

    RsRwTerminate();
}

/*
================
_initialise

The program's own start values: 640 x 448 if psInitialise has set no size
================
*/
static RwBool _initialise(void)
{
    if (RsInitialise()) {
        if (RsGlobal.maximumWidth == 0) {
            RsGlobal.maximumWidth = 640;
        }
        if (RsGlobal.maximumHeight == 0) {
            RsGlobal.maximumHeight = 448;
        }

        return TRUE;
    }
    return FALSE;
}

/*
================
_pluginAttach
================
*/
static RwBool _pluginAttach(void)
{
    if (!RpWorldPluginAttach()) {
        return FALSE;
    }

    if (!RpAnimPluginAttach()) {
        return FALSE;
    }

    if (!RpBonePluginAttach()) {
        return FALSE;
    }

    if (!RpMemInfoPluginAttach()) {
        return FALSE;
    }

    if (!RpMorphPluginAttach()) {
        return FALSE;
    }

    RwSkyInitWorldPipeline();

    return TRUE;
}

/*
================
AppEventHandler

What the program does with an event. What it doesn't process goes on to RsEventHandler
================
*/
RsEventStatus AppEventHandler(RsEvent event, void *param)
{
    switch (event) {
    case rsINITIALISE:
        return _initialise() ? rsEVENTPROCESSED : rsEVENTERROR;
    case rsCAMERASIZE:
        CameraSize(Scene.camera, param, 0.7f, 4.0f / 3.0f);
        return rsEVENTPROCESSED;
    case rsRWINITIALISE:
        return _initialise3D(param) ? rsEVENTPROCESSED : rsEVENTERROR;
    case rsRWTERMINATE:
        _terminate3D();
        return rsEVENTPROCESSED;
    case rsPLUGINATTACH:
        return _pluginAttach() ? rsEVENTPROCESSED : rsEVENTERROR;
    }
    return rsEVENTNOTPROCESSED;
}
