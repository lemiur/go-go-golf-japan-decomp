// mvopen.c -- what the opening begins with: the publisher's logo, that of RenderWare, the opening movie and the title

#include "opening.h"

static ObjIni MovData[] = { { "same/white", 0.5f, 0.5f, 2.0f, 2.0f, 0, -1 } };
static ObjIni ObjData[] = {
    { "same/tk01_str", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "same/t01_all", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "same/t02_sta", 0.5f, 0.25f, 1.0f, 1.0f, 0, -1 },
    { "same/t03_sta", 0.51f, 0.24f, 1.0f, 1.0f, 0, -1 }
};

/*
================
opgOpenMovie

The start button skips the rest up to the menus. Who waits at the title gets the demo: a round of the characters 0 and 2 in the third
tournament of July, played by the computer (guess: Ope_Method 4). count counts pictures, 30 to the second
================
*/
void opgOpenMovie(void)
{
    ObjSet *ost;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwInt32 ii;
    static RwInt32 count;
    static RwInt32 pskip;

    switch (opModeSw2) {
    case 0:
        pskip = 0;

        opModeSw2 = 10;
        break;
    case 10:    // the publisher's logo, a movie
        ObjNo[0] = TextureSetAll(MovData, 1);
        RwTextureDestroy(obj[ObjNo[0]].tx);

        mvpat = 0;
        mflag = 1;
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- マジカルロゴ                                 ---\n");
        printf("----------------------------------------------------\n");
        opModeSw2++;
        count = 0;
        break;
    case 11:
        Fade_Inn(ObjNo[0], 60, 30);
        if (obj[ObjNo[0]].flags) {
            opModeSw2++;
            count = 0;
        }
        break;
    case 12:
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            count = 420;
            pskip = 1;
        }
        if (++count >= 420) {
            TexCntReset(ObjNo[0]);
            opModeSw2++;
        }
        break;
    case 13:
        Fade_Out(ObjNo[0], 30, 30);
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            pskip = 1;
        }
        if (obj[ObjNo[0]].flags) {
            mflag = 4;
            FinishTexture();
            opModeSw2 = pskip ? 90 : 20;
        }
        break;
    case 20:    // the logo of RenderWare, a movie as well
        ObjNo[0] = TextureSetAll(MovData, 1);
        RwTextureDestroy(obj[ObjNo[0]].tx);

        mvpat = 1;
        mflag = 1;
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- レンダウェアームービー                       ---\n");
        printf("----------------------------------------------------\n");
        opModeSw2++;
        count = 0;
        break;
    case 21:
        Fade_Inn(ObjNo[0], 60, 30);
        if (obj[ObjNo[0]].flags) {
            opModeSw2++;
            count = 0;
        }
        break;
    case 22:
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            count = 300;
            pskip = 1;
        }
        if (++count >= 300) {
            TexCntReset(ObjNo[0]);
            opModeSw2++;
        }
        break;
    case 23:
        Fade_Out(ObjNo[0], 30, 30);
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            pskip = 1;
        }
        if (obj[ObjNo[0]].flags) {
            mflag = 4;
            FinishTexture();
            opModeSw2 = pskip ? 90 : 30;
        }
        break;
    case 30:    // the opening movie
        ObjNo[0] = TextureSetAll(MovData, 1);
        RwTextureDestroy(obj[ObjNo[0]].tx);

        mvpat = 2;
        mflag = 1;
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- オープニングムービー                         ---\n");
        printf("----------------------------------------------------\n");
        opModeSw2++;
        count = 0;
        break;
    case 31:
        Fade_Inn(ObjNo[0], 60, 30);
        if (obj[ObjNo[0]].flags) {
            opModeSw2++;
            count = 0;
        }
        break;
    case 32:
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            count = 3120;
            pskip = 1;
        }
        if (++count >= 3120) {
            TexCntReset(ObjNo[0]);
            opModeSw2++;
        }
        break;
    case 33:
        Fade_Out(ObjNo[0], 30, 30);
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            pskip = 1;
        }
        if (obj[ObjNo[0]].flags) {
            mflag = 4;
            FinishTexture();
            opModeSw2 = pskip ? 90 : 50;
        }
        break;
    case 50:    // the title
        GSND_InitData(1);

        ObjNo[1] = TextureSetAll(&ObjData[1], 1);
        ObjNo[2] = TextureSetAll(&ObjData[3], 1);
        ObjNo[3] = TextureSetAll(&ObjData[2], 1);
        printf("\n");
        printf("----------------------------------------------------\n");
        printf("--- タイトル                                     ---\n");
        printf("----------------------------------------------------\n");
        opModeSw2++;
        break;
    case 51:
        Fade_Inn(ObjNo[1], 1, 30);
        if (obj[ObjNo[1]].flags) {
            opModeSw2++;
            count = 0;
        }
        break;
    case 52:
        obj[ObjNo[2]].viewf = obj[ObjNo[3]].viewf = (++count & 0x1F) < 8 ? -1 : 2;
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            TexCntReset(ObjNo[1]);
            opModeSw2++;
            pskip = 1;
            break;
        }
        if (count >= 900) {
            TexCntReset(ObjNo[1]);
            opModeSw2++;
            break;
        }
        // the original has nine lines here that left no code
        break;
    case 53:
        Fade_Out(ObjNo[1], 1, 30);
        Fade_Out(ObjNo[2], 1, 30);
        Fade_Out(ObjNo[3], 1, 30);
        if (opPadTrg & 0x800) {
            GSND_PlaySe(1);
            pskip = 1;
        }
        obj[ObjNo[2]].viewf = obj[ObjNo[3]].viewf = (++count & 0xF) < 8 ? -1 : 2;
        if (obj[ObjNo[1]].flags) {
            FinishTexture();
            opModeSw2 = pskip ? 90 : 92;
        }
        break;
    case 90:    // to the menus
        opModeSwInit();
        opModeSw1 = 10;
        break;
    case 92:    // the demo
        opModeSwInit();

        NpcDataInit();
        PlayerDataInit();
        douhanbufpt = douhanbuf;

        for (ii = 0; ii < 7; ii++) {
            common.Player[ii].PlayerST = 2;
            common.Player[ii].Ope_Method = 5;
        }
        common.Player[0].PlayerST = 0;
        common.Player[2].PlayerST = 1;
        common.Player[0].Ope_Method = 4;
        common.Player[2].Ope_Method = 4;

        dsinit();
        common.nYear = 2000;
        common.nMonth = 7;
        common.Player[0].NowPlay = 3;
        common.Player[0].Rank = 2;

        common.gameMode = 4;
        common.PlayerCourse = opTourData[6][2].course;
        strcpy(common.strName, opTourData[6][2].strName);
        common.money = opTourData[6][2].money;

        opSetExecModule(2);
        break;
    default:
        break;
    }

    RenderFrame();
    rand();    // so what chance decides later depends on the time spent here
}
