// mcsl.c -- saving and loading: the steps, and what they show
//
// lw->focus is the step, FOCUS_... seqname has the same names as text.
// Each step has a picture with its message. The work with the card itself is in mcmain.c: MemCardSystemSeq does what belongs to a
// step and returns how it went. What is saved is all of common.
//
// opModeSw2 is the state of the three screens at the end of the file, opModeSw3 that of Program000 and ProgramMsg. opModeSw4 is the
// slot whose sign is shown, or -1, opModeSw5 the number of panels. opModeSw6 is 1 after saving, opModeSw7 the message that is up,
// opModeSw8 Program000's sw

#include "opening.h"

// the names of the steps
static unsigned char seqname[][256] = {
    "FOCUS_INIT メモリーカード処理初期化",
    "FOCUS_SELECT_SLOT スロット選択：左右で選択 ○で決定",
    "FOCUS_SELECT_FILE ファイル選択：上下で選択 ○で決定",
    "FOCUS_CHECK_INCARD カードさしこみチェック中",
    "FOCUS_CHECK_SLOT スロットチェック中です",
    "FOCUS_CHECK_DIR ディレクトリ情報取得中",
    "FOCUS_CHECK_ICON アイコン定義データ取得中",
    "FOCUS_CHECK_FILE ファイルチェック中",
    "FOCUS_CHECK_FILE_EXIST ファイル存在チェック中",
    "FOCUS_CHECK_END_SAVE セーブ終了時のチェック中",
    "FOCUS_CONFIRM_EXIT_SAVE セーブ時の終了選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_EXIT_LOAD ロード時の終了選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_FORMAT 初期化選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_NEWDATA 新規データ作成選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_NEWFILE 新規データ作成選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_OVERWRITE オーバライト選択：左右で選択 ○で決定",
    "FOCUS_CONFIRM_LOAD ロード選択：左右で選択 ○で決定",
    "FOCUS_ERR_NOCARD カードが抜かれたor検出できなかった",
    "FOCUS_ERR_NOFORMAT フォーマットされていません",
    "FOCUS_ERR_NOSPACE 空き容量がありません",
    "FOCUS_ERR_NOSPACE_FILE ファイルの空き容量がありません",
    "FOCUS_ERR_NOFILE ファイルがありません",
    "FOCUS_ERR_BADCARD PS2形式ではないメモリーカードです",
    "FOCUS_ERR_FORMAT 初期化に失敗しました",
    "FOCUS_ERR_SYNC 同期に失敗しました",
    "FOCUS_ERR_MAKENEWDATA 新規データ作成に失敗しました",
    "FOCUS_ERR_SAVE セーブに失敗しました",
    "FOCUS_ERR_LOAD ロードに失敗しました",
    "FOCUS_ERR_CANNOT_LOAD 破損データをロードしようとしました",
    "FOCUS_IN_FORMAT 初期化中です",
    "FOCUS_IN_SAVE セーブ中です",
    "FOCUS_IN_LOAD ロード中です",
    "FOCUS_IN_MAKENEWDATA 新規データ作成中です",
    "FOCUS_END_FORMAT 初期化終了しました",
    "FOCUS_END_MAKENEWDATA 新規データ作成が終了しました",
    "FOCUS_END_SAVE セーブが終了しました",
    "FOCUS_END_LOAD ロードが終了しました",
    "FOCUS_FINISH メモリーカード処理を終了します",
    "FOCUS_CHECK_NOCARD_BOOT カード抜き起動チェック",
    "FOCUS_ERR_NOCARD_BOOT カードがありません",
    "FOCUS_CONFIRM_NOCARD_BOOT カード無しで起動するか：左右で選択 ○で決定",
    "FOCUS_CHECK_NOSPACE_BOOT カード容量不足起動チェック",
    "FOCUS_ERR_NOSPACE_BOOT 空き容量がありません",
    "FOCUS_CONFIRM_NOSPACE_BOOT 容量なしで起動するか：左右で選択 ○で決定",
    "FOCUS_CHECK_CARDCHANGE カード交換チェック中"
};
// the messages of the steps
static RwChar *MsgChar[] = {
    "mem/ms1/msg00", "mem/ms1/msg01", "mem/ms1/msg02", "mem/ms1/msg03", "mem/ms1/msg04", "mem/ms1/msg05",
    "mem/ms1/msg06", "mem/ms1/msg07", "mem/ms1/msg08", "mem/ms1/msg09", "mem/ms1/msg10", "mem/ms1/msg11",
    "mem/ms1/msg12", "mem/ms1/msg13", "mem/ms1/msg14", "mem/ms1/msg15", "mem/ms1/msg16", "mem/ms1/msg17",
    "mem/ms1/msg18", "mem/ms1/msg19", "mem/ms1/msg20", "mem/ms1/msg21", "mem/ms2/msg22", "mem/ms2/msg23",
    "mem/ms2/msg24", "mem/ms2/msg25", "mem/ms2/msg26", "mem/ms2/msg27", "mem/ms2/msg28", "mem/ms2/msg29",
    "mem/ms2/msg30", "mem/ms2/msg31", "mem/ms2/msg32", "mem/ms2/msg33", "mem/ms2/msg34", "mem/ms2/msg35",
    "mem/ms2/msg36", "mem/ms2/msg37", "mem/ms2/msg38", "mem/ms2/msg39", "mem/ms2/msg40", "mem/ms2/msg41",
    "mem/ms2/msg42", "mem/ms2/msg43", "mem/ms2/msg44"
};
static struct {
    char rno[4];    // [0] 0 before the first step, then 1. [1] 1 when something was saved
    char cnt[4];    // [0] counts the frames of a step
    int mode;    // 0 save, 1 load, 4 the check at the start
    int slot;    // -1 while none is chosen
    int file;    // the chosen save file
    int sel;    // where the cursor is
    int focus;    // the step
    int focusold;    // the step whose message is up
    int entry;    // panels in the list of files
    int reply_dat;    // what MemCardMain returns at the end
    int retry;
} localwork, *lw = &localwork;
enum { SP_BACK, SP_TITL, SP_SSSS, SP_PSMS, SP_PS00, SP_NAME, SP_NM00, SP_SELC, SP_SUAA, SP_MESS };

static ObjIni ObjData[] = {
    { "same/back", 0.5f, 0.5f, 1.0f, 1.0f, 0, -1 },
    { "mem/load", 0.5f, 0.9f, 1.0f, 1.0f, 0, -1 },
    { "mem/save", 0.5f, 0.9f, 1.0f, 1.0f, 0, -1 },
    { "mem/slot1_0", 0.75f, 0.9f, 1.0f, 1.0f, 0, -1 },
    { "mem/slot2_0", 0.75f, 0.9f, 1.0f, 1.0f, 0, -1 }
};
static RwChar *Pfile[] = { "mem/parts", "mem/newdata", "mem/broken" };
static RwChar *Nfile[] = {
    "char/n01_ara", "char/n02_sin", "char/n03_rei", "char/n04_rik", "char/n05_kan", "char/n06_lil", "char/n07_war"
};
// nothing uses this
static ObjIni SltData[] = {
    { "mem/slot1_0", 0.35f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "mem/slot2_0", 0.65f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "mem/slot1_1", 0.35f, 0.4f, 1.0f, 1.0f, 0, -1 },
    { "mem/slot2_1", 0.65f, 0.4f, 1.0f, 1.0f, 0, -1 }
};
static DateStruct GlobalDate[4];    // what the panels say, from SetPanelField

/*
================
Program000

Loads the pictures. sw is 0 for the check at the start, 1 for loading and 2 for saving. These two have a title, and it returns
nonzero when that is up
================
*/
RwInt32 Program000(RwInt32 sw)
{
    RwInt32 ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwInt32 ret = 0;

    switch (opModeSw3) {
    case 0:
        opModeSw8 = sw;
        if (sw) {
            ObjNo[SP_BACK] = TextureSetAll(ObjData, 1);
            ObjNo[SP_TITL] = TextureSetAll(&ObjData[sw], 1);
        }
        ObjNo[SP_PSMS] = CharaReadNext(Pfile, 3);
        ObjNo[SP_PS00] = CopyTexture(ObjNo[SP_PSMS], 4, 0);
        ObjNo[SP_NAME] = CharaReadNext(Nfile, 7);
        ObjNo[SP_NM00] = CopyTexture(ObjNo[SP_NAME], 4, 0);
        ObjNo[SP_SUAA] = ReadTexture("mem/suji0");
        ObjNo[SP_MESS] = -1;
        TextureLock = 110;
        ObjNo[SP_SELC] = ReadTexture("mem/cursor");
        obj[ObjNo[SP_SELC]].scrPy = 0.393f;
        obj[ObjNo[SP_SELC]].color.alpha = 128;
        ObjNo[SP_SSSS] = TextureSetAll(&ObjData[3], 2);
        TextureLock = 0;
        opModeSw3++;
        break;
    case 1:
        if (sw) {
            Fade_Inn(ObjNo[SP_BACK], 1, 30);
            MoveUinn(ObjNo[SP_TITL], 30, 15);
            Zoom_Out(ObjNo[SP_TITL], 30, 15, 2.0f, 1.0f);
            if ((ret = obj[ObjNo[SP_TITL]].flags) != 0) {
                opModeSw3 = 0;
            }
        } else {
            ret = 1;
            opModeSw3 = 0;
        }
        break;
    }
    return ret;
}

/*
================
ProgramMsg

Changes the message to that of step no. Returns 1 when it has been up for a while
================
*/
RwInt32 ProgramMsg(RwInt32 no)
{
    RwInt32 ret = 0;

    switch (opModeSw3) {
    case 0:
        if (opModeSw8 == 0) {
            // these steps have no message then
            if (no == FOCUS_INIT || no == FOCUS_CHECK_NOCARD_BOOT || no == FOCUS_CHECK_NOSPACE_BOOT || no == FOCUS_FINISH) {
                ret++;
                break;
            }
        }

        if (no == FOCUS_INIT || (no >= FOCUS_CHECK_DIR && no <= FOCUS_CHECK_ICON)) {
            no = FOCUS_CHECK_END_SAVE;
        }
        if (no == opModeSw7) {
            ret++;
            break;
        }
        opModeSw7 = no;
        opModeSw3 = ObjNo[SP_MESS] != -1 ? 1 : 2;
        break;
    case 1:
        Fade_Out(ObjNo[SP_MESS], 1, 6);
        if (obj[ObjNo[SP_MESS]].flags) {
            TexBufReset(ObjNo[SP_MESS]);
            TextureInit(ObjNo[SP_MESS]);
            opModeSw3++;
        }
        break;
    case 2:
        TextureLock = 109;
        ObjNo[SP_MESS] = ReadTexture(MsgChar[opModeSw7]);
        TextureLock = 0;
        if (obj[ObjNo[SP_MESS]].dot_h >= 51) {
            PsetTexture(ObjNo[SP_MESS], 0.5f, 0.5f);
        } else {
            PsetTexture(ObjNo[SP_MESS], 0.5f, 0.08f);
        }
        opModeSw3++;
        break;
    case 3:
        Fade_Inn(ObjNo[SP_MESS], 1, 6);
        if (obj[ObjNo[SP_MESS]].flags) {
            TexCntReset(ObjNo[SP_MESS]);
            opModeSw3++;
        }
        break;
    case 4:
        if (++obj[ObjNo[SP_MESS]].cont0 > 12.0f) {
            opModeSw3 = 0;
            ret++;
        }
        break;
    }
    return ret;
}

/*
================
MessSSS

Shows the sign of slot opModeSw4. Nothing calls it: MemCardMain has the same code
================
*/
void MessSSS(void)
{
    switch (opModeSw4) {
    case 0:
        obj[ObjNo[SP_SSSS]].viewf = 2;
        obj[ObjNo[SP_SSSS] + 1].viewf = -1;
        break;
    case 1:
        obj[ObjNo[SP_SSSS]].viewf = -1;
        obj[ObjNo[SP_SSSS] + 1].viewf = 2;
        break;
    default:
        obj[ObjNo[SP_SSSS]].viewf = -1;
        obj[ObjNo[SP_SSSS] + 1].viewf = -1;
        break;
    }
}

/*
================
WakuSelect

Lets panel se of nn blink. no is the place of the panels in ObjNo
================
*/
void WakuSelect(RwInt32 no, RwInt32 se, RwInt32 nn)
{
    RwInt32 ii;
    RwInt32 jj;
    RwInt32 kk;
    ObjSet *ost;
    SuujiStruct *Sp;

    for (ii = 0; ii < nn; ii++) {
        ost = &obj[ObjNo[no] + ii];
        ost->cont0++;
        if (se == ii && ((int) ost->cont0 & 0x1F) < 21) {
            ost->color.red = 192;
        } else {
            ost->color.red = 255;
        }
        if (GlobalDate[ii].stat == 0) {
            for (jj = 0; jj < 7; jj++) {
                Sp = &Suuji[ii * 7 + jj];
                for (kk = Sp->Top; kk < Sp->Nnn; kk++) {
                    if (se == ii && ((int) ost->cont0 & 0x1F) < 21) {
                        obj[kk].color.red = 192;
                    } else {
                        obj[kk].color.red = 255;
                    }
                }
            }
        }
    }
}

/*
================
SelectPanel

Marks the chosen panel
================
*/
void SelectPanel(void)
{
    RwInt32 jj;
    RwInt32 kk;
    SuujiStruct *Sp;

    obj[ObjNo[SP_PS00] + lw->sel].color.red = 128;
    if (GlobalDate[lw->sel].stat == 0) {
        for (jj = 0; jj < 7; jj++) {
            Sp = &Suuji[lw->sel * 7 + jj];
            for (kk = Sp->Top; kk < Sp->Nnn; kk++) {
                obj[kk].color.red = 128;
            }
        }
    }
}

/*
================
Cursor_Sound

UseKey has the buttons that do something in this step
================
*/
void Cursor_Sound(RwInt32 UseKey)
{
    if (opPadTrg & UseKey & 0x20) {
        GSND_PlaySe(SHUHEN_CHASEL_APEAR);
    }
    if (opPadTrg & UseKey & 0x40) {
        GSND_PlaySe(SHUHEN_RANK_RANK);
    }
    if (opPadTrg & UseKey & 0xA000) {
        GSND_PlaySe(SHUHEN_RANK_PLAYER);
    }
    if (opPadTrg & UseKey & 0x5000) {
        GSND_PlaySe(SHUHEN_RANK_PLAYER);
    }
}

/*
================
Cursor_Select

Shows the cursor at the left or right answer (se 0 or 1), blinking
================
*/
void Cursor_Select(RwInt32 se)
{
    ObjSet *ost = &obj[ObjNo[SP_SELC]];

    if (lw->focusold > FOCUS_INIT) {
        ost->scrPx = se * 0.3f + 0.35f;
        if (((int) ++ost->cont0 & 0x1F) < 21) {
            ost->viewf = 2;
        } else {
            ost->viewf = -1;
        }
    }
}

/*
================
Cursor_Delete
================
*/
void Cursor_Delete(void)
{
    RwInt32 ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    obj[ObjNo[SP_SELC]].viewf = -1;
}

/*
================
KillDateFiles

Takes the list of files away
================
*/
void KillDateFiles(void)
{
    RwInt32 ii;
    RwInt32 jj;
    RwInt32 kk;
    SuujiStruct *Sp;

    for (ii = 0; ii < opModeSw5; ii++) {
        for (jj = 0; jj < 7; jj++) {
            SuujiStructCls(ii * 7 + jj, 1);
        }
    }
    for (ii = 0; ii < 4; ii++) {
        obj[ObjNo[SP_PS00] + ii].color.red = 255;
        obj[ObjNo[SP_PS00] + ii].viewf = -1;
        obj[ObjNo[SP_NM00] + ii].viewf = -1;
        if (GlobalDate[ii].stat == 0) {
            for (jj = 0; jj < 7; jj++) {
                Sp = &Suuji[ii * 7 + jj];
                for (kk = Sp->Top; kk < Sp->Nnn; kk++) {
                    obj[kk].color.red = 255;
                }
            }
        }
    }
    opModeSw5 = 0;
}

/*
================
MessAllDelete
================
*/
void MessAllDelete(void)
{
    Cursor_Delete();
    KillDateFiles();
    opModeSw4 = -1;
}

/*
================
MakeDataFiles

Shows the list of files: for each its character, the month and year of the tour, and when it was saved
================
*/
void MakeDataFiles(void)
{
    RwInt32 ii;
    RwInt32 jj;
    RwReal y0;
    RwReal y1;
    RwReal y2;
    DateStruct *gd;
    SuujiStruct *Sp;

    KillDateFiles();
    for (ii = 0; ii < lw->entry; ii++) {
        gd = &GlobalDate[ii];
        y0 = 0.72f - ii * 0.16f;
        y1 = 0.741f - ii * 0.16f;
        y2 = 0.69f - ii * 0.16f;

        switch (gd->stat) {
        case 0:
            MoveTexture(ObjNo[SP_PS00] + ii, ObjNo[SP_PSMS]);
            PsetTexture(ObjNo[SP_PS00] + ii, 0.5f, y0);
            obj[ObjNo[SP_PS00] + ii].viewf = 2;

            MoveTexture(ObjNo[SP_NM00] + ii, ObjNo[SP_NAME] + gd->player);
            PsetTexture(ObjNo[SP_NM00] + ii, 0.275f, y0);
            obj[ObjNo[SP_NM00] + ii].viewf = 2;

            Sp = &Suuji[ii * 7];
            Sp->Suu = gd->year - 2000.0f;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 3;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7], 0.517f, y1);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 1];
            Sp->Suu = gd->month;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 1], 0.579f, y1);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 2];
            Sp->Suu = gd->YY - 2000.0f;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 3;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 2], 0.62f, y2);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 3];
            Sp->Suu = gd->MM;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 3], 0.666f, y2);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 4];
            Sp->Suu = gd->DD;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 4], 0.714f, y2);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 5];
            Sp->Suu = gd->HH;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 5], 0.765f, y2);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            Sp = &Suuji[ii * 7 + 6];
            Sp->Suu = gd->FF;
            Sp->Mas = ObjNo[SP_SUAA];
            Sp->Pir = 0;
            Sp->Tan = -1;
            Sp->Ket = 2;
            Sp->Ika = 0;
            SuujiStructSet(&Suuji[ii * 7 + 6], 0.809f, y2);
            for (jj = Sp->Top; jj < Sp->Nnn; jj++) {
                obj[jj].viewf = 2;
            }
            opModeSw5 = ii + 1;
            break;
        case 1:
            MoveTexture(ObjNo[SP_PS00] + ii, ObjNo[SP_PSMS] + 1);
            PsetTexture(ObjNo[SP_PS00] + ii, 0.5f, 0.7f - ii * 0.15f);
            obj[ObjNo[SP_PS00] + ii].viewf = 2;
            break;
        case 2:
            MoveTexture(ObjNo[SP_PS00] + ii, ObjNo[SP_PSMS] + 2);
            PsetTexture(ObjNo[SP_PS00] + ii, 0.5f, 0.7f - ii * 0.15f);
            obj[ObjNo[SP_PS00] + ii].viewf = 2;
            break;
        }
    }
}

/*
================
SetSaveLoadMode
================
*/
void SetSaveLoadMode(int mode)
{
    lw->mode = mode;
}

/*
================
GetSaveLoadMode
================
*/
int GetSaveLoadMode(void)
{
    return lw->mode;
}

/*
================
MemCardSetEntry

Tells how many panels there are
================
*/
void MemCardSetEntry(int n)
{
    lw->entry = n;
    if (lw->entry >= 5) {
        lw->entry = 4;
    }
    printf("ファイル総数：%d\n", n);
    printf("有効選択肢数：%d\n", lw->entry);
}

/*
================
SetPanelField

Fills in panel n. c is what the save file holds and dir its entry in the folder. type is 0 for a file, 1 for the panel of a new
file, 2 for a broken one
================
*/
void SetPanelField(int n, void *c, sceMcTblGetDir *dir, int type)
{
    RwInt32 ii;
    CommonData *common = c;
    DateStruct *gd = &GlobalDate[n];

    if (n >= 4) {
        return;
    }
    GlobalDate[n].stat = type;

    if (type == 0) {
        gd->YY = dir->_Modify.Year;
        gd->MM = dir->_Modify.Month;
        gd->DD = dir->_Modify.Day;
        gd->HH = dir->_Modify.Hour;
        gd->FF = dir->_Modify.Min;
        gd->SS = dir->_Modify.Sec;

        for (ii = 0; ii < 7; ii++) {
            if (common->Player[ii].PlayerST == 0) {
                break;
            }
        }
        gd->player = ii;
        gd->year = common->nYear;
        gd->month = common->nMonth;
    }
}

/*
================
MemCardGetSelect
================
*/
int MemCardGetSelect(void)
{
    return lw->sel;
}

/*
================
MemCardGetSelectFile
================
*/
int MemCardGetSelectFile(void)
{
    return lw->file;
}

/*
================
MemCardCheckInSlot

Goes to the message for a missing card when there is none
================
*/
void MemCardCheckInSlot(void)
{
    switch (MemCardSystemSeq(FOCUS_CHECK_INCARD)) {
    case 3:
        lw->focus = FOCUS_ERR_NOCARD;
        MessAllDelete();
        break;
    }
}

/*
================
_MCprintSeq

A new step begins: prints its name and puts the cursor where it starts
================
*/
static void _MCprintSeq(int n)
{
    printf("PROGRAM %02d %s\n", n, seqname[n]);

    switch (n) {
    case FOCUS_SELECT_FILE:
        // nothing under these tests in the release
        break;
    case FOCUS_SELECT_SLOT:
        break;
    }

    switch (n) {
    case FOCUS_SELECT_SLOT:
    case FOCUS_SELECT_FILE:
    case FOCUS_CONFIRM_EXIT_SAVE:
    case FOCUS_CONFIRM_EXIT_LOAD:
    case FOCUS_CONFIRM_LOAD:
    case FOCUS_CONFIRM_NOCARD_BOOT:
    case FOCUS_CONFIRM_NOSPACE_BOOT:
        lw->sel = 0;
        break;
    case FOCUS_CONFIRM_FORMAT:
    case FOCUS_CONFIRM_NEWDATA:
    case FOCUS_CONFIRM_NEWFILE:
    case FOCUS_CONFIRM_OVERWRITE:
        lw->sel = 1;
        break;
    }
}

enum { INIT, MOVE, END };

/*
================
MemCardMain

Runs the steps, one call per frame. mode is 0 to save, 1 to load, 4 for the check at the start. Returns 0 until it is over, then 1.
Or -1, if the check finds a card that can be used, or if the player leaves without having saved or loaded
================
*/
int MemCardMain(int mode)
{
    int ret;
    int reply;

    switch (opModeSw4) {    // as in MessSSS
    case 0:
        obj[ObjNo[SP_SSSS]].viewf = 2;
        obj[ObjNo[SP_SSSS] + 1].viewf = -1;
        break;
    case 1:
        obj[ObjNo[SP_SSSS]].viewf = -1;
        obj[ObjNo[SP_SSSS] + 1].viewf = 2;
        break;
    default:
        obj[ObjNo[SP_SSSS]].viewf = -1;
        obj[ObjNo[SP_SSSS] + 1].viewf = -1;
        break;
    }

    reply = 0;
    switch (lw->rno[0]) {
    case INIT:
        lw->mode = mode;
        lw->focus = FOCUS_INIT;
        lw->focusold = FOCUS_NONE;
        lw->rno[0]++;
        // fall through
    case MOVE:
        if (lw->focus != lw->focusold) {
            if (ProgramMsg(lw->focus)) {
                lw->focusold = lw->focus;
                _MCprintSeq(lw->focus);
            }
            break;
        }

        switch (lw->focus) {
        case FOCUS_INIT:
            if (mode == 4) {
                lw->retry = 0;
                lw->focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            lw->rno[1] = 0;
            // fall through
        case FOCUS_SELECT_SLOT:
            opModeSw4 = -1;
            Cursor_Sound(0xA060);
            Cursor_Select(lw->sel);
            lw->slot = SL_NO_SLOT;
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                opModeSw4 = lw->sel;
                lw->slot = lw->sel;
                MemCardSetSlot(lw->slot);
                lw->focus = FOCUS_CHECK_SLOT;
                break;
            }
            if (opPadTrg & 0x40) {
                Cursor_Delete();
                if (mode == 0) {
                    lw->focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else {
                    lw->focus = FOCUS_CONFIRM_EXIT_LOAD;
                }
                break;
            }
            if (opPadTrg & 0xA000) {
                if (opPadTrg & 0x8000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    }
                }
                if (opPadTrg & 0x2000) {
                    if (lw->sel <= 0) {
                        lw->sel++;
                    }
                }
                printf("スロット %d\n", lw->sel);
                break;
            }
            break;
        case FOCUS_CHECK_SLOT:
            ret = MemCardSystemSeq(FOCUS_CHECK_SLOT);
            switch (ret) {
            case MSG_NO_CARD:
                lw->focus = FOCUS_ERR_NOCARD;
                break;
            case MSG_NO_FORMAT:
                lw->focus = FOCUS_ERR_NOFORMAT;
                break;
            case MSG_BAD_CARD:
                lw->focus = FOCUS_ERR_BADCARD;
                break;
            case MSG_OK:
                lw->focus = FOCUS_CHECK_DIR;
                break;
            default:
                lw->focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_DIR:
            ret = MemCardSystemSeq(FOCUS_CHECK_DIR);
            switch (ret) {
            case MSG_NO_DIR:
                if (lw->mode == 0) {
                    lw->focus = FOCUS_CONFIRM_NEWDATA;
                } else {
                    lw->focus = FOCUS_ERR_NOFILE;
                }
                break;
            case MSG_DIR_EXIST:
                lw->focus = FOCUS_CHECK_ICON;
                break;
            case MSG_NO_CARD:
                lw->focus = FOCUS_ERR_NOCARD;
                break;
            default:
                lw->focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_ICON:
            ret = MemCardSystemSeq(FOCUS_CHECK_ICON);
            switch (ret) {
            case MSG_NO_ICON:
                if (lw->mode == 0) {
                    lw->focus = FOCUS_CONFIRM_NEWDATA;
                } else {
                    lw->focus = FOCUS_ERR_NOFILE;
                }
                break;
            case MSG_ICON_EXIST:
                lw->focus = FOCUS_CHECK_FILE;
                break;
            case MSG_NO_CARD:
                lw->focus = FOCUS_ERR_NOCARD;
                break;
            default:
                lw->focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_FILE:
            ret = MemCardSystemSeq(FOCUS_CHECK_FILE);
            switch (ret) {
            case MSG_OK:
                lw->focus = FOCUS_SELECT_FILE;
                MemCardPrintFileList();
                MakeDataFiles();
                if (opModeSw6) {
                    lw->focus = FOCUS_END_SAVE;
                }
                break;
            case MSG_NO_CARD:
                lw->focus = FOCUS_ERR_NOCARD;
                break;
            case MSG_FILE_NOTEXIST:
                lw->focus = FOCUS_ERR_NOFILE;
                break;
            default:
                lw->focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_FILE_EXIST:
            ret = MemCardSystemSeq(FOCUS_CHECK_FILE_EXIST);
            switch (ret) {
            case MSG_FILE_EXIST:
                if (lw->mode == 0) {
                    lw->focus = FOCUS_CONFIRM_OVERWRITE;
                } else {
                    lw->focus = FOCUS_CONFIRM_LOAD;
                }
                break;
            case MSG_FILE_NOTEXIST:
                if (lw->mode == 0) {
                    lw->focus = FOCUS_CONFIRM_NEWFILE;
                } else {
                    lw->focus = FOCUS_ERR_CANNOT_LOAD;
                }
                break;
            case MSG_FILE_ENOUGHSPACE:
                lw->focus = FOCUS_ERR_NOSPACE;
                break;
            case MSG_NO_CARD:
                lw->focus = FOCUS_ERR_NOCARD;
                break;
            default:
                lw->focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_SELECT_FILE:
            Cursor_Sound(0x5060);
            WakuSelect(4, lw->sel, lw->entry);
            if (opPadTrg & 0x20) {
                SelectPanel();
                lw->file = lw->sel;
                lw->focus = FOCUS_CHECK_FILE_EXIST;
                break;
            }
            if (opPadTrg & 0x40) {
                KillDateFiles();
                lw->focus = FOCUS_SELECT_SLOT;
                break;
            }
            if (opPadTrg & 0x5000) {
                if (opPadTrg & 0x1000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    } else {
                        lw->sel = lw->entry - 1;
                    }
                }
                if (opPadTrg & 0x4000) {
                    if (lw->sel < lw->entry - 1) {
                        lw->sel++;
                    } else {
                        lw->sel = 0;
                    }
                }
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CONFIRM_OVERWRITE:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_IN_SAVE;
                    lw->cnt[0] = 0;
                } else {
                    lw->focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (opPadTrg & 0x8000) {
                if (lw->sel > 0) {
                    lw->sel--;
                }
                printf("はい\n");
                break;
            }
            if (opPadTrg & 0x2000) {
                if (lw->sel <= 0) {
                    lw->sel++;
                }
                printf("いいえ\n");
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CONFIRM_NEWFILE:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_IN_SAVE;
                    lw->cnt[0] = 0;
                } else {
                    lw->focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (opPadTrg & 0x8000) {
                if (lw->sel > 0) {
                    lw->sel--;
                }
                printf("はい\n");
                break;
            }
            if (opPadTrg & 0x2000) {
                if (lw->sel <= 0) {
                    lw->sel++;
                }
                printf("いいえ\n");
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CONFIRM_NEWDATA:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_IN_MAKENEWDATA;
                    lw->cnt[0] = 0;
                } else {
                    lw->focus = FOCUS_SELECT_SLOT;
                }
                break;
            }
            if (opPadTrg & 0x8000) {
                if (lw->sel > 0) {
                    lw->sel--;
                }
                printf("はい\n");
                break;
            }
            if (opPadTrg & 0x2000) {
                if (lw->sel <= 0) {
                    lw->sel++;
                }
                printf("いいえ\n");
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CONFIRM_LOAD:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_IN_LOAD;
                    lw->cnt[0] = 0;
                } else {
                    lw->focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (opPadTrg & 0xA000) {
                if (opPadTrg & 0x8000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    }
                }
                if (opPadTrg & 0x2000) {
                    if (lw->sel <= 0) {
                        lw->sel++;
                    }
                }
                printf("%s\n", lw->sel == 0 ? "はい" : "いいえ");
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CONFIRM_EXIT_SAVE:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_FINISH;
                    if (lw->rno[1] == 1) {
                        lw->reply_dat = 1;
                    } else {
                        lw->reply_dat = -1;
                    }
                } else {
                    opModeSw6 = 0;
                    lw->focus = FOCUS_SELECT_SLOT;
                }
                break;
            }
            if (opPadTrg & 0xA000) {
                if (opPadTrg & 0x8000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    }
                }
                if (opPadTrg & 0x2000) {
                    if (lw->sel <= 0) {
                        lw->sel++;
                    }
                }
                printf("%s\n", lw->sel == 0 ? "はい" : "いいえ");
                break;
            }
            break;
        case FOCUS_CONFIRM_EXIT_LOAD:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_FINISH;
                    if (lw->rno[1] == 1) {
                        lw->reply_dat = 1;
                    } else {
                        lw->reply_dat = -1;
                    }
                } else {
                    opModeSw6 = 0;
                    lw->focus = FOCUS_SELECT_SLOT;
                }
                break;
            }
            if (opPadTrg & 0xA000) {
                if (opPadTrg & 0x8000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    }
                }
                if (opPadTrg & 0x2000) {
                    if (lw->sel <= 0) {
                        lw->sel++;
                    }
                }
                printf("%s\n", lw->sel == 0 ? "はい" : "いいえ");
                break;
            }
            break;
        case FOCUS_CONFIRM_FORMAT:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_IN_FORMAT;
                    lw->cnt[0] = 0;
                } else {
                    lw->focus = FOCUS_SELECT_SLOT;
                }
                break;
            }
            if (opPadTrg & 0x8000) {
                if (lw->sel > 0) {
                    lw->sel--;
                }
                printf("はい\n");
                break;
            }
            if (opPadTrg & 0x2000) {
                if (lw->sel <= 0) {
                    lw->sel++;
                }
                printf("いいえ\n");
                break;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_NOCARD:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            break;
        case FOCUS_ERR_NOSPACE:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_NOSPACE_FILE:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_FILE;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_BADCARD:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_NOFORMAT:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                if (lw->mode == 0) {
                    lw->focus = FOCUS_CONFIRM_FORMAT;
                } else {
                    lw->focus = FOCUS_SELECT_SLOT;
                }
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_FORMAT:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_SYNC:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_CANNOT_LOAD:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_IN_MAKENEWDATA:
            if (lw->cnt[0]++ > 0) {    // from the second frame on, so that the message can be seen. The same below
                ret = MemCardSystemSeq(FOCUS_IN_MAKENEWDATA);
                switch (ret) {
                case MSG_OK:
                    lw->focus = FOCUS_END_MAKENEWDATA;
                    break;
                case MSG_FILE_ENOUGHSPACE:
                    lw->focus = FOCUS_ERR_NOSPACE;
                    break;
                case MSG_NG:
                    lw->focus = FOCUS_ERR_MAKENEWDATA;
                    break;
                case MSG_NO_CARD:
                    lw->focus = FOCUS_ERR_NOCARD;
                    break;
                default:
                    lw->focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_IN_FORMAT:
            if (lw->cnt[0]++ > 0) {
                ret = MemCardSystemSeq(FOCUS_IN_FORMAT);
                switch (ret) {
                case MSG_OK:
                    lw->focus = FOCUS_END_FORMAT;
                    break;
                case MSG_NG:
                    lw->focus = FOCUS_ERR_FORMAT;
                    break;
                case MSG_NO_CARD:
                    lw->focus = FOCUS_ERR_NOCARD;
                    break;
                default:
                    lw->focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_END_FORMAT:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_CHECK_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_END_MAKENEWDATA:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_CHECK_FILE;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_END_LOAD:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                MessAllDelete();
                lw->focus = FOCUS_FINISH;
                lw->reply_dat = 1;
                lw->cnt[0] = 0;
            }
            break;
        case FOCUS_ERR_MAKENEWDATA:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_SAVE:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_FILE;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_LOAD:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_FILE;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_ERR_NOFILE:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_SELECT_SLOT;
            }
            MemCardCheckInSlot();
            break;
        case FOCUS_CHECK_END_SAVE:
            if (lw->cnt[0]++ > 0) {
                ret = MemCardSystemSeq(FOCUS_CHECK_END_SAVE);
                switch (ret) {
                case MSG_OK:
                    lw->focus = FOCUS_END_SAVE;
                    MemCardPrintFileList();
                    MakeDataFiles();
                    opModeSw6 = 1;
                    break;
                case MSG_NO_CARD:
                    lw->focus = FOCUS_ERR_NOCARD;
                    break;
                default:
                    lw->focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_END_SAVE:
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                MessAllDelete();
                lw->focus = FOCUS_CONFIRM_EXIT_SAVE;
                lw->rno[1] = 1;
            }
            break;
        case FOCUS_IN_SAVE:
            if (lw->cnt[0]++ > 0) {
                ret = MemCardSystemSeq(FOCUS_IN_SAVE);
                switch (ret) {
                case MSG_OK:
                    lw->focus = FOCUS_CHECK_END_SAVE;
                    lw->cnt[0] = 0;
                    break;
                case MSG_NG:
                    lw->focus = FOCUS_ERR_SAVE;
                    break;
                case MSG_FILE_ENOUGHSPACE:
                    lw->focus = FOCUS_ERR_NOSPACE_FILE;
                    break;
                case MSG_NO_CARD:
                    lw->focus = FOCUS_ERR_NOCARD;
                    break;
                default:
                    lw->focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_IN_LOAD:
            if (lw->cnt[0]++ > 0) {
                ret = MemCardSystemSeq(FOCUS_IN_LOAD);
                switch (ret) {
                case MSG_OK:
                    lw->focus = FOCUS_END_LOAD;
                    break;
                case MSG_NG:
                    lw->focus = FOCUS_ERR_LOAD;
                    break;
                case MSG_BAD_HEADER:
                    lw->focus = FOCUS_ERR_LOAD;
                    break;
                case MSG_NO_CARD:
                    lw->focus = FOCUS_ERR_NOCARD;
                    break;
                default:
                    lw->focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_CHECK_NOCARD_BOOT:
            ret = MemCardSystemSeq(FOCUS_CHECK_NOCARD_BOOT);
            switch (ret) {
            case MSG_OK:
                lw->focus = FOCUS_CHECK_NOSPACE_BOOT;
                break;
            default:
                if (++lw->retry >= 15) {
                    lw->focus = FOCUS_FINISH;
                    lw->reply_dat = 1;
                    lw->cnt[0] = 0;
                }
                break;
            }
            break;
        case FOCUS_ERR_NOCARD_BOOT:    // no step leads here
            Cursor_Sound(0x20);
            if (opPadTrg & 0x20) {
                lw->focus = FOCUS_CONFIRM_NOCARD_BOOT;
            }
            break;
        case FOCUS_CONFIRM_NOCARD_BOOT:
            Cursor_Sound(0xA020);
            Cursor_Select(lw->sel);
            if (opPadTrg & 0x20) {
                Cursor_Delete();
                if (lw->sel == 0) {
                    lw->focus = FOCUS_FINISH;
                    lw->cnt[0] = 0;
                    lw->reply_dat = 1;
                    lw->cnt[0] = 0;
                } else {
                    lw->retry = 0;
                    lw->focus = FOCUS_CHECK_NOCARD_BOOT;
                }
                break;
            }
            if (opPadTrg & 0x8000) {
                if (lw->sel > 0) {
                    lw->sel--;
                }
                printf("はい\n");
                break;
            }
            if (opPadTrg & 0x2000) {
                if (lw->sel <= 0) {
                    lw->sel++;
                }
                printf("いいえ\n");
                break;
            }
            break;
        case FOCUS_CHECK_NOSPACE_BOOT:
            ret = MemCardSystemSeq(FOCUS_CHECK_NOSPACE_BOOT);
            switch (ret) {
            case MSG_OK:
                lw->focus = FOCUS_FINISH;
                lw->reply_dat = -1;
                lw->cnt[0] = 0;
                break;
            default:
                lw->focus = FOCUS_ERR_NOSPACE_BOOT;
                break;
            }
            break;
        case FOCUS_ERR_NOSPACE_BOOT:
            if (MemCardSystemSeq(FOCUS_CHECK_CARDCHANGE)) {
                Cursor_Delete();
                lw->retry = 0;
                lw->focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                Cursor_Sound(0x20);
                if (opPadTrg & 0x20) {
                    lw->focus = FOCUS_CONFIRM_NOSPACE_BOOT;
                }
            }
            break;
        case FOCUS_CONFIRM_NOSPACE_BOOT:
            if (MemCardSystemSeq(FOCUS_CHECK_CARDCHANGE)) {
                Cursor_Delete();
                lw->retry = 0;
                lw->focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                Cursor_Sound(0xA020);
                Cursor_Select(lw->sel);
                if (opPadTrg & 0x20) {
                    Cursor_Delete();
                    if (lw->sel == 0) {
                        lw->focus = FOCUS_FINISH;
                        lw->reply_dat = 1;
                        lw->cnt[0] = 0;
                    } else {
                        lw->retry = 0;
                        lw->focus = FOCUS_CHECK_NOCARD_BOOT;
                    }
                    break;
                }
                if (opPadTrg & 0x8000) {
                    if (lw->sel > 0) {
                        lw->sel--;
                    }
                    printf("はい\n");
                    break;
                }
                if (opPadTrg & 0x2000) {
                    if (lw->sel <= 0) {
                        lw->sel++;
                    }
                    printf("いいえ\n");
                    break;
                }
            }
            break;
        case FOCUS_FINISH:
            if (lw->cnt[0]++ > 0) {
                reply = lw->reply_dat;
            }
            break;
        default:
            printf("err unknown seq!!\n");
            lw->focus = FOCUS_SELECT_SLOT;
        }
        break;
    case END:
        printf("=== MemCard end phase ===\n");
    }

    return reply;
}

/*
================
MemCardWork
================
*/
void MemCardWork(void)
{
    bzero(&localwork, sizeof(localwork));
}

/*
================
MemCardBootCheck
================
*/
int MemCardBootCheck(void)
{
    MemCardSetMode(0);

    return MemCardMain(4);
}

/*
================
MemCardLoad
================
*/
int MemCardLoad(void *address, size_t length)
{
    MemCardSetMode(0);
    MemCardSetAddress(address);
    MemCardSetLength(length);
    return MemCardMain(1);
}

/*
================
MemCardSave
================
*/
int MemCardSave(void *address, size_t length)
{
    MemCardSetMode(0);
    MemCardSetAddress(address);
    MemCardSetLength(length);
    return MemCardMain(0);
}

/*
================
opgBootCheckMain

The check of the memory cards at the start. Returns 1 when it is over
================
*/
int opgBootCheckMain(void)
{
    int done;
    RwInt32 ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static RwInt32 ret;

    done = 0;
    switch (opModeSw2) {
    case 0:
        opModeSw3 = 0;
        opModeSw4 = -1;
        opModeSw5 = 0;
        opModeSw6 = 0;
        opModeSw7 = -1;
        opModeSw8 = -1;
        opModeSw2++;
        break;
    case 1:
        if (Program000(0)) {
            opModeSw2++;
        }
        break;
    case 2:
        GSND_InitData(1);

        MemCardSystemInit();
        MemCardWork();
        opModeSw2++;
        break;
    case 3:
        ret = MemCardBootCheck();
        FlushCache(0);
        if (ret) {
            opModeSw2 = 99;
        }
        break;
    case 99:
        FinishTexture();
        opModeSwInit();
        done = 1;
        break;
    }
    RenderFrame();
    return done;
}

/*
================
opgDataLoadMain

The screen that loads a game, and then goes on with it, or back to the choice of the game mode
================
*/
void opgDataLoadMain(void)
{
    RwInt32 ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static RwInt32 ret;
    static RwInt32 bak;

    switch (opModeSw2) {
    case 0:
        opModeSw3 = 0;
        opModeSw4 = -1;
        opModeSw5 = 0;
        opModeSw6 = 0;
        opModeSw7 = -1;
        opModeSw8 = -1;
        bak = common.Option_Inf.Dualshock_flag;
        opModeSw2++;
        break;
    case 1:
        if (Program000(1)) {
            opModeSw2++;
        }
        break;
    case 2:
        GSND_InitData(1);

        MemCardSystemInit();
        MemCardWork();
        opModeSw2++;
        break;
    case 3:
        ret = MemCardLoad(&common, sizeof(common));
        FlushCache(0);
        if (ret) {
            opModeSw2 = 99;
        }
        break;
    case 99:
        FinishTexture();
        opModeSwInit();
        common.Option_Inf.Dualshock_flag = bak;
        switch (ret) {
        case 1:
            opModeSw1 = OPMODESW_GI;
            break;
        case -1:
            opModeSw1 = OPMODESW_TX;
            break;
        }
        break;
    }
    RenderFrame();
}

/*
================
opgDataSaveMain

The screen that saves the game. The tournament begins behind it in any case
================
*/
void opgDataSaveMain(void)
{
    static RwInt32 ret;

    switch (opModeSw2) {
    case 0:
        opModeSw3 = 0;
        opModeSw4 = -1;
        opModeSw5 = 0;
        opModeSw6 = 0;
        opModeSw7 = -1;
        opModeSw8 = -1;
        opModeSw2++;
        break;
    case 1:
        if (Program000(2)) {
            opModeSw2++;
        }
        break;
    case 2:
        GSND_InitData(1);

        MemCardSystemInit();
        MemCardWork();
        opModeSw2++;
        break;
    case 3:
        ret = MemCardSave(&common, sizeof(common));
        FlushCache(0);
        if (ret) {
            opModeSw2 = 99;
        }
        break;
    case 99:
        FinishTexture();
        opModeSwInit();

        RunTourProg();
        break;
    }
    RenderFrame();
}
