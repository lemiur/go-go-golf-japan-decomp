// dbg.c -- error messages, and stopwatches in units of 1/256 millisecond

#include "common.h"

struct {
    int start;
    int end;
    int time;
} dbg_time[16];
DbgErrCbFunc *dbg_err_cb_func;

/*
================
DBG_SetErrCbFunc

Sets the function that DBG_FatalErr calls before it stops the game
================
*/
void DBG_SetErrCbFunc(DbgErrCbFunc *err_cb_func)
{
    dbg_err_cb_func = err_cb_func;
}

/*
================
DBG_Err

var1 to var3 are only printed as numbers: str isn't used as a format
================
*/
void DBG_Err(char *str, void *var1, void *var2, void *var3)
{
    if (str) {
        printf("\n\n\n\n--- Error --- <%s>\n", str);
    } else {
        printf("\n\n\n\n--- Error --- #UnKnown\n");
    }
    printf("<%x> <%x> <%x>\n\n\n\n\n", var1, var2, var3);
}

/*
================
DBG_FatalErr

Never returns
================
*/
void DBG_FatalErr(char *str, void *var1, void *var2, void *var3)
{
    DBG_Err(str, var1, var2, var3);
    if (dbg_err_cb_func) {
        dbg_err_cb_func(str, var1, var2, var3);
    }
    for (;;) {
    }
}

/*
================
dbg

Nothing calls it
================
*/
int dbg(int v1, int v2, int v3, int v4)
{
    return 0;
}

/*
================
DBG_TimeStart
================
*/
void DBG_TimeStart(int no)
{
    if (no >= 16) {
        return;
    }
    dbg_time[no].start = RsTimer();
}

/*
================
DBG_TimeEnd
================
*/
void DBG_TimeEnd(int no)
{
    int time;

    if (no >= 16) {
        return;
    }
    dbg_time[no].end = RsTimer();
    time = dbg_time[no].end - dbg_time[no].start;
    if (time < 0) {
        time = 0;
    }
    dbg_time[no].time = time;
}

/*
================
DBG_TimeGet
================
*/
int DBG_TimeGet(int no)
{
    if (no >= 16) {
        return 0;
    }
    return dbg_time[no].time;
}
