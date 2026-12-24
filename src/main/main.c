// main.c -- the game program: checks what the opening program left in GLB_common, starts the modules, and runs the game frame by
// frame
//
// Some names in GLB_common are Japanese: Soshitsu is a player's talent for a kind of shot, JyukuExp his practice in it from 0 to
// 100, tokui_club the clubs he is good with. PlayerST is 0 for a person, 1 for the computer, and 2 for a player who isn't in the
// game.

// RULE-EXCEPTION: R25, the original called SPR_InitMdul without a prototype: playmain passes integers in integer registers, and
// the function takes floats. functions.h has a prototype, so the function gets another name while the headers are read
#define SPR_InitMdul SPR_InitMdul_with_prototype
#include "common.h"
#undef SPR_InitMdul

static void main_ExitAll(void);
static void main_WriteCommonData(void);

static GlbCommon main_common_buff;    // unused in the original as well: the debug info lists it
static RwTexDictionary *main_tex_dic;
static int main_vout_handler_id;
static int main_vout_enable_backup;

/*
================
playmain

The main loop runs until GAME_Exec asks for the end. A frame takes two vertical blanks at least
================
*/
void playmain(void)
{
    static RwRGBA col = { 60, 60, 60, 255 };
    RwCamera *camera;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int step = 0;    // never used
    int mode;    // unused as well
    int res;
    static int init_flag;
    static unsigned int old_v;

    GLB_common = (GlbCommon *) MAGSYS_GetCommonBuf();
    printf("main:GlbCommon:%x,Player:%x,NpcPlayer:%x,shuhenData:%x,plyr.points:%x,Player.pd.PlayerHole:%x,"
            "Player.pd.Fade:%x,parent:[%x,%d]\n",
            GLB_common, GLB_common->Player, GLB_common->NpcPlayer, GLB_common->shuhenData, &GLB_common->Player[0].Points,
            &GLB_common->Player[0].Points, &GLB_common->Player[0].Fade, &GLB_common->ParentProgram, GLB_common->ParentProgram);

    DBG_SetErrCbFunc(NULL);
    MEM_Init();

    main_CheckCommon();

    main_InitGlb();
    main_InitRw();
    sceGsSyncVCallback(main_vin_func);
    i = MEM_SetType(MAGSYS_MEMTYPE_DBG_FONT);
    DBG_FontInitialize(NULL);
    MEM_SetType(i);

    TSK_InitMdul();
    IPT_InitMdul(1);
    main_vout_handler_id = AddIntcHandler(3, main_vout_func, -1);    // 3: the end of the vertical blank
    main_vout_enable_backup = EnableIntc(3);
    UTL_InitMdul(320.0f, 224.0f);
    LGT_InitMdul();
    i = MEM_SetType(MAGSYS_MEMTYPE_CAM);
    CAM_InitMdul(GLB_world, 2, 640, 448);
    DBG_SetErrCbFunc(UTL_DispErrFunc);
    MEM_SetType(i);
    SPR_InitMdul(320, 224);    // BUG: the numbers don't arrive, see spr.c
    MAGSYS_ReadDummyFile("cdrom0:/dummy.bmp");
    TEX_InitMdul();
    RND_Init(0, GLB_common->randSeed);

    GSND_InitData(0);
    init_flag = 0;
    old_v = 0;

    while (1) {
        DBG_TimeStart(0);
        DBG_TimeStart(1);
        IPT_Exec();
        res = GAME_Exec(&init_flag);
        if (res) {
            break;
        }
        TSK_Exec(0);
        TSK_Exec(-1);
        GSND_Manage();
        RND_Generate(0);
        DBG_TimeEnd(1);

        UTL_WaitVSync(1);

        // a frame that was ready in time waits for one more
        if (old_v + 1 == GLB_v_cnt) {
            UTL_WaitVSync(1);
        }

        DBG_TimeEnd(0);
        old_v = GLB_v_cnt;
    }
    main_ExitAll();
}

/*
================
main_ExitAll

Ends what playmain started, and has the opening program run next
================
*/
static void main_ExitAll(void)
{
    int n;
    int err;

    if (main_vout_enable_backup) {
        DisableIntc(3);
    }
    if (main_vout_handler_id >= 0) {
        err = RemoveIntcHandler(3, main_vout_handler_id);
        if (err < 0) {
            // nothing under this test in the release
        }
    }

    CAM_TermMdul();
    LGT_TermMdul();
    main_WriteCommonData();
    DBG_FontFinalize(NULL);
    RwTexDictionaryDestroy(main_tex_dic);
    RWEnd();
    n = MEM_FreeAll(-1, -1);
    if (n > 0) {
        printf("\n++++ Malloc remain (%d)\n", n);
    }
    MEM_Init();
    SetExecModule(1);
}

/*
================
main_WriteCommonData

Does nothing in the release
================
*/
static void main_WriteCommonData(void)
{
}

/*
================
main_InitGlb

NOTE: main_CheckCommon has just set randSeed to 0, so the random numbers are the same each time
================
*/
void main_InitGlb(void)
{
    srand(GLB_common->randSeed % 20);
    GLB_common->randSeed = rand();
    GLB_v_cnt = 0;
}

/*
================
main_CheckCommonWarning

Does nothing in the release
================
*/
void main_CheckCommonWarning(void)
{
}

/*
================
main_CheckCommonPlayer

Checks the data of a player who is in the game, and puts most of what is wrong in order.
BUG: some prints have %f for an integer
================
*/
void main_CheckCommonPlayer(PlayerData *pd, int no)
{
    int i;
    float jyukuren;
    // unused in the original as well: the debug info lists it
    static char *name[7] = { "アラシ", "シンゴ", "レイコ", "リキヤ", "カンゾウ", "リリィ", "ウォーレン" };

    if (pd->PlayerST == 2) {
        return;
    }

    pd->no = no;

    if (pd->Status > PLYR_HOLE_EXIST) {
        main_CheckCommonWarning();
        printf("commonPlayer:Status ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Status);
        pd->Status = PLYR_HOLE_EXIST;
    }
    if (pd->Ope_Method > PRIM_ITEM_COM) {
        main_CheckCommonWarning();
        printf("commonPlayer:Ope_Method ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Ope_Method);
        pd->Ope_Method = PRIM_ITEM_CON1;
    }

    for (i = 0; i < 13; i++) {
        if (pd->strName[i] == '\0') {
            break;
        }
    }
    if (i == 13) {
        main_CheckCommonWarning();
        printf("commonPlayer:Name ,%sError!!!!!!!!!!!!!!!!!!!!\n", pd->strName);
        pd->strName[0] = '\0';
    }

    if (pd->PlayerType > GOLF_PLAYER_WARREN) {
        main_CheckCommonWarning();
        printf("commonPlayer:PlayerType ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->PlayerType);
    }
    // BUG: always, not only when it is wrong, so all players share the club bonuses of Kanzo
    pd->PlayerType = GOLF_PLAYER_KANZO;

    if (pd->Straight.JyukuExp < 0.0f || pd->Straight.JyukuExp > 100.0f) {
        main_CheckCommonWarning();
        printf("commonPlayer:JyukuExpStraight ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Straight.JyukuExp);
        pd->Straight.JyukuExp = 0.0f;
    }

    if (pd->Straight.Soshitsu < 10 || pd->Straight.Soshitsu > 50) {
        main_CheckCommonWarning();
        printf("commonPlayer:SoshitsuStraight ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Straight.Soshitsu);
        pd->Straight.Soshitsu = 10;
    }
    if (pd->Draw.JyukuExp < 0.0f || pd->Draw.JyukuExp > 100.0f) {
        printf("commonPlayer:JyukuExpDraw ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Draw.JyukuExp);
        pd->Draw.JyukuExp = 0.0f;
        main_CheckCommonWarning();
    }
    if (pd->Draw.Soshitsu < 10 || pd->Draw.Soshitsu > 50) {
        printf("commonPlayer:SoshitsuDraw ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Draw.Soshitsu);
        pd->Draw.Soshitsu = 0;
        main_CheckCommonWarning();
    }

    if (pd->Fade.JyukuExp < 0.0f || pd->Fade.JyukuExp > 100.0f) {
        main_CheckCommonWarning();
        printf("commonPlayer:JyukuExp ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Fade.JyukuExp);
        pd->Fade.JyukuExp = 0.0f;
    }
    if (pd->Fade.Soshitsu < 10 || pd->Fade.Soshitsu > 50) {
        printf("commonPlayer:SoshitsuFade ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Fade.Soshitsu);
        pd->Fade.Soshitsu = 0;
        main_CheckCommonWarning();
    }

    if (pd->High.JyukuExp < 0.0f || pd->High.JyukuExp > 100.0f) {
        main_CheckCommonWarning();
        printf("commonPlayer:JyukuExp ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->High.JyukuExp);
        pd->High.JyukuExp = 0.0f;
    }
    if (pd->High.Soshitsu < 10 || pd->High.Soshitsu > 50) {
        printf("commonPlayer:SoshitsuHigh ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->High.Soshitsu);
        pd->High.Soshitsu = 0;
        main_CheckCommonWarning();
    }

    if (pd->Low.JyukuExp < 0.0f || pd->Low.JyukuExp > 100.0f) {
        main_CheckCommonWarning();
        printf("commonPlayer:JyukuExp ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Low.JyukuExp);
        pd->Low.JyukuExp = 0.0f;
    }
    if (pd->Low.Soshitsu < 10 || pd->Low.Soshitsu > 50) {
        printf("commonPlayer:SoshitsuLow ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->Low.Soshitsu);
        pd->Low.Soshitsu = 0;
        main_CheckCommonWarning();
    }
    for (i = 0; i < CLUB_MAX; i++) {
        pd->HavingClub[i] = 1;
    }

    pd->Points = 0;
    pd->Oner = 0;

    pd->PlayerHole = 0;

    if (pd->AllJapanPrize > 10000000) {
        main_CheckCommonWarning();
    }
    if (pd->AllWorldPrize > 10000000) {
        main_CheckCommonWarning();
    }

    if (pd->YearJapanPrize > 10000000) {
        main_CheckCommonWarning();
    }
    if (pd->YearWorldPrize > 10000000) {
        main_CheckCommonWarning();
    }

    if (pd->AllWinNum > 100000) {
        main_CheckCommonWarning();
    }
    if (pd->WinNum > 12) {
        main_CheckCommonWarning();
    }

    if (pd->GameNum > 12) {
        main_CheckCommonWarning();
    }

    if (pd->AllGameNum > 100000) {
        main_CheckCommonWarning();
    }

    if (pd->NpcPoint.level < 10 || pd->NpcPoint.level > 22) {
        printf("commonPlayer:NpcPoint.level ,%fError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.level);
        pd->NpcPoint.level = 22;
        main_CheckCommonWarning();
    }
    for (i = 0; i < 3; i++) {
        if (pd->NpcPoint.course[i] < 0 || pd->NpcPoint.course[i] > 1) {
            printf("commonPlayer:NpcPoint.course ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.course[i]);
            main_CheckCommonWarning();
            pd->NpcPoint.course[i] = 1;
        }
    }
    if (pd->NpcPoint.biggame < 0 || pd->NpcPoint.biggame > 1) {
        main_CheckCommonWarning();
        printf("commonPlayer:NpcPoint.biggame ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.biggame);
        pd->NpcPoint.biggame = 1;
    }

    if (pd->NpcPoint.tokui_club < 1 || pd->NpcPoint.tokui_club > 3) {
        printf("commonPlayer:tokui_club ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.tokui_club);
        pd->NpcPoint.tokui_club = 1;
        main_CheckCommonWarning();
    }
    if (pd->Rank > PLAYER_RANK_WPRO) {
        printf("commonPlayer:Rank ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Rank);
        pd->Rank = PLAYER_RANK_KEN;
        main_CheckCommonWarning();
    }

    if (pd->PlayerST > 2) {
        printf("commonPlayer:PlayerST ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->PlayerST);
        main_CheckCommonWarning();
    }

    for (i = 0; i < 21; i++) {
        if (pd->Score[i] < -1 || pd->Score[i] > 100) {
            printf("commonPlayer:Score ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Score[i]);
            pd->Score[i] = -1;
            main_CheckCommonWarning();
        }
    }
    for (i = 0; i < 18; i++) {
        if (pd->UpDown[i] < -1 || pd->UpDown[i] > 1) {
            printf("commonPlayer:UpDown ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->UpDown[i]);
            main_CheckCommonWarning();
        }
    }

    if (pd->Holenum > 100) {
        printf("commonPlayer:Holenum ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Holenum);

        pd->Holenum = 0;
        main_CheckCommonWarning();
    }

    if (GLB_common->gameMode) {
        switch (GLB_common->course) {
        case 1:
            jyukuren = 30.0f;
            break;
        case 2:
            jyukuren = 40.0f;
            break;
        default:
            jyukuren = 20.0f;
            break;
        }

        pd->Straight.JyukuExp = jyukuren;
        pd->Fade.JyukuExp = jyukuren;
        pd->Draw.JyukuExp = jyukuren;
        pd->High.JyukuExp = jyukuren;
        pd->Low.JyukuExp = jyukuren;
    }
}

/*
================
main_CheckCommonNpc

Checks the data of one of the 60 computer players. no is his number in GLB_common
================
*/
void main_CheckCommonNpc(NpcPlayer *pd, int no)
{
    int i;

    for (i = 0; i < 13; i++) {
        if (pd->strName[i] == '\0') {
            break;
        }
    }
    if (i == 13) {
        printf("commonNPC: ,%sError!!!!!!!!!!!!!!!!!!!!\n", pd->strName);
        pd->strName[0] = '\0';
        main_CheckCommonWarning();
    }

    for (i = 0; i < 21; i++) {
        if (pd->Score[i] < -1 || pd->Score[i] > 100) {
            printf("commonNPC:Score ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->Score);    // BUG: the address, not pd->Score[i]
            main_CheckCommonWarning();
            pd->Score[i] = -1;
        }
    }
    if (pd->group < -1 || pd->group > 5) {
        printf("commonNPC:group ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->group);
        pd->group = no / 2;
        main_CheckCommonWarning();
    }
    if (pd->NpcPoint.level < 10 || pd->NpcPoint.level > 22) {
        printf("commonNPC:level ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.level);

        main_CheckCommonWarning();
    }
    for (i = 0; i < 3; i++) {
        if (pd->NpcPoint.course[i] < 0 || pd->NpcPoint.course[i] > 1) {
            printf("commonNPCPlayer:NpcPoint.course ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.course[i]);
            main_CheckCommonWarning();
            pd->NpcPoint.course[i] = 1;
        }
    }
    if (pd->NpcPoint.biggame < 0 || pd->NpcPoint.biggame > 1) {
        main_CheckCommonWarning();
        printf("commonNPCPlayer:NpcPoint.biggame ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.biggame);
        pd->NpcPoint.biggame = 1;
    }

    if (pd->NpcPoint.tokui_club < 1 || pd->NpcPoint.tokui_club > 3) {
        printf("commonNPCPlayer:tokui_club ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->NpcPoint.tokui_club);
        pd->NpcPoint.tokui_club = 1;
        main_CheckCommonWarning();
    }

    if (pd->curHole) {
        printf("commonNPCPlayer:curHole ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->curHole);
        main_CheckCommonWarning();
        pd->curHole = 0;
    }
    if (pd->newRank > 10) {
        main_CheckCommonWarning();
        printf("commonNPCPlayer:newRank ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->newRank);
        pd->newRank = 0;
    }
    if (pd->oldRank > 10) {
        printf("commonNPCPlayer:oldRank ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->oldRank);
        main_CheckCommonWarning();
        pd->oldRank = 0;
    }

    for (i = 0; i < 18; i++) {
        if (pd->totalScore[i]) {
            main_CheckCommonWarning();
            printf("commonNPCPlayer:totalScore ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->totalScore[i]);
            pd->totalScore[i] = 0;
        }
    }

    if (pd->rankInfo) {
        printf("commonNPCPlayer:rankInfo ,%dError!!!!!!!!!!!!!!!!!!!!\n", pd->rankInfo);
        pd->rankInfo = 0;
        main_CheckCommonWarning();
    }
}

/*
================
main_CheckCommon

Checks GLB_common. Only what belongs to a player is put in order; the rest is left as it is
================
*/
void main_CheckCommon(void)
{
    int i;

    GLB_common->course = GLB_common->PlayerCourse - 1;

    GLB_common->randSeed = 0;
    if (GLB_common->Option_Inf.Stereo_flg < 0 || GLB_common->Option_Inf.Stereo_flg > 1) {
        main_CheckCommonWarning();
    }

    if (GLB_common->SaveModule < 0 || GLB_common->SaveModule > 2) {
        main_CheckCommonWarning();
    }

    if (GLB_common->nMonth < 0 || GLB_common->nMonth > 11) {
        main_CheckCommonWarning();
    }

    if (GLB_common->nDate < 0 || GLB_common->nDate > 30) {
        main_CheckCommonWarning();
        printf("common:nDateError!!!!!!!!!!!!!!!!\n");
    }
    if (GLB_common->nDay < 0 || GLB_common->nDay > 6) {
        printf("common:nDayError!!!!!!!!!!!!!!!!\n");
    }

    if (GLB_common->PlayerCourse < 1 || GLB_common->PlayerCourse > 3) {
        main_CheckCommonWarning();
    }

    if (GLB_common->nYear < 2000 || GLB_common->nYear > 2999) {
        main_CheckCommonWarning();
    }

    for (i = 0; i < GOLF_PLAYER_MAX; i++) {
        main_CheckCommonPlayer(&GLB_common->Player[i], i);
    }
    for (i = 0; i < 60; i++) {
        main_CheckCommonNpc(&GLB_common->NpcPlayer[i], i);
    }

    if (GLB_common->ParentProgram != PARENT_OPENING) {
        main_CheckCommonWarning();
    }

    if (GLB_common->gameMode < 0 || GLB_common->gameMode > GAMEV_PLAYDEMO) {
        main_CheckCommonWarning();
    }

    for (i = 0; i < 31; i++) {
        if (GLB_common->strName[i] == '\0') {
            break;
        }
    }
    if (i == 31) {
        GLB_common->strName[i] = '\0';
        main_CheckCommonWarning();
    }

    if (GLB_common->money > 10000000000L) {
        main_CheckCommonWarning();
    }

    if (GLB_common->opJobMode == OPJOBMODE_FIRST || GLB_common->opJobMode > OPJOBMODE_TOUR_RET) {
        main_CheckCommonWarning();
    }
}

/*
================
main_InitCommon

Fills GLB_common for a game without the opening program. Nothing calls it
================
*/
void main_InitCommon(void)
{
    int i;

    GLB_common->randSeed = 0;
    GLB_common->Option_Inf.Stereo_flg = 1;
    GLB_common->SaveModule = 2;
    GLB_common->weather = WEATHER_SUNNY;
    GLB_common->nMonth = 0;
    GLB_common->nDate = 0;
    GLB_common->nDay = 0;
    GLB_common->PlayerCourse = 0;

    GLB_common->course = 0;

    GLB_common->nYear = 2000;
    for (i = 0; i < GOLF_PLAYER_MAX; i++) {
        main_InitCommonPlayer(&GLB_common->Player[i], i);
    }
    for (i = 0; i < 60; i++) {
        main_InitCommonNpc(&GLB_common->NpcPlayer[i], i);
    }

    GLB_common->ParentProgram = PARENT_OPENING;
    GLB_common->argument[0] = '\0';

    GLB_common->gameMode = GAMEV_TOUR;

    strcpy(GLB_common->strName, "プロテスト");
    GLB_common->money = 10000;
}

/*
================
main_InitCommonPlayer
================
*/
void main_InitCommonPlayer(PlayerData *pd, int no)
{
    float jyukuren;
    static char *name[7] =
            { "アラシ", "シンゴ", "レイコ", "リキヤ", "カンゾウ", "リリィ", "ウォーレン" };
    static int initDataSoshitsu[7][5] = {
        { 10, 50, 15, 35, 10 },
        { 25, 15, 20, 25, 40 },
        { 40, 15, 25, 20, 15 },
        { 25, 40, 25, 50, 10 },
        { 25, 5, 45, 20, 40 },
        { 45, 20, 25, 20, 25 },
        { 40, 10, 50, 50, 15 }
    };
    int i;

    pd->no = no;
    pd->Status = PLYR_HOLE_EXIST;
    pd->Ope_Method = PRIM_ITEM_CON1;
    strcpy(pd->strName, name[no]);
    pd->PlayerType = GOLF_PLAYER_ARASHI;
    pd->Straight.Soshitsu = initDataSoshitsu[no][0];
    pd->Draw.Soshitsu = initDataSoshitsu[no][1];
    pd->Fade.Soshitsu = initDataSoshitsu[no][2];
    pd->High.Soshitsu = initDataSoshitsu[no][3];
    pd->Low.Soshitsu = initDataSoshitsu[no][4];

    switch (GLB_common->course) {
    case 1:
        jyukuren = 30.0f;
        break;
    case 2:
        jyukuren = 40.0f;
        break;
    default:
        jyukuren = 20.0f;
        break;
    }

    pd->Straight.JyukuExp = jyukuren;
    pd->Fade.JyukuExp = jyukuren;
    pd->Draw.JyukuExp = jyukuren;
    pd->High.JyukuExp = jyukuren;
    pd->Low.JyukuExp = jyukuren;

    for (i = 0; i < CLUB_MAX; i++) {
        pd->HavingClub[i] = 1;
    }
    pd->Points = 0;
    pd->Oner = 0;
    pd->PlayerHole = 0;

    pd->AllJapanPrize = 0;
    pd->AllWorldPrize = 0;
    pd->YearJapanPrize = 0;
    pd->YearWorldPrize = 0;
    pd->AllWinNum = 0;
    pd->WinNum = 0;
    pd->GameNum = 0;
    pd->AllGameNum = 0;
    pd->DriverDistance = 0;

    pd->NpcPoint.level = 0;
    pd->NpcPoint.course[0] = 0;
    pd->NpcPoint.course[1] = 0;
    pd->NpcPoint.course[2] = 0;
    pd->NpcPoint.biggame = 0;
    pd->NpcPoint.tokui_club = 1;
    pd->Rank = PLAYER_RANK_KEN;
    pd->RankUpCnt = 0;

    pd->PlayerST = no ? 2 : 0;

    for (i = 0; i < 21; i++) {
        pd->Score[i] = -1;
    }
    for (i = 0; i < 18; i++) {
        pd->UpDown[i] = 0;
    }
    pd->Shotnum = 0;
    pd->PatNum = 0;
    pd->ShotPatnum = 0;
    pd->DriverNum = 0;
    pd->Holenum = 0;
    pd->ParOnNum = 0;
    pd->GoodShotNum = 0;
    pd->EagleNum = 0;
    pd->BdNum = 0;
    pd->ParNum = 0;
    pd->BogieNum = 0;
    pd->DBogieNum = 0;
    pd->BadShotNum = 0;
}

/*
================
main_InitCommonNpc
================
*/
void main_InitCommonNpc(NpcPlayer *pd, int no)
{
    static const NpcInitData npc[60] = {
        { "ウイッス", 22, 0, 1, 1, 1, 3 },
        { "ガルジオ", 20, 1, 0, 0, 1, 3 },
        { "スチュワード", 20, 1, 0, 1, 1, 1 },
        { "デバル", 20, 1, 1, 0, 0, 2 },
        { "アーニング", 19, 0, 1, 0, 0, 1 },
        { "オマエラ", 19, 1, 1, 1, 1, 1 },
        { "ラブ", 19, 1, 0, 1, 1, 1 },
        { "イエスマン", 18, 1, 1, 0, 0, 1 },
        { "ゲーセン", 18, 0, 1, 1, 1, 2 },
        { "モングリ", 18, 1, 1, 0, 1, 3 },
        { "レナウド", 17, 1, 1, 1, 0, 1 },
        { "トレビアン", 17, 1, 1, 1, 0, 1 },
        { "イースト", 17, 0, 0, 0, 1, 2 },
        { "ゲリプー", 16, 1, 1, 1, 1, 2 },
        { "サテン", 16, 1, 0, 1, 0, 2 },
        { "バンドベルト", 16, 0, 1, 1, 0, 3 },
        { "ローリング", 15, 0, 1, 0, 1, 1 },
        { "ヒメデス", 15, 1, 0, 0, 0, 1 },
        { "オッサン", 15, 0, 0, 1, 0, 2 },
        { "ニラクシー", 14, 1, 1, 1, 0, 2 },
        { "チョンボ", 20, 1, 0, 0, 1, 1 },
        { "ナオ", 20, 1, 1, 0, 1, 1 },
        { "アヤ", 19, 1, 1, 1, 1, 3 },
        { "ツヨシ", 19, 1, 1, 0, 0, 3 },
        { "アカギ", 18, 1, 0, 1, 1, 2 },
        { "ビンゴ", 18, 0, 1, 1, 0, 1 },
        { "デイヴ", 17, 1, 1, 1, 0, 2 },
        { "ミドリ", 17, 0, 1, 0, 0, 3 },
        { "カズ", 16, 0, 0, 0, 1, 3 },
        { "アキ", 16, 0, 0, 1, 0, 3 },
        { "タニブチ", 15, 1, 0, 1, 0, 1 },
        { "ヨーコ", 15, 1, 0, 1, 1, 3 },
        { "リョーケン", 14, 0, 1, 0, 0, 3 },
        { "コヤマ", 14, 0, 0, 0, 0, 2 },
        { "タイチ", 13, 1, 1, 0, 1, 1 },
        { "ハラヘッタ", 13, 0, 1, 0, 0, 1 },
        { "ヒガシ", 12, 0, 1, 0, 0, 2 },
        { "ヒガチャン", 12, 1, 0, 0, 0, 1 },
        { "マル", 11, 0, 0, 1, 0, 2 },
        { "カームラ", 11, 1, 0, 0, 0, 2 },
        { "ジェッツ", 15, 1, 1, 1, 0, 1 },
        { "ヒデ", 15, 0, 0, 1, 0, 1 },
        { "クサハラ", 14, 1, 1, 0, 0, 2 },
        { "メシツカイ", 14, 0, 0, 0, 0, 1 },
        { "コンラン", 14, 0, 0, 0, 0, 1 },
        { "ガセ", 13, 1, 0, 0, 0, 2 },
        { "ケーイチ", 13, 0, 0, 0, 0, 1 },
        { "ヨッコン", 13, 0, 0, 1, 0, 3 },
        { "サト", 12, 1, 0, 0, 0, 1 },
        { "フドン", 12, 1, 0, 0, 0, 1 },
        { "バトミントン", 12, 0, 0, 0, 0, 2 },
        { "チャント", 12, 1, 0, 0, 0, 2 },
        { "カヅナリ", 12, 0, 0, 0, 0, 1 },
        { "タカ", 11, 0, 0, 0, 0, 2 },
        { "ヒロフミ", 11, 1, 0, 0, 0, 3 },
        { "エイヂ", 11, 0, 0, 0, 0, 1 },
        { "ポパーイ", 11, 1, 0, 1, 0, 1 },
        { "イタッ", 10, 0, 1, 0, 0, 2 },
        { "ノブロー", 10, 0, 0, 0, 0, 1 },
        { "キム", 10, 1, 0, 0, 0, 3 }
    };
    int i;

    strcpy(pd->strName, npc[no].strName);
    for (i = 0; i < 21; i++) {
        pd->Score[i] = 0;
    }
    pd->group = -1;
    pd->NpcPoint.level = npc[no].level;
    pd->NpcPoint.course[0] = npc[no].cur1;
    pd->NpcPoint.course[1] = npc[no].cur2;
    pd->NpcPoint.course[2] = npc[no].cur3;
    pd->NpcPoint.biggame = npc[no].biggame;
    pd->NpcPoint.tokui_club = npc[no].tokui_club;
    pd->AllJapanPrize = 0;
    pd->AllWorldPrize = 0;
    pd->YearJapanPrize = 0;
    pd->YearWorldPrize = 0;
    pd->AllWinNum = 0;
    pd->WinNum = 0;
    pd->GameNum = 0;
    pd->AllGameNum = 0;
    pd->ShotPatnum = 0;
    pd->DriverDistance = 0;
    pd->NowPlay = PLYR_TOUR_NONE;
    pd->GoodShotNum = 0;
    pd->EagleNum = 0;
    pd->BdNum = 0;
    pd->ParNum = 0;
    pd->BogieNum = 0;
    pd->DBogieNum = 0;
    pd->BadShotNum = 0;
    pd->DriverNum = 0;

    pd->curHole = 0;
    pd->newRank = 0;
    pd->oldRank = 0;
    for (i = 0; i < 18; i++) {
        pd->totalScore[i] = 0;
    }
    pd->curScore = 0;
    pd->rankInfo = 0;
}

/*
================
main_InitRw
================
*/
void main_InitRw(void)
{
    RwBBox bbox;
    RwVideoMode info;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;    // unused as well
    int mt;

    mt = MEM_SetType(MAGSYS_MEMTYPE_RW_INIT);
    RWInit();

    bbox.inf.x = bbox.inf.y = bbox.inf.z = -10000.0f;
    bbox.sup.x = bbox.sup.y = bbox.sup.z = 10000.0f;
    MEM_SetType(MAGSYS_MEMTYPE_FIRST_WORLD);
    GLB_world = RpWorldCreate(&bbox);

    main_tex_dic = RwTexDictionaryCreate();
    RwTexDictionarySetCurrent(main_tex_dic);
    MEM_SetType(mt);
}

/*
================
main_vin_func

Called at the start of every vertical blank
================
*/
int main_vin_func(int arg)
{
    GLB_v_cnt++;
    return 0;
}

/*
================
main_vout_func

Interrupt handler for the end of the vertical blank
================
*/
int main_vout_func(int ca)
{
    IPT_VBlankExec();
    ExitHandler();
    return 0;
}
