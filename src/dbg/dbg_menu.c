// dbg_menu.c -- a menu of text lines with a frame around the selected one. Nothing in the game uses it

#include "common.h"

/*
================
MenuInitialize

Where font is NULL, dbg_font_info is used
================
*/
void MenuInitialize(DbgMenu *menu, DbgFont *font)
{
    RwInt32 i;
    RtCharsetDesc desc;
    RwRGBA *col;

    if (!font) {
        font = DBG_FontGetInfoAdr();
    }

    menu->font = font;
    menu->item = NULL;
    menu->num = 0;
    menu->sel = 0;
    menu->x = 0;
    menu->y = 0;
    menu->underlay = FALSE;

    RtCharsetGetDesc(DBG_FontGetCharset(font), &desc);
    menu->width = desc.width;
    menu->height = desc.height;

    RwEngineGetVideoModeInfo(&menu->video, RwEngineGetCurrentVideoMode());

    col = DBG_FontGetForegroundColor(font);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetScreenX(&menu->cursor[i], 0.0f);
        RwIm2DVertexSetScreenY(&menu->cursor[i], 0.0f);
        RwIm2DVertexSetScreenZ(&menu->cursor[i], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetIntRGBA(&menu->cursor[i], col->red, col->green, col->blue, col->alpha);

        RwIm2DVertexSetScreenX(&menu->box[i], 0.0f);
        RwIm2DVertexSetScreenY(&menu->box[i], 0.0f);
        RwIm2DVertexSetScreenZ(&menu->box[i], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetIntRGBA(&menu->box[i], 0, 0, 0, 204);
    }

    menu->cursor[4] = menu->cursor[0];
}

/*
================
DBG_MenuUnderlayOn
================
*/
void DBG_MenuUnderlayOn(DbgMenu *menu)
{
    menu->underlay = TRUE;
}

/*
================
DBG_MenuUnderlayOff
================
*/
void DBG_MenuUnderlayOff(DbgMenu *menu)
{
    menu->underlay = FALSE;
}

/*
================
DBG_MenuSetUnderlayColor
================
*/
void DBG_MenuSetUnderlayColor(DbgMenu *menu, RwRGBA *col)
{
    RwInt32 i;

    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&menu->box[i], col->red, col->green, col->blue, col->alpha);
    }
}

/*
================
DBG_MenuSetMenu

Shows the num lines of item at x, y, and fits the frame and the box behind the text to the longest one
================
*/
void DBG_MenuSetMenu(DbgMenu *menu, RwChar **item, RwInt32 num, RwInt32 sel, RwInt32 x, RwInt32 y)
{
    RwInt32 i;
    RwUInt32 len;
    RwUInt32 max;
    RwReal sx;
    RwReal sy;
    RwReal ex;
    RwReal ey;

    menu->item = item;
    menu->num = num;
    menu->sel = sel;
    menu->x = x;
    menu->y = y;

    for (i = 0, max = 0; i < num; i++) {
        len = rwstrlen(menu->item[i]);
        if (len > max) {
            max = len;
        }
    }

    sx = x - 3;
    ex = x + max * menu->width + 3;

    if (sx < 0.0f) {
        sx = 0.0f;
    }
    if (ex >= menu->video.width) {
        ex = menu->video.width - 1;
    }

    RwIm2DVertexSetScreenX(&menu->cursor[0], sx);
    RwIm2DVertexSetScreenX(&menu->cursor[4], sx);
    RwIm2DVertexSetScreenX(&menu->cursor[1], sx);
    RwIm2DVertexSetScreenX(&menu->cursor[2], ex);
    RwIm2DVertexSetScreenX(&menu->cursor[3], ex);

    sx = x - 7;
    sy = y - 3;
    ex = x + max * menu->width + 7;
    ey = y + menu->num * (menu->height - 2) + 3;

    if (sx < 0.0f) {
        sx = 0.0f;
    }
    if (sy < 0.0f) {
        sy = 0.0f;
    }
    if (ex >= menu->video.width) {
        ex = menu->video.width - 1;
    }
    if (ey >= menu->video.height) {
        ey = menu->video.height - 1;
    }

    RwIm2DVertexSetScreenX(&menu->box[0], sx);
    RwIm2DVertexSetScreenY(&menu->box[0], sy);
    RwIm2DVertexSetScreenX(&menu->box[1], sx);
    RwIm2DVertexSetScreenY(&menu->box[1], ey);
    RwIm2DVertexSetScreenX(&menu->box[2], ex);
    RwIm2DVertexSetScreenY(&menu->box[2], sy);
    RwIm2DVertexSetScreenX(&menu->box[3], ex);
    RwIm2DVertexSetScreenY(&menu->box[3], ey);
}

/*
================
DBG_MenuRender
================
*/
void DBG_MenuRender(DbgMenu *menu)
{
    RwInt32 i;
    RwInt32 x;
    RwInt32 y;
    RwReal sy;
    RwReal ey;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);

    if (menu->underlay) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, menu->box, 4);
    }

    sy = menu->y + menu->sel * (menu->height - 2) - 1;
    ey = sy + (menu->height - 2) + 1;
    if (sy > 0.0f && ey < menu->video.height) {
        RwIm2DVertexSetScreenY(&menu->cursor[0], sy);
        RwIm2DVertexSetScreenY(&menu->cursor[4], sy);
        RwIm2DVertexSetScreenY(&menu->cursor[1], ey);
        RwIm2DVertexSetScreenY(&menu->cursor[2], ey);
        RwIm2DVertexSetScreenY(&menu->cursor[3], sy);
        RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, menu->cursor, 5);
    }

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);

    x = menu->x;
    y = menu->y;
    for (i = 0; i < menu->num; i++) {
        DBG_FontPrint(menu->font, x, y, menu->item[i]);

        y += menu->height - 2;
    }
}

/*
================
DBG_MenuHandler

Moves the selection with up and down. Returns the selected line when circle is pressed, -2 for cross, else -1. The buttons
held down, press, aren't used
================
*/
int DBG_MenuHandler(DbgMenu *menu, RwUInt32 press, RwUInt32 push)
{
    if (push & 0x40) {
        return -2;
    }
    if (push & 0x20) {
        return menu->sel;
    }

    if (push & 0x1000) {
        menu->sel--;
    }
    if (push & 0x4000) {
        menu->sel++;
    }

    if (menu->sel < 0) {
        menu->sel = menu->num - 1;
    } else if (menu->sel >= menu->num) {
        menu->sel = 0;
    }

    return -1;
}
