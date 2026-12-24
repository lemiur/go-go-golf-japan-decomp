// disp.c -- puts the movie's decoded frames into the raster that obj[0] shows

#include "common.h"
#include "movie_in.h"

/*
================
loadImage

Copies frame idx into the raster and takes it off the queue. A frame is stored as columns 16 pixels wide, from the left
to the right
================
*/
static inline void loadImage(int idx)
{
    RwRaster *raster;
    RwInt32 w;    // in columns
    RwInt32 h;
    RwInt32 stride;
    RwUInt8 *dp;
    RwUInt8 *sp;
    RwInt32 i;
    RwInt32 j;

    raster = movie->movieInfo.raster;
    sp = movie->voData[idx];
    dp = RwRasterLock(raster, rwRASTERLOCKREADWRITE);
    w = obj[0].dot_w / 16;
    h = obj[0].dot_h;
    stride = RwRasterGetStride(raster);

    for (i = 0; i < w; i++) {
        for (j = 0; j < h; j++) {
            memcpy(dp, sp, 16 * 4);
            dp += stride;
            sp += 16 * 4;
        }
        dp -= stride * h;
        dp += 16 * 4;
    }

    RwRasterUnlock(raster);
    voBufDecCount(&movie->voBuf);
    return;
}

/*
================
MovieToRaster

Moves the next decoded frame, if there is one, into the raster. Does so only while the movie's status is 2 to 4
================
*/
void MovieToRaster(void)
{
    int voidx;

    if (movie->status >= MOVIE_PLAYING && movie->status < MOVIE_END) {
        voidx = voBufGetTag(&movie->voBuf);
        if (voidx >= 0) {
            loadImage(voidx);
        }
    }
    return;
}
