// readall.c -- the screen that reads all pictures of the opening into memory, while "now loading" is shown

#include "opening.h"

enum { SP_BACK, SP_LOAD };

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
        ObjNo[SP_BACK] = TextureSetAll(ObjData, 1);
        ObjNo[SP_LOAD] = TextureSetAll(&ObjData[1], 1);
        opModeSw2++;
        break;
    case 1:
        MoveRinn(ObjNo[SP_LOAD], 1, 15);
        Fade_Inn(ObjNo[SP_LOAD], 1, 15);
        if (obj[ObjNo[SP_LOAD]].flags) {
            opModeSw2++;
        }
        break;
    case 2:
        Mas_ReadTexture();
        opModeSw2++;
        break;
    case 3:
        RwTextureDestroy(obj[ObjNo[SP_BACK]].tx);
        TextureLock = 1;
        mvpat = 3;
        mflag = 1;
        TexCntReset(ObjNo[SP_LOAD]);
        opModeSw2++;
        break;
    case 4:
        MoveRout(ObjNo[SP_LOAD], 1, 15);
        Fade_Out(ObjNo[SP_LOAD], 1, 15);
        Fade_Inn(ObjNo[SP_BACK], 30, 30);
        if (obj[ObjNo[SP_BACK]].flags) {
            TexBufReset(ObjNo[SP_LOAD]);
            TextureInit(ObjNo[SP_LOAD]);
            opModeSwInit();
            opModeSw1 = OPMODESW_GM;
        }
        break;
    default:
        break;
    }

    RenderFrame();
}
