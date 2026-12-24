// mcmain.c -- the memory card: finds, makes, loads and saves the game's files
//
// All of them are in the folder BISLPS-20037: icon.sys, the icon, a file of one byte with the name of the folder, and up to four
// save files, whose names end with a number of two digits. A save file has 28 * 1024 bytes and starts with a memcard_header.
// mcsl.c decides what is done when, and shows it.
//
// Nothing calls MemCardGetFormat, MemCardSetSelect, MemCardSystemEnd, MemCardloadIopModule and _halt

#include "opening.h"

static void _MCerror(char *msg);
static int _MCerrcheck(int n);
static void _MCprintinfo(void);
static void _MCprintinfoEx(void);
static void _MCprint_result(void);
static void _MCprint_dirinfo(void);

static unsigned char rwbuff[1024];
static char buffer[29680];    // 29 * 1024 - sizeof(memcard_header)
static RwInt32 MemCardInit = 0;    // 1 after MemCardSystemInit
static struct {
    RwUInt32 code;
    RwUInt32 mainstep;
    int errcnt;                                             // tries so far
    int count;                                              // save files found
    int mode;                                               // not 0: the names of the save files end with TMP
    int port;
    int slot;
    int type;                                               // of the card, from sceMcGetInfo: 2 for a PS2 memory card
    int free;                                               // clusters of 1024 bytes
    int format;                                             // 0 if the card isn't formatted
    int cmd;                                                // what sceMcSync waited for
    int result;                                             // and how it ended
    int fd;
    int entry;                                              // entries in dir
    int newdata;                                            // the entry that was looked for, or -1
    int sel;                                                // number of the chosen save file
    int size;
    sceMcIconSys icon;
    sceMcTblGetDir dir[16] __attribute__((aligned(64)));
    sceMcTblGetDir ent[4];                                  // by number of the save file
    int check_header[4];                                    // 1 if the save file could be read
    unsigned char fname[64];
    memcard_header mch;
} localwork, *lw = &localwork;
static unsigned char *MCiconname[3] = { "icon1.ico", "icon1.ico", "icon1.ico" };
static int flag_ps1[2] = { 0 };    // a card of the first PlayStation was seen in the slot
static struct {
    void *address;
    size_t length;
} specwork, *spec = &specwork;

/*
================
MemCardSetAddress

The data to save, or where to load it
================
*/
void MemCardSetAddress(void *address)
{
    spec->address = address;
}

/*
================
MemCardSetLength
================
*/
void MemCardSetLength(size_t length)
{
    spec->length = length;
}

/*
================
MemCardSetSlot
================
*/
void MemCardSetSlot(int slot)
{
    lw->port = slot;
}

/*
================
MemCardGetType
================
*/
int MemCardGetType(void)
{
    return lw->type;
}

/*
================
MemCardGetFormat
================
*/
int MemCardGetFormat(void)
{
    return lw->format;
}

/*
================
MemCardSetSelect

Chooses a save file by its number
================
*/
int MemCardSetSelect(int sel)
{
    lw->sel = sel;
    return lw->sel;
}

/*
================
MemCardSetMode

Mode 0 is the only one that is ever set. The others have names of their own for the save files
================
*/
int MemCardSetMode(int mode)
{
    lw->mode = mode;
    return lw->mode;
}

/*
================
calc_sum

Adds up len bytes
================
*/
signed char calc_sum(unsigned char *p, long len)
{
    signed char s;

    s = 0;
    while (len--) {
        s += *p++;
    }
    return s;
}

/*
================
MemCardInitHeader

Fills in icon.sys: the title, the names of the icons, and the colours and lights behind them
================
*/
void MemCardInitHeader(sceMcIconSys *icon)
{
    static sceVu0IVECTOR bgcolor[4] = {
        { 128 },
        { 0, 128 },
        { 0, 0, 128 },
        { 128, 128, 128 }
    };
    static sceVu0FVECTOR lightdir[3] = {
        { 0.5f, 0.5f, 0.5f },
        { 0.0f, -0.4f, -0.1f },
        { -0.5f, -0.5f, 0.5f }
    };
    static sceVu0FVECTOR lightcol[3] = {
        { 0.48f, 0.48f, 0.03f },
        { 0.5f, 0.33f, 0.2f },
        { 0.14f, 0.14f, 0.38f }
    };
    static sceVu0FVECTOR ambient = { 0.5f, 0.5f, 0.5f };

    strcpy(icon->Head, "PS2D");
    icon->Reserv1 = 0;
    icon->OffsLF = 16;
    icon->Reserv2 = 0;
    icon->TransRate = 96;

    memcpy(icon->BgColor, bgcolor, sizeof(bgcolor));
    memcpy(icon->LightDir, lightdir, sizeof(lightdir));
    memcpy(icon->LightColor, lightcol, sizeof(lightcol));
    memcpy(icon->Ambient, ambient, sizeof(ambient));

    strcpy(icon->TitleName, "ＧｏＧｏＧｏｌｆ魔法株式会社");

    strcpy(icon->FnameView, "icon1.ico");
    strcpy(icon->FnameCopy, "icon1.ico");
    strcpy(icon->FnameDel, "icon1.ico");

    bzero(icon->Reserve3, sizeof(icon->Reserve3));
}

enum { MC_INITFAILED = -101, MC_INITFAILED_MCSERV = -120, MC_INITFAILED_MCMAN = -121 };

/*
================
MemCardSystemInit

-101, -120 and -121 are the errors of sceMcInit
================
*/
void MemCardSystemInit(void)
{
    int ret;

    if (MemCardInit == 0) {
        memset(&localwork, 0, sizeof(localwork));
        MemCardInitHeader(&lw->icon);

        ret = sceMcInit();
        switch (ret) {
        case MC_INITFAILED:
            _MCerror("MCinit Failed.\n");
            break;
        case MC_INITFAILED_MCSERV:
            _MCerror("MCinit InvalidVersion mcserv.irx.\n");
            break;
        case MC_INITFAILED_MCMAN:
            _MCerror("MCinit InvalidVersion mcman.irx.\n");
            break;
        default:
            printf("MCinit ok.\n");
        }
        MemCardInit++;
    }
}

/*
================
MemCardSystemEnd
================
*/
void MemCardSystemEnd(void)
{
}

/*
================
MemCardSystemSeq

Does one step of the work with the card, and waits until it is done. seq is the step, FOCUS_...:

CHECK_INCARD        is there a card
CHECK_SLOT          is it a PS2 memory card, and is it formatted
CHECK_DIR           is the game's folder there
CHECK_ICON          are the files in it that it should have
CHECK_FILE          read all save files for the panels, and add a panel for a new one
CHECK_FILE_EXIST    does the chosen save file exist
CHECK_END_SAVE      read all save files for the panels again
IN_FORMAT           format the card
IN_SAVE             save
IN_LOAD             load
IN_MAKENEWDATA      make the folder and its files
CHECK_NOCARD_BOOT   is there a PS2 memory card in one of the slots
CHECK_NOSPACE_BOOT  can the game be saved on a card in one of the slots
CHECK_CARDCHANGE    was a card changed, or one of the first PlayStation put in

Returns 0 for yes or success, but 1 for yes in FOCUS_CHECK_CARDCHANGE. Otherwise
1   it failed, or the data is damaged; for FOCUS_CHECK_NOSPACE_BOOT: no room
2   not a PS2 memory card
3   no card, or an error of the card
4   not formatted
5   no folder
6   a file is missing or has a wrong size
7   there is a folder
8   the files are all there
9   the save file exists
10  no save file
11  not enough room
12  an empty save file, from MemCardSystemLoad
13  given up after 20 tries
================
*/
int MemCardSystemSeq(int seq)
{
    int ret;
    int i;
    int f;
    int size;
    int tmpsize;
    int src;
    unsigned char tmpstr[128];

    switch (seq) {
    case FOCUS_CHECK_SLOT:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            ret = MemCardGetType();
            switch (ret) {
            case MEMCARD_TYPE_PS1:
            case MEMCARD_TYPE_PS2:
            case MEMCARD_TYPE_POCKET:
                return MSG_BAD_CARD;
            case MEMCARD_TYPE_NONE:
                return MSG_NO_CARD;
            }
            return MSG_BAD_CARD;
        } else if (lw->result == 0) {
            // nothing under this test in the release
        } else if (lw->result == -1) {
            // nothing under this test in the release
        } else if (lw->result == -2) {
            // nothing under this test in the release
        } else {
            // nothing under this test in the release
        }

        ret = MemCardGetType();
        switch (ret) {
        case MEMCARD_TYPE_PS2:
            if (lw->format == 0) {
                return MSG_NO_FORMAT;
            }
            return MSG_OK;
        default:
            return MSG_BAD_CARD;
        }
        break;
    case FOCUS_CHECK_DIR:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return MSG_ERR_SYNC;
            }
            _MCprint_dirinfo();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }
            lw->entry = lw->result;

            lw->newdata = MemCardIsFileExist("BISLPS-20037");
            if (lw->result <= 16 || lw->newdata >= 0) {
                break;
            }
        }

        if (lw->newdata >= 0) {
            return MSG_DIR_EXIST;
        } else {
            return MSG_NO_DIR;
        }
        break;
    case FOCUS_CHECK_ICON:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return MSG_ERR_SYNC;
            }
            _MCprint_dirinfo();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("icon.sys");
            if (lw->result <= 16 || lw->newdata >= 0) {
                break;
            }
        }

        if (lw->newdata == -1) {
            return MSG_NO_ICON;
        }

        lw->newdata = MemCardCompareFileSize(lw->newdata, sizeof(lw->icon));
        if (lw->newdata == -1) {
            return MSG_NO_ICON;
        }

        for (i = 0; i < 3; i++) {
            lw->result = 0;
            lw->newdata = -1;

            while (1) {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BISLPS-20037");
                strcat(lw->fname, "/*");

                lw->errcnt = 0;

                do {
                    sceMcSync(0, &lw->cmd, &lw->result);
                    _MCprintinfoEx();
                    ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                    lw->errcnt++;
                    sceMcSync(0, &lw->cmd, &lw->result);
                    _MCprintinfoEx();
                } while (_MCerrcheck(ret) && lw->errcnt < 20);
                if (lw->errcnt == 20) {
                    return MSG_ERR_SYNC;
                }
                _MCprint_dirinfo();
                if (lw->result < -9) {
                    return MSG_NO_CARD;
                }
                lw->newdata = MemCardIsFileExist(MCiconname[i]);
                if (lw->result <= 16 || lw->newdata >= 0) {
                    break;
                }
            }

            if (lw->newdata == -1) {
                return MSG_NO_ICON;
            }

            {
                int MCiconsize[] = { 17550, 17550, 17550 };

                lw->newdata = MemCardCompareFileSize(lw->newdata, MCiconsize[i]);
                if (lw->newdata == -1) {
                    return MSG_NO_ICON;
                }
            }
        }

        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return MSG_ERR_SYNC;
            }
            _MCprint_dirinfo();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("BISLPS-20037");
            if (lw->result <= 16 || lw->newdata >= 0) {
                break;
            }
        }

        if (lw->newdata == -1) {
            return MSG_NO_ICON;
        }
        lw->newdata = MemCardCompareFileSize(lw->newdata, 1);
        if (lw->newdata == -1) {
            return MSG_NO_ICON;
        }

        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/*");
            ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            _MCprint_dirinfo();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }

            sprintf(tmpstr, "%s%02d", "BISLPS-20037", 0);

            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist(tmpstr);
            if (lw->result <= 16 || lw->newdata >= 0) {
                break;
            }
        }

        if (lw->newdata == -1) {
            return MSG_NO_ICON;
        }

        return MSG_ICON_EXIST;
    case FOCUS_IN_FORMAT:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcFormat(lw->port, lw->slot);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < 0) {
            return MSG_NG;
        }
        return MSG_OK;
    case FOCUS_IN_MAKENEWDATA:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }

        printf("【MC】空き容量＝[%d]クラスタ\n", lw->free);
        if (lw->free < 52) {
            return MSG_FILE_ENOUGHSPACE;
        }
        size = sizeof(lw->icon);
        size = (size + 1023) / 1024;
        if (size > lw->free) {
            return MSG_FILE_ENOUGHSPACE;
        }

        src = sceOpen("cdrom0:\\ICON1.ICO;1", 1);

        size = 1024;
        tmpsize = 0;
        while (size == 1024) {
            size = sceRead(src, rwbuff, 1024);
            tmpsize += size;
        }
        sceClose(src);

        tmpsize = (tmpsize + 1023) / 1024;
        if (tmpsize > lw->free) {
            return MSG_FILE_ENOUGHSPACE;
        }

        // the folder
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcMkdir(lw->port, lw->slot, lw->fname);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        // icon.sys
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        strcat(lw->fname, "/");
        strcat(lw->fname, "icon.sys");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->fd = lw->result;

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcWrite(lw->fd, &lw->icon, sizeof(lw->icon));
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        // the file with the name of the folder: one byte
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        strcat(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->fd = lw->result;

        rwbuff[0] = 0;
        sceMcWrite(lw->fd, rwbuff, 1);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        // the icon, in pieces of 1024 bytes
        src = sceOpen("cdrom0:\\ICON1.ICO;1", 1);
        strcpy(lw->fname, "/");
        strcpy(lw->fname, "BISLPS-20037");    // BUG: strcat was meant; it still finds the folder
        strcat(lw->fname, "/");
        strcat(lw->fname, MCiconname[0]);

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->fd = lw->result;

        size = 1024;
        while (size == 1024) {
            size = sceRead(src, rwbuff, 1024);
            sceMcWrite(lw->fd, rwbuff, size);
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }
        }
        sceClose(src);
        sceMcClose(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        // save file 0, marked as empty by its version of 255
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        strcat(lw->fname, "/");

        sprintf(tmpstr, "%s%02d", "BISLPS-20037", 0);
        strcat(lw->fname, tmpstr);

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->fd = lw->result;

        lw->mch.version = 255;
        lw->mch.sum = 0;

        sceMcWrite(lw->fd, &lw->mch, sizeof(lw->mch));
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        sceMcFlush(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        sceMcWrite(lw->fd, buffer, 28 * 1024 - sizeof(lw->mch));
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        sceMcFlush(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        return MSG_OK;
        break;
    case FOCUS_CHECK_FILE:
        memset(lw->ent, 0, sizeof(lw->ent));

        for (i = 0; i < 4; i++) {
            lw->result = 0;
            lw->newdata = -1;

            while (1) {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BISLPS-20037");
                strcat(lw->fname, "/");
                sprintf(tmpstr, "%s%02d", "BISLPS-20037", i);
                strcat(lw->fname, tmpstr);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                _MCprint_dirinfo();
                if (lw->result < -9) {
                    return MSG_NO_CARD;
                }

                lw->newdata = MemCardIsFileExist(tmpstr);

                if (lw->newdata >= 0) {
                    memcpy(&lw->ent[i], &lw->dir[lw->newdata], sizeof(lw->ent[i]));
                    break;
                }
                if (lw->result <= 16) {
                    break;
                }
            }
        }

        lw->count = 0;
        for (i = 0; i < 4; i++) {
            int tmp;

            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BISLPS-20037", i);
            strcat(lw->fname, tmpstr);

            lw->sel = i;
            tmp = MemCardIsFileExist(tmpstr);

            if (tmp != -1) {
                if (lw->dir[tmp].FileSizeByte == 28 * 1024) {
                    ret = MemCardSystemLoad(buffer, 28 * 1024 - sizeof(lw->mch));
                    switch (ret) {
                    case MSG_NO_CARD:
                        return MSG_NO_CARD;
                    case MSG_BAD_HEADER:
                        lw->check_header[i] = 0;
                        break;
                    case MSG_NG:
                        lw->check_header[i] = 0;
                        SetPanelField(lw->count++, NULL, NULL, 2);
                        break;
                    default:
                        lw->check_header[i] = 1;
                        SetPanelField(lw->count++, buffer, &lw->dir[tmp], 0);
                    }
                } else {
                    lw->check_header[i] = 0;
                    SetPanelField(lw->count++, NULL, NULL, 2);
                }
            }
        }
        // a panel for a new save file, when saving and if there is room for one
        if ((GetSaveLoadMode() == 0 && lw->free > 28) || lw->count == 0) {
            MemCardSetEntry(lw->count + 1);
            SetPanelField(lw->count, NULL, NULL, 1);
        } else {
            MemCardSetEntry(lw->count);
        }

        if (GetSaveLoadMode() == 1) {
            if (lw->count == 0) {
                return MSG_FILE_NOTEXIST;
            }
        }
        return MSG_OK;
        break;
    case FOCUS_CHECK_END_SAVE:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                lw->errcnt++;
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfoEx();
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return MSG_ERR_SYNC;
            }
            _MCprint_dirinfo();
            if (lw->result < -9) {
                return MSG_NO_CARD;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("icon.sys");
            if (lw->result <= 16 || lw->newdata >= 0) {
                break;
            }
        }

        memset(lw->ent, 0, sizeof(lw->ent));

        for (i = 0; i < 4; i++) {
            lw->result = 0;
            lw->newdata = -1;

            while (1) {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BISLPS-20037");
                strcat(lw->fname, "/");
                sprintf(tmpstr, "%s%02d", "BISLPS-20037", i);
                strcat(lw->fname, tmpstr);

                lw->errcnt = 0;

                do {
                    sceMcSync(0, &lw->cmd, &lw->result);
                    _MCprintinfoEx();
                    ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                    lw->errcnt++;
                    sceMcSync(0, &lw->cmd, &lw->result);
                    _MCprintinfoEx();
                } while (_MCerrcheck(ret) && lw->errcnt < 20);
                if (lw->errcnt == 20) {
                    return MSG_ERR_SYNC;
                }
                _MCprint_dirinfo();
                if (lw->result < -9) {
                    return MSG_NO_CARD;
                }

                lw->newdata = MemCardIsFileExist(tmpstr);

                if (lw->newdata >= 0) {
                    memcpy(&lw->ent[i], &lw->dir[lw->newdata], sizeof(lw->ent[i]));
                    break;
                }
                if (lw->result <= 16) {
                    break;
                }
            }
        }

        lw->count = 0;
        for (i = 0; i < 4; i++) {
            int tmp;

            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BISLPS-20037", i);
            strcat(lw->fname, tmpstr);

            lw->sel = i;
            tmp = MemCardIsFileExist(tmpstr);

            if (tmp != -1) {
                if (lw->dir[tmp].FileSizeByte == 28 * 1024) {
                    ret = MemCardSystemLoad(buffer, 28 * 1024 - sizeof(lw->mch));
                    switch (ret) {
                    case MSG_NO_CARD:
                        return MSG_NO_CARD;
                    case MSG_BAD_HEADER:
                        lw->check_header[i] = 0;
                        break;
                    case MSG_NG:
                        lw->check_header[i] = 0;
                        SetPanelField(lw->count++, NULL, NULL, 2);
                        break;
                    default:
                        lw->check_header[i] = 1;
                        SetPanelField(lw->count++, buffer, &lw->dir[tmp], 0);
                    }
                } else {
                    lw->check_header[i] = 0;
                    SetPanelField(lw->count++, NULL, NULL, 2);
                }
            }
        }
        MemCardSetEntry(lw->count);

        return MSG_OK;
        break;
    case FOCUS_CHECK_FILE_EXIST:
        lw->sel = MemCardGetSelect();
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BISLPS-20037");
        strcat(lw->fname, "/");
        sprintf(tmpstr, "%s%02d", "BISLPS-20037", lw->sel);
        strcat(lw->fname, tmpstr);

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfoEx();
        } while (_MCerrcheck(ret) && lw->errcnt < 20);
        if (lw->errcnt == 20) {
            return MSG_ERR_SYNC;
        }
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }

        ret = MemCardIsFileExistEntry(tmpstr, lw->sel);
        if (ret >= 0) {
            return MSG_FILE_EXIST;
        } else {
            return MSG_FILE_NOTEXIST;
        }
        break;
    case FOCUS_IN_SAVE:
        lw->sel = MemCardGetSelectFile();
        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, spec->address, spec->length);
        ret = MemCardSystemSave(buffer, 28 * 1024 - sizeof(lw->mch));
        return ret;
    case FOCUS_IN_LOAD:
        lw->sel = MemCardGetSelectFile();
        ret = MemCardSystemLoad(buffer, 28 * 1024 - sizeof(lw->mch));
        if (ret == MSG_OK) {
            memcpy(spec->address, buffer, spec->length);
        }
        return ret;
    case FOCUS_CHECK_INCARD:
        ret = sceMcGetInfo(lw->port, lw->slot, NULL, NULL, NULL);
        sceMcSync(0, &lw->cmd, &lw->result);
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }
        return MSG_OK;
    case FOCUS_CHECK_CARDCHANGE:
        for (i = 0; i < 2; i++) {
            lw->port = i;
            lw->slot = 0;
            sceMcGetInfo(lw->port, lw->slot, &lw->type, NULL, NULL);
            sceMcSync(0, &lw->cmd, &lw->result);

            if (lw->cmd != 1) {
                continue;
            }
            switch (lw->result) {
            case 0:
                ret = MemCardGetType();
                switch (ret) {
                case MEMCARD_TYPE_PS1:
                    if (flag_ps1[i] == 0) {
                        flag_ps1[i] = 1;
                        return MSG_NG;
                    }
                    break;
                case MEMCARD_TYPE_NONE:
                    flag_ps1[i] = 0;
                    // fall through
                case MEMCARD_TYPE_PS2:
                case MEMCARD_TYPE_POCKET:
                }
                break;
            case -2:
            case -1:
                return MSG_NG;
            default:
                if (lw->result < -10) {
                    // nothing under this test in the release
                }
                ret = MemCardGetType();
                switch (ret) {
                case MEMCARD_TYPE_PS1:
                    if (flag_ps1[i] == 0) {
                        flag_ps1[i] = 1;
                        return MSG_NG;
                    }
                    break;
                case MEMCARD_TYPE_NONE:
                    flag_ps1[i] = 0;
                    // fall through
                case MEMCARD_TYPE_PS2:
                case MEMCARD_TYPE_POCKET:
                }
            }
        }

        return MSG_OK;
    case FOCUS_CHECK_NOCARD_BOOT:
        for (i = 0; i < 2; i++) {
            lw->port = i;
            lw->slot = 0;

            sceMcGetInfo(lw->port, lw->slot, &lw->type, NULL, NULL);
            sceMcSync(0, &lw->cmd, &lw->result);
            _MCprintinfo();

            if (lw->cmd != 1) {
                continue;
            }
            if (lw->result < -10) {
                continue;
            }
            switch (lw->result) {
            case -2:
            case -1:
            case 0:
                ret = MemCardGetType();
                switch (ret) {
                case MEMCARD_TYPE_PS2:
                    return MSG_OK;
                }
                break;
            }
        }

        return MSG_NO_CARD;
    case FOCUS_CHECK_NOSPACE_BOOT:
        f = 0;
        for (i = 0; i < 2; i++) {
            lw->port = i;
            lw->slot = 0;
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfo();
                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                continue;
            }
            ret = MemCardGetType();
            switch (ret) {
            case MEMCARD_TYPE_PS2:
                break;
            case MEMCARD_TYPE_NONE:
            case MEMCARD_TYPE_PS1:
            case MEMCARD_TYPE_POCKET:
            default:
                continue;
            }

            printf("MEMCARD FREE=%d\n", lw->free);

            if (lw->free >= 52) {
                return MSG_OK;
            }
            if (lw->format == 0) {
                return MSG_OK;
            }
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BISLPS-20037");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BISLPS-20037", 0);
            strcat(lw->fname, tmpstr);

            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, 0, 16, lw->dir);
                lw->errcnt++;
                sceMcSync(0, &lw->cmd, &lw->result);
                _MCprintinfo();
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                continue;
            }
            _MCprint_dirinfo();
            if (lw->result < -9) {
                continue;
            }
            lw->entry = lw->result;

            lw->newdata = MemCardIsFileExist(tmpstr);
            if (lw->newdata >= 0) {
                return MSG_OK;
            }

            f++;
        }
        if (f) {
            return MSG_NG;
        } else {
            return MSG_NO_CARD;
        }
    }

    return MSG_NG;
}

/*
================
MemCardloadIopModule

Does nothing in this release
================
*/
void MemCardloadIopModule(void)
{
}

/*
================
MemCardSystemLoad

Loads the chosen save file. Returns the same numbers as MemCardSystemSeq
================
*/
int MemCardSystemLoad(void *address, long length)
{
    int ret;
    unsigned char tmpstr[128];
    signed char sum;

    strcpy(lw->fname, "/");
    strcat(lw->fname, "BISLPS-20037");
    strcat(lw->fname, "/");

    switch (lw->mode) {
    case 0:
        sprintf(tmpstr, "%s%02d", "BISLPS-20037", lw->sel);
        break;
    default:
        sprintf(tmpstr, "%s%02dTMP", "BISLPS-20037", lw->sel);
    }
    strcat(lw->fname, tmpstr);

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        ret = sceMcOpen(lw->port, lw->slot, lw->fname, 1);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
    } while (_MCerrcheck(ret) && lw->errcnt < 20);
    if (lw->errcnt == 20) {
        return MSG_ERR_SYNC;
    }
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    lw->fd = lw->result;

    sceMcRead(lw->fd, &lw->mch, sizeof(lw->mch));
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    if (lw->mch.version == 255) {
        sceMcClose(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }
        return MSG_BAD_HEADER;
    }

    // the sum in the header makes all bytes together 0
    sum = calc_sum((unsigned char *) &lw->mch, sizeof(lw->mch));

    sceMcRead(lw->fd, address, length);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }
    if (lw->result != length) {
        return MSG_NG;
    }

    sum = calc_sum(address, length) + sum;

    if (sum) {
        sceMcClose(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        if (lw->result < -9) {
            return MSG_NO_CARD;
        }
        return MSG_NG;
    }

    sceMcClose(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    return MSG_OK;
}

/*
================
MemCardSystemSave

Writes the chosen save file. Returns the same numbers as MemCardSystemSeq
================
*/
int MemCardSystemSave(void *address, long length)
{
    int ret;
    unsigned char tmpstr[128];
    int size;

    strcpy(lw->fname, "/");
    strcat(lw->fname, "BISLPS-20037");
    strcat(lw->fname, "/");

    switch (lw->mode) {
    case 0:
        sprintf(tmpstr, "%s%02d", "BISLPS-20037", lw->sel);
        break;
    default:
        sprintf(tmpstr, "%s%02dTMP", "BISLPS-20037", lw->sel);
    }
    strcat(lw->fname, tmpstr);

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
    } while (_MCerrcheck(ret) && lw->errcnt < 20);
    if (lw->errcnt == 20) {
        return MSG_ERR_SYNC;
    }

    if (lw->count == lw->sel) {
        // BUG: never true, so nothing checks for enough room
        if (MemCardIsFileExist(lw->fname) < -1) {
            size = (length + sizeof(lw->mch) + 1023) / 1024;

            if (size > lw->free) {
                return MSG_FILE_ENOUGHSPACE;
            }
        }
    }

    ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    lw->fd = lw->result;

    lw->mch.version = 1;
    lw->mch.sum = 0;

    lw->mch.sum = calc_sum((unsigned char *) &lw->mch, sizeof(lw->mch));

    lw->mch.sum = calc_sum(address, length) + lw->mch.sum;

    lw->mch.sum *= -1;

    size = sizeof(lw->mch);
    sceMcWrite(lw->fd, &lw->mch, size);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }
    if (lw->result >= 0) {
        if (lw->result != size) {
            return MSG_NG;
        }
    }
    switch (lw->result) {
    case -5:
    case -4:
    case -3:
    case -2:
        return MSG_NG;
    }

    sceMcFlush(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    size = length;
    sceMcWrite(lw->fd, address, size);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }
    if (lw->result >= 0) {
        if (lw->result != size) {
            return MSG_NG;
        }
    }
    switch (lw->result) {
    case -5:
    case -4:
    case -3:
    case -2:
        return MSG_NG;
    }

    sceMcFlush(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);
    _MCprintinfoEx();
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
        ret = sceMcClose(lw->fd);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
        _MCprintinfoEx();
    } while (_MCerrcheck(ret) && lw->errcnt < 20);
    if (lw->errcnt == 20) {
        return MSG_ERR_SYNC;
    }
    if (lw->result < -9) {
        return MSG_NO_CARD;
    }

    return MSG_OK;
}

/*
================
MemCardIsFileExist

Looks for name among the entries of the last sceMcGetDir. Returns its index, or -1
================
*/
int MemCardIsFileExist(char *name)
{
    int i;
    int ret = 0;

    for (i = 0; i < lw->entry; i++) {
        ret = strcmp(name, lw->dir[i].EntryName);
        if (ret == 0) {
            return i;
        }
    }

    return -1;
}

/*
================
MemCardIsFileExistEntry

Returns 0 if save file n has this name and could be read, otherwise -1
================
*/
int MemCardIsFileExistEntry(char *name, int n)
{
    int ret = 0;

    ret = strcmp(name, lw->ent[n].EntryName);
    if (ret == 0) {
        if (lw->check_header[n] == 1) {
            return 0;
        } else {
            return -1;
        }
    }

    return -1;
}

/*
================
MemCardCompareFileSize

Returns 0 if entry n of the last sceMcGetDir has this size, otherwise -1
================
*/
int MemCardCompareFileSize(int n, size_t size)
{
    if (lw->dir[n].FileSizeByte == size) {
        return 0;
    }

    return -1;
}

/*
================
_halt
================
*/
void _halt(void)
{
}

/*
================
_MCerror
================
*/
static void _MCerror(char *msg)
{
}

enum { MC_OK };

/*
================
_MCerrcheck

For the result of a function of the card library: 0 if it started, otherwise n
================
*/
static int _MCerrcheck(int n)
{
    switch (n) {
    case MC_OK:
        return 0;
    default:
        if (n > 0) {
            _MCerror("Mc MultipleFunctions.\n");
        } else {
            _MCerror("Mc Err in.\n");
        }
    }

    return n;
}

// by the number of the function that sceMcSync waited for. Nothing uses it any more
static char *str_cmd[] = {
    "(none)", " 1.sceMcFuncNoCardInfo", " 2.sceMcFuncNoOpen", " 3.sceMcFuncNoClose", " 4.sceMcFuncNoSeek",
    " 5.sceMcFuncNoRead", " 6.sceMcFuncNoWrite", " 7.", " 8.", " 9.", "10.sceMcFuncNoFlush", "11.sceMcFuncNoMkdir",
    "12.sceMcFuncNoChdir", "13.sceMcFuncNoGetDir", "14.sceMcFuncNoFileInfo", "15.sceMcFuncNoDelete",
    "16.sceMcFuncNoFormat", "17.sceMcFuncNoUnformat", "18.sceMcFuncNoEntSpace"
};

/*
================
_MCprintinfo

The prints are gone from this release, here, in the functions below and in _MCerror
================
*/
static void _MCprintinfo(void)
{
}

/*
================
_MCprintinfoEx
================
*/
static void _MCprintinfoEx(void)
{
    _MCprint_result();
}

/*
================
_MCprint_result
================
*/
static void _MCprint_result(void)
{
}

/*
================
_MCprint_dirinfo
================
*/
static void _MCprint_dirinfo(void)
{
}

/*
================
MemCardPrintFileList
================
*/
void MemCardPrintFileList(void)
{
}
