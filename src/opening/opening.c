// opening.c -- the opening program's main loop, and the player's skill and records
//
// Nothing calls the functions for the skill and the records, or those for playcourseno

#include "opening.h"

static u_char JyukuExpUpSw = 0;
static u_char playcourseno = 0;

// The pads' buttons, those of the second pad in the upper half: before, now and just pressed
static u_int PadOld;
static u_int PadData;
static u_int PadTrg;

// for the pad, too, but not used
static RwChar act_align[] = { 0, 1, -1, -1, -1, -1 };
static u_long128 pad_dma_buf[2][16];
static u_int PadAct[2];

/*
================
ipt_WaitReady

Asks a thousand times at most for a state in which the pad takes commands. Returns -1 if there is no pad or it stays busy.
ipt/ipt.c has a function of its own by this name, and nothing calls this one
================
*/
int ipt_WaitReady(int port)
{
    int m;
    int i;

    for (i = 0; i < 1000; i++) {
        m = scePadGetState(port, 0);
        if (m == 2 || m == 6 || m == 0) {    // found without a mode table, stable, or not connected
            break;
        }
    }

    if (i < 1000 && m) {
        return 0;
    } else {
        return -1;
    }
}

/*
================
InitControll
================
*/
void InitControll(void)
{
    int port;    // not used, but the debug info lists it

    PadOld = 0;
    PadData = 0;
    PadTrg = 0;
}

/*
================
opPadManager

Reads the pads and puts the buttons of both together: all that are down, and those just pressed
================
*/
static void opPadManager(void)
{
    int port;    // not used, but the debug info lists it

    PadOld = PadData;
    PadData = PadRead();
    PadTrg = (PadData ^ PadOld) & PadData;

    opPadData = ((PadData >> 16) | PadData) & 0xFFFF;
    opPadTrg = ((PadTrg >> 16) | PadTrg) & 0xFFFF;
}

/*
================
openingmain

The opening program: sets everything up, runs the screen that opModeSw1 names until opSetExecModule sets opExitFlg, and
leaves in opJobMode what to do when the game comes back here
================
*/
void openingmain(void)
{
    static int FirstBoot = 0;

    printf("\n");
    printf("=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
    printf("= WELCOME OPENING JOB! (^o^)/                      =\n");
    printf("=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
    printf("= common.gameMode  = %d)\n", common.gameMode);
    printf("= common.opJobMode = %d)\n", common.opJobMode);
    printf("=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");

    srand(common.randSeed % 20);
    common.randSeed = rand();

    opExitFlg = 0;

    optimer.msec = 0;
    optimer.sec = 0;
    optimer.min = 0;
    optimer.hour = 0;

    switch (common.opJobMode) {
    case OPJOBMODE_FIRST:    // from the start: new data and the opening movie
        common.Option_Inf.Stereo_flag = 1;
        common.Option_Inf.Dualshock_flag = 0;
        opModeSw1 = OPMODESW_MV;

        common.nYear = 2000;
        common.nMonth = 1;
        NpcDataInit();
        PlayerDataInit();
        douhanbufpt = douhanbuf;
        break;
    case OPJOBMODE_MACTH_RET:
    case OPJOBMODE_STO_RET:
        opModeSw1 = OPMODESW_TX;
        break;
    case OPJOBMODE_TOUR_RET:    // back from a tour round
        opModeSw1 = OPMODESW_RS;
        break;
    }

    opRWInit();

    GSND_InitData(1);

    InitControll();

    MAGSYS_ReadMrgFile("cdrom0:/TEXTURES/OPENING.MRG", 3500000);

    mflag = 0;
    TexBufMode = 0;
    TextureLock = 0;
    Mas_TextureInit();
    TextureInit(-1);
    opModeSwInit();
    ArashiReiko = 0;

    if (FirstBoot == 0) {
        do {
            opPadManager();
            ViewSkip = opPadData & 5;
        } while (!opgBootCheckMain());
        FirstBoot++;
    }

    while (1) {
        opPadManager();
        ViewSkip = opPadData & 5;

        switch (opModeSw1) {
        case OPMODESW_MV:
            opgOpenMovie();
            break;
        case OPMODESW_GM:
            opgGameMode();
            break;
        case OPMODESW_LO:
            opgDataLoadMain();
            break;
        case OPMODESW_CS:
            opgCharSelect();
            break;
        case OPMODESW_DS:
            opgDataScreen();
            break;
        case OPMODESW_RS:
            opgRankingScreen();
            break;
        case OPMODESW_NS:
            opgNinzuSelect();
            break;
        case OPMODESW_CO:
            opgCourseSelect();
            break;
        case OPMODESW_GI:
            opgGameIntroduction();
            break;
        case OPMODESW_SV:
            opgDataSaveMain();
            break;
        case OPMODESW_TX:
            opgMasterRead();
            break;
        default:
            printf("\n--------------\nMain Loop Error!! code:%d\n--------------\n", opModeSw1);
            break;
        }

        SndQueueExec();

        if (opExitFlg) {
            break;
        }
    }

    {    // the line records show this block without a statement in front of it
        RwCamera *retcamera1;
        RwCamera *retcamera2;

        retcamera1 = RwCameraClear(gCamera, col, rwCAMERACLEARIMAGE);
        retcamera2 = RwCameraBeginUpdate(gCamera);
        if (retcamera2) {
            RwCameraEndUpdate(gCamera);
        }
        RsCameraShowRaster(gCamera);
    }

    opRWExit();
    // BUG: what is printed as the address of PlayerHole is that of Points again
    printf("opening:GlbCommon:%x,Player:%x,NpcPlayer:%x,shuhenData:%x,plyr.points:%x,Player.pd.PlayerHole:%x,Player.pd.Fade:%x,parent:[%x,%d]\n",
           &common, common.Player, common.NpcPlayer, common.shuhenData, &common.Player[0].Points, &common.Player[0].Points,
           &common.Player[0].Fade, &common.ParentProgram, common.ParentProgram);

    MAGSYS_ReleaseMrgFile();

    switch (GameVGet()) {
    case GAMEV_TOUR:
        common.opJobMode = OPJOBMODE_TOUR_RET;
        break;
    case GAMEV_MACTH:
        common.opJobMode = OPJOBMODE_MACTH_RET;
        break;
    case GAMEV_STO:
        common.opJobMode = OPJOBMODE_STO_RET;
        break;
    case GAMEV_PLAYDEMO:
        common.opJobMode = OPJOBMODE_FIRST;
        break;
    default:
        common.opJobMode = OPJOBMODE_FIRST;
        break;
    }
}

/*
================
OpeningplaymainSkip

Always 0. In the original, 35 lines without code stand in front of the return
================
*/
u_char OpeningplaymainSkip(void)
{
    return 0;
}

/*
================
OpeningJyukuExpUp

Raises the player's skill (jyuku) with one kind of ball, BALL_... The higher it is, the
less it rises; one time in ten it rises by 3 in any case. JyukuExpUpSw tells whether it rose
================
*/
void OpeningJyukuExpUp(u_char tama)
{
    BallAbirity *pt;
    u_char pno = 0;
    u_char ret = 1;

    printf("OpeningJyukuExpUp Exec!!\n");

    pno = opPlayerNoGet();

    switch (tama) {
    case BL_STRAIGHT:
        pt = &common.Player[pno].Straight;
        break;
    case BL_DRAW:
        pt = &common.Player[pno].Draw;
        break;
    case BL_FADE:
        pt = &common.Player[pno].Fade;
        break;
    case BL_HIGH:
        pt = &common.Player[pno].High;
        break;
    case BL_LOW:
        pt = &common.Player[pno].Low;
        break;
    }

    if (Randl(10) == 0) {
        pt->JyukuExp += 3.0;
    } else {
        if (pt->JyukuExp >= 100.0) {
            ret = 0;
        } else if (pt->JyukuExp >= 85.0) {
            pt->JyukuExp += 0.1;
        } else if (pt->JyukuExp >= 70.0) {
            pt->JyukuExp += 0.5;
        } else {
            pt->JyukuExp += 1.0;
        }
    }
    if (pt->JyukuExp > 100.0) {
        pt->JyukuExp = 100.0f;
    }

    JyukuExpUpSw = ret;
}

/*
================
OpeningDriverDataGet

Adds a drive of y to the records of the player (p 0) or of the one who plays with him (PlayerST 1)
================
*/
char OpeningDriverDataGet(u_char p, u_long y)
{
    u_char pno = 255;
    int i;

    if (p == 0) {
        pno = opPlayerNoGet();
    } else {
        for (i = 0; i < 7; i++) {
            if (common.Player[i].PlayerST == 1) {
                pno = i;
            }
        }
        if (pno == 255) {
            return -1;
        }
    }
    common.Player[pno].DriverDistance += y;
    common.Player[pno].DriverNum++;
    return 0;
}

/*
================
OpeningParOnDataGet

Counts a green reached in regulation, for the same two
================
*/
char OpeningParOnDataGet(u_char p)
{
    u_char pno = 255;
    int i;

    if (p == 0) {
        pno = opPlayerNoGet();
    } else {
        for (i = 0; i < 7; i++) {
            if (common.Player[i].PlayerST == 1) {
                pno = i;
            }
        }
        if (pno == 255) {
            return -1;
        }
    }
    common.Player[pno].ParOnNum++;
    return 0;
}

/*
================
OpeningPatDataGet

Counts a putt, for the same two
================
*/
char OpeningPatDataGet(u_char p)
{
    u_char pno = 255;
    int i;

    if (p == 0) {
        pno = opPlayerNoGet();
    } else {
        for (i = 0; i < 7; i++) {
            if (common.Player[i].PlayerST == 1) {
                pno = i;
            }
        }
        if (pno == 255) {
            return -1;
        }
    }
    common.Player[pno].PatNum++;

    return 0;
}

/*
================
OpeningJyukuExpUpChk
================
*/
u_char OpeningJyukuExpUpChk(void)
{
    return JyukuExpUpSw;
}

/*
================
OpeningJyukuExpUpSwInit
================
*/
void OpeningJyukuExpUpSwInit(void)
{
    JyukuExpUpSw = 0;
}

/*
================
GameVGet
================
*/
u_char GameVGet(void)
{
    return common.gameMode;
}

/*
================
PlayCourseGet
================
*/
u_char PlayCourseGet(void)
{
    return playcourseno;
}

/*
================
PlayCourseSet
================
*/
void PlayCourseSet(u_char no)
{
    playcourseno = no;
}
