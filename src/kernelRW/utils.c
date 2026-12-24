// utils.c -- reads clumps and worlds, sets the search path for textures, picks an atomic, and unpacks sprite files (.stx)
//
// Most of the first half looks like the sample framework that came with RenderWare 3 (guess: from the names and the shape; that
// source wasn't at hand). MAGSYS_ is the studio's own prefix. The `return;` at the end of void functions is the original's: the
// jumps are there.

#include "common.h"

#define STX_WORK_SIZE (700 * 1024)    // our name. The first part of RasterReadFromSTX's buffer: a piece of the packed file

RpClump *PickedClump = NULL;
RpAtomic *PickedAtomic = NULL;
GlobalScene Scene;
RwBBox PickBox;
static int BufferReadPointer;
static u_char *CompBuffer;

/*
================
AtomicGetBBox

The box around the vertices of an atomic, in its own coordinates
================
*/
void AtomicGetBBox(RpAtomic *atom, RwBBox *box)
{
    RpGeometry *geom = RpAtomicGetGeometry(atom);
    RwInt32 nVerts = RpGeometryGetNumVertices(geom);
    RpMorphTarget *morph = RpGeometryGetMorphTarget(geom, 0);
    RwV3d *verts = RpMorphTargetGetVertices(morph);
    RwUInt16 i;

    box->inf = *verts;
    box->sup = *verts;

    for (verts++, i = 1; i < nVerts; i++, verts++) {
        if (verts->x < box->inf.x) {
            box->inf.x = verts->x;
        }
        if (verts->y < box->inf.y) {
            box->inf.y = verts->y;
        }
        if (verts->z < box->inf.z) {
            box->inf.z = verts->z;
        }
        if (verts->x > box->sup.x) {
            box->sup.x = verts->x;
        }
        if (verts->y > box->sup.y) {
            box->sup.y = verts->y;
        }
        if (verts->z > box->sup.z) {
            box->sup.z = verts->z;
        }
    }

    // guess: a margin of 1.0f. The compiler leaves only copies of the members onto themselves
    RwV3dScaleMacro(&box->sup, &box->sup, 1.0f);
    RwV3dScaleMacro(&box->inf, &box->inf, 1.0f);

    return;
}

/*
================
DffLoad

Reads a clump. Returns NULL if the file is missing or has none. Nobody calls this or the next
================
*/
RpClump *DffLoad(RwChar *filename)
{
    RwStream *stream = NULL;
    RpClump *clump = NULL;
    RwChar *pathName;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char tmpfile[256];
    char *psFilename;    // unused as well

    strcpy(tmpfile, filename);

    stream = MAGSYS_RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, tmpfile);

    if (stream) {
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            clump = RpClumpStreamRead(stream);
        }

        MAGSYS_RwStreamClose(stream, NULL);
    }

    return clump;
}

/*
================
BspLoad

Reads a world. Returns NULL if the file is missing or has none
================
*/
RpWorld *BspLoad(RwChar *filename)
{
    RwStream *stream = NULL;
    RpWorld *world = NULL;

    stream = MAGSYS_RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
            world = RpWorldStreamRead(stream);
        }

        MAGSYS_RwStreamClose(stream, NULL);
    }

    return world;
}

/*
================
WorldCreate

An empty world, 800 long, wide and high. The only call is in the part of _initialise3D that can't be reached
================
*/
RpWorld *WorldCreate(void)
{
    RwBBox bb;

    bb.inf.x = bb.inf.y = bb.inf.z = -400.0f;
    bb.sup.x = bb.sup.y = bb.sup.z = 400.0f;

    return RpWorldCreate(&bb);
}

/*
================
CameraReset

Puts the camera at the centre of the world, without a rotation. Nobody calls it
================
*/
void CameraReset(RpWorld *w, RwCamera *c)
{
    RwV3d off;

    if (w && c) {
        RwFrameSetIdentity(RwCameraGetFrame(c));

        RwV3dAddMacro(&off, &RpWorldGetBBox(w)->inf,
                &RpWorldGetBBox(w)->sup);
        RwV3dScaleMacro(&off, &off, 0.5f);

        RwFrameTranslate(RwCameraGetFrame(c), &off, rwCOMBINEREPLACE);
    }

    return;
}

/*
================
_autoPickCB

For RpClumpForAllAtomics: stores the atomic in the pointer at data, and ends the search
================
*/
static RpAtomic *_autoPickCB(RpAtomic *atom, void *data)
{
    *(RpAtomic **) data = atom;
    return NULL;
}

/*
================
AutoPick

Leaves the first atomic of the clump in PickedAtomic, its box in PickBox and the clump in PickedClump
================
*/
void AutoPick(RpClump *clump)
{
    PickedAtomic = NULL;
    PickedClump = NULL;
    if (clump) {
        RpClumpForAllAtomics(clump, _autoPickCB, &PickedAtomic);

        if (PickedAtomic) {
            AtomicGetBBox(PickedAtomic, &PickBox);
            PickedClump = RpAtomicGetClump(PickedAtomic);
        }
    }

    return;
}

/*
================
MAGSYS_SetTexturePath

Lets RenderWare look for textures in the folder of filename, or in subdir below it. Returns FALSE if filename is NULL
================
*/
RwBool MAGSYS_SetTexturePath(char *filename, char *subdir)
{
    char *tmpFileName = NULL;
    RwChar *path;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwChar tmp_fname[128];
    int i;

    i = MEM_SetType2(MAGSYS_MEMTYPE_PATH);
    if (subdir && filename) {
        tmpFileName = RwMalloc(strlen(filename) + strlen(subdir) + 2);
    } else if (filename) {
        tmpFileName = RwMalloc(strlen(filename) + 4);
    }
    MEM_SetType2(i);
    if (tmpFileName) {
        strcpy(tmpFileName, filename);
        for (i = strlen(tmpFileName) - 1; i >= 0; i--) {
            if (tmpFileName[i] == '\\' || tmpFileName[i] == '/') {
                tmpFileName[i + 1] = '\0';
                break;
            }
        }

        if (subdir) {
            strcat(tmpFileName, subdir);

            strcat(tmpFileName, "\\");
        }

        strcpy(tmp_fname, tmpFileName);

        i = strlen(tmp_fname);
        if (tmp_fname[i - 2] == '/' && tmp_fname[i - 1] == '.') {
            tmp_fname[i - 2] = tmp_fname[i - 1] = '\0';
        }

        RwImageSetPath(tmp_fname);

        RwFree(tmpFileName);
        return TRUE;
    }
    return FALSE;
}

/*
================
MAGSYS_SetTextureAndFilePath

Writes the full path of filename to tmpfile, and lets RenderWare look for textures in its folder
================
*/
void MAGSYS_SetTextureAndFilePath(char *tmpfile, char *filename)
{
    MAGSYS_AddFilePath(tmpfile, filename);
    MAGSYS_SetTexturePath(tmpfile, NULL);
}

/*
================
BufferReadInt

The next number of the unpacked file. It isn't always aligned, so it is put together from bytes
================
*/
void BufferReadInt(int *data)
{
    *data = CompBuffer[BufferReadPointer] | (CompBuffer[BufferReadPointer + 1] << 8)
            | (CompBuffer[BufferReadPointer + 2] << 16) | (CompBuffer[BufferReadPointer + 3] << 24);

    BufferReadPointer += 4;
}

/*
================
BufferRead

Copies the next bytes of the unpacked file
================
*/
void BufferRead(u_char *dest, int size)
{
    memcpy(dest, &CompBuffer[BufferReadPointer], size);
    BufferReadPointer += size;
}

/*
================
RasterReadFromSTX

Reads the images of a sprite file: all of them with fnum -1, otherwise only number fnum. RasArray gets the rasters that were
made. fname (the names), num (how many parts an image has) and info (the parts, one after the other) are filled in for every
image of the file. cmp_buf is memory to work in: STX_WORK_SIZE bytes for the packed file, and behind them the unpacked one. With
NULL, both are allocated here
================
*/
void RasterReadFromSTX(char (*fname)[16], int fnum, RwRaster **RasArray, RwInt32 *num, SPR_INFO *info, RwStream *stream,
        void *cmp_buf)
{
    int i;
    int j;
    int width;
    int height;
    int depth;
    int format;
    int type;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int stride;
    int mt;
    int counter;
    u_char data;
    u_char dnum;
    u_char *cmpbuffer;
    u_char *pal;
    RwImage *Image;
    STX_HEADER header;
    int filesize;    // unused as well
    int i_cnt;
    int f_cnt;
    RwStream *d_stream;    // unused as well

    i_cnt = 0;
    f_cnt = 0;

    mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_HEAD);
    RwStreamRead(stream, &header, 12);
    MEM_SetType2(mt);
    printf("stx size=%d, inc num=%d\n", header.size, header.img_num);

    mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_COMP);
    if (cmp_buf) {
        CompBuffer = (u_char *) cmp_buf + STX_WORK_SIZE;
    } else {
        CompBuffer = MEM_Alloc(-1, -1, header.size);
    }
    MEM_SetType2(mt);
    if (!CompBuffer) {
        printf("Out of Memory for Melto Buffer\n");
        MEM_SetType2(mt);
        return;
    }

    mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_COMP2);
    if (cmp_buf) {
        cmpbuffer = cmp_buf;
    } else {
        cmpbuffer = MEM_Alloc(-1, -1, STX_WORK_SIZE);
    }
    MEM_SetType2(mt);
    if (!cmpbuffer) {
        printf("Out of Memory for Work Buffer\n");
        MEM_Free(CompBuffer);
        MEM_SetType2(mt);
        return;
    }

    // pairs of a count and the byte to repeat. A packed file of STX_WORK_SIZE bytes or more stops the program
    printf("Expand start\n");
    counter = 0;
    while (counter < header.size) {
        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_EXT);
        RwStreamRead(stream, cmpbuffer, STX_WORK_SIZE);
        MEM_SetType2(mt);
        j = 0;
        while (j < STX_WORK_SIZE && counter < header.size) {
            dnum = cmpbuffer[j];
            data = cmpbuffer[j + 1];
            j += 2;
            for (i = 0; i < dnum; i++) {
                CompBuffer[counter] = data;
                counter++;
            }
        }
        if (j >= STX_WORK_SIZE) {
            printf("Cmpress Buf not enough.\n");
            for (;;) {
            }
        }
    }
    printf("Expand end\n");

    i = 0;
    BufferReadPointer = 0;

    while (1) {
        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_ETC);

        BufferReadInt(&width);
        BufferReadInt(&height);
        BufferReadInt(&depth);

        if (width == -1) {
            break;
        }

        if (width <= 0 || width > 4096 || height <= 0 || height > 4096) {
            printf("stx analyze error.\n");
            for (;;) {
            }
        }

        BufferRead((u_char *) fname[f_cnt], 16);

        BufferReadInt(&num[f_cnt]);

        for (j = 0; j < num[f_cnt]; j++) {
            BufferRead((u_char *) info[i_cnt].name, 16);
            BufferReadInt(&info[i_cnt].u);
            BufferReadInt(&info[i_cnt].v);
            BufferReadInt(&info[i_cnt].w);
            BufferReadInt(&info[i_cnt].h);
            i_cnt++;
        }
        MEM_SetType2(mt);

        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_IMAGE1);
        Image = RwImageCreate(width, height, depth);
        MEM_SetType2(mt);
        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_IMAGE2);
        RwImageAllocatePixels(Image);
        MEM_SetType2(mt);
        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_IMAGE3);
        stride = RwImageGetStride(Image);
        MEM_SetType2(mt);

        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_PIXEL);
        BufferRead(RwImageGetPixels(Image), height * stride);
        MEM_SetType2(mt);

        mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_PAL);
        if (depth == 4 || depth == 8) {
            pal = (u_char *) RwImageGetPalette(Image);
            BufferRead(pal, 1024);
        }

        MEM_SetType2(mt);

        if (fnum < 0 || fnum == f_cnt) {
            mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_RASTER);
            Image = RwImageFindRasterFormat(Image, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);

            RasArray[i] = RwRasterCreate(width, height, depth, rwRASTERTYPETEXTURE);

            MEM_SetType2(mt);
            if ((width & 7) || (height & 7)) {
                printf("*********************** not x8\n");
            }
            printf("%3d: w=%d h=%d d=%d Ras=%08x Im=%08x\n", i, width, height, depth, RasArray[i], Image);
            if (!RasArray[i]) {
                printf("\nRaster could not create.\n");
            }
            mt = MEM_SetType2(MAGSYS_MEMTYPE_STX_RASTER_SET);
            RasArray[i] = RwRasterSetFromImage(RasArray[i], Image);
            MEM_SetType2(mt);
            i++;
        }

        RwImageDestroy(Image);

        f_cnt++;
    }

    if (!cmp_buf) {
        MEM_Free(CompBuffer);
        MEM_Free(cmpbuffer);
    }
    MEM_SetType2(mt);
}
