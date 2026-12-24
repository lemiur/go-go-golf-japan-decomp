// library.h -- the library functions the game calls: C library, Sony libraries, RenderWare 3
//
// Written by hand: the debug info has no prototypes for them, and no SDK header was at hand. They are written down from
// knowledge of the libraries' public interfaces, with the types of types.h; the first ones come from the Hard Hitter project.
// What a matching call confirms is the number of parameters and which are int, 64-bit, float or pointer; not const, not
// signedness, not what a pointer points to. Add a function here when a new one turns up.
//
// Japanese release: the European one's header without the 37 functions that this release doesn't call, and with the 25 that only this one
// calls: animation by key frames (RpAnimSequence), RpMorph, and Sony's older DMA functions.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

// C library
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
void bzero(void *dst, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
size_t strlen(const char *s);
int toupper(int c);
int rand(void);
void exit(int status);
double sin(double x);
double cos(double x);
double sqrt(double x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float acosf(float x);
float atan2f(float y, float x);
float sqrtf(float x);
#define M_PI 3.14159265358979323846    // math.h
double floor(double x);
int atoi(const char *s);
int sscanf(const char *s, const char *format, ...);
void srand(unsigned int seed);

// Sony kernel
int AddIntcHandler(int cause, int (*handler)(), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int RotateThreadReadyQueue(int priority);
extern int _gp;    // set by the linker; its address is a thread's $gp
extern int _end;    // set by the linker; its address is the end of the program
extern int _stack;    // set by the linker; its address is the start of the stack's memory
// the end of an interrupt handler: waits for its writes and allows interrupts again
#define ExitHandler() __asm__ volatile("sync.l; ei")

// timer 0 and its interrupt, with the names of Sony's manuals (kernelRW/sky.c, opening/rwopen.c)
#define T0_COUNT  ((volatile u_int *) 0x10000000)
#define T0_MODE   ((volatile u_int *) 0x10000010)
#define T0_COMP   ((volatile u_int *) 0x10000020)
#define T0_HOLD   ((volatile u_int *) 0x10000030)
#define INTC_TIM0 9
void FlushCache(int operation);

// Sony files, IOP and RPC
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceLseek(int fd, int offset, int whence);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadIopHeap(const char *name, void *addr);
int sceSifLoadModule(const char *name, int args, const char *argp);

// Sony disc
int sceCdInit(int mode);
int sceCdDiskReady(int mode);
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdReadIOPm(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdGetError(void);

// Sony graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);
int *sceGsSyncVCallback(int (*func)(int));
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDmaAddRef(sceDmaTag **tag, int size, void *addr);
void sceDmaAddEnd(sceDmaTag **tag, int size, void *addr);
int sceDevVif0Reset(void);
int sceDevVu0Reset(void);
void sceVu0AddVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);
void sceVu0ScaleVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float s);
float sceVu0InnerProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
int sceGsSyncV(int mode);
void sceVu0SubVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);
void sceVu0DivVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float q);

// Sony memory card
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcFlush(int fd);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);

// Sony movies
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);

// Sony pads, sound and clock
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int sceSdRemoteInit(void);
int sceSdRemote(int mode, ...);

// RenderWare core. Its macros have their public names, from knowledge of the library: the debug info doesn't have them
#define FALSE 0
#define TRUE 1
#define rwObjectGetParent(object) (((const RwObject *) (object))->parent)
#define RwMatrixGetRight(matrix) (&(matrix)->right)
#define RwMatrixGetUp(matrix) (&(matrix)->up)
#define RwMatrixGetAt(matrix) (&(matrix)->at)
#define RwMatrixGetPos(matrix) (&(matrix)->pos)
// This compiler leaves both jumps of a do-while (0) in the code, so it is known which macros have one
#define RwMatrixSetIdentity(m) \
    do { \
        (m)->right.x = (m)->up.y = (m)->at.z = 1.0f; \
        (m)->right.y = (m)->right.z = (m)->up.x = 0.0f; \
        (m)->up.z = (m)->at.x = (m)->at.y = 0.0f; \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f; \
        (m)->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL; \
    } while (0)
#define RwV3dAdd(o, a, b) ((o)->x = (a)->x + (b)->x, (o)->y = (a)->y + (b)->y, (o)->z = (a)->z + (b)->z)
#define RwV3dSub(o, a, b) ((o)->x = (a)->x - (b)->x, (o)->y = (a)->y - (b)->y, (o)->z = (a)->z - (b)->z)
#define RwV3dScale(o, a, s) ((o)->x = (a)->x * (s), (o)->y = (a)->y * (s), (o)->z = (a)->z * (s))
// the same as statements
#define RwV3dAddMacro(o, a, b) \
    do { \
        (o)->x = (a)->x + (b)->x; \
        (o)->y = (a)->y + (b)->y; \
        (o)->z = (a)->z + (b)->z; \
    } while (0)
#define RwV3dScaleMacro(o, a, s) \
    do { \
        (o)->x = (a)->x * (s); \
        (o)->y = (a)->y * (s); \
        (o)->z = (a)->z * (s); \
    } while (0)
#define RwV3dDotProduct(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)
#define RwV3dCrossProduct(o, a, b) \
    ((o)->x = (a)->y * (b)->z - (a)->z * (b)->y, \
     (o)->y = (a)->z * (b)->x - (a)->x * (b)->z, \
     (o)->z = (a)->x * (b)->y - (a)->y * (b)->x)
#define RwIm2DVertexSetScreenX(vert, scrnx) ((vert)->u.els.scrVertex.x = (scrnx))
#define RwIm2DVertexSetScreenY(vert, scrny) ((vert)->u.els.scrVertex.y = (scrny))
#define RwIm2DVertexSetScreenZ(vert, scrnz) ((vert)->u.els.scrVertex.z = (scrnz))
#define RwIm2DVertexSetU(vert, texU, recipz) ((vert)->u.els.u = (texU))
#define RwIm2DVertexSetV(vert, texV, recipz) ((vert)->u.els.v = (texV))
#define RwIm2DVertexSetRecipCameraZ(vert, recipz) ((vert)->u.els.recipZ = (recipz))
#define RwIm2DVertexSetIntRGBA(v, r, g, b, a) \
    do { \
        (v)->u.els.color.red = (r); \
        (v)->u.els.color.green = (g); \
        (v)->u.els.color.blue = (b); \
        (v)->u.els.color.alpha = (a); \
    } while (0)
// draw_poly shows that the position fills objVertex_w as well, with z
#define RwIm3DVertexSetPos(vert, imx, imy, imz) \
    ((vert)->u.els.objVertex.x = (imx), (vert)->u.els.objVertex.y = (imy), \
     (vert)->u.els.objVertex.z = (vert)->u.els.objVertex_w = (imz))
#define RwIm3DVertexSetU(vert, imu) ((vert)->u.els.u = (imu))
#define RwIm3DVertexSetV(vert, imv) ((vert)->u.els.v = (imv))
#define RwIm3DVertexSetRGBA(vert, r, g, b, a) \
    ((vert)->u.els.color.red = (r), (vert)->u.els.color.green = (g), (vert)->u.els.color.blue = (b), (vert)->u.els.color.alpha = (a))
extern RwGlobals ourGlobals;    // reached through these macros, which have the public names of RenderWare's headers
#define rwsprintf ourGlobals.stringFuncs.vecSprintf
#define rwvsprintf ourGlobals.stringFuncs.vecVsprintf
#define rwstrcpy ourGlobals.stringFuncs.vecStrcpy
#define rwstrncpy ourGlobals.stringFuncs.vecStrncpy
#define rwstrcat ourGlobals.stringFuncs.vecStrcat
#define rwstrncat ourGlobals.stringFuncs.vecStrncat
#define rwstrrchr ourGlobals.stringFuncs.vecStrrchr
#define rwstrchr ourGlobals.stringFuncs.vecStrchr
#define rwstrstr ourGlobals.stringFuncs.vecStrstr
#define rwstrcmp ourGlobals.stringFuncs.vecStrcmp
#define rwstricmp ourGlobals.stringFuncs.vecStricmp
#define rwstrlen ourGlobals.stringFuncs.vecStrlen
#define rwstrupr ourGlobals.stringFuncs.vecStrupr
#define rwstrlwr ourGlobals.stringFuncs.vecStrlwr
#define rwstrtok ourGlobals.stringFuncs.vecStrtok
#define rwsscanf ourGlobals.stringFuncs.vecSscanf
#define RwMalloc(size) (ourGlobals.memoryFuncs.rwmalloc(size))
#define RwFree(ptr) (ourGlobals.memoryFuncs.rwfree(ptr))
#define RwRealloc(ptr, size) (ourGlobals.memoryFuncs.rwrealloc(ptr, size))
#define RwCalloc(num, size) (ourGlobals.memoryFuncs.rwcalloc(num, size))
RwBool RwEngineInit(RwMemoryFunctions *memFuncs);
RwBool RwEngineOpen(RwEngineOpenParams *initParams);
RwBool RwEngineStart(void);
RwBool RwEngineStop(void);
RwBool RwEngineClose(void);
RwBool RwEngineTerm(void);
RwBool RwEngineSetVideoMode(RwInt32 modeIndex);
RwFileFunctions *RwOsGetFileInterface(void);
RwMemoryFunctions *RwOsGetMemoryInterface(void);
RwBool RwResourcesEmptyArena(void);
RwBool RwResourcesSetArenaSize(RwUInt32 size);
RwBool RwRenderStateSet(RwRenderState state, void *value);
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType, RwSky2DVertex *vertices, RwInt32 numVertices);
void *RwIm3DTransform(RwSkyIm3DVertex *pVerts, RwUInt32 numVerts, RwMatrix *ltm, RwUInt32 flags);
RwBool RwIm3DRenderPrimitive(RwPrimitiveType primType);
RwBool RwIm3DEnd(void);
RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData);
RwBool RwStreamClose(RwStream *stream, void *pData);
RwBool RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut, RwUInt32 *versionOut);
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *matrix);
RwMatrix *RwMatrixUpdate(RwMatrix *matrix);
RwMatrix *RwMatrixRotate(RwMatrix *matrix, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix *RwMatrixScale(RwMatrix *matrix, const RwV3d *scale, RwOpCombineType combineOp);
RwMatrix *RwMatrixTranslate(RwMatrix *matrix, const RwV3d *translation, RwOpCombineType combineOp);
RwMatrix *RwMatrixTransform(RwMatrix *matrix, const RwMatrix *transform, RwOpCombineType combineOp);
RwFrame *RwFrameCreate(void);
RwBool RwFrameDestroy(RwFrame *frame);
RwMatrix *RwFrameGetMatrix(RwFrame *frame);
RwMatrix *RwFrameGetLTM(RwFrame *frame);
RwFrame *RwFrameUpdateObjects(RwFrame *frame);
RwFrame *RwFrameSetIdentity(RwFrame *frame);
RwFrame *RwFrameTranslate(RwFrame *frame, const RwV3d *v, RwOpCombineType combine);
RwInt32 RwEngineGetCurrentVideoMode(void);
RwVideoMode *RwEngineGetVideoModeInfo(RwVideoMode *modeinfo, RwInt32 modeIndex);
RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length);
RwReal RwIm2DGetNearScreenZ(void);
RwReal RwIm2DGetFarScreenZ(void);
RwBool RwIm2DRenderLine(RwSky2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);
RwReal RwV3dNormalize(RwV3d *out, const RwV3d *in);
RwFrame *RwFrameRotate(RwFrame *frame, const RwV3d *axis, RwReal angle, RwOpCombineType combine);
RwFrame *RwFrameScale(RwFrame *frame, const RwV3d *v, RwOpCombineType combine);
RwFrame *RwFrameForAllChildren(RwFrame *frame, RwFrameCallBack callBack, void *data);
void RwSkyInitWorldPipeline(void);

// RenderWare camera
RwCamera *RwCameraCreate(void);
RwBool RwCameraDestroy(RwCamera *camera);
RwCamera *RwCameraBeginUpdate(RwCamera *camera);
RwCamera *RwCameraEndUpdate(RwCamera *camera);
RwCamera *RwCameraClear(RwCamera *camera, RwRGBA *colour, RwInt32 clearMode);
RwCamera *RwCameraShowRaster(RwCamera *camera, void *pDev, RwUInt32 flags);
RwCamera *RwCameraGetCurrentCamera(void);
RwFrame *RwCameraGetFrame(const RwCamera *camera);
RwCamera *RwCameraSetFrame(RwCamera *camera, RwFrame *frame);
RwRaster *RwCameraGetRaster(const RwCamera *camera);
RwCamera *RwCameraSetRaster(RwCamera *camera, RwRaster *raster);
RwRaster *RwCameraGetZRaster(const RwCamera *camera);
RwCamera *RwCameraSetZRaster(RwCamera *camera, RwRaster *zRaster);
const RwV2d *RwCameraGetViewWindow(const RwCamera *camera);
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow);
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip);
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip);
RwCamera *RwCameraSetFogDistance(RwCamera *camera, RwReal fogDistance);
RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere);
RpWorld *RwCameraGetWorld(const RwCamera *camera);
RwReal RwCameraGetNearClipPlane(const RwCamera *camera);
RwReal RwCameraGetFarClipPlane(const RwCamera *camera);

// RenderWare rasters, images and textures
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);
RwBool RwRasterDestroy(RwRaster *raster);
RwInt32 RwRasterGetWidth(const RwRaster *raster);
RwInt32 RwRasterGetHeight(const RwRaster *raster);
RwInt32 RwRasterGetStride(const RwRaster *raster);
RwUInt8 *RwRasterLock(RwRaster *raster, RwInt32 lockMode);
RwRaster *RwRasterUnlock(RwRaster *raster);
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image);
RwImage *RwImageRead(const RwChar *imageName);
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskname);
RwBool RwImageDestroy(RwImage *image);
RwInt32 RwImageGetWidth(const RwImage *image);
RwInt32 RwImageGetHeight(const RwImage *image);
RwInt32 RwImageGetDepth(const RwImage *image);
const RwChar *RwImageSetPath(const RwChar *path);
RwImage *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth, RwInt32 *npHeight, RwInt32 *npDepth, RwInt32 *npFormat);
RwImage *RwImageReadBMP(const RwChar *imageName);
RwBool RwImageRegisterImageFormat(const RwChar *extension, RwImageCallBackRead imageRead, RwImageCallBackWrite imageWrite);
RwTexture *RwTextureCreate(RwRaster *raster);
RwBool RwTextureDestroy(RwTexture *texture);
RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name);
RwTexture *RwTextureSetFilterMode(RwTexture *texture, RwTextureFilterMode filtering);
RwTexDictionary *RwTexDictionaryCreate(void);
RwBool RwTexDictionaryDestroy(RwTexDictionary *dict);
RwTexDictionary *RwTexDictionarySetCurrent(RwTexDictionary *dict);
RwRaster *RwRasterGetParent(const RwRaster *raster);
RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth);
RwImage *RwImageAllocatePixels(RwImage *image);
RwInt32 RwImageGetStride(const RwImage *image);
RwUInt8 *RwImageGetPixels(const RwImage *image);
RwRGBA *RwImageGetPalette(const RwImage *image);

// RenderWare world
RpWorld *RpWorldCreate(RwBBox *boundingBox);
RwBool RpWorldPluginAttach(void);
const RwV3d *RpWorldGetOrigin(const RpWorld *world);
RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera);
RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light);
RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light);
RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector);
RpClump *RpClumpStreamRead(RwStream *stream);
RwFrame *RpClumpGetFrame(const RpClump *clump);
RwBool RpClumpDestroy(RpClump *clump);
RpClump *RpClumpRender(RpClump *clump);
RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData);
RwFrame *RpAtomicGetFrame(const RpAtomic *atomic);
#define RpAtomicRender(atomic) ((atomic)->renderCallBack(atomic))
const RpGeometry *RpGeometryForAllMaterials(const RpGeometry *geometry, RpMaterialCallBack fpCallBack, void *pData);
RpLight *RpLightCreate(RwInt32 type);
RwBool RpLightDestroy(RpLight *light);
RpLight *RpLightSetColor(RpLight *light, const RwRGBAReal *color);
RpLight *RpLightSetFlags(RpLight *light, RwUInt32 flags);
RpLight *RpLightSetFrame(RpLight *light, RwFrame *frame);
RpWorld *RpLightGetWorld(const RpLight *light);
RwBool RpWorldDestroy(RpWorld *world);
RpWorld *RpWorldRender(RpWorld *world);
RpWorld *RpWorldStreamRead(RwStream *stream);
const RwBBox *RpWorldGetBBox(const RpWorld *world);
RwUInt32 RpWorldGetFlags(const RpWorld *world);
RwInt32 RpWorldGetNumMaterials(const RpWorld *world);
RwInt32 RpWorldGetNumClumps(RpWorld *world);
RpWorld *RpWorldAddClump(RpWorld *world, RpClump *clump);
RpWorld *RpWorldRemoveClump(RpWorld *world, RpClump *clump);
RpWorld *RpWorldRemoveCamera(RpWorld *world, RwCamera *camera);
RpWorld *RpWorldForAllClumps(RpWorld *world, RpClumpCallBack fpCallBack, void *pData);
RpWorld *RpWorldForAllLights(RpWorld *world, RpLightCallBack fpCallBack, void *pData);
RpWorld *RpWorldForAllMaterials(RpWorld *world, RpMaterialCallBack fpCallBack, void *pData);
RpWorld *RpClumpGetWorld(const RpClump *clump);
RwBool RpAtomicDestroy(RpAtomic *atomic);
RpClump *RpAtomicGetClump(const RpAtomic *atomic);
RpGeometry *RpAtomicGetGeometry(const RpAtomic *atomic);
RpInterpolator *RpAtomicGetInterpolator(RpAtomic *atomic);
RpInterpolator *RpInterpolatorSetStartMorphTarget(RpInterpolator *interpolator, RwInt32 morphTarget);
RpInterpolator *RpInterpolatorSetEndMorphTarget(RpInterpolator *interpolator, RwInt32 morphTarget);
RpInterpolator *RpInterpolatorSetValue(RpInterpolator *interpolator, RwReal value);
RpGeometry *RpGeometryLock(RpGeometry *geometry, RwInt32 lockMode);
RpGeometry *RpGeometryUnlock(RpGeometry *geometry);
RwUInt32 RpGeometryGetFlags(const RpGeometry *geometry);
RpGeometry *RpGeometrySetFlags(RpGeometry *geometry, RwUInt32 flags);
RwInt32 RpGeometryGetNumMorphTargets(const RpGeometry *geometry);
RpMorphTarget *RpGeometryGetMorphTarget(const RpGeometry *geometry, RwInt32 morphTarget);
RwInt32 RpGeometryGetNumVertices(const RpGeometry *geometry);
RwInt32 RpGeometryGetNumTriangles(const RpGeometry *geometry);
RpTriangle *RpGeometryGetTriangles(const RpGeometry *geometry);
RwV3d *RpMorphTargetGetVertices(const RpMorphTarget *morphTarget);
RwTexture *RpMaterialGetTexture(const RpMaterial *material);
const RwRGBA *RpMaterialGetColor(const RpMaterial *material);
RpMaterial *RpMaterialSetColor(RpMaterial *material, const RwRGBA *color);
const RwRGBAReal *RpLightGetColor(const RpLight *light);
RwFrame *RpLightGetFrame(const RpLight *light);

// RenderWare toolkits
RtCharset *RtCharsetCreate(const RwRGBA *foreGround, const RwRGBA *backGround);
RwBool RtCharsetDestroy(RtCharset *charSet);
RtCharset *RtCharsetSetColors(RtCharset *charSet, const RwRGBA *foreGround, const RwRGBA *backGround);

// RenderWare animation and bones plug-ins
RwBool RpAnimPluginAttach(void);
RpAnimSequence *RpAnimSequenceCreate(const RwChar *name, RpAnimType type, RwInt32 numKeys, RwInt32 numInterps);
RwBool RpAnimSequenceDestroy(RpAnimSequence *sequence);
RwChar *RpAnimSequenceGetName(RpAnimSequence *sequence);
RpAnimSequence *RpAnimSequenceSetRotateKey(RpAnimSequence *sequence, RwInt32 key, RtQuat *quat);
RpAnimSequence *RpAnimSequenceSetTranslateKey(RpAnimSequence *sequence, RwInt32 key, RwV3d *vector);
RpRotateKey *RpAnimSequenceGetRotateKey(RpAnimSequence *sequence, RwInt32 key);
RpTranslateKey *RpAnimSequenceGetTranslateKey(RpAnimSequence *sequence, RwInt32 key);
RpAnimSequence *RpAnimFrameGetRotationSequence(RwFrame *frame, const RwChar *name);
RpAnimSequence *RpAnimFrameGetTranslationSequence(RwFrame *frame, const RwChar *name);
RpAnimSequence *RpAnimSequenceSetInterpolator(RpAnimSequence *sequence, RwInt32 interp, RwInt32 startKey, RwInt32 endKey, RwReal time);
RwFrame *RpAnimFrameAddSequence(RwFrame *frame, RpAnimSequence *sequence);
RwFrame *RpAnimFrameRemoveSequence(RwFrame *frame, RpAnimSequence *sequence);
RwFrame *RpAnimFrameForAllSequences(RwFrame *frame, RpAnimFrameForAllSequencesCallBack callBack, void *data);
RpClump *RpAnimClumpAddSequence(RpClump *clump, const RwChar *name, RpAnimClumpSequenceCallBack callBack, void *data);
RpClump *RpAnimClumpRemoveSequence(RpClump *clump, const RwChar *name);
RpClump *RpAnimClumpStartSequence(RpClump *clump, const RwChar *name, RwBool forward, RwInt32 priority, RwReal position);
RpClump *RpAnimClumpStopSequence(RpClump *clump, const RwChar *name);
RpClump *RpAnimClumpAddTime(RpClump *clump, RwReal time);
RpClump *RpAnimClumpForAllSequences(RpClump *clump, RpAnimClumpForAllSequencesCallBack callBack, void *data);
RwChar *RpAnimClumpSequenceGetName(RpAnimClumpSequence *sequence);
RwBool RpMorphPluginAttach(void);
RpGeometry *RpMorphGeometryCreateInterpolators(RpGeometry *geometry, RwInt32 numInterpolators);
RpGeometry *RpMorphGeometrySetInterpolator(RpGeometry *geometry, RwInt32 interpNum, RwInt32 startMorphTarget, RwInt32 endMorphTarget, RwReal time);
RpGeometry *RpMorphGeometrySetNextInterpolator(RpGeometry *geometry, RwInt32 interpNum, RwInt32 nextInterpNum);
RpGeometry *RpMorphGeometrySetCallBack(RpGeometry *geometry, RpMorphGeometryCallBack callBack);
RpAtomic *RpMorphAtomicSetCurrentInterpolator(RpAtomic *atomic, RwInt32 interpNum);
RwInt32 RpMorphAtomicGetCurrentInterpolator(RpAtomic *atomic);
RpMorphInterpolator *RpMorphAtomicGetInterpolator(RpAtomic *atomic, RwInt32 interpNum);
RpAtomic *RpMorphAtomicSetTime(RpAtomic *atomic, RwReal position);
RpAtomic *RpMorphAtomicAddTime(RpAtomic *atomic, RwReal time);
RwBool RpMemInfoPluginAttach(void);
RwBool RpSkySelectDeepZBuffer(RwBool deepZ);
RwBool RtQuatConvertFromMatrix(RtQuat *quat, const RwMatrix *matrix);
RwImage *RwImageReadPNG(const RwChar *imageName);
RwBool RpBonePluginAttach(void);
RpClump *RpBoneClumpInitialize(RpClump *clump);
RpClump *RpBoneClumpSkinUpdate(RpClump *clump);

// RenderWare toolkits
RtCharset *RtCharsetPrint(RtCharset *charSet, const RwChar *string, RwInt32 x, RwInt32 y);
RtCharset *RtCharsetGetDesc(RtCharset *charset, RtCharsetDesc *desc);
void Rt2dOpen(RwCamera *cam);
void Rt2dClose(void);
Rt2dBrush *Rt2dBrushCreate(void);
RwBool Rt2dBrushDestroy(Rt2dBrush *brush);
Rt2dBrush *Rt2dBrushSetRGBA(Rt2dBrush *brush, RwRGBA *col0, RwRGBA *col1, RwRGBA *col2, RwRGBA *col3);
Rt2dBrush *Rt2dBrushSetUV(Rt2dBrush *brush, RwV2d *uv0, RwV2d *uv1, RwV2d *uv2, RwV2d *uv3);
Rt2dBrush *Rt2dBrushSetTexture(Rt2dBrush *brush, RwTexture *texture);
Rt2dBrush *Rt2dBrushSetWidth(Rt2dBrush *brush, RwReal width);
Rt2dPath *Rt2dPathCreate(void);
RwBool Rt2dPathDestroy(Rt2dPath *path);
Rt2dPath *Rt2dPathMoveto(Rt2dPath *path, RwReal x, RwReal y);
Rt2dPath *Rt2dPathLineto(Rt2dPath *path, RwReal x, RwReal y);
Rt2dPath *Rt2dPathRect(Rt2dPath *path, RwReal x, RwReal y, RwReal w, RwReal h);
Rt2dPath *Rt2dPathStroke(Rt2dPath *path, Rt2dBrush *brush);
Rt2dPath *Rt2dPathFill(Rt2dPath *path, Rt2dBrush *brush);
const Rt2dPath *Rt2dPathGetBBox(const Rt2dPath *path, Rt2dBBox *bbox);
RwBool Rt2dDeviceSetCamera(RwCamera *cam);
RwBool Rt2dDeviceSetFlat(RwReal r);
Rt2dPath *Rt2dDeviceGetClippath(Rt2dPath *path);
RwBool Rt2dCTMPush(void);
RwBool Rt2dCTMPop(void);
RwBool Rt2dCTMSetIdentity(void);
RwMatrix *Rt2dCTMScale(RwReal x, RwReal y);
RwMatrix *Rt2dCTMTranslate(RwReal x, RwReal y);
RwMatrix *Rt2dCTMRotate(RwReal theta);

// libpng 1.2.0, for kernelRW/mtpng.c

// <stdarg.h>, for functions of the game with "..."
#define va_start(ap, last) \
    ((ap) = (va_list) ((char *) __builtin_next_arg(last) - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))
#define va_arg(ap, type) (*(type *) (void *) (((ap) = (va_list) ((char *) (ap) + 8)) - 8))
#define va_end(ap)

// Macros for expressions that repeat. The names are ours: the original's aren't recorded. All of these come from Hard Hitter, by the same
// studio, where compiling confirmed them. Matching functions confirm each of them here, too.
// MIN and MAX compare with <= and >=.
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define SIGN(x) ((x) < 0 ? -1 : (x) > 0 ? 1 : 0)
#define DEG2RAD(x) ((x) * 3.1415927f / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / 3.1415927f)
#define SET_VECTOR(v, vx, vy, vz) ((v)->x = (vx), (v)->y = (vy), (v)->z = (vz))
#define SET_COLOR(c, r, g, b, a) ((c)->red = (r), (c)->green = (g), (c)->blue = (b), (c)->alpha = (a))

// What a camera of game/game_cam.c works on: game_DrwInit stores the GameInfo in ptr[0] of its Calg. In the original CAM_BALL was a macro or
// something like it: the code computes the address of the ball first, and its member's address from that (88 places)
#define CAM_GAME(calg) ((GameInfo *) (calg)->ptr[0])
#define CAM_PLYR(calg) (CAM_GAME(calg)->cur_plyr)
#define CAM_BALL(calg) (&CAM_PLYR(calg)->ball)

// ---------------------------------------------------------------- the game's own constants
//
// The names are those that the game has as text. The debug info has names for these and many more numbers, in enums without a tag that the
// generated headers don't have yet: NOTES.md, "Open". The number behind each line is that of its first name.

// The kinds of ground: a layer's, and the ball's attr. The names are those of cors_attr_str_tbl (cors/cors.c). Its last entry is "ATTR_NUM", so the
// prefix is probably the original's. 99 (in the air) and 100 (below the course) have no names.
enum {
    ATTR_OB, ATTR_FAIRWAY, ATTR_FAIRWAYEDGE, ATTR_ROUGH, ATTR_PONDS, ATTR_PONDB, ATTR_BUNKER,    // 0
    ATTR_GREEN, ATTR_GREENEDGE, ATTR_TEE, ATTR_FLAG, ATTR_TREE, ATTR_ROAD, ATTR_WOOD, ATTR_WOOD3D,    // 7
    ATTR_PIN, ATTR_DIPOT, ATTR_CUP, ATTR_WATER, ATTR_FOREST, ATTR_SEA, ATTR_BRIDGE, ATTR_FALL,    // 15
    ATTR_ROCK, ATTR_ETCHARD, ATTR_ETCNORM, ATTR_ETCSOFT, ATTR_ETCOB, ATTR_CLOUD, ATTR_BG1, ATTR_BG2,    // 23
    ATTR_BG3, ATTR_WATERANM, ATTR_SEAANM, ATTR_STORM, ATTR_NUM    // 31
};

// What a block of memory is for: MEM_SetType, MEM_SetType2, MEM_Alloc and their like. The names are those of mem_type_str (mem/mem.c), the
// prefix is ours. -1 stands for the type that is set.
enum {
    MEM_TYPE_NONE, MEM_TYPE_CD, MEM_TYPE_TEX, MEM_TYPE_RW, MEM_TYPE_PATH, MEM_TYPE_STX,    // 0
    MEM_TYPE_SPR_MDUL, MEM_TYPE_REPLAY, MEM_TYPE_ANM, MEM_TYPE_TRANS_MAN, MEM_TYPE_TRANS_CLUB,    // 6
    MEM_TYPE_LAY_DATA, MEM_TYPE_LGT, MEM_TYPE_TRC, MEM_TYPE_TEX_BSP, MEM_TYPE_TEX_CLUMP,    // 11
    MEM_TYPE_DMY_FILE_LIST, MEM_TYPE_CORS_CLS, MEM_TYPE_CORS_DATA, MEM_TYPE_CORS_TREE,    // 16
    MEM_TYPE_ATTACH_CHARA, MEM_TYPE_CHARA_TEX_CHANGE, MEM_TYPE_ANM_LIST, MEM_TYPE_ATTACH_CLUB,    // 20
    MEM_TYPE_CHARA_INIT, MEM_TYPE_CORS_PAK, MEM_TYPE_TREE_ANIM, MEM_TYPE_RW_INIT, MEM_TYPE_FIRST_WORLD,    // 24
    MEM_TYPE_CLOUD_DISP, MEM_TYPE_ATTR_DISP, MEM_TYPE_RVX, MEM_TYPE_CAM, MEM_TYPE_DBG_FONT,    // 29
    MEM_TYPE_CD_HEAP, MEM_TYPE_BALL, MEM_TYPE_CUBE, MEM_TYPE_WORLD_RENDER, MEM_TYPE_DRW_BALL,    // 34
    MEM_TYPE_DRW_PLAYER, MEM_TYPE_DRW_IMAGE, MEM_TYPE_DRW_SPNT, MEM_TYPE_VULD, MEM_TYPE_TREE_DISP,    // 39
    MEM_TYPE_CHARA_BLOCK, MEM_TYPE_CLUB_BLOCK, MEM_TYPE_CORS_BLOCK, MEM_TYPE_STX_HEAD,    // 44
    MEM_TYPE_STX_COMP, MEM_TYPE_STX_COMP2, MEM_TYPE_STX_EXT, MEM_TYPE_STX_ETC, MEM_TYPE_STX_IMAGE1,    // 48
    MEM_TYPE_STX_PIXEL, MEM_TYPE_STX_PAL, MEM_TYPE_STX_RASTER, MEM_TYPE_STX_RASTER_SET,    // 53
    MEM_TYPE_STX_IMAGE2, MEM_TYPE_STX_IMAGE3, MEM_TYPE_MRGFILE, MEM_TYPE_SET_STX, MEM_TYPE_ADD_STX,    // 57
    MEM_TYPE_LENZ_FLARE, MEM_TYPE_TREE_CLONE, MEM_TYPE_STX_FILE    // 62
};

// The clubs: PlyrSwing.club and its like. The names are strClubName's (game/game_dbg.c), odd spelling included.
enum {
    CLUB_WOOD_1, CLUB_WOOD_3, CLUB_WOOD_4, CLUB_WOOD_5, CLUB_IRON_3, CLUB_IRON_4, CLUB_IRON_5,    // 0
    CLUB_IRON_6, CLUB_IRON_7, CLUB_IRON_8, CLUB_IRON_9, CLUB_PICTHING_W, CLUB_SAND_W, CLUB_PUTTER    // 7
};

// The shot types: straight, draw, fade, high, low. The names are shot_name's (game/game_drw.c), the prefix is ours.
enum {
    SHOT_ST, SHOT_DR, SHOT_FD, SHOT_HI, SHOT_LO    // 0
};

// The sound effects of the game itself, not of opening/, which loads other sounds. The names are those of sename (gsnd/gsnd.c): GSND_DebugSeMenu plays
// group * 1000 + n and prints the name for it. 38 and 2013 to 2015 are used and have no names.
enum {
    SS_BACKSWING_M, SS_BACKSWING_L, SS_SWING_L, SS_SWING_M, SS_SWING_S, SS_1W_L, SS_1W_M, SS_1W_S,    // 0
    SS_5I_L, SS_5I_M, SS_5I_S, SS_9I_L, SS_9I_M, SS_9I_S, SS_PATTING, SS_KOROKORO, SS_FUCHI,    // 8
    SS_CHUCKDAN_HIGH, SS_ROUGH, SS_BANKER1, SS_WATER1, SS_ROCK, SS_ASPHALT, SS_MIKI, SS_LEAF, SS_PIN,    // 17
    SS_SPINNEARL, SS_SPINNEARH, SS_SPIN, SS_FLYNEAR, SS_FLYLOW, SS_FLYHIGH, SS_FLYGO, SS_FLYFAR,    // 26
    SS_FLYCOME, SS_DROP, SS_FLYCOME2, SS_IMPACT,    // 34
    SS_ENTER = 2000, SS_CHOICE_CLUB, SS_CHANGE_TOP, SS_CHANGE_DIRECT, SS_TAMASUGI, SS_SCROLL_UP,    // 2000
    SS_SCROLL_DOWN, SS_TOPPOSI, SS_OVERSWING, SS_POPUP_IN, SS_POPUP_OUT, SS_POPUP, SS_CAMERA,    // 2006
    SS_ZAWAMEKI = 3000, SS_NICESHOT, SS_NORMSHOT, SS_ZANNEN, SS_HARDBLOW, SS_NORMBLOW, SS_SOFTBLOW,    // 3000
    SS_BIRDS    // 3007
};

// The cameras: game_SetCalgNo and Calg.alg_no. The names are calg_name's (game/game_cam.c), the prefix is ours. That table lacks the entry for 8, so
// the names behind it stand one place too early there; the functions in game_calg_func_tbl confirm each number. I_BEST_2 is named after its function.
enum {
    CALG_NO_WatchBall = -4, CALG_NO_PadControl, CALG_NO_Keep,    // -4
    CALG_NO_ADR = 0, CALG_NO_BACK_SWING_START, CALG_NO_BACK_SWING, CALG_NO_DOWN_SWING,    // 0
    CALG_NO_I_FAWAY_0, CALG_NO_I_FAWAY_1, CALG_NO_I_BEST_0, CALG_NO_I_BEST_1, CALG_NO_I_BEST_2,    // 4
    CALG_NO_I_RF_0, CALG_NO_I_RF_1, CALG_NO_I_RF_2, CALG_NO_I_RF_3, CALG_NO_I_BK_0, CALG_NO_I_BK_1,    // 9
    CALG_NO_I_BK_2, CALG_NO_I_WATER_0, CALG_NO_I_WATER_1, CALG_NO_I_FO_0, CALG_NO_I_FO_1,    // 15
    CALG_NO_I_PAT_0, CALG_NO_F_I_DRAW_0, CALG_NO_F_I_DRAW_1, CALG_NO_F_I_DRAW_2, CALG_NO_F_I_FADE_0,    // 20
    CALG_NO_F_I_FADE_1, CALG_NO_F_I_FADE_2, CALG_NO_F_I_STRA_0, CALG_NO_F_I_STRA_1, CALG_NO_F_I_STRA_2,    // 25
    CALG_NO_F_W_DRAW_0, CALG_NO_F_W_DRAW_1, CALG_NO_F_W_DRAW_2, CALG_NO_F_W_DRAW_3, CALG_NO_F_W_DRAW_4,    // 30
    CALG_NO_F_W_FADE_0, CALG_NO_F_W_FADE_1, CALG_NO_F_W_FADE_2, CALG_NO_F_W_FADE_3, CALG_NO_F_W_FADE_4,    // 35
    CALG_NO_F_W_STRA_0, CALG_NO_F_W_STRA_1, CALG_NO_F_W_STRA_2, CALG_NO_F_W_STRA_3, CALG_NO_F_W_STRA_4,    // 40
    CALG_NO_LAND0, CALG_NO_L_FAWAY_0, CALG_NO_L_FAWAY_1, CALG_NO_L_BK_0, CALG_NO_L_WOOD_0,    // 45
    CALG_NO_L_WOOD_1, CALG_NO_L_GREEN_0, CALG_NO_L_RF_0, CALG_NO_L_RF_1, CALG_NO_L_RF_2,    // 50
    CALG_NO_L_WATER_0, CALG_NO_L_WATER_1, CALG_NO_L_WATER_2, CALG_NO_L_PAT_0, CALG_NO_L_PAT_1,    // 55
    CALG_NO_BALL_STOP, CALG_NO_F_SMPLE_0, CALG_NO_F_BALL_SIGHT, CALG_NO_FLY_NORMAL, CALG_NO_LAND_NORMAL    // 60
};

// The steps of the memory card: lw->focus in opening/mcsl.c and the argument of MemCardSystemSeq. The names are seqname's (opening/mcsl.c).
enum {
    FOCUS_INIT, FOCUS_SELECT_SLOT, FOCUS_SELECT_FILE, FOCUS_CHECK_INCARD, FOCUS_CHECK_SLOT,    // 0
    FOCUS_CHECK_DIR, FOCUS_CHECK_ICON, FOCUS_CHECK_FILE, FOCUS_CHECK_FILE_EXIST, FOCUS_CHECK_END_SAVE,    // 5
    FOCUS_CONFIRM_EXIT_SAVE, FOCUS_CONFIRM_EXIT_LOAD, FOCUS_CONFIRM_FORMAT, FOCUS_CONFIRM_NEWDATA,    // 10
    FOCUS_CONFIRM_NEWFILE, FOCUS_CONFIRM_OVERWRITE, FOCUS_CONFIRM_LOAD, FOCUS_ERR_NOCARD,    // 14
    FOCUS_ERR_NOFORMAT, FOCUS_ERR_NOSPACE, FOCUS_ERR_NOSPACE_FILE, FOCUS_ERR_NOFILE, FOCUS_ERR_BADCARD,    // 18
    FOCUS_ERR_FORMAT, FOCUS_ERR_SYNC, FOCUS_ERR_MAKENEWDATA, FOCUS_ERR_SAVE, FOCUS_ERR_LOAD,    // 23
    FOCUS_ERR_CANNOT_LOAD, FOCUS_IN_FORMAT, FOCUS_IN_SAVE, FOCUS_IN_LOAD, FOCUS_IN_MAKENEWDATA,    // 28
    FOCUS_END_FORMAT, FOCUS_END_MAKENEWDATA, FOCUS_END_SAVE, FOCUS_END_LOAD, FOCUS_FINISH,    // 33
    FOCUS_CHECK_NOCARD_BOOT, FOCUS_ERR_NOCARD_BOOT, FOCUS_CONFIRM_NOCARD_BOOT, FOCUS_CHECK_NOSPACE_BOOT,    // 38
    FOCUS_ERR_NOSPACE_BOOT, FOCUS_CONFIRM_NOSPACE_BOOT, FOCUS_CHECK_CARDCHANGE    // 42
};

#endif
