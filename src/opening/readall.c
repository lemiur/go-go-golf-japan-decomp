// readall.c -- the screen that reads all pictures of the opening into memory, while "now loading" is shown

#include "opening.h"

static ObjIni ObjData[] = {
    { "same/white", 0.5f, 0.5f, 2.0f, 2.0f, 0, -1 },
    { "same/nowlod", 0.75f, 0.125f, 1.0f, 1.0f, 0, -1 }
};

/*
================
opgMasterRead

Leads to the mode menu, with entry 0 locked and a movie running in it
================
*/
void opgMasterRead(void)
{
    RwInt32 cnt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static RwInt32 max;    // unused as well

    switch (opModeSw2) {
    case 0:
        ObjNo[0] = TextureSetAll(ObjData, 1);
        ObjNo[1] = TextureSetAll(&ObjData[1], 1);
        opModeSw2++;
        break;
    case 1:
        MoveRinn(ObjNo[1], 1, 15);
        Fade_Inn(ObjNo[1], 1, 15);
        if (obj[ObjNo[1]].flags) {
            opModeSw2++;
        }
        break;
    case 2:
        Mas_ReadTexture();
        opModeSw2++;
        break;
    case 3:
        RwTextureDestroy(obj[ObjNo[0]].tx);
        TextureLock = 1;
        mvpat = 3;
        mflag = 1;
        TexCntReset(ObjNo[1]);
        opModeSw2++;
        break;
    case 4:
        MoveRout(ObjNo[1], 1, 15);
        Fade_Out(ObjNo[1], 1, 15);
        Fade_Inn(ObjNo[0], 30, 30);
        if (obj[ObjNo[0]].flags) {
            TexBufReset(ObjNo[1]);
            TextureInit(ObjNo[1]);
            opModeSwInit();
            opModeSw1 = 0;
        }
        break;
    default:
        break;
    }

    RenderFrame();
}
