// utl.c -- helpers for everything: packed files, vectors, matrices with angles in degrees, projection to the screen, textures
// from image files, and screen shots

#include "common.h"

static int utl_drw_flag;
float utl_cent_x;                  // half of the screen's width and height
float utl_cent_y;
char *utl_dmy_file_list_buf;
char *utl_dmy_file_list[256];      // points into utl_dmy_file_list_buf, 128 characters each
int utl_dmy_file_num;
int utl_dmy_file_max;
static int utl_capture_no;

/*
================
UTL_SetCoordinate

Does nothing, nor does the next one. Nothing calls them
================
*/
void UTL_SetCoordinate(MagVec rot, SgCOORDUNIT *coor, short nScale, int motion_type)
{
}

/*
================
UTL_SetTurnCoordinate
================
*/
void UTL_SetTurnCoordinate(int nTmdIndex, MagVec pos1, MagVec pos2, int motion_type)
{
}

/*
================
utl_TransCallBack
================
*/
static RpMaterial *utl_TransCallBack(RpMaterial *material, void *data)
{
    material->color = *(RwRGBA *) data;
    return material;
}

/*
================
utl_TransColorChange

Sets the colour of all materials. data is an RwRGBA
================
*/
static RpAtomic *utl_TransColorChange(RpAtomic *atomic, void *data)
{
    RpGeometry *geom;

    geom = RpAtomicGetGeometry(atomic);
    RpGeometrySetFlags(geom, RpGeometryGetFlags(geom) | rpGEOMETRYMODULATEMATERIALCOLOR);
    RpGeometryForAllMaterials(geom, utl_TransCallBack, data);

    return atomic;
}

/*
================
UTL_ChangeAlpha

Sets the alpha of all materials of a clump, and makes them white
================
*/
void UTL_ChangeAlpha(RpClump *clump, int alpha)
{
    static RwRGBA col = { 255, 255, 255, 255 };

    col.alpha = alpha;
    RpClumpForAllAtomics(clump, utl_TransColorChange, &col);
}

/*
================
UTL_ChangeColor

Sets the colour of all materials of a clump
================
*/
void UTL_ChangeColor(RpClump *clump, MagCol *col)
{
    RpClumpForAllAtomics(clump, utl_TransColorChange, col);
}

/*
================
UTL_Unpak

Returns entry number index of a packed file, or NULL. The file starts with the number of entries. That and each entry's size
stand in 16 bytes of their own; the size is a multiple of 16
================
*/
u_long128 *UTL_Unpak(u_long128 *pak_mem, int index)
{
    u_long128 *p;
    int pack_num;

    if (!pak_mem) {
        return NULL;
    }
    pack_num = *(int *) pak_mem;
    if (index >= pack_num || pack_num <= 0) {
        return NULL;
    } else {
        p = &pak_mem[1];
        while (index--) {
            p += (*(u_int *) p >> 4) + 1;
        }
        // the memory that MEM_Alloc gives out
        if ((int) p < 0x360000 || (int) p >= 0x1FE0000) {
            // nothing under this test in the release
        }
    }

    return &p[1];
}

/*
================
UTL_ReadClumpFromPakMem

Was to load a clump from a packed file. BUG: takes what UTL_Unpak returns for the entry's size, which stands 16 bytes before
that. Nothing calls it
================
*/
RpClump *UTL_ReadClumpFromPakMem(u_long128 *pak_mem, int index)
{
    RwMemory rw_mem;
    RwStream *stream;
    u_long128 *p;
    RpClump *clump;

    p = UTL_Unpak(pak_mem, index);
    if (!p) {
        return NULL;
    }
    rw_mem.length = (int) &p[*(u_int *) p >> 4] - (int) p;
    rw_mem.start = (RwUInt8 *) &p[1];
    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rw_mem);
    if (!stream) {
        return NULL;
    } else if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
        clump = RpClumpStreamRead(stream);
    } else {
        clump = NULL;
    }
    MAGSYS_RwStreamClose(stream, &rw_mem);

    return clump;
}

/*
================
UTL_GetSizeVector
================
*/
float UTL_GetSizeVector(MagVec *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

/*
================
UTL_NormalVector

Sets dst to src scaled to length 1, or to 0 when src has no length. Returns the length of src
================
*/
float UTL_NormalVector(MagVec *dst, MagVec *src)
{
    double x;
    double y;
    double z;
    double d;

    x = src->x;
    y = src->y;
    z = src->z;
    d = sqrt(x * x + y * y + z * z);
    if (d == 0.0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        dst->x = x / d;
        dst->y = y / d;
        dst->z = z / d;
    }

    return d;
}

/*
================
UTL_ResizeVector

Sets dst to src scaled to length len, or to 0 when src has no length. Returns the length src had
================
*/
float UTL_ResizeVector(MagVec *dst, MagVec *src, float len)
{
    double x;
    double y;
    double z;
    double d;

    x = src->x;
    y = src->y;
    z = src->z;
    d = sqrt(x * x + y * y + z * z);
    if (d != 0.0) {
        dst->x = len * x / d;
        dst->y = len * y / d;
        dst->z = len * z / d;
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    }

    return d;
}

/*
================
UTL_MoveVectorScl

Sets dst to src moved by len in the direction dir
================
*/
void UTL_MoveVectorScl(MagVec *dst, MagVec *dir, MagVec *src, float len)
{
    double x;
    double y;
    double z;
    double d;
    MagVec tmpVec;

    x = dir->x;
    y = dir->y;
    z = dir->z;
    d = sqrt(x * x + y * y + z * z);
    if (d != 0.0) {
        tmpVec.x = len * x / d;
        tmpVec.y = len * y / d;
        tmpVec.z = len * z / d;
    } else {
        tmpVec.x = 0.0f;
        tmpVec.y = 0.0f;
        tmpVec.z = 0.0f;
    }

    RwV3dAdd(dst, &tmpVec, src);
}

/*
================
UTL_MoveVectorSclXZ

Sets dst to src moved by len in the direction dir, without dir's y
================
*/
void UTL_MoveVectorSclXZ(MagVec *dst, MagVec *dir, MagVec *src, float len)
{
    double x;
    double y;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    double z;
    double d;
    MagVec tmpVec;

    x = dir->x;
    z = dir->z;
    d = sqrt(x * x + z * z);
    if (d != 0.0) {
        tmpVec.x = len * x / d;
        tmpVec.y = 0.0f;
        tmpVec.z = len * z / d;
    } else {
        tmpVec.x = 0.0f;
        tmpVec.y = 0.0f;
        tmpVec.z = 0.0f;
    }

    RwV3dAdd(dst, &tmpVec, src);
}

/*
================
UTL_GetDistance
================
*/
float UTL_GetDistance(MagVec *Pos1, MagVec *Pos2)
{
    MagVec tmpv;

    RwV3dSub(&tmpv, Pos1, Pos2);
    return UTL_GetSizeVector(&tmpv);
}

/*
================
UTL_GetSizeVectorXZ
================
*/
float UTL_GetSizeVectorXZ(MagVec *v)
{
    return sqrtf(v->x * v->x + v->z * v->z);
}

/*
================
UTL_GetDistanceXZ
================
*/
float UTL_GetDistanceXZ(MagVec *Pos1, MagVec *Pos2)
{
    MagVec tmpv;

    RwV3dSub(&tmpv, Pos1, Pos2);
    return UTL_GetSizeVectorXZ(&tmpv);
}

/*
================
UTL_ScaleVectorXZ

Sets x and z of v0 to those of v1 times q; v0 keeps its y. Nothing calls it, nor the next three
================
*/
void UTL_ScaleVectorXZ(MagVec *v0, MagVec *v1, float q)
{
    float temp;

    temp = v0->y;
    RwV3dScale(v0, v1, q);
    v0->y = temp;
}

/*
================
UTL_DivVectorXZ

Sets x and z of v0 to those of v1 divided by q; v0 keeps its y
================
*/
void UTL_DivVectorXZ(MagVec *v0, MagVec *v1, float q)
{
    float temp;

    temp = v0->y;
    RwV3dScale(v0, v1, 1.0f / q);
    v0->y = temp;
}

/*
================
UTL_AddVectorXZ

Sets x and z of v0 to the sums of v1 and v2; v0 keeps its y
================
*/
void UTL_AddVectorXZ(MagVec *v0, MagVec *v1, MagVec *v2)
{
    float tempy;
    float tempw;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    tempy = v0->y;
    RwV3dAdd(v0, v1, v2);
    v0->y = tempy;
}

/*
================
SetTransparent

Does nothing, and nothing calls it
================
*/
void SetTransparent(void)
{
}

/*
================
Randl

Returns a random number from 0 to nnn - 1
================
*/
int Randl(u_char nnn)
{
    return RND_Generate(0) % nnn;
}

static const RwV3d yAxis = { 0.0f, 1.0f, 0.0f };
static const RwV3d xAxis = { 1.0f, 0.0f, 0.0f };
static const RwV3d zAxis = { 0.0f, 0.0f, 1.0f };

/*
================
UTL_RwFrameRotateX
================
*/
inline void UTL_RwFrameRotateX(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &xAxis, angle, combine);
}

/*
================
UTL_RwFrameRotateY
================
*/
inline void UTL_RwFrameRotateY(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &yAxis, angle, combine);
}

/*
================
UTL_RwFrameRotateZ
================
*/
inline void UTL_RwFrameRotateZ(RwFrame *frame, RwReal angle, RwOpCombineType combine)
{
    RwFrameRotate(frame, &zAxis, angle, combine);
}

/*
================
UTL_RotateX

The functions of this group put their operation before what matrix already does
================
*/
inline void UTL_RotateX(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &xAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
UTL_RotateY
================
*/
inline void UTL_RotateY(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &yAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
UTL_RotateZ
================
*/
inline void UTL_RotateZ(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &zAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
UTL_RotateZXY

A point is turned around z first, then x, then y
================
*/
void UTL_RotateZXY(MagMtx *matrix, MagVec *r)
{
    RwMatrixRotate(matrix, &yAxis, r->y, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &xAxis, r->x, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &zAxis, r->z, rwCOMBINEPRECONCAT);
}

/*
================
UTL_Translate
================
*/
inline void UTL_Translate(MagMtx *matrix, MagVec *v)
{
    RwMatrixTranslate(matrix, v, rwCOMBINEPRECONCAT);
}

/*
================
UTL_WorldTranslate

Moves a matrix by the origin of the current camera's world, or of GLB_world
================
*/
void UTL_WorldTranslate(MagMtx *matrix)
{
    RwCamera *rw_cam;
    RpWorld *world;

    rw_cam = RwCameraGetCurrentCamera();
    if (rw_cam) {
        world = RwCameraGetWorld(rw_cam);
    } else {
        world = GLB_world;
    }
    RwMatrixTranslate(matrix, RpWorldGetOrigin(world), rwCOMBINEPRECONCAT);
}

/*
================
UTL_ScaleV
================
*/
inline void UTL_ScaleV(MagMtx *matrix, MagVec *v)
{
    RwMatrixScale(matrix, v, rwCOMBINEPRECONCAT);
}

/*
================
UTL_Scale
================
*/
inline void UTL_Scale(MagMtx *matrix, float k)
{
    MagVec v;

    SET_VECTOR(&v, k, k, k);
    RwMatrixScale(matrix, &v, rwCOMBINEPRECONCAT);
}

/*
================
UTL_GetTranslate
================
*/
void UTL_GetTranslate(MagMtx *mtx, MagVec *dst)
{
    *dst = *RwMatrixGetPos(mtx);
}

/*
================
UTL_Transform
================
*/
void UTL_Transform(MagMtx *mtx, MagVec *dst, MagVec *src)
{
    if (dst != src) {
        *dst = *src;
    }
    RwV3dTransformPoints(dst, dst, 1, mtx);
}

/*
================
UTL_GetMatrixAngle

Sets dst to the angles with which UTL_RotateZXY gives the rotation of mtx, in degrees
================
*/
void UTL_GetMatrixAngle(MagMtx *mtx, MagVec *dst)
{
    MagVec *p0;
    MagVec *p1;
    MagVec *p2;
    MagVec otr;
    RwReal xz;
    MagMtx mtx2;
    float inr;

    p0 = &mtx->at;
    xz = UTL_GetSizeVectorXZ(p0);
    dst->x = -RAD2DEG(atan2f(p0->y, xz));
    dst->y = RAD2DEG(atan2f(p0->x, p0->z));
    p1 = &mtx->up;
    UTL_InitMatrix(&mtx2);
    UTL_RotateY(&mtx2, dst->y);
    UTL_RotateX(&mtx2, dst->x);
    p2 = &mtx2.up;
    inr = RwV3dDotProduct(p1, p2);
    RwV3dCrossProduct(&otr, p1, p2);
    dst->z = -RAD2DEG(acosf(inr));
    if (RwV3dDotProduct(p0, &otr) < 0.0f) {
        dst->z *= -1.0f;
    }
}

/*
================
UTL_RwCameraFrustumTestSphere

Tests a sphere of radius 1 at p against the current camera.
guess: a bug, because RenderWare takes a position in the world, and this gives it one in the coordinates of the camera
================
*/
RwFrustumTestResult UTL_RwCameraFrustumTestSphere(MagVec *p)
{
    RwCamera *camera;
    RwSphere Sphere;

    camera = RwCameraGetCurrentCamera();
    Sphere.radius = 1.0f;
    UTL_TransRWCoord(&Sphere.center, p);
    return RwCameraFrustumTestSphere(camera, &Sphere);
}

/*
================
UTL_TransRWCoord

Transforms a position in the world into the coordinates of the current camera
================
*/
void UTL_TransRWCoord(MagVec *dst, MagVec *pos)
{
    Cam *cam;
    RpWorld *world;

    cam = CAM_GetCurrent();
    world = RwCameraGetWorld(cam->rw_cam);
    RwV3dAdd(dst, pos, RpWorldGetOrigin(world));
    RwV3dTransformPoints(dst, dst, 1, &cam->inv_mtx);
}

/*
================
UTL_Trans2D

Projects a position in the coordinates of the camera to the screen. 0, 0 is the middle. z stays
================
*/
void UTL_Trans2D(MagVec *dst, MagVec *src)
{
    RwCamera *rw_cam;
    RwV2d *v;

    rw_cam = RwCameraGetCurrentCamera();
    if (!rw_cam) {
        rw_cam = CAM_GetCurrent()->rw_cam;
    }
    v = RwCameraGetViewWindow(rw_cam);
    if (fabsf(src->z) == 0.0f) {
        dst->x = dst->y = 0.0f;
    } else {
        dst->x = utl_cent_x * src->x / (-src->z * v->x);
        dst->y = utl_cent_y * src->y / (-src->z * v->y);
    }
    dst->z = src->z;
}

/*
================
UTL_GetCamScale

Returns the size on the screen, in pixels, of one unit at the distance z from the camera
================
*/
float UTL_GetCamScale(float z)
{
    RwV2d *v;

    v = RwCameraGetViewWindow(RwCameraGetCurrentCamera());
    if (z == 0.0f) {
        return 0.0f;
    } else {
        return utl_cent_x / (fabsf(z) * v->x);
    }
}

/*
================
UTL_IsInScreen

Tests a sphere at p with radius r. Returns 3 if it is on the screen, 2 if its centre is, 1 if a part of it is, or 0. It is also
0 if the centre is behind the camera
================
*/
int UTL_IsInScreen(MagVec *p, float r)
{
    MagVec v;
    float x;
    float y;

    UTL_TransRWCoord(&v, p);
    UTL_Trans2D(&v, &v);
    x = fabsf(v.x);
    y = fabsf(v.y);
    r *= UTL_GetCamScale(v.z);
    if (v.z <= 0.0f) {
        return 0;
    } else if (x + r < utl_cent_x && y + r < utl_cent_y) {
        return 3;
    } else if (x < utl_cent_x && y < utl_cent_y) {
        return 2;
    } else if (x - r < utl_cent_x && y - r < utl_cent_y) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
UTL_InitMatrix
================
*/
void UTL_InitMatrix(MagMtx *mtx)
{
    RwMatrixSetIdentity(mtx);
}

/*
================
UTL_TurnVMatrix

Turns mtx so that its z axis points against v
================
*/
void UTL_TurnVMatrix(MagMtx *mtx, MagVec *v)
{
    RwReal xz;
    RwReal ang;

    ang = RAD2DEG(atan2f(-v->x, -v->z));
    UTL_RotateY(mtx, ang);
    xz = UTL_GetSizeVectorXZ(v);
    ang = RAD2DEG(atan2f(v->y, xz));
    UTL_RotateX(mtx, ang);
}

/*
================
UTL_TurnDMatrix

Turns mtx so that it takes the direction v to the z axis. Nothing calls it
================
*/
void UTL_TurnDMatrix(MagMtx *mtx, MagVec *v)
{
    RwReal xz;
    RwReal ang;

    xz = UTL_GetSizeVectorXZ(v);
    ang = RAD2DEG(atan2f(v->y, xz));
    UTL_RotateX(mtx, ang);
    ang = RAD2DEG(atan2f(v->x, v->z));
    UTL_RotateY(mtx, -ang);
}

/*
================
UTL_VectorRotateY

Sets dst to src turned around the y axis; theta is in degrees
================
*/
void UTL_VectorRotateY(MagVec *dst, MagVec *src, float theta)
{
    float tmp;
    float tsin;
    float tcos;

    tsin = sinf(DEG2RAD(-theta));
    tcos = cosf(DEG2RAD(-theta));
    tmp = src->x * tcos - src->z * tsin;
    dst->z = src->x * tsin + src->z * tcos;
    dst->x = tmp;
    dst->y = src->y;
}

/*
================
UTL_Adj180

Brings an angle in degrees into the range from -180 to 180, without 180
================
*/
float UTL_Adj180(float r)
{
    while (r >= 180.0f) {
        r -= 360.0f;
    }
    while (r < -180.0f) {
        r += 360.0f;
    }
    return r;
}

/*
================
UTL_Adj180XYZ
================
*/
void UTL_Adj180XYZ(MagVec *v)
{
    v->x = UTL_Adj180(v->x);
    v->y = UTL_Adj180(v->y);
    v->z = UTL_Adj180(v->z);
}

/*
================
UTL_SwapInt
================
*/
void UTL_SwapInt(int *a, int *b)
{
    int c;

    c = *a;
    *a = *b;
    *b = c;
}

/*
================
UTL_WaitVSync

Waits for cnt vertical blanks
================
*/
void UTL_WaitVSync(int cnt)
{
    unsigned int s;

    s = GLB_v_cnt;
    while (s + cnt > GLB_v_cnt) {
        ;
    }
}

/*
================
UTL_GetRotY

Returns the angle about the y axis of the direction x, z, in degrees
================
*/
float UTL_GetRotY(float x, float z)
{
    return -RAD2DEG(atan2f(x, -z));
}

/*
================
UTL_ResetDrwFlag

Nothing sets the flag, and nothing calls this or the next one
================
*/
void UTL_ResetDrwFlag(void)
{
    utl_drw_flag = 0;
}

/*
================
UTL_IsDrw
================
*/
int UTL_IsDrw(void)
{
    return utl_drw_flag;
}

/*
================
UTL_SetDefaultFocus
================
*/
void UTL_SetDefaultFocus(Cam *cam)
{
    CAM_SetFocus(cam, 1.5f, 1.5f * 1.3f);
}

/*
================
UTL_SetFocus

f is relative to the default focus
================
*/
void UTL_SetFocus(Cam *cam, float f)
{
    f *= 1.5f;
    CAM_SetFocus(cam, f, f * 1.3f);
}

/*
================
UTL_GetHoleNoChar

The character for a hole in file names: 1 to 9, then a to i
================
*/
char UTL_GetHoleNoChar(int hole)
{
    return hole < 9 ? '1' + hole : 'a' + hole - 9;
}

/*
================
UTL_InitMdul

cent_x and cent_y are half of the screen's width and height
================
*/
void UTL_InitMdul(float cent_x, float cent_y)
{
    utl_cent_x = cent_x;
    utl_cent_y = cent_y;
}

/*
================
UTL_GetPnt2LineDistance

Returns the distance of a point from the line through v0 and v1. Nothing calls it
================
*/
float UTL_GetPnt2LineDistance(MagVec *pnt, MagVec *v0, MagVec *v1)
{
    MagVec v;

    UTL_GetPnt2LineVertical(&v, pnt, v0, v1);
    return UTL_GetSizeVector(&v);
}

/*
================
UTL_GetPnt2LineVertical

Gives the vector from a point to the nearest point on the line through v0 and v1
================
*/
void UTL_GetPnt2LineVertical(MagVec *dst, MagVec *pnt, MagVec *v0, MagVec *v1)
{
    MagVec b;
    MagVec v;
    MagVec v2;
    float bs;
    float f;

    RwV3dSub(&b, v1, v0);
    bs = b.x * b.x + b.y * b.y + b.z * b.z;
    RwV3dSub(&v2, pnt, v0);
    f = (v2.x * b.x + v2.y * b.y + v2.z * b.z) / bs;
    RwV3dScale(&v, &b, f);
    RwV3dAdd(&v, &v, v0);
    RwV3dSub(&v, &v, pnt);
    *dst = v;
}

/*
================
UTL_ReadBmpTex

Loads a raster from an image file, with a second file as mask if mask_fname isn't NULL. Sets *raster to NULL if that fails
================
*/
void UTL_ReadBmpTex(RwRaster **raster, char *path, char *fname, char *mask_fname)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int width;
    int height;
    int depth;
    int format;
    RwImage *image;

    RwImageSetPath(path);
    if (mask_fname) {
        image = RwImageReadMaskedImage(fname, mask_fname);
    } else {
        image = RwImageRead(fname);
    }

    if (!image) {
        printf("Could not generate image.(...path='%s' / file '%s' )\n", path, fname);
        *raster = NULL;
    } else {
        width = RwImageGetWidth(image);
        height = RwImageGetHeight(image);
        depth = RwImageGetDepth(image);
        image = RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
        *raster = RwRasterCreate(width, height, depth, rwRASTERTYPETEXTURE);
        *raster = RwRasterSetFromImage(*raster, image);

        if (!RwImageDestroy(image)) {
            // nothing under this test in the release
        }
    }
}

/*
================
UTL_InitDmyFileList

Makes room for a list of up to 256 files for MAGSYS_SetDummyFileList. Returns -1 if file_max is larger
================
*/
int UTL_InitDmyFileList(int file_max)
{
    int i;
    int mt;

    if (file_max > 256) {
        return -1;
    }
    mt = MEM_SetType2(MAGSYS_MEMTYPE_DMY_FILE_LIST);
    utl_dmy_file_list_buf = MEM_Alloc(-1, -1, file_max * 128);
    MEM_SetType2(mt);
    memset(utl_dmy_file_list_buf, 0, file_max * 128);
    for (i = 0; i < file_max; i++) {
        utl_dmy_file_list[i] = &utl_dmy_file_list_buf[i * 128];
    }
    utl_dmy_file_num = 0;
    utl_dmy_file_max = file_max;
    return 0;
}

/*
================
UTL_TermDmyFileList
================
*/
void UTL_TermDmyFileList(void)
{
    int i;

    MEM_Free(utl_dmy_file_list_buf);
    utl_dmy_file_list_buf = NULL;
    for (i = 0; i < utl_dmy_file_max; i++) {
        utl_dmy_file_list[i] = NULL;
    }
    utl_dmy_file_num = 0;
    MAGSYS_SetDummyFileList(NULL);
}

/*
================
UTL_AddDmyFileList

Returns -1 if the list is full or the name has 128 characters or more
================
*/
int UTL_AddDmyFileList(char *str)
{
    if (utl_dmy_file_num < utl_dmy_file_max) {
        if (strlen(str) >= 128) {
            return -1;
        }
        strcpy(utl_dmy_file_list[utl_dmy_file_num], str);
        utl_dmy_file_num++;
        return 0;
    }
    return -1;
}

/*
================
UTL_SetDmyFileList

Ends the list with an empty name and passes it on.
BUG: a full list has no room for that name. The pointer behind it is NULL, or after 256 files belongs to another variable
================
*/
void UTL_SetDmyFileList(void)
{
    if (utl_dmy_file_num > 0) {
        strcpy(utl_dmy_file_list[utl_dmy_file_num], "");
        MAGSYS_SetDummyFileList(utl_dmy_file_list);
    } else {
        MAGSYS_SetDummyFileList(NULL);
    }
}

/*
================
UTL_GetAlphaBlendStr

Returns the name of a blend mode of RenderWare
================
*/
char *UTL_GetAlphaBlendStr(int no)
{
    static char *blend_str[13] = {
        "BLENDNABLEND",
        "BLENDZERO          (0,    0,    0,    0   )",
        "BLENDONE           (1,    1,    1,    1   )",
        "BLENDSRCCOLOR      (Rs,   Gs,   Bs,   As  )",
        "BLENDINVSRCCOLOR   (1-Rs, -1Gs, 1-Bs, 1-As)",
        "BLENDSRCALPHA      (As,   As,   As,   As  )",
        "BLENDINVSRCALPHA   (1-As, 1-As, 1-As, 1-As)",
        "BLENDDESTALPHA     (Ad,   Ad,   Ad,   Ad  )",
        "BLENDINVDESTALPHA  (1-Ad, 1-Ad, 1-Ad, -1Ad)",
        "BLENDDESTCOLOR     (Rd,   Gd,   Bd,   Ad  )",
        "BLENDINVDESTCOLOR  (1-Rd, 1-Gd, 1-Bd, 1-Ad)",
        "BLENDSRCALPHASAT   (f,    f,    f,    1   )  f = min (As, 1-Ad)",
        ""
    };

    if (no >= 12) {
        no = 12;
    }
    return blend_str[no];
}

/*
================
UTL_InitCaptureNo

Sets the number in the name of the next screen shot
================
*/
void UTL_InitCaptureNo(int no)
{
    utl_capture_no = no;
}

/*
================
UTL_Capture

Writes a screen shot to the host computer, as the bare pixels. Nothing calls it
================
*/
void UTL_Capture(void)
{
    sceGsStoreImage sp;
    u_long128 *image_buf;
    unsigned int m;
    u_int fd;
    char fname[128];
    sceDmaChan *dmach;

    UTL_WaitVSync(10);
    dmach = sceDmaGetChan(1);
    sceDmaSync(dmach, 0, 100000);
    m = (unsigned int) MEM_Alloc(-1, -1, 640 * 448 * 3 + 128);
    if (m == 0) {
        printf("capture malloc error !!\n");
        return;
    }

    image_buf = (u_long128 *) (m & 0x7FFFFFF0);
    sceGsSetDefStoreImage(&sp, 0, 10, 1, 0, 0, 640, 448);
    UTL_WaitVSync(10);
    FlushCache(0);
    UTL_WaitVSync(10);
    sceGsExecStoreImage(&sp, image_buf);
    UTL_WaitVSync(10);
    sceGsSyncPath(0, 0);
    sprintf(fname, "host0:/export/cdimage/golf/test/capture/image%02d.raw", utl_capture_no);
    if ((fd = sceOpen(fname, 0x602)) == -1) {    // for writing, as a new file. BUG: the memory isn't freed here
        printf("can not open '%s'\n", fname);
        return;
    }

    sceWrite(fd, image_buf, 640 * 448 * 3);
    sceClose(fd);
    MEM_Free((void *) m);
    UTL_WaitVSync(10);
    utl_capture_no++;
}

/*
================
UTL_GetCrossPntOfLineAndCircle

Finds the points c1 and c2 where the line through pp and p crosses a circle, on the ground. Returns the distance of the centre
from the line. If it is larger than r, c1 and c2 aren't set
================
*/
float UTL_GetCrossPntOfLineAndCircle(MagVec *c1, MagVec *c2, MagVec *p, MagVec *pp, MagVec *center, float r)
{
    float ang;
    float dist;
    float x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec v;
    MagVec v2;
    MagMtx mtx;

    ang = RAD2DEG(atan2f(p->z - pp->z, p->x - pp->x));

    UTL_InitMatrix(&mtx);
    UTL_RotateY(&mtx, -ang);
    SET_VECTOR(&v, -center->x, 0.0f, -center->z);
    UTL_Translate(&mtx, &v);
    SET_VECTOR(&v2, p->x, 0.0f, p->z);
    UTL_Transform(&mtx, &v2, &v2);

    dist = fabsf(v2.z);
    if (dist > r) {
        return dist;
    }
    SET_VECTOR(&v, sqrtf(r * r - dist * dist), 0.0f, 0.0f);

    UTL_InitMatrix(&mtx);
    SET_VECTOR(&v2, center->x, 0.0f, center->z);
    UTL_Translate(&mtx, &v2);
    UTL_RotateY(&mtx, ang);
    UTL_Transform(&mtx, c1, &v);
    v.x *= -1.0f;
    UTL_Transform(&mtx, c2, &v);

    return dist;
}

/*
================
UTL_MemAlloc

MEM_Alloc for memory that has to be there: without it the game stops after some prints
================
*/
void *UTL_MemAlloc(int type, int type2, int size)
{
    int i;
    void *p;

    p = MEM_Alloc(type, type2, size);
    if (!p) {
        printf("\n\n\n\n\n\n\n\n\n\n\n\n< < < < < < < < malloc error > > > > > > > > > > \n\n\n\n");
        MEM_DispInfo(-1, -1, 0, 1);
        printf("\n\n\n\n\n");
        for (i = 0; i < MAGSYS_MEMTYPE_NUM; i++) {
            MEM_DispInfo(i, -1, 0, 0);
        }
        printf("Mem Free = %x\n", MEM_GetFree());
        printf("Max Free = %x\n", MEM_GetMaxFree());
        printf("\n\n\n\n\n");
        for (;;) {
        }
    }
    return p;
}

/*
================
UTL_DrwNowLoading

Shows load2.bmp, with a camera of its own if cam is NULL. Nothing calls it
================
*/
void UTL_DrwNowLoading(Cam *cam)
{
    RWFASTSPRITE spr;
    Cam tmp_cam;
    Cam *cam_p;
    static char path[64];
    static char fname[64];

    if (!cam) {
        cam_p = &tmp_cam;
        CAM_Init(cam_p);
    } else {
        cam_p = cam;
    }
    CAM_SetCurrent(cam_p);
    CAM_Clear();
    CAM_Begin();
    strcpy(path, "cdrom0:/");
    strcpy(fname, "load2.bmp");
    MAGSYS_ConvCdFname(fname, 0);
    UTL_ReadBmpTex(&spr.raster, path, fname, NULL);

    SET_COLOR(&spr.col, 255, 255, 255, 255);
    SET_VECTOR(&spr.p0, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&spr.p1, 1024.0f, 512.0f, 0.0f);
    spr.w = 512.0f;
    spr.h = 512.0f;
    spr.u = spr.v = 0.0f;
    RWSortFastSprite(&spr);
    CAM_End();
    CAM_ShowRaster();
    RwRasterDestroy(spr.raster);
    if (!cam) {
        CAM_Term(cam_p);
    }
}

/*
================
UTL_DrwClump

Draws a clump at p, turned by r
================
*/
int UTL_DrwClump(RpClump *clump, MagVec *p, MagVec *r)
{
    RwFrame *frame;
    MagMtx *mtx;

    frame = RpClumpGetFrame(clump);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            UTL_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            UTL_Translate(mtx, p);
            UTL_RotateZXY(mtx, r);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(clump);
            return 0;
        }
    }
    return -1;
}

/*
================
UTL_DispMemInfo
================
*/
void UTL_DispMemInfo(void)
{
    int i;

    for (i = 0; i < MAGSYS_MEMTYPE_NUM; i++) {
        MEM_DispInfo(i, -1, 0, 0);
    }
    printf("Mem Free = %x\n", MEM_GetFree());
    printf("Max Free = %x\n", MEM_GetMaxFree());
}

/*
================
UTL_DispErrFunc

Shows the message of a fatal error (see DBG_SetErrCbFunc). NOTE: the original doesn't pass on the three arguments, so
numbers in the message are wrong
================
*/
void UTL_DispErrFunc(char *str, void *var1, void *var2, void *var3)
{
    CAM_Begin();
    DBG_FontPrint(NULL, 40, 40, str);
    CAM_End();
    CAM_ShowRaster();
}
