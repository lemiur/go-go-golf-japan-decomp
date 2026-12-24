// movmain.c -- the movie player: memory, threads and state
//
// One thread reads the file and splits it into picture and sound data, another one decodes the pictures. The caller calls
// MovieUpdate in each frame, which lets them run and then copies a decoded picture into the raster. movie->status is
// MOVIE_...: START fills the buffers, ABORT is told to stop, and at TERM all of the file is read.
// movie->movieInfo.flags: 1 start again at the end, 4 the movie has sound.
//
// Where a member is reached as (&movie->x)->y, the original had macros that took the structure's address: the code computes
// that address first. Their names aren't recorded.

#include "common.h"
#include "movie_in.h"

// registers of the DMA controller, with the names of Sony's manual
#define D_CTRL ((volatile u_int *) 0x1000E000)
#define D_STAT ((volatile u_int *) 0x1000E010)

static void fileReadMain(void);

MovieWork *movie = NULL;
void *movieAddress;

/*
================
MovieOpen

Gets the memory, creates the raster and the threads, and opens the file. Returns FALSE when the memory or the file can't be
had. All buffers are in one block, each at a multiple of 64. The movie becomes the texture of obj[0], in its own size
================
*/
RwBool MovieOpen(RwChar *bsfilename, RwUInt32 width, RwUInt32 height, RwUInt32 flags)
{
    RwUInt32 mpegWorkSize;
    RwUInt32 voDataOffset;
    RwUInt32 voDataSize;
    RwUInt32 audioBuffOffset;
    RwUInt32 audioBuffSize = 0;
    RwUInt32 i;
    RwUInt32 tw;
    RwUInt32 th;
    struct ThreadParam th_param;
    ObjSet *ost;

    if (movie) {
        MovieClose();
    }

    mpegWorkSize = width * height * 9 / 2 + 2048;
    voDataOffset = (sizeof(MovieWork) + mpegWorkSize + 63) / 64 * 64;
    voDataSize = width * height * 4;
    audioBuffOffset = (voDataOffset + voDataSize * 5 + 63) / 64 * 64;
    if (flags & 4) {
        audioBuffSize = 0xC000;
    }
    movieAddress = RwMalloc(audioBuffOffset + audioBuffSize + 63);
    if (!movieAddress) {
        return FALSE;
    }

    movie = (MovieWork *) (((u_int) movieAddress + 63) / 64 * 64);
    movie->viBufTagUnc = UncAddr(movie->viBufTag);
    movie->mpegWork = (u_char *) movie + sizeof(MovieWork);
    movie->mpegWorkSize = mpegWorkSize;
    for (i = 0; i < 5; i++) {
        movie->voData[i] = (u_char *) movie + voDataOffset + voDataSize * i;
    }
    movie->audioBuff = (u_char *) movie + audioBuffOffset;

    ost = obj;
    movie->movieInfo.flags = flags;
    movie->movieInfo.frames = 0;
    movie->movieInfo.raster = NULL;
    ost->dot_w = width;
    ost->dot_h = height;

    *D_CTRL |= 3;    // turns the DMA controller on
    *D_STAT = 4;     // clears the interrupt flag of channel 2, which goes to the graphics chip

    // the raster is large enough for the movie, and has powers of two for its size
    for (tw = 1; tw < width; tw <<= 1) {
    }
    for (th = 1; th < height; th <<= 1) {
    }
    movie->movieInfo.raster = RwRasterCreate(tw, th, 32, rwRASTERTYPETEXTURE);

    obj[0].tx = RwTextureCreate(movie->movieInfo.raster);

    th_param.entry = fileReadMain;
    th_param.stack = movie->fileReadStack;
    th_param.stackSize = 16384;
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    movie->fileReadTh = CreateThread(&th_param);

    th_param.entry = videoDecMain;
    th_param.stack = movie->videoDecStack;
    th_param.stackSize = 16384;
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    movie->videoDecTh = CreateThread(&th_param);

    if (!strFileOpen(&movie->strf, bsfilename)) {
        MovieClose();
        return FALSE;
    }

    movie->status = MOVIE_STOP;
    return TRUE;
}

/*
================
MovieStart

Starts from the beginning. A movie that already plays goes on
================
*/
void MovieStart(void)
{
    if (!movie) {
        return;
    }
    if (movie->status == MOVIE_START || movie->status == MOVIE_PLAYING) {
        return;
    }
    if (movie->status) {
        MovieStop();
    }
    strFileRewind(&movie->strf);

    (&movie->readBuf)->put = (&movie->readBuf)->count = 0;

    sceMpegInit();
    videoDecCreate(&movie->videoDec, movie->mpegWork, movie->mpegWorkSize);

    if (movie->movieInfo.flags & 4) {
        sceSdRemoteInit();
        sceSdRemote(1, 0x8000, 0);    // starts the sound library
        audioDecCreate(&movie->audioDec);
    }

    sceMpegAddStrCallback(&movie->videoDec.mpeg, sceMpegStrM2V, 0, videoCallback, movie->readBufData);
    sceMpegAddStrCallback(&movie->videoDec.mpeg, sceMpegStrPCM, 0, pcmCallback, movie->readBufData);

    voBufCreate(&movie->voBuf);

    StartThread(movie->fileReadTh, NULL);
    StartThread(movie->videoDecTh, &movie->videoDec);

    movie->status = MOVIE_START;
    return;
}

/*
================
MovieStop

Tells the threads to stop, waits until they have, and ends them
================
*/
void MovieStop(void)
{
    if (!movie) {
        return;
    }
    if (movie->status == MOVIE_STOP) {
        return;
    }
    while (movie->status != MOVIE_END) {
        if (movie->status == MOVIE_PLAYING) {
            movie->status = MOVIE_ABORT;
        }
        RotateThreadReadyQueue(0);
        MovieToRaster();
    }

    voBufDelete(&movie->voBuf);

    TerminateThread(movie->videoDecTh);
    TerminateThread(movie->fileReadTh);

    viBufDelete(&movie->videoDec.vibuf);
    sceMpegDelete(&movie->videoDec.mpeg);
    if (movie->movieInfo.flags & 4) {
        sceSifFreeIopHeap((void *) (&movie->audioDec)->iopBuff);
    }

    movie->status = MOVIE_STOP;
    return;
}

/*
================
MovieClose

Closes the file and gives back what MovieOpen took, except the raster and its texture
================
*/
void MovieClose(void)
{
    if (!movie) {
        return;
    }
    if (movie->status) {
        MovieStop();
    }
    strFileClose(&movie->strf);

    DeleteThread(movie->videoDecTh);
    DeleteThread(movie->fileReadTh);

    RwFree(movieAddress);
    movieAddress = NULL;
    movie = NULL;
    return;
}

/*
================
MovieUpdate

Called in each frame: lets the threads run and moves the next picture into the raster
================
*/
void MovieUpdate(void)
{
    if (!movie) {
        return;
    }
    if (movie->status == MOVIE_STOP) {
        return;
    }
    if (movie->status == MOVIE_END && (movie->movieInfo.flags & 1)) {
        MovieStop();
        MovieStart();
    }
    RotateThreadReadyQueue(0);
    MovieToRaster();
    RotateThreadReadyQueue(0);
    return;
}

/*
================
fileReadMain

The thread that reads the file. It sets the status to MOVIE_PLAYING once the buffers are full, and to
MOVIE_END when all pictures are decoded
================
*/
static void fileReadMain(void)
{
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int readrest;
    int writerest;
    int count;
    int proceed;

    readrest = movie->strf.size;
    writerest = movie->strf.size - 4;

    while (movie->status != MOVIE_TERM
        && (&movie->videoDec)->state != 3) {
        if (movie->status == MOVIE_ABORT) {
            (&movie->videoDec)->state = 1;
        }

        // from the disc into the read buffer
        putsize = readBufBeginPut(&movie->readBuf, &put_ptr);
        if (readrest > 0 && putsize >= 0x10000) {
            count = strFileRead(&movie->strf, put_ptr, 0x10000);

            readBufEndPut(&movie->readBuf, count);
            readrest -= count;
        }

        RotateThreadReadyQueue(0);

        // from there to the decoders, through videoCallback and pcmCallback
        getsize = readBufBeginGet(&movie->readBuf, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&movie->videoDec.mpeg, get_ptr, getsize, movie->readBufData, 0x80000);

            readBufEndGet(&movie->readBuf, proceed);
            writerest -= proceed;
            if (writerest <= 0) {
                movie->status = MOVIE_TERM;
            }
        }

        // play when there is sound for the whole IOP buffer, and all frame buffers are full
        if (movie->status == MOVIE_START && (!(movie->movieInfo.flags & 4) || (&movie->audioDec)->totalBytesSent >= 0x6000)
            && voBufIsFull(&movie->voBuf)) {
            if (movie->movieInfo.flags & 4) {
                audioDecStart(&movie->audioDec);
            }
            movie->status = MOVIE_PLAYING;
        }

        if (movie->movieInfo.flags & 4) {
            audioDecSendToIOP(&movie->audioDec);
        }
    }

    while (!videoDecFlush(&movie->videoDec)) {
        RotateThreadReadyQueue(0);
    }
    strFileRewind(&movie->strf);

    while ((viBufCount(&movie->videoDec.vibuf) || !sceMpegIsRefBuffEmpty(&movie->videoDec.mpeg))
        && (&movie->videoDec)->state != 3) {
        RotateThreadReadyQueue(0);
    }
    if (movie->movieInfo.flags & 4) {
        audioDecReset(&movie->audioDec);
    }
    movie->status = MOVIE_END;
    return;
}

/*
================
MovieGetMovieInfo
================
*/
RwBool MovieGetMovieInfo(MovieInfo *movi)
{
    if (!movie) {
        return FALSE;
    }
    *movi = movie->movieInfo;
    return TRUE;
}
