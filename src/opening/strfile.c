// strfile.c -- reads a movie file from the disc

#include "common.h"

/*
================
strFileOpen

Opens the file and finds out its size. Returns 0 when that fails, else 1
================
*/
int strFileOpen(StrFile *file, char *filename)
{
    int ret;

    file->fd = sceOpen(filename, 1);    // for reading
    if (file->fd < 0) {
        printf("Cannot open '%s'(sceOpen)\n", filename);
        return 0;
    }

    file->size = sceLseek(file->fd, 0, 2);    // 2: to the end
    if (file->size < 0) {
        printf("sceLseek() fails (%s): %d\n", filename, file->size);
        sceClose(file->fd);
        return 0;
    }

    ret = sceLseek(file->fd, 0, 0);    // 0: from the start
    if (ret < 0) {
        printf("sceLseek() fails (%s)\n", filename);
        sceClose(file->fd);
        return 0;
    }

    return 1;
}

/*
================
strFileClose
================
*/
int strFileClose(StrFile *file)
{
    sceClose(file->fd);

    return 1;
}

/*
================
strFileRead

Returns the number of bytes read
================
*/
int strFileRead(StrFile *file, void *buff, int size)
{
    int count;

    count = sceRead(file->fd, buff, size);

    return count;
}

/*
================
strFileRewind

Goes back to the start of the file
================
*/
void strFileRewind(StrFile *file)
{
    sceLseek(file->fd, 0, 0);
    return;
}
