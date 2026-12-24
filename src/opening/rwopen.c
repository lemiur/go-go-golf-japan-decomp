// rwopen.c -- the opening's screen: start and end of RenderWare, the pictures in obj[] and their movements, the numbers made of
// them, and RenderFrame, which draws everything
//
// The first part, down to opRsRwTerminate, is a copy of RenderWare's sample framework: compare kernelRW/skeleton.c, sky.c and gmain.c,
// which do the same for the game.
//
// An ObjSet is a picture on the screen; the functions take its number in obj[], no:
//   type             0 without a texture of its own, 1 with one, 2 with that of another entry
//   viewf            0 free, -1 not shown, 1 a line, 2 shown, -2 as -1, and the movements leave it alone
//   scrPx, scrPy     its place, scrSw, scrSh its size and scr_l, scr_t, scr_w, scr_h its rectangle; 1.0f is the whole screen
//   scrRv, scrRo     mirrored (or which line), and turned by so many degrees
//   cont0, cont1     for zooming and fading: the frames waited, and how far it is
//   move0 to move2   the same for a movement, and where it ends
//   flags            1 when zooming or fading has ended, 2 for a movement
//   sound            what is played at the end, or -1
//
// The movements are called in every frame: wa is how many frames to wait first, fr how many it takes

// RULE-EXCEPTION: R25, the original called CameraSize without a prototype: in opCameraSizeSet the floats go to it as doubles.
// functions.h has one, so the function gets another name while the headers are read
#define CameraSize CameraSize_with_prototype
#include "opening.h"
#undef CameraSize

static int opTimerHandler(int ca);
static RwBool opInitialise(void);
static RwBool opRsInitialise(void);
static RwUInt32 oppsTimer(void);
static RwBool opInitialize3D(void *param);
static RwBool opRsRwInitialise(void *displayID);
static RwMemoryFunctions *oppsGetMemoryFunctions(void);
static void *private_malloc(size_t s);
static void private_free(void *alignedMem);
static void *private_realloc(void *oldMem, size_t newSize);
static void *private_calloc(size_t a, size_t b);
static RwBool oppsInstallFileSystem(void);
static RwBool opRsSetDebug(void);
static RwBool opPluginAttach(void);
static RwBool oppsSelectDevice(void);
static RwBool opRsRegisterImageLoader(void);
static void opCameraSizeSet(void);
static void opRsErrorMessage(RwChar *text);
static void oppsErrorMessage(RwChar *message);
static RwBool opInitialize2D(RwCamera *camera);
static void opTerminate3D(void);
static void opTerminate2D(void);
static void opRsRwTerminate(void);

static int skyTimerHandlerHid = -1;
static RwReal ViewWindow = 1.0f;
RwInt32 WinWidth = 640;
RwInt32 WinHeight = 448;
RwReal WinAspect = 4.0f / 3.0f;
RwCamera *gCamera = NULL;

RwRGBA col[] = {
    { 0, 0, 0, 0 },
    { 0, 0, 255, 255 },
    { 255, 0, 0, 255 },
    { 255, 0, 255, 255 },
    { 0, 255, 0, 255 },
    { 0, 255, 255, 255 },
    { 255, 255, 0, 255 },
    { 255, 255, 255, 255 },
    { 0, 0, 0, 255 },
    { 0, 0, 127, 255 },
    { 127, 0, 0, 255 },
    { 127, 0, 127, 255 },
    { 0, 127, 0, 255 },
    { 0, 127, 127, 255 },
    { 127, 127, 0, 255 },
    { 127, 127, 127, 255 },
    { 240, 240, 240, 240 }
};

// the cups of the five tournaments of each month
RwChar *CupData[12][5] = {
    { "same/cose0/cup01", "same/cose0/cup02", "same/cose0/cup03", "same/cose0/cup04", "same/cose0/cup05" },
    { "same/cose0/cup01", "same/cose0/cup06", "same/cose0/cup07", "same/cose0/cup08", "same/cose0/cup09" },
    { "same/cose0/cup01", "same/cose0/cup10", "same/cose0/cup11", "same/cose0/cup12", "same/cose0/cup13" },
    { "same/cose0/cup01", "same/cose0/cup14", "same/cose0/cup15", "same/cose0/cup16", "same/cose0/cup17" },
    { "same/cose0/cup01", "same/cose0/cup18", "same/cose0/cup19", "same/cose0/cup20", "same/cose0/cup21" },
    { "same/cose0/cup01", "same/cose0/cup22", "same/cose0/cup23", "same/cose0/cup24", "same/cose0/cup25" },
    { "same/cose0/cup01", "same/cose0/cup26", "same/cose0/cup27", "same/cose0/cup28", "same/cose0/cup29" },
    { "same/cose0/cup01", "same/cose1/cup30", "same/cose1/cup31", "same/cose1/cup32", "same/cose1/cup33" },
    { "same/cose0/cup01", "same/cose1/cup34", "same/cose1/cup35", "same/cose1/cup36", "same/cose1/cup37" },
    { "same/cose0/cup01", "same/cose1/cup38", "same/cose1/cup39", "same/cose1/cup40", "same/cose1/cup41" },
    { "same/cose0/cup01", "same/cose1/cup42", "same/cose1/cup43", "same/cose1/cup44", "same/cose1/cup45" },
    { "same/cose0/cup01", "same/cose1/cup46", "same/cose1/cup47", "same/cose1/cup48", "same/cose1/cup49" }
};

static unsigned long sweHighCount;
static RwUInt32 LastFrameTime;
static RwUInt32 LastAnimTime;
static RwMemoryFunctions bugWorkAround;
static Rt2dBBox WinBBox;
RsGlobalType opRsGlobal;
Rt2dBrush *opBrush;
RwInt32 TexBufMode;
RwInt32 TextureLock;
ObjSet obj[128];
SuujiStruct Suuji[32];
RwInt32 ObjNo[64];
RwInt32 rflag;
RwInt32 mflag;
RwInt32 mvpat;
RwInt32 ArashiReiko;
RwInt32 Controller[4];
RwInt32 ViewSkip;
ObjSet mas_obj[180];

/*
================
opRWInit

Starts timer 0 and RenderWare. Returns 0 when that fails
================
*/
int opRWInit(void)
{
    skyTimerHandlerHid = AddIntcHandler(INTC_TIM0, opTimerHandler, 0);

    sweHighCount = 0;
    *T0_COUNT = 0;
    *T0_COMP = 0;
    *T0_HOLD = 0;
    *T0_MODE = 0x281;    // counts, with an interrupt at every overflow, a 16th of the bus clock: 9,216,000 per second
    EnableIntc(INTC_TIM0);

    opInitialise();

    if (!opInitialize3D(NULL)) {
        return 0;
    }

    {    // the block is the original's: the debug info marks it
        RwVideoMode videoMode;

        RwEngineGetVideoModeInfo(&videoMode, RwEngineGetCurrentVideoMode());
        opRsGlobal.maximumWidth = videoMode.width;
        opRsGlobal.maximumHeight = videoMode.height;
    }

    opCameraSizeSet();

    return 1;
}

/*
================
opRWExit
================
*/
void opRWExit(void)
{
    opTerminate3D();

    RsEventHandler(rsTERMINATE, NULL);
    DisableIntc(INTC_TIM0);
    RemoveIntcHandler(INTC_TIM0, skyTimerHandlerHid);
}

/*
================
opTimerHandler

Counts the overflows of timer 0, which has 16 bits, in the upper bits of sweHighCount
================
*/
static int opTimerHandler(int ca)
{
    if (ca == INTC_TIM0 && (*T0_MODE & 0x800)) {
        *T0_MODE |= 0x800;    // writing the overflow flag clears it
        sweHighCount += 0x10000;
    }
    return 0;
}

/*
================
opInitialise
================
*/
static RwBool opInitialise(void)
{
    if (opRsInitialise()) {
        opRsGlobal.appName = "GOGOGolf Opening";
        LastAnimTime = LastFrameTime = oppsTimer();
        return TRUE;
    }
    return FALSE;
}

/*
================
opRsInitialise

The size before opRWInit asks for the video mode
================
*/
static RwBool opRsInitialise(void)
{
    opRsGlobal.appName = "GOGOGolf Opening";
    opRsGlobal.maximumWidth = 640;
    opRsGlobal.maximumHeight = 224;

    opRsGlobal.quit = FALSE;

    opRsGlobal.keyboard.inputDeviceType = rsKEYBOARD;
    opRsGlobal.keyboard.inputEventHandler = NULL;
    opRsGlobal.keyboard.used = FALSE;

    opRsGlobal.mouse.inputDeviceType = rsMOUSE;
    opRsGlobal.mouse.inputEventHandler = NULL;
    opRsGlobal.mouse.used = FALSE;

    opRsGlobal.pad.inputDeviceType = rsPAD;
    opRsGlobal.pad.inputEventHandler = NULL;
    opRsGlobal.pad.used = FALSE;

    return TRUE;
}

/*
================
oppsTimer

The time since opRWInit, 1,474.56 to the second. Both halves are read twice: if the timer overflowed between the first two, the second
pair is used
================
*/
static RwUInt32 oppsTimer(void)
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
        return ((low0 & 0xFFFF) | high0) / 6250;
    } else {
        return ((low1 & 0xFFFF) | high1) / 6250;
    }
}

/*
================
opInitialize3D

Starts RenderWare and makes the camera
================
*/
static RwBool opInitialize3D(void *param)
{
    if (!opRsRwInitialise(param)) {
        opRsErrorMessage("opRsRwInitialise failed.");
        return FALSE;
    }

    gCamera = CameraCreate(opRsGlobal.maximumWidth, opRsGlobal.maximumHeight, TRUE);

    if (!gCamera) {
        opRsErrorMessage("Cannot create camera.");
        return FALSE;
    } else {
        RwV2d vw;

        vw.x = 1.0f;
        vw.y = opRsGlobal.maximumHeight * vw.x / opRsGlobal.maximumWidth;
        RwCameraSetViewWindow(gCamera, &vw);

        RwCameraSetNearClipPlane(gCamera, 0.05f);
        RwCameraSetFarClipPlane(gCamera, 100.0f);
    }

    if (!opInitialize2D(gCamera)) {
        opRsErrorMessage("Cannot initialize 2D components.");
        return FALSE;
    }

    return TRUE;
}

/*
================
opRsRwInitialise

Starts RenderWare
================
*/
static RwBool opRsRwInitialise(void *displayID)
{
    RwEngineOpenParams openParams;

    if (!RwEngineInit(oppsGetMemoryFunctions())) {
        return FALSE;
    }

    oppsInstallFileSystem();
    MAGSYS_RwChgFileInterface(RwOsGetFileInterface());

    opRsSetDebug();

    if (!opPluginAttach()) {
        return FALSE;
    }

    openParams.displayID = displayID;

    if (!RwEngineOpen(&openParams)) {
        return FALSE;
    }

    if (!oppsSelectDevice()) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }

    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }

    opRsRegisterImageLoader();

    return TRUE;
}

/*
================
oppsGetMemoryFunctions

Returns NULL, so RenderWare takes its default functions although the table is filled in
================
*/
static RwMemoryFunctions *oppsGetMemoryFunctions(void)
{
    bugWorkAround.rwmalloc = private_malloc;
    bugWorkAround.rwfree = private_free;
    bugWorkAround.rwrealloc = private_realloc;
    bugWorkAround.rwcalloc = private_calloc;

    return NULL;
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
oppsInstallFileSystem
================
*/
static RwBool oppsInstallFileSystem(void)
{
    return FALSE;
}

/*
================
opRsSetDebug
================
*/
static RwBool opRsSetDebug(void)
{
    return TRUE;
}

/*
================
opPluginAttach
================
*/
static RwBool opPluginAttach(void)
{
    return TRUE;
}

/*
================
oppsSelectDevice
================
*/
static RwBool oppsSelectDevice(void)
{
    return TRUE;
}

/*
================
opRsRegisterImageLoader
================
*/
static RwBool opRsRegisterImageLoader(void)
{
    if (!RwImageRegisterImageFormat("bmp", RwImageReadBMP, NULL)) {
        return FALSE;
    }

    if (!RwImageRegisterImageFormat("png", RwImageReadPNG, NULL)) {
        return FALSE;
    }

    return TRUE;
}

/*
================
opCameraSizeSet

WinHeight is twice the height of the camera's raster, which holds every other line
================
*/
static void opCameraSizeSet(void)
{
    RwVideoMode videoMode;

    CameraSize(gCamera, NULL, ViewWindow, 4.0f / 3.0f);

    RwEngineGetVideoModeInfo(&videoMode, RwEngineGetCurrentVideoMode());
    WinWidth = RwRasterGetWidth(RwCameraGetRaster(gCamera));
    WinHeight = RwRasterGetHeight(RwCameraGetRaster(gCamera)) * 2;

    if (videoMode.flags & rwVIDEOMODEEXCLUSIVE) {
        WinAspect = 4.0f / 3.0f;
    } else {
        WinAspect = (float) WinWidth / WinHeight;
    }
    Rt2dDeviceSetCamera(gCamera);

    if (gCamera) {
        Rt2dPath *path;

        Rt2dCTMPush();
        Rt2dCTMSetIdentity();
        path = Rt2dPathCreate();
        Rt2dDeviceGetClippath(path);
        Rt2dPathGetBBox(path, &WinBBox);
        Rt2dPathDestroy(path);
        Rt2dCTMPop();
    }
}

/*
================
opRsErrorMessage
================
*/
static void opRsErrorMessage(RwChar *text)
{
    oppsErrorMessage(text);

    return;
}

/*
================
oppsErrorMessage

Shows nothing
================
*/
static void oppsErrorMessage(RwChar *message)
{
    return;
}

/*
================
opInitialize2D
================
*/
static RwBool opInitialize2D(RwCamera *camera)
{
    RwChar tempStr[256];

    Rt2dOpen(camera);
    Rt2dDeviceSetFlat(0.5f);
    opBrush = Rt2dBrushCreate();

    strcpy(tempStr, "cdrom0:/TEXTURES/");
    MAGSYS_ConvCdFname(tempStr, 0);

    RwImageSetPath(tempStr);

    return TRUE;
}

/*
================
opTerminate3D
================
*/
static void opTerminate3D(void)
{
    if (gCamera) {
        CameraDestroy(gCamera);
    }

    opTerminate2D();

    opRsRwTerminate();
}

/*
================
opTerminate2D
================
*/
static void opTerminate2D(void)
{
    RwInt32 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (opBrush) {
        Rt2dBrushDestroy(opBrush);
        opBrush = NULL;
    }
    Rt2dClose();
}

/*
================
opRsRwTerminate
================
*/
static void opRsRwTerminate(void)
{
    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
    return;
}

// the pictures that Mas_ReadTexture keeps in mas_obj
static RwChar *MasterFile[] = {
    "same/gt_logo", "same/metalb", "same/cf01_ara", "same/cf02_sin", "same/cf03_rei", "same/cf04_rik",
    "same/cf05_kan", "same/cf06_lil", "same/cf07_war", "mode/ti01_md", "mode/f01_tu1", "mode/f02_mh1",
    "mode/f03_st1", "mode/f04_op1", "mode/f01_tu2", "mode/f02_mh2", "mode/f03_st2", "mode/f04_op2", "mode/t01_c1",
    "mode/t02_c1", "mode/t01_c2", "mode/t02_c2", "mode/f05_du1", "mode/f05_du2", "mode/f06_on1", "mode/f07_of1",
    "mode/f06_on2", "mode/f07_of2", "mode/en/en10_tr", "mode/en/en11_mh", "mode/en/en12_sk", "mode/en/en13_op",
    "mode/en/en10_tr2", "mode/en/en11_mh2", "mode/en/en12_sk2", "mode/en/en13_op2", "mode/en/en01_nw",
    "mode/en/en02_cn", "mode/en/en01_nw2", "mode/en/en02_cn2", "char/chasel_1", "char/chasel_w", "char/p1",
    "char/p2", "char/p3", "char/p4", "char/ec01_ara", "char/ec02_sin", "char/ec03_rei", "char/ec04_rik",
    "char/ec05_kan", "char/ec06_lil", "char/ec07_war", "char/n01_ara", "char/n02_sin", "char/n03_rei",
    "char/n04_rik", "char/n05_kan", "char/n06_lil", "char/n07_war", "char/ic01_w", "char/ic02_i", "char/ic03_p",
    "char/it00_st", "char/it01_dr", "char/it02_fa", "char/it03_lo", "char/it04_hi", "cont/t_consel",
    "cont/i01_p1_1", "cont/i02_p2_1", "cont/i03_p3_1", "cont/i04_p4_1", "cont/i01_p1_2", "cont/i02_p2_2",
    "cont/i03_p3_2", "cont/i04_p4_2", "cont/ring_1", "cont/ring_2", "cont/co_01", "cont/co_02", "cont/co_05",
    "cont/co_06", "cont/en07_p1", "cont/en08_p2", "cont/en09_p3", "cont/en10_p4", "cont/en01_c1", "cont/en02_c2",
    "cont/en05_c5", "cont/en06_c6", "cose/c01_lgt", "cose/c02_mou", "cose/c03_wes", "cose/kaz", "cose/ti01_co",
    "cose/ti02_se", "cose/g01_lgt", "cose/g02_mou", "cose/g03_wes", "cose/t01_lgt", "cose/t02_mou", "cose/t03_wes",
    "cose/m01_lgt", "cose/m02_mou", "cose/m03_wes", "data/sy/t_ready", "data/sy/bar_3", "data/sy/bar_2",
    "data/sy/bar_1", "data/sy/ts01_st", "data/sy/ts02_dr", "data/sy/ts03_fd", "data/sy/ts04_hi", "data/sy/ts05_ro",
    "data/sy/nt01_1st", "data/sy/nt01_2th", "data/sy/nt01_6th", "data/sy/tr00_rea", "data/sy/tr01_s_2",
    "data/sy/tr03_s_2", "data/sy/tr01_s_1", "data/sy/tr03_s_1", "data/n0/na01_ara", "data/n0/na02_sin",
    "data/n0/na03_rei", "data/n0/na04_rik", "data/n0/na05_kan", "data/n0/na06_liy", "data/n0/na07_war",
    "data/n0/cl01_ara", "data/n0/cl02_sin", "data/n0/cl03_rei", "data/n0/cl04_rik", "data/n0/cl05_kan",
    "data/n0/cl06_liy", "data/n0/cl07_war", "data/n0/tx04_kn", "data/n0/tx03_pr", "data/n0/tx02_tp",
    "data/n0/tx01_wt", "data/n0/toku_k", "data/en/en01_sta", "data/en/en02_nex", "data/en/en03_tr2",
    "data/en/en05_sv2", "data/en/en03_tr", "data/en/en05_sv", "data/su41", "data/t01_tuki", "data/s04_suji",
    "data/s01_oku", "data/s02_man", "data/i01_yam", "data/i02_umi", "data/i03_iwa", "same/cose0/cup01",
    "same/cose0/cup02", "same/cose0/cup05", "same/cose0/cup06", "same/cose0/cup07", "same/cose0/cup08",
    "same/cose0/cup09", "*"
};

/*
================
Mas_TexBufReset

Frees the textures of mas_obj
================
*/
void Mas_TexBufReset(void)
{
    RwInt32 ii;
    ObjSet *ost;

    for (ii = 179; ii >= 0; ii--) {
        ost = &mas_obj[ii];
        if (ost->type == 1) {
            RwTextureDestroy(ost->tx);
        }
        ost->type = 0;
    }
    TexBufMode = 0;
}

/*
================
Mas_TextureInit

BUG: it covers the first 128 entries only, as many as obj has. mas_obj has 180
================
*/
void Mas_TextureInit(void)
{
    RwInt32 ii;

    for (ii = TextureLock; ii < 128; ii++) {
        mas_obj[ii].type = mas_obj[ii].viewf = 0;
    }
}

/*
================
Mas_FinishTexture
================
*/
void Mas_FinishTexture(void)
{
    Mas_TexBufReset();
    Mas_TextureInit();
}

/*
================
Mas_ReadTexture

Reads all pictures of MasterFile into mas_obj. From then on ReadTexture takes them from there
================
*/
void Mas_ReadTexture(void)
{
    ObjSet *ost;
    RwReal hx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwReal hy;    // unused as well
    RwChar buf[256];
    RwImage *image;
    RwRaster *praster;
    RwRaster *raster;
    RwInt32 i;
    RwInt32 tw;
    RwInt32 th;
    RwInt32 depth;
    RwInt32 src_stride;
    RwInt32 dst_stride;
    RwInt32 wsize;
    RwReal left;
    RwReal right;
    RwReal bottom;
    RwReal top;
    RwUInt8 *srcp;
    RwUInt8 *dstp;
    RwInt32 TexCount;

    for (TexCount = 0; TexCount < 180; TexCount++) {
        if (*MasterFile[TexCount] == '*') {
            break;
        }
        sprintf(buf, "%s%s", MasterFile[TexCount], ".png");

        MAGSYS_ConvCdFname(buf, 0);

        image = RwImageRead(buf);
        ost = &mas_obj[TexCount];
        ost->dot_w = RwImageGetWidth(image);
        ost->dot_h = RwImageGetHeight(image);
        depth = RwImageGetDepth(image);
        for (tw = 1; tw < ost->dot_w; tw <<= 1) {
        }
        for (th = 1; th < ost->dot_h; th <<= 1) {
        }
        praster = RwRasterCreate(ost->dot_w, ost->dot_h, depth, 0);
        RwRasterSetFromImage(praster, image);
        raster = RwRasterCreate(tw, th, depth, rwRASTERTYPETEXTURE);
        srcp = RwRasterLock(praster, rwRASTERLOCKREAD);
        src_stride = RwRasterGetStride(praster);
        dstp = RwRasterLock(raster, rwRASTERLOCKWRITE);
        dst_stride = RwRasterGetStride(raster);
        wsize = ost->dot_w * depth / 8;
        for (i = 0; i < ost->dot_h; i++) {
            memcpy(dstp, srcp, wsize);
            srcp += src_stride;
            dstp += dst_stride;
        }
        RwRasterUnlock(praster);
        RwRasterUnlock(raster);
        RwRasterDestroy(praster);
        RwImageDestroy(image);
        ost->tx = RwTextureCreate(raster);
        left = 0.5f / tw;
        right = (ost->dot_w - 0.5f) / tw;
        top = 0.5f / th;
        bottom = (ost->dot_h - 0.5f) / th;
        ost->uv[0].x = left;
        ost->uv[0].y = bottom;
        ost->uv[1].x = right;
        ost->uv[1].y = bottom;
        ost->uv[2].x = right;
        ost->uv[2].y = top;
        ost->uv[3].x = left;
        ost->uv[3].y = top;
        ost->scr_w = (float) ost->dot_w / WinWidth;
        ost->scr_h = (float) ost->dot_h / WinHeight;
        ost->scr_l = -ost->scr_w / 2.0f;
        ost->scr_t = -ost->scr_h / 2.0f;
        ost->scrPx = 0.5f;
        ost->scrPy = 0.5f;
        ost->scrSw = 1.0f;
        ost->scrSh = 1.0f;
        ost->scrRv = 0;
        ost->scrRo = 0;
        ost->sound = -1;
        ost->scrRc = 0;
        ost->cont0 = 0.0f;
        ost->cont1 = 0.0f;
        ost->move0 = 0.0f;
        ost->move1 = 0.0f;
        ost->move2 = 0.0f;
        ost->nonc0 = 0.0f;
        ost->type = 1;
        ost->flags = 0;
        ost->color.red = 255;
        ost->color.green = 255;
        ost->color.blue = 255;
        ost->color.alpha = 255;
        ost->viewf = -1;
    }
    TexBufMode = 1;
}

/*
================
TexCntReset

Sets the counters of picture no back, for the next movement; of all pictures when no is negative
================
*/
void TexCntReset(RwInt32 no)
{
    RwInt32 ii;
    ObjSet *ost;

    if (no < 0) {
        for (ii = 0; ii < 128; ii++) {
            ost = &obj[ii];
            if (ost->viewf) {
                ost->sound = -1;
                ost->scrRc = 0;
                ost->cont0 = 0.0f;
                ost->cont1 = 0.0f;
                ost->move0 = 0.0f;
                ost->move1 = 0.0f;
                ost->move2 = 0.0f;
                ost->nonc0 = 0.0f;
                ost->flags = 0;
            }
        }
    } else {
        ost = &obj[no];
        if (ost->viewf) {
            ost->sound = -1;
            ost->scrRc = 0;
            ost->cont0 = 0.0f;
            ost->cont1 = 0.0f;
            ost->move0 = 0.0f;
            ost->move1 = 0.0f;
            ost->move2 = 0.0f;
            ost->nonc0 = 0.0f;
            ost->flags = 0;
        }
    }
}

/*
================
TexBufReset

Frees the texture of picture no, or of all from TextureLock on when no is negative
================
*/
void TexBufReset(RwInt32 no)
{
    RwInt32 ii;
    ObjSet *ost;

    if (no < 0) {
        TexCntReset(-1);
        for (ii = 127; ii >= TextureLock; ii--) {
            ost = &obj[ii];
            if (ost->type == 1) {
                RwTextureDestroy(ost->tx);
                ost->type = 0;
            }
        }
    } else {
        TexCntReset(no);
        ost = &obj[no];
        if (ost->type == 1) {
            RwTextureDestroy(ost->tx);
            ost->type = 0;
        }
    }
}

/*
================
TextureInit

Makes the entry no free, or all from TextureLock on when no is negative
================
*/
void TextureInit(RwInt32 no)
{
    RwInt32 ii;
    ObjSet *ost;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (no < 0) {
        for (ii = 127; ii >= TextureLock; ii--) {
            obj[ii].type = obj[ii].viewf = 0;
        }
    } else {
        obj[no].type = obj[no].viewf = 0;
    }
}

/*
================
FinishTexture
================
*/
void FinishTexture(void)
{
    TexBufReset(-1);
    TextureInit(-1);
}

/*
================
SearchTex

Returns the first free entry, or -1
================
*/
RwInt32 SearchTex(void)
{
    RwInt32 ii;

    for (ii = TextureLock; ii < 128; ii++) {
        if (obj[ii].viewf == 0) {
            return ii;
        }
    }
    return -1;
}

/*
================
ReadTexture

Puts a picture into a free entry and returns its number, or -1 when all are taken
================
*/
RwInt32 ReadTexture(RwChar *FileName)
{
    RwInt32 no;
    RwInt32 ii;
    ObjSet *ost;
    RwReal hx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwReal hy;    // unused as well
    RwChar buf[256];
    RwImage *image;
    RwRaster *praster;
    RwRaster *raster;
    RwInt32 i;
    RwInt32 tw;
    RwInt32 th;
    RwInt32 depth;
    RwInt32 src_stride;
    RwInt32 dst_stride;
    RwInt32 wsize;
    RwReal left;
    RwReal right;
    RwReal bottom;
    RwReal top;
    RwUInt8 *srcp;
    RwUInt8 *dstp;

    if ((no = SearchTex()) != -1) {
        if (TexBufMode) {
            for (ii = 0; ii < 180; ii++) {
                if (*MasterFile[ii] == '*') {
                    printf("file not found : %s\n", FileName);
                    for (;;) {
                    }
                }
                if (!strcmp(MasterFile[ii], FileName)) {
                    obj[no] = mas_obj[ii];
                    obj[no].type = 2;
                    return no;
                }
            }
        } else {
            sprintf(buf, "%s%s", FileName, ".png");

            MAGSYS_ConvCdFname(buf, 0);

            image = RwImageRead(buf);
            ost = &obj[no];
            ost->dot_w = RwImageGetWidth(image);
            ost->dot_h = RwImageGetHeight(image);
            depth = RwImageGetDepth(image);
            for (tw = 1; tw < ost->dot_w; tw <<= 1) {
            }
            for (th = 1; th < ost->dot_h; th <<= 1) {
            }
            praster = RwRasterCreate(ost->dot_w, ost->dot_h, depth, 0);
            RwRasterSetFromImage(praster, image);
            raster = RwRasterCreate(tw, th, depth, rwRASTERTYPETEXTURE);
            srcp = RwRasterLock(praster, rwRASTERLOCKREAD);
            src_stride = RwRasterGetStride(praster);
            dstp = RwRasterLock(raster, rwRASTERLOCKWRITE);
            dst_stride = RwRasterGetStride(raster);
            wsize = ost->dot_w * depth / 8;
            for (i = 0; i < ost->dot_h; i++) {
                memcpy(dstp, srcp, wsize);
                srcp += src_stride;
                dstp += dst_stride;
            }
            RwRasterUnlock(praster);
            RwRasterUnlock(raster);
            RwRasterDestroy(praster);
            RwImageDestroy(image);
            ost->tx = RwTextureCreate(raster);
            left = 0.5f / tw;
            right = (ost->dot_w - 0.5f) / tw;
            top = 0.5f / th;
            bottom = (ost->dot_h - 0.5f) / th;
            ost->uv[0].x = left;
            ost->uv[0].y = bottom;
            ost->uv[1].x = right;
            ost->uv[1].y = bottom;
            ost->uv[2].x = right;
            ost->uv[2].y = top;
            ost->uv[3].x = left;
            ost->uv[3].y = top;
            ost->scr_w = (float) ost->dot_w / WinWidth;
            ost->scr_h = (float) ost->dot_h / WinHeight;
            ost->scr_l = -ost->scr_w / 2.0f;
            ost->scr_t = -ost->scr_h / 2.0f;
            ost->scrPx = 0.5f;
            ost->scrPy = 0.5f;
            ost->scrSw = 1.0f;
            ost->scrSh = 1.0f;
            ost->scrRv = 0;
            ost->scrRo = 0;
            ost->sound = -1;
            ost->scrRc = 0;
            ost->cont0 = 0.0f;
            ost->cont1 = 0.0f;
            ost->move0 = 0.0f;
            ost->move1 = 0.0f;
            ost->move2 = 0.0f;
            ost->nonc0 = 0.0f;
            ost->type = 1;
            ost->flags = 0;
            ost->color.red = 255;
            ost->color.green = 255;
            ost->color.blue = 255;
            ost->color.alpha = 255;
            ost->viewf = -1;
        }
    }
    return no;
}

/*
================
PsetTexture

Sets the place of a picture
================
*/
void PsetTexture(RwInt32 no, float px, float py)
{
    ObjSet *ost = &obj[no];

    ost->scrPx = px;
    ost->scrPy = py;
}

/*
================
RestTexture

Sets the size of a picture
================
*/
void RestTexture(RwInt32 no, float sx, float sy)
{
    ObjSet *ost = &obj[no];
    RwInt32 tw;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwInt32 th;    // unused as well
    RwReal left;    // unused as well
    RwReal right;    // unused as well
    RwReal bottom;    // unused as well
    RwReal top;    // unused as well

    ost->scrSw = sx;
    ost->scrSh = sy;
}

/*
================
CopyTexture

Copies suu entries, from mas on in steps of inc, into free ones. Returns the number of the first
================
*/
RwInt32 CopyTexture(RwInt32 mas, RwInt32 suu, RwInt32 inc)
{
    RwInt32 no;
    RwInt32 ii;
    RwInt32 jj;

    for (ii = 0; ii < suu; ii++) {
        jj = SearchTex();
        if (ii == 0) {
            no = jj;
        }
        obj[jj] = obj[mas];
        obj[jj].type = 2;
        mas += inc;
    }
    return no;
}

/*
================
MoveTexture

Makes dst a copy of mas
================
*/
RwInt32 MoveTexture(RwInt32 dst, RwInt32 mas)
{
    TexBufReset(dst);
    obj[dst] = obj[mas];
    obj[dst].type = 2;
    return dst;
}

/*
================
TextureSetAll

Reads the nn pictures of a table. Returns the number of the first
================
*/
RwInt32 TextureSetAll(ObjIni *ini, RwInt32 nn)
{
    RwInt32 no;
    RwInt32 ii;
    RwInt32 jj;
    ObjSet *ost;

    for (ii = 0; ii < nn; ii++) {
        jj = ReadTexture(ini->file);
        if (ii == 0) {
            no = jj;
        }
        if (ini->px != 0.5f || ini->py != 0.5f) {
            PsetTexture(jj, ini->px, ini->py);
        }
        if (ini->zx != 1.0f || ini->zy != 1.0f) {
            RestTexture(jj, ini->zx, ini->zy);
        }
        ost = &obj[jj];
        ost->scrRo = ini->rr;
        ost->viewf = ini->fg;
        ini++;
    }
    return no;
}

/*
================
Zoom_Inn

Lets a picture grow from nothing to its full size
================
*/
void Zoom_Inn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->cont0 == 0.0f) {
        ost->scrSw = ost->scrSh = 0.0f;
        ost->viewf = 2;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if ((ost->cont1 += 1.0f / fr) > 1.0f) {
            ost->cont1 = 1.0f;
            ost->flags |= 1;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrSw = ost->scrSh = ost->cont1;
    }
}

/*
================
Zoom_Out

Lets it shrink from the size zm to zx
================
*/
void Zoom_Out(RwInt32 no, RwInt32 wa, RwInt32 fr, float zm, float zx)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->cont0 == 0.0f) {
        ost->cont1 = zm;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if ((ost->cont1 -= (zm - zx) / fr) < zx) {
            ost->cont1 = zx;
            ost->flags |= 1;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrSw = ost->scrSh = ost->cont1;
        ost->viewf = 2;
    }
}

/*
================
Fade_Inn
================
*/
void Fade_Inn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->cont0 == 0.0f) {
        ost->color.alpha = 0;
        ost->viewf = 2;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if ((ost->cont1 += 256.0f / fr) > 255.0f) {
            ost->cont1 = 255.0f;
            ost->flags |= 1;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->color.alpha = (int) ost->cont1;
    }
}

/*
================
Fade_Out
================
*/
void Fade_Out(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->cont0 == 0.0f) {
        ost->color.alpha = 255;
        ost->viewf = 2;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if ((ost->cont1 += 256.0f / fr) > 255.0f) {
            ost->cont1 = 255.0f;
            ost->flags |= 1;
            ost->viewf = -1;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->color.alpha = 255.0f - ost->cont1;
    }
}

/*
================
MoveLinn

The functions Move.inn bring a picture in from outside the screen: to the left, to the right, down and up
================
*/
void MoveLinn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPx;
        ost->scrPx += 1.0f;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrPx = ost->move2 + (1.0f - ost->move1);
        ost->viewf = 2;
    }
}

/*
================
MoveRinn
================
*/
void MoveRinn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPx;
        ost->scrPx -= 1.0f;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrPx = ost->move2 - (1.0f - ost->move1);
        ost->viewf = 2;
    }
}

/*
================
MoveDinn

Nobody calls it
================
*/
void MoveDinn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPy;
        ost->scrPy += 1.0f;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrPy = ost->move2 + (1.0f - ost->move1);
        ost->viewf = 2;
    }
}

/*
================
MoveUinn
================
*/
void MoveUinn(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPy;
        ost->scrPy -= 1.0f;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
        ost->scrPy = ost->move2 - (1.0f - ost->move1);
        ost->viewf = 2;
    }
}

/*
================
MoveLout

This one and the next take it out: to the left and to the right
================
*/
void MoveLout(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPx;
    }
    if (++ost->move0 > wa) {
        if (ost->sound != -1) {
            GSND_PlaySe(ost->sound);
            ost->sound = -1;
        }
        ost->move0 = wa;
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            ost->viewf = -1;
        }
        ost->scrPx = ost->move2 - ost->move1;
    }
}

/*
================
MoveRout
================
*/
void MoveRout(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move2 = ost->scrPx;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if (ost->sound != -1) {
            GSND_PlaySe(ost->sound);
            ost->sound = -1;
        }
        if ((ost->move1 += 1.0f / fr) > 1.0f) {
            ost->move1 = 1.0f;
            ost->flags |= 2;
            ost->viewf = -1;
        }
        ost->scrPx = ost->move2 + ost->move1;
    }
}

/*
================
MoveVsub

Moves it to xx
================
*/
void MoveVsub(RwInt32 no, RwInt32 wa, RwInt32 fr, float xx)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == -2) {
        return;
    }
    if (ost->move0 == 0.0f) {
        ost->move1 = ost->scrPx;
        ost->move2 = (xx - ost->scrPx) / fr;
    }
    if (++ost->move0 > wa) {
        ost->move0 = wa;
        if (xx > ost->move1) {
            ost->move1 += ost->move2;
            if (xx < ost->move1) {
                ost->move1 = xx;
                ost->flags |= 2;
                if (ost->sound != -1) {
                    GSND_PlaySe(ost->sound);
                    ost->sound = -1;
                }
            }
        }
        if (xx < ost->move1) {
            ost->move1 += ost->move2;
            if (xx > ost->move1) {
                ost->move1 = xx;
                ost->flags |= 2;
                if (ost->sound != -1) {
                    GSND_PlaySe(ost->sound);
                    ost->sound = -1;
                }
            }
        }
        ost->scrPx = ost->move1;
    }
}

/*
================
PutSelCont

A choice between su things: the pictures from top on are the plain ones, the next su the same for the chosen one. The chosen one, no,
grows to 1.25 times its size and back. cont0 and cont1 are the sizes here
================
*/
void PutSelCont(RwInt32 top, RwInt32 su, RwInt32 no)
{
    RwInt32 ii;
    ObjSet *os0;
    ObjSet *os1;
    float zm;

    for (ii = 0; ii < su; ii++) {
        os0 = &obj[top + ii];
        os1 = &obj[top + ii + su];
        if (ii != no) {
            os1->cont0 = 1.0f;
            os1->cont1 = 1.25f;
            os0->viewf = 2;
            os1->viewf = -1;
        } else {
            os0->viewf = -1;
            os1->viewf = 2;
            if (os1->cont0 < 1.25f) {
                os1->cont0 += 0.05f;
                zm = os1->cont1 > 1.25f ? 1.25f : os1->cont0;    // BUG: it tests cont1, not cont0
                RestTexture(top + ii + su, zm, zm);
            } else {
                if (os1->cont1 > 1.0f) {
                    os1->cont1 -= 0.05f;
                    zm = os1->cont1 < 1.0f ? 1.0f : os1->cont1;
                    RestTexture(top + ii + su, zm, zm);
                }
            }
        }
    }
}

/*
================
ZoomCursor

A choice between nn things: the pictures from tp on are for the chosen one, the next nn for the others. The chosen one, no, grows and
shrinks between its size and mx times that, by ad in each frame. cont0 tells whether it grows
================
*/
void ZoomCursor(RwInt32 tp, RwInt32 no, RwInt32 nn, float ad, float mx)
{
    RwInt32 ii;
    ObjSet *ost;

    for (ii = 0; ii < nn; ii++) {
        ost = &obj[tp + ii];
        if (no == ii) {
            if (ost->cont0 != 0.0f) {
                ost->scrSw += ad;
                ost->scrSh += ad;
                if (ost->scrSw > mx) {
                    ost->scrSw = ost->scrSh = mx;
                    ost->cont0 = 0.0f;
                }
            } else {
                ost->scrSw -= ad;
                ost->scrSh -= ad;
                if (ost->scrSw < 1.0f) {
                    ost->scrSw = ost->scrSh = 1.0f;
                    ost->cont0 = 1.0f;
                }
            }
            ost->viewf = 2;
            ost += nn;
            ost->viewf = -1;
        } else {
            ost->scrSw = ost->scrSh = 1.0f;
            ost->cont0 = 0.0f;
            ost->viewf = -1;
            ost += nn;
            ost->viewf = 2;
        }
    }
}

/*
================
OnOfCursor

The same with a chosen one that blinks: 21 frames of 32 it is shown as chosen. Nobody calls it
================
*/
void OnOfCursor(RwInt32 tp, RwInt32 no, RwInt32 nn)
{
    RwInt32 ii;
    ObjSet *ost;

    for (ii = 0; ii < nn; ii++) {
        ost = &obj[tp + ii];
        if (no == ii) {
            if (((int) ++ost->cont0 & 0x1F) < 21) {
                ost->viewf = 2;
                ost += nn;
                ost->viewf = -1;
            } else {
                ost->viewf = -1;
                ost += nn;
                ost->viewf = 2;
            }
        } else {
            ost->cont0 = 0.0f;
            ost->viewf = -1;
            ost += nn;
            ost->viewf = 2;
        }
    }
}

// a disc for each corner of the screen, x and y: outside, the step to it, and in it
static float off[8] = { -0.3f, -0.3f, 1.3f, -0.3f, 1.3f, 1.3f, -0.3f, 1.3f };
static float add[8] = { 0.01f, 0.01f, -0.01f, 0.01f, -0.01f, -0.01f, 0.01f, -0.01f };
static float pos[8] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };

/*
================
RoundSet

Reads the four quarters of a disc, for corner po of the screen: 0 and 1 below, 2 and 3 above. It begins outside. Returns the number
of the first quarter
================
*/
RwInt32 RoundSet(RwInt32 po, RwChar **FileName, RwInt32 vf)
{
    RwInt32 no;
    ObjSet *ost;
    RwInt32 ii;

    if ((no = SearchTex()) != -1) {
        for (ii = 0; ii < 4; ii++) {
            ost = &obj[ReadTexture(FileName[(po + ii) & 3])];
            ost->scrSh = 4.0f / 3.0f;
            ost->scr_w = 168.0f / WinWidth;
            ost->scr_h = 168.0f / WinWidth;
            ost->scrPx = off[po * 2];
            ost->scrPy = off[po * 2 + 1];
            ost->scr_l = 0.0f;
            ost->scr_t = 0.0f;
            ost->scrRo = ii * 90;

            ost->color.alpha = 255;
            ost->viewf = vf;
        }
    }
    return no;
}

/*
================
RoundMov

Moves the disc in 30 frames, with vt 1 from the outside into its corner
================
*/
void RoundMov(RwInt32 no, RwInt32 po, RwInt32 wa, RwInt32 vt)
{
    ObjSet *ost;
    RwInt32 ii;

    for (ii = 0; ii < 4; ii++) {
        ost = &obj[no + ii];
        if (++ost->cont0 > wa) {
            ost->cont0 = wa;
            if (++ost->cont1 < 30.0f) {
                ost->scrPx += add[po * 2] * vt;
                ost->scrPy += add[po * 2 + 1] * vt;
            } else {
                ost->flags |= 1;
                if (ost->sound != -1) {
                    GSND_PlaySe(ost->sound);
                    ost->sound = -1;
                }
            }
        }
    }
}

/*
================
DiskRotate

Turns the disc by rp degrees, with vt 1 one way and else the other. Returns TRUE after nn calls
================
*/
RwBool DiskRotate(RwInt32 no, RwInt32 rp, RwInt32 nn, RwInt32 vt)
{
    ObjSet *ost = &obj[no];

    if (vt == 1) {
        if ((ost->scrRo += rp) == 360) {
            ost->scrRo = 0;
        }
        ost++;
        if ((ost->scrRo += rp) == 360) {
            ost->scrRo = 0;
        }
        ost++;
        if ((ost->scrRo += rp) == 360) {
            ost->scrRo = 0;
        }
        ost++;
        if ((ost->scrRo += rp) == 360) {
            ost->scrRo = 0;
        }
    } else {
        if ((ost->scrRo -= rp) == 0) {
            ost->scrRo = 360;
        }
        ost++;
        if ((ost->scrRo -= rp) == 0) {
            ost->scrRo = 360;
        }
        ost++;
        if ((ost->scrRo -= rp) == 0) {
            ost->scrRo = 360;
        }
        ost++;
        if ((ost->scrRo -= rp) == 0) {
            ost->scrRo = 360;
        }
    }
    if (ost->scrRc == 0) {
        ost->scrRc = nn;
    }
    if (ost->scrRc) {
        ost->scrRc--;
    }
    return ost->scrRc == 0;
}

/*
================
CharaReadNext

Reads mx pictures without showing them. Returns the number of the first
================
*/
RwInt32 CharaReadNext(RwChar **file, RwInt32 mx)
{
    RwInt32 no;
    ObjSet *ost;
    RwInt32 ii;

    if ((no = SearchTex()) != -1) {
        for (ii = 0; ii < mx; ii++) {
            ost = &obj[ReadTexture(file[ii])];
            ost->viewf = -1;
        }
    }
    return no;
}

/*
================
CharaReadDisk

The same for quarters of a disc
================
*/
RwInt32 CharaReadDisk(RwChar **file, RwInt32 mx)
{
    RwInt32 no;
    ObjSet *ost;
    RwInt32 ii;

    if ((no = SearchTex()) != -1) {
        for (ii = 0; ii < mx; ii++) {
            ost = &obj[ReadTexture(file[ii])];
            ost->scrSh = 4.0f / 3.0f;
            ost->scr_w = 168.0f / WinWidth;
            ost->scr_h = 168.0f / WinWidth;
            ost->scr_l = 0.0f;
            ost->scr_t = 0.0f;

            ost->color.alpha = 255;
            ost->viewf = -1;
        }
    }
    return no;
}

/*
================
CharaDiskMov

Moves quarter ch of those from no on in 30 frames, with vt 1 from the outside into corner po, and with -1 out of it. The first one has the
counters for all
================
*/
void CharaDiskMov(RwInt32 no, RwInt32 po, RwInt32 ch, RwInt32 wa, RwInt32 vt)
{
    ObjSet *ost = &obj[no];
    ObjSet *ot0 = &obj[no + ch];
    float *vvv = vt == 1 ? off : pos;

    if (ost->cont0 == 0.0f) {
        ot0->scrPx = vvv[po * 2];
        ot0->scrPy = vvv[po * 2 + 1];
        ot0->scrRo = po * 90;
        ot0->viewf = 2;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if (++ost->cont1 < 30.0f) {
            ot0->scrPx += add[po * 2] * vt;
            ot0->scrPy += add[po * 2 + 1] * vt;
        } else {
            ost->flags |= 1;
            if (ot0->sound != -1) {
                GSND_PlaySe(ot0->sound);
                ot0->sound = -1;
            }
        }
    }
}

/*
================
CharaDiskRotate

Turns from quarter ch to the next of the mx, with vt 1, or to the one before: in nn frames, by rp degrees in each. Both are shown
meanwhile
================
*/
void CharaDiskRotate(RwInt32 no, RwInt32 po, RwInt32 ch, RwInt32 rp, RwInt32 nn, RwInt32 vt, RwInt32 mx)
{
    RwInt32 ii;
    RwInt32 rr;
    RwInt32 jj;
    ObjSet *ost = &obj[no];
    ObjSet *ot0 = &obj[no + ch];
    ObjSet *ot1;

    if (vt == 1) {
        jj = ch != mx - 1 ? ch + 1 : 0;
    } else {
        jj = (ch == 0 ? mx : ch) - 1;
    }
    ot1 = &obj[no + jj];
    if (ost->scrRc == 0) {
        for (ii = 0; ii < mx; ii++) {
            ost->viewf = -1;
            ost++;
        }
        ost = &obj[no];
        ot0->scrPx = ot1->scrPx = pos[po * 2];
        ot0->scrPy = ot1->scrPy = pos[po * 2 + 1];
        ot0->viewf = ot1->viewf = 2;
        rr = po * 90;
        if (vt == 1) {
            ot0->scrRo = rr - 90 == 0 ? 360 : rr - 90;
        } else {
            ot0->scrRo = rr + 90 == 360 ? 0 : rr + 90;
        }
        ot1->scrRo = rr;
        ost->scrRc = nn;
    }
    if (vt == 1) {
        if ((ot0->scrRo += rp) == 360) {
            ot0->scrRo = 0;
        }
        if ((ot1->scrRo += rp) == 360) {
            ot1->scrRo = 0;
        }
    } else {
        if ((ot0->scrRo -= rp) == 0) {
            ot0->scrRo = 360;
        }
        if ((ot1->scrRo -= rp) == 0) {
            ot1->scrRo = 360;
        }
    }
    if (ost->scrRc) {
        ost->scrRc--;
    }
    if (ost->scrRc == 0) {
        ost->flags |= 1;
    }
}

/*
================
MetalSet

The metal ring around a disc: puts it outside corner po
================
*/
void MetalSet(RwInt32 no, RwInt32 po)
{
    ObjSet *ost = &obj[no];

    ost->scrSh = 4.0f / 3.0f;
    ost->scr_w = 144.0f / WinWidth;
    ost->scr_h = 144.0f / WinWidth;
    ost->scrPx = off[po * 2];
    ost->scrPy = off[po * 2 + 1];
    ost->scr_l = -ost->scr_w / 2.0f;
    ost->scr_t = -ost->scr_h / 2.0f;
    ost->viewf = 2;
}

/*
================
MetalMov

Moves it as RoundMov does
================
*/
void MetalMov(RwInt32 no, RwInt32 po, RwInt32 wa, RwInt32 vt)
{
    ObjSet *ost = &obj[no];

    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if (++ost->cont1 < 30.0f) {
            ost->scrPx += add[po * 2] * vt;
            ost->scrPy += add[po * 2 + 1] * vt;
        } else {
            ost->flags |= 1;
            if (ost->sound != -1) {
                GSND_PlaySe(ost->sound);
                ost->sound = -1;
            }
        }
    }
}

/*
================
MetalRot

Turns it as DiskRotate does
================
*/
RwBool MetalRot(RwInt32 no, RwInt32 rp, RwInt32 nn, RwInt32 vt)
{
    ObjSet *ost = &obj[no];

    if (vt == 1) {
        if ((ost->scrRo += rp) == 360) {
            ost->scrRo = 0;
        }
    } else {
        if ((ost->scrRo -= rp) == 0) {
            ost->scrRo = 360;
        }
    }
    if (ost->scrRc == 0) {
        ost->scrRc = nn;
    }
    if (ost->scrRc) {
        ost->scrRc--;
    }
    return ost->scrRc == 0;
}

/*
================
MetalRou

Turns it by 2 degrees when it is shown
================
*/
void MetalRou(RwInt32 no)
{
    ObjSet *ost = &obj[no];

    if (ost->viewf == 2) {
        if ((ost->scrRo += 2) == 360) {
            ost->scrRo = 0;
        }
    }
}

/*
================
Line1Set

Takes an entry for a line, which RenderFrame draws. Nobody calls it
================
*/
RwInt32 Line1Set(void)
{
    RwInt32 no;
    ObjSet *ost;

    if ((no = SearchTex()) != -1) {
        ost = &obj[no];
        ost->scrRv = 1;
        ost->cont0 = 0.0f;
        ost->cont1 = 0.0f;
        ost->type = 0;
        ost->flags = 0;
        ost->viewf = 1;
    }
    return no;
}

/*
================
Line2Set

The same for a pair of lines, at the top and at the bottom
================
*/
RwInt32 Line2Set(void)
{
    RwInt32 no;
    ObjSet *ost;

    if ((no = SearchTex()) != -1) {
        ost = &obj[no];
        ost->scrRv = 2;
        ost->cont0 = 0.0f;
        ost->cont1 = 0.0f;
        ost->type = 0;
        ost->flags = 0;
        ost->viewf = 1;
    }
    return no;
}

/*
================
Line2Mov

Lets the lines grow over the whole width
================
*/
void Line2Mov(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    ObjSet *ost = &obj[no];

    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if ((ost->cont1 += 1.0f / fr) > 1.0f) {
            ost->cont1 = 1.0f;
            ost->flags |= 1;
        }
    }
    ost->nonc0 = ost->cont1;
}

/*
================
SoneTexture

Cuts digit su out of a picture that has the ten digits side by side, and puts it ke places to the left
================
*/
void SoneTexture(RwInt32 no, RwInt32 su, RwInt32 ke)
{
    ObjSet *ost = &obj[no];
    RwInt32 tw;
    float left;
    float right;
    float ww;
    float w1;
    float xx;

    ww = ost->dot_w / 10.0f;
    w1 = ww / WinWidth;
    xx = su * ww;

    for (tw = 1; tw < ost->dot_w; tw <<= 1) {
    }
    left = (xx + 0.5f) / tw;
    right = (xx + ww - 0.5f) / tw;
    ost->uv[0].x = left;
    ost->uv[1].x = right;
    ost->uv[2].x = right;
    ost->uv[3].x = left;
    ost->scr_l = -w1 * ke;
    ost->scr_w = w1;
    ost->viewf = -1;
}

/*
================
SuujiStructSet

Makes the pictures for a number (suuji): its value Suu, with up to Ket digits, 4 at most, and Ika decimals, 2 at most. Mas is the picture
with the digits, Pir the point and Tan the unit, or -1. Puts it at px, py and leaves in Top and Nnn which entries it has
================
*/
void SuujiStructSet(SuujiStruct *Sp, float px, float py)
{
    RwInt32 ii;
    RwInt32 tp;
    RwInt32 nn;
    RwInt32 su;
    float hosei;
    float tz;

    tz = 0.0f;

    su = Sp->Suu;
    nn = tp = SearchTex();

    switch (Sp->Ket) {
    case 4:
        if (su >= 1000) {
            MoveTexture(nn, Sp->Mas);
            SoneTexture(nn, su % 10000 / 1000, 4);
            nn++;
        }
        // fall through
    case 3:
        if (su >= 100) {
            MoveTexture(nn, Sp->Mas);
            SoneTexture(nn, su % 1000 / 100, 3);
            nn++;
        }
        // fall through
    case 2:
        if (su >= 10) {
            MoveTexture(nn, Sp->Mas);
            SoneTexture(nn, su % 100 / 10, 2);
            nn++;
        }
        // fall through
    default:
        MoveTexture(nn, Sp->Mas);
        SoneTexture(nn, su % 10, 1);
        nn++;
    }

    if (Sp->Ika) {
        MoveTexture(nn, Sp->Pir);
        obj[nn].scr_l = obj[nn].dot_w / WinWidth;    // BUG: a division of ints, so 0
        nn++;
        hosei = Sp->Suu + 0.005f;    // rounded to two decimals, even if only one is shown
        if (Sp->Ika > 0) {
            MoveTexture(nn, Sp->Mas);
            SoneTexture(nn, (int) (hosei * 10.0f) % 10, 0);
            obj[nn].scr_l += obj[nn].scr_w * 0.75f;
            tz = obj[nn].scr_l + obj[nn].scr_w / 2.0f;
            nn++;
        }
        if (Sp->Ika >= 2) {
            MoveTexture(nn, Sp->Mas);
            SoneTexture(nn, (int) (hosei * 100.0f) % 10, -1);
            obj[nn].scr_l += obj[nn].scr_w;
            tz = obj[nn].scr_l + obj[nn].scr_w;
            nn++;
        }
    }

    if (Sp->Tan != -1) {
        MoveTexture(nn, Sp->Tan);
        obj[nn].scr_l = tz;
        nn++;
    }

    for (ii = tp; ii < nn; ii++) {
        obj[ii].scrPx = px;
        obj[ii].scrPy = py;
    }

    Sp->Top = tp;
    Sp->Nnn = nn;
}

/*
================
SuujiStructCls

Frees the textures of a number, and with sw its entries as well
================
*/
void SuujiStructCls(RwInt32 no, RwInt32 sw)
{
    RwInt32 ii;
    ObjSet *ost;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    SuujiStruct *Sp;

    Sp = &Suuji[no];
    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        TexBufReset(ii);
        if (sw) {
            obj[ii].viewf = 0;
        }
    }
}

/*
================
SuujiStructMsk

Sets viewf for a number
================
*/
void SuujiStructMsk(RwInt32 no, RwInt32 pm)
{
    RwInt32 ii;
    ObjSet *ost;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    SuujiStruct *Sp;

    Sp = &Suuji[no];
    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        obj[ii].viewf = pm;
    }
}

/*
================
Fade_Inn_Suji

The functions ..._Suji move, fade or zoom all pictures of a number, and return the flags of the first
================
*/
RwInt32 Fade_Inn_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        Fade_Inn(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
Fade_Out_Suji
================
*/
RwInt32 Fade_Out_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        Fade_Out(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
MoveLinn_Suji
================
*/
RwInt32 MoveLinn_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        MoveLinn(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
MoveRinn_Suji
================
*/
RwInt32 MoveRinn_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        MoveRinn(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
MoveLout_Suji
================
*/
RwInt32 MoveLout_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        MoveLout(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
MoveRout_Suji
================
*/
RwInt32 MoveRout_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        MoveRout(ii, wt, fr);
    }
    return obj[Sp->Top].flags;
}

/*
================
MoveVsub_Suji
================
*/
RwInt32 MoveVsub_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr, float xx)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        MoveVsub(ii, wt, fr, xx);
    }
    return obj[Sp->Top].flags;
}

/*
================
Zoom_Out_Suji
================
*/
RwInt32 Zoom_Out_Suji(SuujiStruct *Sp, RwInt32 wt, RwInt32 fr, float zm, float zx)
{
    RwInt32 ii;

    for (ii = Sp->Top; ii < Sp->Nnn; ii++) {
        Zoom_Out(ii, wt, fr, zm, zx);
    }
    return obj[Sp->Top].flags;
}

/*
================
SearchStr

Returns the number of a name: 0 to 59 for the computer players, 60 to 66 for the characters, or 119. BUG: it looks at 60 characters.
There are 7
================
*/
RwInt32 SearchStr(u_char *mas)
{
    RwInt32 ii;

    for (ii = 0; ii < 60; ii++) {
        if (!strcmp(mas, NpcInitData0[ii].strName)) {
            return ii;
        }
    }
    for (ii = 0; ii < 60; ii++) {
        if (!strcmp(mas, PlayerInitData0[ii].strName)) {
            return ii + 60;
        }
    }
    return 119;
}

/*
================
SetPlate

Shows name st in entry tar. The pictures from mas on have ten names each, one below the other
================
*/
void SetPlate(RwInt32 mas, RwInt32 tar, u_char *st)
{
    ObjSet *ost;
    RwInt32 no;
    RwInt32 of;
    RwInt32 th;
    float top;
    float btm;
    float hh;
    float yy;

    no = SearchStr(st);
    of = no % 10;
    MoveTexture(tar, no / 10 + mas);
    ost = &obj[tar];
    hh = ost->dot_h / 10.0f;
    yy = of * hh;

    for (th = 1; th < ost->dot_h; th <<= 1) {
    }
    top = (yy + 0.5f) / th;
    btm = (yy + hh - 0.5f) / th;
    ost->uv[0].y = btm;
    ost->uv[1].y = btm;
    ost->uv[2].y = top;
    ost->uv[3].y = top;
    ost->scr_h = 0.05f;
    ost->scr_t = -0.05f;
    ost->viewf = -1;
}

/*
================
CharSel3

Three pictures come up from below: the first shrinks to its size on the way, the others come from the left and the right. Then a fourth
takes the place of these two, and fades out
================
*/
void CharSel3(RwInt32 no, RwInt32 wa, RwInt32 fr)
{
    float acc;
    ObjSet *ost = &obj[no];

    if (ost->cont0 == 0.0f) {
        RestTexture(no, 3.0f, 3.0f);
        PsetTexture(no, 0.5f, -0.125f);
        PsetTexture(no + 1, -0.5f, -0.125f);
        PsetTexture(no + 2, 1.5f, -0.125f);
        ost->color.alpha = 127;
        ost->viewf = 2;
        ost++;
        ost->color.alpha = 127;
        ost->viewf = 2;
        ost++;
        ost->color.alpha = 127;
        ost->viewf = 2;
        ost -= 2;
    }
    if (++ost->cont0 > wa) {
        ost->cont0 = wa;
        if (ost->cont1 < 1.0f) {
            acc = 1.0f / fr;
            ost->cont1 += acc;
            if (ost->cont1 >= 1.0f) {
                ost->cont1 = 1.0f;

                RestTexture(no, 1.0f, 1.0f);
                ost->scrPy = 0.875f;
                ost++;
                ost->scrPy = 0.875f;
                ost->scrPx = 0.5f;
                ost++;
                ost->scrPy = 0.875f;
                ost->scrPx = 0.5f;
            } else {
                ost->scrSw -= acc * 2.0f;
                ost->scrSh -= acc * 2.0f;
                RestTexture(no, ost->scrSw, ost->scrSh);
                ost->scrPy += acc;
                ost++;
                ost->scrPy += acc;
                ost->scrPx += acc;
                ost++;
                ost->scrPy += acc;
                ost->scrPx -= acc;
            }
        } else {
            if (ost->move0 == 0.0f) {
                ost->move0 = 1.0f;
                ost->color.alpha = 255;
                ost++;
                ost->viewf = -1;
                ost++;
                ost->viewf = -1;
                ost++;
                ost->viewf = 2;
            } else {
                Fade_Out(no + 3, 30, 30);
            }
        }
    }
}

/*
================
RenderFrame

Draws the screen: the entries of obj in order. A movie is the texture of entry 0. mflag says what it does: 0 nothing, 1 to be opened
(mvpat says which), 2 to be started, 3 playing, 4 to be closed
================
*/
void RenderFrame(void)
{
    RwCamera *retcamera1;
    RwCamera *retcamera2;
    RwInt32 ii;
    ObjSet *ost;
    Rt2dPath *path;

    if (mflag) {
        switch (mflag) {
        case 1:
            switch (mvpat) {
            case 0:
                MovieOpen("cdrom:\\MOV\\MAGI.PSS", 320, 240, 4);    // the publisher's logo
                break;
            case 1:
                MovieOpen("cdrom:\\MOV\\RWSPLASH.PSS", 320, 240, 4);
                break;
            case 2:
                MovieOpen("cdrom:\\MOV\\GOLFOPEN.PSS", 320, 240, 4);
                break;
            case 3:
                MovieOpen("cdrom:\\MOV\\GOLFSHU.PSS", 320, 240, 5);
                break;
            }

            mflag++;
            break;
        case 2:
            MovieStart();
            mflag++;
            break;
        case 3:
            MovieUpdate();
            break;
        case 4:
            MovieClose();
            mflag = 0;
            break;
        }
    }

    retcamera1 = RwCameraClear(gCamera, col, rwCAMERACLEARIMAGE);
    retcamera2 = RwCameraBeginUpdate(gCamera);

    if (retcamera2) {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);

        for (ii = 0; ii < 128; ii++) {
            ost = &obj[ii];
            switch (ost->viewf) {
            case 1:
                switch (ost->scrRv) {
                case 1:
                    Rt2dCTMPush();
                    Rt2dCTMTranslate(0.0f, 0.0f);
                    Rt2dCTMScale(1.0f, 1.0f);
                    path = Rt2dPathCreate();
                    Rt2dPathMoveto(path, 0.0f, 0.05f);
                    Rt2dPathLineto(path, ost->nonc0, 0.05f);
                    Rt2dBrushSetTexture(opBrush, NULL);
                    Rt2dBrushSetRGBA(opBrush, &col[4], &col[6], &col[6], &col[4]);
                    Rt2dBrushSetWidth(opBrush, 8.0f / WinHeight);
                    Rt2dPathStroke(path, opBrush);
                    Rt2dPathDestroy(path);
                    Rt2dCTMPop();
                    break;
                case 2:
                    Rt2dCTMPush();
                    Rt2dCTMTranslate(0.0f, 0.0f);
                    Rt2dCTMScale(1.0f, 1.0f);
                    path = Rt2dPathCreate();
                    Rt2dPathMoveto(path, 0.0f, 0.85f);
                    Rt2dPathLineto(path, 0.0f + ost->nonc0, 0.85f);
                    Rt2dPathMoveto(path, 1.0f, 0.075f);
                    Rt2dPathLineto(path, 1.0f - ost->nonc0, 0.075f);
                    Rt2dBrushSetTexture(opBrush, NULL);
                    Rt2dBrushSetRGBA(opBrush, &col[16], &col[16], &col[16], &col[16]);
                    Rt2dBrushSetWidth(opBrush, 4.0f / WinHeight);
                    Rt2dPathStroke(path, opBrush);
                    Rt2dPathDestroy(path);
                    Rt2dCTMPop();
                    break;
                }
                break;
            case 2:
                Rt2dCTMPush();
                Rt2dCTMTranslate(ost->scrPx, ost->scrPy);
                Rt2dCTMScale(ost->scrSw, ost->scrSh);
                Rt2dCTMRotate(ost->scrRo);

                path = Rt2dPathCreate();
                Rt2dPathRect(path, ost->scr_l, ost->scr_t, ost->scr_w, ost->scr_h);

                switch (ost->scrRv) {
                case 0:
                    Rt2dBrushSetUV(opBrush, &ost->uv[0], &ost->uv[1], &ost->uv[2], &ost->uv[3]);
                    break;
                case 1:
                    Rt2dBrushSetUV(opBrush, &ost->uv[1], &ost->uv[0], &ost->uv[3], &ost->uv[2]);
                    break;
                case 2:
                    Rt2dBrushSetUV(opBrush, &ost->uv[3], &ost->uv[2], &ost->uv[1], &ost->uv[0]);
                    break;
                case 3:
                    Rt2dBrushSetUV(opBrush, &ost->uv[2], &ost->uv[3], &ost->uv[0], &ost->uv[1]);
                    break;
                default:
                    Rt2dBrushSetUV(opBrush, &ost->uv[0], &ost->uv[1], &ost->uv[2], &ost->uv[3]);
                    break;
                }
                Rt2dBrushSetRGBA(opBrush, &ost->color, &ost->color, &ost->color, &ost->color);
                Rt2dBrushSetTexture(opBrush, ost->tx);
                Rt2dPathFill(path, opBrush);

                Rt2dPathDestroy(path);

                Rt2dCTMPop();
                break;
            }
        }

        RwCameraEndUpdate(gCamera);
    }
    RsCameraShowRaster(gCamera);
}
