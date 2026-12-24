// dbg_font.c -- text for debug displays, with a character set of RenderWare
//
// Where a DbgFont is NULL, dbg_font_info is used.

#include "common.h"

DbgFont dbg_font_info;

/*
================
DBG_FontInitialize

Makes the character set in light grey on black
================
*/
void DBG_FontInitialize(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore.red = 160;
    font->fore.green = 160;
    font->fore.blue = 160;
    font->fore.alpha = 160;
    font->back.red = 0;
    font->back.green = 0;
    font->back.blue = 0;
    font->back.alpha = 128;

    font->font = RtCharsetCreate(&font->fore, &font->back);
}

/*
================
DBG_FontFinalize
================
*/
void DBG_FontFinalize(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }

    RtCharsetDestroy(font->font);
}

/*
================
DBG_FontPrint

Draws text at x, y, with the format of printf. It always reads 12 arguments, given or not, as 64-bit integers: a double
passes through them unchanged
================
*/
void DBG_FontPrint(DbgFont *font, RwInt32 x, RwInt32 y, RwChar *format, ...)
{
    RwChar buffer[128];
    va_list ap;
    long args[12];
    RwInt32 i;
    int mt;

    mt = MEM_SetType(MAGSYS_MEMTYPE_DBG_FONT);
    if (!font) {
        font = &dbg_font_info;
    }

    va_start(ap, format);
    for (i = 0; i < 12; i++) {
        args[i] = va_arg(ap, long);
    }
    rwsprintf(buffer, format, args[0], args[1], args[2], args[3], args[4], args[5], args[6],
            args[7], args[8], args[9], args[10], args[11]);

    RtCharsetPrint(font->font, buffer, x, y);
    MEM_SetType(mt);
}

/*
================
DBG_FontSetColor
================
*/
void DBG_FontSetColor(DbgFont *font, RwRGBA *fore)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore = *fore;

    RtCharsetSetColors(font->font, &font->fore, &font->back);
}

/*
================
DBG_FontSetColors
================
*/
void DBG_FontSetColors(DbgFont *font, RwRGBA *fore, RwRGBA *back)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore = *fore;
    font->back = *back;

    RtCharsetSetColors(font->font, &font->fore, &font->back);
}

/*
================
DBG_FontGetCharset
================
*/
RtCharset *DBG_FontGetCharset(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return font->font;
}

/*
================
DBG_FontGetForegroundColor
================
*/
RwRGBA *DBG_FontGetForegroundColor(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return &font->fore;
}

/*
================
DBG_FontGetBackgroundColor
================
*/
RwRGBA *DBG_FontGetBackgroundColor(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return &font->back;
}

/*
================
DBG_FontGetInfoAdr
================
*/
DbgFont *DBG_FontGetInfoAdr(void)
{
    return &dbg_font_info;
}
