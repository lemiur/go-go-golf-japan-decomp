// camera.c -- makes, moves and turns RenderWare cameras
//
// The first half and the RwFrameRotate and RwMatrixRotate functions look like the sample framework that came with RenderWare 3
// (guess: from the names and the shape; that source wasn't at hand). The `return;` at the end of void functions is the
// original's: the jumps are there.
//
// The debug info has another GsRVIEWUNIT for this file than for the rest of the game: with VECTORs in place of MagVecs, and with
// super. types.h has the other one, so it is kept out of the way here. Nor does it have MagVec, and the three axes below show
// that: with its alignment they would start at a multiple of 16, and yAxis is at 0x002CAE18.

#define WITHOUT_MAGVEC
#define GsRVIEWUNIT SharedGsRVIEWUNIT
#include "common.h"
#undef GsRVIEWUNIT

enum {
    PRIM_POINT, PRIM_LINE, PRIM_LINESTRIP, PRIM_TRIANGLE, PRIM_TRIANGLESTRIP, PRIM_TRIANGLEFAN, PRIM_SPRITE
};

typedef struct {
    VECTOR yd;                                      // 0x0
    VECTOR zd;                                      // 0x10
    VECTOR p;                                       // 0x20
    VECTOR r;                                       // 0x30
    MATRIX wv;                                      // 0x40
    MATRIX ws;                                      // 0x80
    MATRIX wc;                                      // 0xC0
    GsCOORDUNIT *super;                             // 0x100
} GsRVIEWUNIT;    // 0x110 bytes

/*
================
CameraSize

Fits the camera's rasters and its view window to rect. Without rect, they get the size of the video mode in a full-screen mode, and
of the camera's raster otherwise. Only a full-screen mode uses aspectRatio
================
*/
void CameraSize(RwCamera *camera, RwRect *rect, RwReal viewWindow, RwReal aspectRatio)
{
    if (camera) {
        RwV2d vw;
        RwVideoMode videoMode;
        RwRect r;
        RwRaster *subRaster;

        RwEngineGetVideoModeInfo(&videoMode, RwEngineGetCurrentVideoMode());

        if (!rect) {
            if (videoMode.flags & rwVIDEOMODEEXCLUSIVE) {
                r.w = videoMode.width;
                r.h = videoMode.height;
            } else {
                r.w = RwRasterGetWidth(RwCameraGetRaster(camera));
                r.h = RwRasterGetHeight(RwCameraGetRaster(camera));
            }
            r.x = r.y = 0;
            rect = &r;
        }

        if (videoMode.flags & rwVIDEOMODEEXCLUSIVE) {
            vw.x = viewWindow;
            vw.y = viewWindow / aspectRatio;
        } else {
            if (rect->w > rect->h) {
                vw.x = viewWindow;
                vw.y = rect->h * viewWindow / rect->w;
            } else {
                vw.x = rect->w * viewWindow / rect->h;
                vw.y = viewWindow;
            }
        }
        subRaster = RwCameraGetRaster(camera);
        if (subRaster) {
            RwRasterSubRaster(subRaster, RwRasterGetParent(subRaster), rect);
        }

        subRaster = RwCameraGetZRaster(camera);
        if (subRaster) {
            RwRasterSubRaster(subRaster, RwRasterGetParent(subRaster), rect);
        }

        RwCameraSetViewWindow(camera, &vw);
    }

    return;
}

/*
================
CameraDestroy

Destroys the camera with its frame and its rasters. camera may be NULL
================
*/
void CameraDestroy(RwCamera *camera)
{
    RwRaster *raster;
    RwRaster *tmpRaster;

    if (camera) {
        if (RwCameraGetFrame(camera)) {
            RwFrameDestroy(RwCameraGetFrame(camera));
        }

        raster = RwCameraGetRaster(camera);
        if (raster) {
            tmpRaster = RwRasterGetParent(raster);

            RwRasterDestroy(raster);

            if (tmpRaster && tmpRaster != raster) {
                RwRasterDestroy(tmpRaster);
            }
        }

        raster = RwCameraGetZRaster(camera);
        if (raster) {
            tmpRaster = RwRasterGetParent(raster);

            RwRasterDestroy(raster);

            if (tmpRaster && tmpRaster != raster) {
                RwRasterDestroy(tmpRaster);
            }
        }
        RwCameraDestroy(camera);
    }

    return;
}

/*
================
CameraCreate

Makes a camera with a frame and rasters of its own. Returns NULL if anything is missing
================
*/
RwCamera *CameraCreate(RwInt32 width, RwInt32 height, RwBool zBuffer)
{
    RwCamera *camera;
    RwRect rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = width;
    rect.h = height;

    camera = RwCameraCreate();

    if (camera) {
        RwCameraSetFrame(camera, RwFrameCreate());
        RwCameraSetRaster(camera, RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA));
        RwRasterSubRaster(RwCameraGetRaster(camera), RwRasterCreate(width, height, 0, rwRASTERTYPECAMERA), &rect);

        if (zBuffer) {
            RwCameraSetZRaster(camera, RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER));
            RwRasterSubRaster(RwCameraGetZRaster(camera), RwRasterCreate(width, height, 0, rwRASTERTYPEZBUFFER), &rect);
        }

        if (RwCameraGetFrame(camera) && RwCameraGetRaster(camera) && RwRasterGetParent(RwCameraGetRaster(camera))
                && (!zBuffer || (RwCameraGetZRaster(camera) && RwRasterGetParent(RwCameraGetZRaster(camera))))) {
            return camera;
        }
    }

    CameraDestroy(camera);
    return NULL;
}

/*
================
CameraMoveRW

Moves the camera along its own axes. Nobody calls this or the next three
================
*/
void CameraMoveRW(RwCamera *cam, RwV3d *v)
{
    RwV3d offset;
    RwMatrix *cameraMatrix;
    RwV3d *at;
    RwV3d *up;
    RwV3d *right;

    cameraMatrix = RwFrameGetMatrix(RwCameraGetFrame(cam));

    at = RwMatrixGetAt(cameraMatrix);
    up = RwMatrixGetUp(cameraMatrix);
    right = RwMatrixGetRight(cameraMatrix);

    offset.x = v->x * right->x + v->y * up->x + v->z * at->x;
    offset.y = v->x * right->y + v->y * up->y + v->z * at->y;
    offset.z = v->x * right->z + v->y * up->z + v->z * at->z;

    RwFrameTranslate(RwCameraGetFrame(cam), &offset, rwCOMBINEPOSTCONCAT);

    return;
}

/*
================
CameraPan

Turns the camera to the side, by angle degrees around pos, or on the spot without pos
================
*/
void CameraPan(RwCamera *cam, RwV3d *pos, RwReal angle)
{
    RwV3d invCamPos;
    RwFrame *cameraFrame = RwCameraGetFrame(cam);
    RwMatrix *cameraMatrix = RwFrameGetMatrix(cameraFrame);
    RwV3d camPos;

    camPos = pos ? *pos : *RwMatrixGetPos(cameraMatrix);
    RwV3dScaleMacro(&invCamPos, &camPos, -1.0f);

    RwFrameTranslate(cameraFrame, &invCamPos, rwCOMBINEPOSTCONCAT);

    RwMatrixRotate(cameraMatrix, RwMatrixGetUp(cameraMatrix), angle, rwCOMBINEPOSTCONCAT);

    RwFrameTranslate(cameraFrame, &camPos, rwCOMBINEPOSTCONCAT);

    return;
}

/*
================
CameraTilt

As CameraPan, but up and down
================
*/
void CameraTilt(RwCamera *cam, RwV3d *pos, RwReal angle)
{
    RwV3d invCamPos;
    RwFrame *cameraFrame = RwCameraGetFrame(cam);
    RwMatrix *cameraMatrix = RwFrameGetMatrix(cameraFrame);
    RwV3d camPos;

    camPos = pos ? *pos : *RwMatrixGetPos(cameraMatrix);
    RwV3dScaleMacro(&invCamPos, &camPos, -1.0f);

    RwFrameTranslate(cameraFrame, &invCamPos, rwCOMBINEPOSTCONCAT);

    RwMatrixRotate(cameraMatrix, RwMatrixGetRight(cameraMatrix), angle, rwCOMBINEPOSTCONCAT);

    RwFrameTranslate(cameraFrame, &camPos, rwCOMBINEPOSTCONCAT);

    return;
}

/*
================
CameraRotate

As CameraPan, but around the direction in which the camera looks
================
*/
void CameraRotate(RwCamera *cam, RwV3d *pos, RwReal angle)
{
    RwV3d invCamPos;
    RwFrame *cameraFrame = RwCameraGetFrame(cam);
    RwMatrix *cameraMatrix = RwFrameGetMatrix(cameraFrame);
    RwV3d camPos;

    camPos = pos ? *pos : *RwMatrixGetPos(cameraMatrix);
    RwV3dScaleMacro(&invCamPos, &camPos, -1.0f);

    RwFrameTranslate(cameraFrame, &invCamPos, rwCOMBINEPOSTCONCAT);

    RwMatrixRotate(cameraMatrix, RwMatrixGetAt(cameraMatrix), angle, rwCOMBINEPOSTCONCAT);

    RwFrameTranslate(cameraFrame, &camPos, rwCOMBINEPOSTCONCAT);

    return;
}

static const RwV3d yAxis = { 0.0f, 1.0f, 0.0f };

static const RwV3d xAxis = { 1.0f, 0.0f, 0.0f };

static const RwV3d zAxis = { 0.0f, 0.0f, 1.0f };

/*
================
RwFrameRotateX

This and the next five have names like RenderWare's functions, but are the game's own
================
*/
inline void RwFrameRotateX(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &xAxis, angle, combine);
}

/*
================
RwFrameRotateY
================
*/
inline void RwFrameRotateY(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &yAxis, angle, combine);
}

/*
================
RwFrameRotateZ
================
*/
inline void RwFrameRotateZ(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &zAxis, angle, combine);
}

/*
================
RwMatrixRotateX
================
*/
inline void RwMatrixRotateX(RwMatrix *matrix, RwReal angle, RwOpCombineType combine)
{
    RwMatrixRotate(matrix, &xAxis, angle, combine);
}

/*
================
RwMatrixRotateY
================
*/
inline void RwMatrixRotateY(RwMatrix *matrix, RwReal angle, RwOpCombineType combine)
{
    RwMatrixRotate(matrix, &yAxis, angle, combine);
}

/*
================
RwMatrixRotateZ
================
*/
inline void RwMatrixRotateZ(RwMatrix *matrix, RwReal angle, RwOpCombineType combine)
{
    RwMatrixRotate(matrix, &zAxis, angle, combine);
}

/*
================
RWSetProjection

Sets the view window for a screen of 800 x 600 at the distance proj from the eye. Nobody calls the rest of this file
================
*/
void RWSetProjection(float proj, RwCamera *camera)
{
    RwV2d win;

    if (proj <= 0.0f) {
        proj = 0.1f;
    }
    win.x = 400.0f / proj;
    win.y = 300.0f / proj;
    RwCameraSetViewWindow(camera, &win);
}

/*
================
RWGetProjection

The proj that RWSetProjection was called with
================
*/
float RWGetProjection(RwCamera *camera)
{
    float proj;

    proj = 400.0f / camera->viewWindow.x;
    return proj;
}

float CourseScale = 1.0f;

/*
================
SetCourseScale

RWCameraChange divides positions by it
================
*/
void SetCourseScale(float scale)
{
    CourseScale = scale;
}

/*
================
RWCameraChange

Puts the camera at view->p and lets it look at view->r, turned so that view->yd is up. The y axis of the view points down
================
*/
void RWCameraChange(GsRVIEWUNIT *view, RwCamera *camera)
{
    RwFrame *cameraFrame;
    RwMatrix *cameraMatrix;
    RwV3d *worg;
    RwV3d tmpv;
    RwReal rot;

    cameraFrame = RwCameraGetFrame(camera);
    cameraMatrix = RwFrameGetMatrix(cameraFrame);
    worg = RpWorldGetOrigin(Scene.world);

    RwFrameSetIdentity(cameraFrame);
    tmpv.x = view->r[0] - view->p[0];
    tmpv.y = -view->r[1] + view->p[1];
    tmpv.z = view->r[2] - view->p[2];

    rot = atan2f(view->yd[0], view->yd[1]);
    RwFrameRotateZ(cameraFrame, RAD2DEG(rot), rwCOMBINEPOSTCONCAT);

    rot = atan2f(tmpv.y, sqrtf(tmpv.x * tmpv.x + tmpv.z * tmpv.z));

    RwFrameRotateX(cameraFrame, RAD2DEG(-rot), rwCOMBINEPOSTCONCAT);

    rot = atan2f(tmpv.x, tmpv.z);

    RwFrameRotateY(cameraFrame, RAD2DEG(rot), rwCOMBINEPOSTCONCAT);

    cameraMatrix->pos.x = worg->x + view->p[0] / CourseScale;
    cameraMatrix->pos.y = worg->y - view->p[1] / CourseScale;
    cameraMatrix->pos.z = worg->z + view->p[2] / CourseScale;

    RwV3dNormalize(RwMatrixGetRight(cameraMatrix), RwMatrixGetRight(cameraMatrix));
    RwV3dNormalize(RwMatrixGetUp(cameraMatrix), RwMatrixGetUp(cameraMatrix));
    RwFrameUpdateObjects(cameraFrame);
}
