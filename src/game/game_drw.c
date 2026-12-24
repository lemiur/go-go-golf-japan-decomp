// game_drw.c -- draws a hole: the players, clubs, balls and lights, and loads what they need
//
// game_DrwInit loads one part a frame, by drw_init_stat, until that is GAME_DRW_INIT_STAT_END. game_DrwExec then draws every frame.
// A player has three models in the object table of anm/anm.c: his own at pd->no, the shadow at pd->no + 16 and at
// pd->no + 8 a transparent one that shows the swing to come. The clubs have the same three.
// game->phase is the phase of game.c. The player aims in GAME_PHASE_BALL_IMAGE, and the ball moves in GAME_PHASE_BALL_OUT.

#include "common.h"

// how a club lies in the hand, for each player and kind of motion. Only game_DrwClubAdjParam reads it
GameClubAdj club_adj[7][10] = {
    {
        { { 0.0984f, -0.008f, 0.0869f }, { -1.0f, 17.0f, 117.0f } },
        { { 0.0892f, -0.004f, 0.0715f }, { -1.0f, 10.0f, 116.0f } },
        { { 0.1053f, 0.0029f, 0.092f }, { -1.0f, 21.0f, 116.0f } },
        { { 0.0556f, -0.003f, 0.0599f }, { -7.0f, 14.0f, 114.0f } },
        { { 0.0f, -0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.113f, -0.0066f, 0.1104f }, { 0.0f, 15.0f, 96.0f } },
        { { 0.115f, -0.0062f, 0.0497f }, { -5.0f, 15.0f, 120.0f } },
        { { 0.1331f, -0.0534f, 0.0617f }, { -2.0f, 18.0f, 115.0f } },
        { { 0.0804f, -0.013f, 0.0485f }, { -9.0f, 14.0f, 118.0f } },
        { { 0.0677f, -0.0038f, 0.0662f }, { 2.0f, -3.0f, 118.0f } }
    },
    {
        { { 0.1179f, 0.0051f, 0.0902f }, { -4.0f, 18.0f, 124.0f } },
        { { 0.1025f, -0.0035f, 0.0668f }, { -2.0f, 20.0f, 113.0f } },
        { { 0.1248f, 0.0186f, 0.0605f }, { -19.0f, 42.0f, 112.0f } },
        { { 0.0904f, 0.0123f, 0.0835f }, { -11.0f, 15.0f, 111.0f } },
        { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.1039f, 0.0439f, -0.026f }, { -35.0f, 145.0f, -33.0f } },
        { { 0.0998f, 0.01f, 0.0389f }, { -2.0f, 21.0f, 112.0f } },
        { { 0.1124f, 0.011f, 0.0815f }, { -4.0f, 19.0f, 101.0f } },
        { { 0.085f, -0.0082f, -0.05f }, { -12.0f, 16.0f, 107.0f } },
        { { 0.0893f, 0.039f, -0.0423f }, { -56.0f, -174.0f, -74.0f } }
    },
    {
        { { 0.1111f, 0.0004f, 0.0725f }, { 3.0f, 20.0f, 133.0f } },
        { { 0.1144f, -0.0254f, 0.0897f }, { -10.0f, 32.0f, 112.0f } },
        { { 0.0991f, 0.0234f, 0.0777f }, { -7.0f, -19.0f, 117.0f } },
        { { 0.1066f, 0.0283f, 0.1002f }, { -7.0f, 11.0f, 99.0f } },
        { { 0.0f, -0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.1165f, 0.0123f, 0.1283f }, { -4.0f, 20.0f, 103.0f } },
        { { 0.00872f, 0.0048f, 0.0191f }, { -3.0f, 19.0f, 101.0f } },
        { { 0.0889f, 0.0233f, 0.0406f }, { -0.0f, 21.0f, 109.0f } },
        { { 0.0732f, 0.0059f, 0.0201f }, { 8.0f, 17.0f, 100.0f } },
        { { 0.0694f, 0.0237f, 0.0955f }, { 7.0f, -1.0f, 107.0f } }
    },
    {
        { { 0.0984f, -0.008f, 0.0869f }, { -1.0f, 17.0f, 117.0f } },
        { { 0.0892f, -0.004f, 0.0715f }, { -1.0f, 10.0f, 116.0f } },
        { { 0.1053f, 0.0029f, 0.092f }, { -1.0f, 21.0f, 116.0f } },
        { { 0.0556f, -0.003f, 0.0599f }, { -7.0f, 14.0f, 114.0f } },
        { { 0.0f, -0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.113f, -0.0066f, 0.1104f }, { 0.0f, 15.0f, 96.0f } },
        { { 0.115f, -0.0062f, 0.0497f }, { -5.0f, 15.0f, 120.0f } },
        { { 0.1331f, -0.0534f, 0.0617f }, { -2.0f, 18.0f, 115.0f } },
        { { 0.0804f, -0.013f, 0.0485f }, { -9.0f, 14.0f, 118.0f } },
        { { 0.0677f, -0.0038f, 0.0662f }, { 2.0f, -3.0f, 118.0f } }
    },
    {
        { { 0.0984f, -0.008f, 0.0869f }, { -1.0f, 17.0f, 117.0f } },
        { { 0.0892f, -0.004f, 0.0715f }, { -1.0f, 10.0f, 116.0f } },
        { { 0.1053f, 0.0029f, 0.092f }, { -1.0f, 21.0f, 116.0f } },
        { { 0.0556f, -0.003f, 0.0599f }, { -7.0f, 14.0f, 114.0f } },
        { { 0.0f, -0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.113f, -0.0066f, 0.1104f }, { 0.0f, 15.0f, 96.0f } },
        { { 0.115f, -0.0062f, 0.0497f }, { -5.0f, 15.0f, 120.0f } },
        { { 0.1331f, -0.0534f, 0.0617f }, { -2.0f, 18.0f, 115.0f } },
        { { 0.0804f, -0.013f, 0.0485f }, { -9.0f, 14.0f, 118.0f } },
        { { 0.0677f, -0.0038f, 0.0662f }, { 2.0f, -3.0f, 118.0f } }
    },
    {
        { { 0.1111f, 0.0004f, 0.0725f }, { 3.0f, 20.0f, 133.0f } },
        { { 0.1144f, -0.0254f, 0.0897f }, { -10.0f, 32.0f, 112.0f } },
        { { 0.0991f, 0.0234f, 0.0777f }, { -7.0f, -19.0f, 117.0f } },
        { { 0.1066f, 0.0283f, 0.1002f }, { -7.0f, 11.0f, 99.0f } },
        { { 0.0f, -0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.1165f, 0.0123f, 0.1283f }, { -4.0f, 20.0f, 103.0f } },
        { { 0.00872f, 0.0048f, 0.0191f }, { -3.0f, 19.0f, 101.0f } },
        { { 0.0889f, 0.0233f, 0.0406f }, { -0.0f, 21.0f, 109.0f } },
        { { 0.0732f, 0.0059f, 0.0201f }, { 8.0f, 17.0f, 100.0f } },
        { { 0.0694f, 0.0237f, 0.0955f }, { 7.0f, -1.0f, 107.0f } }
    },
    {
        { { 0.1179f, 0.0051f, 0.0902f }, { -4.0f, 18.0f, 124.0f } },
        { { 0.1025f, -0.0035f, 0.0668f }, { -2.0f, 20.0f, 113.0f } },
        { { 0.1248f, 0.0186f, 0.0605f }, { -19.0f, 42.0f, 112.0f } },
        { { 0.0904f, 0.0123f, 0.0835f }, { -11.0f, 15.0f, 111.0f } },
        { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 0.1039f, 0.0439f, -0.026f }, { -35.0f, 145.0f, -33.0f } },
        { { 0.0998f, 0.01f, 0.0389f }, { -2.0f, 21.0f, 112.0f } },
        { { 0.1124f, 0.011f, 0.0815f }, { -4.0f, 19.0f, 101.0f } },
        { { 0.085f, -0.0082f, -0.05f }, { -12.0f, 16.0f, 107.0f } },
        { { 0.0893f, 0.039f, -0.0423f }, { -56.0f, -174.0f, -74.0f } }
    }
};
GameClubAdj club_adj2[7][10];    // the same for tests: all 0, and game->club_adjust is never set
static int tmd_top_tbl[] = { 0, 16, 8 };    // a player's three models: his own, the shadow, the transparent one
static int atomic_count = 0;
static RpClump *game_ball_clump[1][3];    // the ball's shadow, the ball from near and from far away
static RpClump *game_mark_clump[4];
static OLDBALL game_ball_ary[20];    // not used
static int opr_lgt;    // the light that game_DrwLgtInfo works on, and which of its colours
static int lgt_csr;
static RpClump *game_club_clump[3][3][14];    // by model, set and club
static RwMatrix game_mtx_buf[64];
static int game_atomic_cnt;
static int game_atomic_num;
static Cls game_drw_plyr_cls;
static Cls game_drw_ball_cls;
static RpClump *tee_peg_clump;
static MagVec ballPos[1500];    // the path of the ball for the shot as it is aimed
static RwV3d maxvec;

/*
================
game_LoadImage

Reads the 16 pictures of the balls that show the path of a shot
================
*/
void game_LoadImage(GameInfo *game)
{
    RpClump **clump_p;
    int i;
    u_long128 *pak;
    u_long128 *adr;
    RwMemory memory;
    RwStream *stream;
    MagCol col = { 255, 255, 255, 255 };

    pak = MAGSYS_GetMrgFileAdr("testcobe.pak");
    for (i = 0; i < 16; i++) {
        clump_p = &game->shot_img_clump[i];
        *clump_p = NULL;
        adr = UTL_Unpak(pak, i);
        if (!adr) {
            break;
        }
        memory.start = (RwUInt8 *) adr;
        memory.length = *((RwUInt32 *) adr - 4);
        stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
        if (stream) {
            if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
                *clump_p = RpClumpStreamRead(stream);
                UTL_ChangeColor(*clump_p, &col);
            }
        }
    }
}

/*
================
game_DrwCheckHumanGeom

For all frames under one: finds the one furthest to the side of the left hand, where the club goes
================
*/
RwFrame *game_DrwCheckHumanGeom(RwFrame *frame, void *data)
{
    RwMatrix *matrix;
    int depth;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    RwFrameForAllChildren(frame, game_DrwCheckHumanGeom, data);

    atomic_count++;

    matrix = RwFrameGetLTM(frame);
    if (maxvec.x < matrix->pos.x) {
        maxvec = matrix->pos;
        *(RwFrame **) data = frame;
    }

    return frame;
}

/*
================
game_DrwAttachChar

Reads a player's model and gets it ready for the motions
================
*/
RpClump *game_DrwAttachChar(RwMemory *mem, int bone_flag)
{
    RpClump *clump = NULL;
    RwStream *stream = NULL;
    int mt;

    mt = MEM_SetType(MAGSYS_MEMTYPE_ATTACH_CHARA);

    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, mem);
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            clump = RpClumpStreamRead(stream);
        }
        if (clump) {
            ANM_ClumpForAllFramesAddSequences(clump);
            if (bone_flag) {
                RpBoneClumpInitialize(clump);
            }
        }
        MAGSYS_RwStreamClose(stream, mem);
    }
    MEM_SetType(mt);
    return clump;
}

/*
================
game_DrwReadOneModelAndAllMotions

Reads the three models of a player from his packed file. The third is a copy of the second, whose size stays in
memory.length
================
*/
void game_DrwReadOneModelAndAllMotions(int plyr_idx, u_long128 *pak)
{
    u_long128 *addr;
    u_long128 *caddr;
    RwMemory memory;
    RpClump *clump;
    int idx;
    int mt;
    int i;
    static MagCol col_black = { 64, 64, 64, 128 };

    caddr = MEM_Alloc(MAGSYS_MEMTYPE_TRANS_MAN, -1, 0x100000);
    MEM_BlockModeStart(-1, MAGSYS_MEMTYPE_CHARA_BLOCK, 0x200000);
    addr = UTL_Unpak(pak, 1);
    for (i = 0; i < 3; i++) {
        idx = plyr_idx + tmd_top_tbl[i];
        ANM_GetHObject(idx)->Clumps = NULL;
        ANM_GetHObject(idx)->LeftHandFrame = NULL;
        clump = NULL;

        atomic_count = 0;

        if (i < 2) {
            addr = UTL_Unpak(pak, i);
            if (!addr) {
                break;
            }
            memory.start = (RwUInt8 *) addr;
            memory.length = *((RwUInt32 *) addr - 4);
        } else {
            memory.start = (RwUInt8 *) caddr;
        }
        if (i == 1) {
            // BUG: a larger file would write behind the buffer
            if (memory.length > 0x100000) {
                // nothing under this test in the release
            }
            memcpy(caddr, memory.start, memory.length);
        }

        clump = game_DrwAttachChar(&memory, TRUE);
        maxvec.x = maxvec.y = maxvec.z = -10000.0f;
        RwFrameForAllChildren(RpClumpGetFrame(clump), game_DrwCheckHumanGeom, &ANM_GetHObject(idx)->LeftHandFrame);
        if (i == 0) {
            mt = MEM_SetType(MAGSYS_MEMTYPE_CHARA_TEX_CHANGE);
            TEX_ChangeClump(clump, PLYR_GetTexConvTbl(plyr_idx));
            MEM_SetType(mt);

            MEM_SetType(MAGSYS_MEMTYPE_ANM_LIST);
            ANM_SequenceListCreate(clump, idx);
            MEM_SetType(mt);
        } else {
            if (i == 1) {
                UTL_ChangeColor(clump, &col_black);
            }
        }
        ANM_GetHObject(idx)->Clumps = clump;
    }
    MEM_BlockModeEnd();
    MEM_Free(caddr);
    if (!RpAnimClumpStartSequence(ANM_GetHObject(plyr_idx + tmd_top_tbl[1])->Clumps, "default", TRUE, 0, 0.0f)) {
        // nothing under this test in the release
    }
    if (!RpAnimClumpStartSequence(ANM_GetHObject(plyr_idx + tmd_top_tbl[2])->Clumps, "default", TRUE, 0, 0.0f)) {
        // nothing under this test in the release
    }
}

/*
================
game_LoadCharaMrg

Starts to load a player's file
================
*/
void game_LoadCharaMrg(int plyr_idx, void *buf)
{
    char name[16];
    char fname[128];

    strcpy(name, "char");
    name[4] = plyr_idx + '0';
    name[5] = '\0';
    strcpy(fname, "cdrom0:/");
    strcat(fname, name);
    strcat(fname, ".mrg");
    if (MAGSYS_LoadFile(fname, buf, 0) < 0) {
        // nothing under this test in the release
    }

    printf("loading char %d --- %x\n", plyr_idx, buf);
}

/*
================
game_DrwInitChara

Reads all players' models. While one is worked on, the next one's file is loaded into the other buffer, and at last the
file of the hole
================
*/
void game_DrwInitChara(GameInfo *game)
{
    u_long128 *addr;
    u_long128 *pak;
    u_long128 *sdw;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u_long128 *trns;    // unused as well
    int i;
    int plyr_idx;
    int num;    // unused as well
    RpClump *clump;    // unused as well
    char tmpfile[128];    // unused as well
    char tmppath[128];
    char name[16];
    TexConvTbl *tbl;
    int club_no;    // unused as well
    void *mrg_file_buf[2];
    int buf_idx;

    for (i = 0; i < 2; i++) {
        mrg_file_buf[i] = UTL_MemAlloc(-1, -1, 0x160000);
    }
    buf_idx = 0;
    game_LoadCharaMrg(game->plyr_ary[0].pd->no, mrg_file_buf[buf_idx]);
    for (i = 0; i < game->player_num; i++) {
        plyr_idx = game->plyr_ary[i].pd->no;
        while (!MAGSYS_IsLoadFileEnd()) {
            ;
        }

        MAGSYS_SetMrgFileAdr(mrg_file_buf[buf_idx]);
        tbl = PLYR_GetTexConvTbl(plyr_idx);
        TEX_ReInit();
        TEX_SetPath("cdrom0:/");
        TEX_Read(tbl, 2, 1.0f);
        UTL_InitDmyFileList(256);
        TEX_AddDmyFileList(tbl);
        UTL_SetDmyFileList();
        strcpy(name, "char");
        name[4] = plyr_idx + '0';
        name[5] = '\0';
        strcat(name, ".pak");
        pak = addr = MAGSYS_GetMrgFileAdr(name);
        MAGSYS_SetTextureAndFilePath(tmppath, ".");
        if (i < game->player_num - 1) {
            buf_idx ^= 1;
            game_LoadCharaMrg(game->plyr_ary[i + 1].pd->no, mrg_file_buf[buf_idx]);
        } else {
            game_ReadCorsMrg(game, game->hole);
            game->cors_mrg_load = 1;
        }

        game_DrwReadOneModelAndAllMotions(plyr_idx, addr);
        UTL_TermDmyFileList();
    }
    for (i = 0; i < 2; i++) {
        MEM_Free(mrg_file_buf[i]);
    }
}

/*
================
game_DrwAttachClub

Reads the model of a club. club_type is 0 for the woods, 1 for the irons and 2 for the putter
================
*/
RpClump *game_DrwAttachClub(int drw_type, int club_set_type, int club_type, RwMemory *mem)
{
    RpClump *clump;
    RwStream *stream = NULL;
    int club_no;
    int s;
    int e;
    int mt;
    static MagCol col_black = { 64, 64, 64, 128 };

    clump = NULL;
    mt = MEM_SetType(MAGSYS_MEMTYPE_ATTACH_CLUB);
    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, mem);
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            clump = RpClumpStreamRead(stream);
            if (clump) {
                if (club_type == 0) {
                    s = 0;
                    e = 3;
                } else if (club_type == 2) {
                    s = e = CLUB_PUTTER;
                } else {
                    s = 4;
                    e = 12;
                }
                for (club_no = s; club_no <= e; club_no++) {
                    game_club_clump[drw_type][club_set_type][club_no] = clump;
                }
                if (drw_type == 1) {
                    UTL_ChangeColor(clump, &col_black);
                }
            }
        }
        MAGSYS_RwStreamClose(stream, mem);
    }
    MEM_SetType(mt);
    return clump;
}

/*
================
game_DrwInitClub

Reads all sets of clubs. Each club is read three times, from copies
================
*/
void game_DrwInitClub(GameInfo *game)
{
    u_long128 *addr;
    u_long128 *club_set_pak;
    u_long128 *pak;
    u_long128 *sdw;
    u_long128 *trns;
    int club_set_num;
    int club_num;
    int i;
    int j;
    char club_fname[128];
    char tmpfile[128];
    char tmppath[128];
    RwMemory memory;
    RpClump *clump;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    strcpy(tmpfile, "cdrom0:/");
    strcpy(tmppath, "ball");

    strcpy(club_fname, "cdrom0:/ball/club.pak");
    pak = MAGSYS_LoadFileHeapSize(club_fname, 0x32000);
    MAGSYS_SetTexturePath(tmpfile, tmppath);
    club_set_num = *(int *) pak;
    for (i = 0; i < club_set_num; i++) {
        club_set_pak = UTL_Unpak(pak, i);
        club_num = *(int *) club_set_pak;
        for (j = 0; j < club_num; j++) {
            addr = UTL_Unpak(club_set_pak, j);
            memory.start = (RwUInt8 *) addr;
            memory.length = *((RwUInt32 *) addr - 4);

            sdw = MEM_Alloc(MAGSYS_MEMTYPE_TRANS_CLUB, -1, memory.length);
            memcpy(sdw, memory.start, memory.length);

            trns = MEM_Alloc(MAGSYS_MEMTYPE_TRANS_CLUB, -1, memory.length);
            memcpy(trns, memory.start, memory.length);

            game_DrwAttachClub(0, i, j, &memory);
            memory.start = (RwUInt8 *) sdw;
            game_DrwAttachClub(1, i, j, &memory);
            memory.start = (RwUInt8 *) trns;
            game_DrwAttachClub(2, i, j, &memory);
            MEM_Free(trns);
            MEM_Free(sdw);
        }
    }
    MEM_Free(pak);
}

/*
================
game_ClubAdjust

For tests: the second debug pad would change club_adj2, the places with cross held and otherwise the angles, but the
function returns at once
================
*/
void game_ClubAdjust(GameInfo *game)
{
    Plyr *plyr;
    int no;
    int m;

    return;

    // can't be reached
    if (game->club_adjust == 0) {
        return;
    }
    plyr = game->cur_plyr;
    no = plyr->pd->no;
    m = plyr->spnt[plyr->spnt_slct].swing.motion_type;
    if (IPT_dbg_pad2->btn & 0x40) {
        if (IPT_dbg_pad2->btn & 0x1000) {
            club_adj2[no][m].p.y += 0.01f;
        } else if (IPT_dbg_pad2->btn & 0x4000) {
            club_adj2[no][m].p.y -= 0.01f;
        }
        if (IPT_dbg_pad2->btn & 0x8000) {
            club_adj2[no][m].p.z += 0.01f;
        } else if (IPT_dbg_pad2->btn & 0x2000) {
            club_adj2[no][m].p.z -= 0.01f;
        }
        if (IPT_dbg_pad2->btn & 0x8) {
            club_adj2[no][m].p.x += 0.01f;
        } else if (IPT_dbg_pad2->btn & 0x4) {
            club_adj2[no][m].p.x -= 0.01f;
        }
    } else {
        if (IPT_dbg_pad2->btn & 0x4) {
            club_adj2[no][m].r.z += 1.0f;
        } else if (IPT_dbg_pad2->btn & 0x8) {
            club_adj2[no][m].r.z -= 1.0f;
        }
        if (IPT_dbg_pad2->btn & 0x1000) {
            club_adj2[no][m].r.x += 1.0f;
        } else if (IPT_dbg_pad2->btn & 0x4000) {
            club_adj2[no][m].r.x -= 1.0f;
        }
        if (IPT_dbg_pad2->btn & 0x8000) {
            club_adj2[no][m].r.y += 1.0f;
        } else if (IPT_dbg_pad2->btn & 0x2000) {
            club_adj2[no][m].r.y -= 1.0f;
        }
    }
}

/*
================
game_DrwClub

Draws the club that the player idx holds. alpha is 255 for the club itself, 0 for its shadow, and otherwise for the
transparent club; below 0 that is red.
BUG: col_trans_count goes up to 5, one behind the end of col_trans
================
*/
void game_DrwClub(GameInfo *game, int idx, int alpha)
{
    static MagCol col_red = { 120, 64, 64, 160 };
    static MagCol col_trans[5] = {
        { 32, 32, 32, 120 },
        { 64, 64, 64, 120 },
        { 128, 128, 128, 120 },
        { 192, 192, 192, 120 },
        { 255, 255, 255, 120 }
    };
    static int col_trans_count = 0;
    RpClump *clump;
    int club_no;
    int club_type;
    Plyr *plyr;
    MagMtx mtx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagMtx *mtx_p;
    MagMtx *mtx2_p;
    MagMtx mtx3;
    RwFrame *cframe;
    RwFrame *frame;
    MagVec p;
    MagVec *pos_p;    // unused as well
    MagVec r;    // unused as well
    MagVec v;    // unused as well
    Tsk *tsk;    // unused as well
    int no;
    int m;
    PlyrSwing *swing;    // unused as well

    plyr = game->cur_plyr;
    no = plyr->pd->no;
    m = plyr->spnt[plyr->spnt_slct].swing.motion_type;

    club_no = game_GetDispClub(game);
    club_type = CLUB_GetClubSetType(no);
    if (alpha == 255) {
        clump = game_club_clump[0][club_type][club_no];
    } else if (alpha == 0) {
        clump = game_club_clump[1][club_type][club_no];
    } else {
        clump = game_club_clump[2][club_type][club_no];
        if (alpha < 0) {
            UTL_ChangeColor(clump, &col_red);
        } else {
            if (++col_trans_count >= 6) {
                col_trans_count = 0;
            }
            col_trans[col_trans_count].alpha = alpha;
            UTL_ChangeColor(clump, &col_trans[col_trans_count]);
        }
    }
    cframe = RpClumpGetFrame(clump);
    if (cframe) {
        mtx_p = RwFrameGetMatrix(cframe);
        UTL_InitMatrix(mtx_p);

        if (alpha == 0) {
            RwV3dAdd(&p, RpWorldGetOrigin(GLB_world), &plyr->p);
            UTL_Translate(mtx_p, &p);
            game_MulShadowMtx(mtx_p, plyr->swing.ry, &plyr->r, 1);
            RwV3dScale(&p, &p, -1.0f);
            UTL_Translate(mtx_p, &p);
        }
        if (game->club_adjust) {
            UTL_Translate(mtx_p, &club_adj2[no][m].p);
        }

        frame = ANM_GetHObject(idx)->LeftHandFrame;
        mtx2_p = RwFrameGetLTM(frame);
        RwMatrixTransform(mtx_p, mtx2_p, rwCOMBINEPRECONCAT);
        if (game->club_adjust == 0) {
            // nothing under this test in the release
        } else {
            UTL_RotateZXY(mtx_p, &club_adj2[no][m].r);
            mtx3 = *mtx_p;
        }
        RwMatrixUpdate(mtx_p);
        RwFrameUpdateObjects(cframe);
        RpClumpRender(clump);
    }
}

/*
================
game_ReadyMotion

The player moves a little while he waits
================
*/
void game_ReadyMotion(GameInfo *game, Plyr *plyr)
{
    int motion_type;

    motion_type = plyr->spnt[plyr->spnt_slct].swing.motion_type;
    PLYR_MotionRepeat(game->cur_plyr, motion_type + 6);
}

/*
================
game_DrwPlayerModel

Draws the player and his club, a little larger than he is when he is far away
================
*/
void game_DrwPlayerModel(GameInfo *game, Plyr *plyr, int idx, int bone_update)
{
    RwFrame *frame;
    RpClump *clump;
    MagVec p;
    MagVec v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagMtx mtx;
    MagMtx *mtx_p;
    static MagCol col_red = { 96, 64, 64, 120 };
    static MagCol col_red_c = { 160, 0, 0, 120 };
    static MagCol col_trans = { 64, 64, 64, 120 };
    int i;    // unused as well

    if (game->plyr_disp == 0) {
        return;
    }
    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    PLYR_SetMatrix(plyr, &mtx, plyr->playing_motion);
    clump = ANM_GetHObject(idx)->Clumps;
    if (clump) {
        frame = RpClumpGetFrame(clump);
        mtx_p = RwFrameGetMatrix(frame);

        UTL_TransRWCoord(&p, &plyr->p);
        p.z = 10.0f / UTL_GetCamScale(p.z);
        if (p.z > 1.0f) {
            UTL_Scale(&mtx, (p.z + 1.0f) * 0.5f);
        }

        *mtx_p = mtx;
        RwMatrixUpdate(mtx_p);
        RwFrameUpdateObjects(frame);
        if (bone_update) {
            RpBoneClumpSkinUpdate(clump);
        }
        RpClumpRender(clump);
    }
    game_DrwClub(game, idx, 255);
    game_ClubAdjust(game);
}

/*
================
game_SetShadowRenderState
================
*/
void game_SetShadowRenderState(void)
{
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODENASHADEMODE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
}

/*
================
game_SetMatrixCB

Notes the matrices of all frames that a motion moves
================
*/
RpAnimClumpSequence *game_SetMatrixCB(RpAnimClumpSequence *animClumpSequence, RwBool active, void *data)
{
    rpAnimFrameList *flist;
    RwFrame *frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (active) {
        flist = animClumpSequence->frameList;
        while (flist) {
            if (game_atomic_cnt >= 64) {
                break;
            }
            game_mtx_buf[game_atomic_cnt++] = *RwFrameGetMatrix(flist->frame);
            flist = flist->next;
        }
    }
    return animClumpSequence;
}

/*
================
game_GetMatrixCB

Gives the frames of another model the matrices that game_SetMatrixCB has noted
================
*/
RpAnimClumpSequence *game_GetMatrixCB(RpAnimClumpSequence *animClumpSequence, RwBool active, void *data)
{
    rpAnimFrameList *flist;
    RwMatrix *mtx;
    int list_num;

    if (active) {
        list_num = 0;
        flist = animClumpSequence->frameList;
        while (flist) {
            if (game_atomic_cnt >= 64) {
                break;
            }
            mtx = RwFrameGetMatrix(flist->frame);
            *mtx = game_mtx_buf[game_atomic_cnt++];
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(flist->frame);
            flist = flist->next;
            list_num++;
        }
    }
    return animClumpSequence;
}

/*
================
game_MulShadowMtx

Turns the matrix of a model into that of its shadow: flat on the ground, away from the sun
================
*/
void game_MulShadowMtx(MagMtx *mtx_p, float plyr_ry, MagVec *plyr_r, int is_club)
{
    float sun_angle;
    float rx;
    float ry;
    MagVec v;

    if (is_club) {
        UTL_RotateY(mtx_p, 90.0f);
        UTL_RotateY(mtx_p, plyr_r->y);
        UTL_RotateX(mtx_p, plyr_r->x);
        UTL_RotateZ(mtx_p, plyr_r->z);
    }

    sun_angle = -120.0f;
    rx = -30.0f + MIN(20.0f, fabsf(plyr_r->z) + fabsf(plyr_r->x));
    ry = sun_angle;
    UTL_RotateY(mtx_p, -ry);

    SET_VECTOR(&v, 0.0f, -0.01f, 0.0f);
    UTL_Translate(mtx_p, &v);

    UTL_RotateY(mtx_p, ry);
    UTL_RotateX(mtx_p, 5.0f);
    UTL_RotateY(mtx_p, -ry);

    SET_VECTOR(&v, 1.0f, -0.001f, 1.0f);
    UTL_ScaleV(mtx_p, &v);

    SET_VECTOR(&v, 0.0f, 1.0f, 0.0f);
    UTL_Translate(mtx_p, &v);

    UTL_RotateX(mtx_p, rx);
    UTL_RotateY(mtx_p, ry);

    if (is_club) {
        UTL_RotateZ(mtx_p, -plyr_r->z);
        UTL_RotateX(mtx_p, -plyr_r->x);
        UTL_RotateY(mtx_p, -plyr_r->y);
        UTL_RotateY(mtx_p, -90.0f);
    }
}

/*
================
game_DrwPlayerShadow

Draws the player's shadow, unless he is outside the picture or something hides him
================
*/
void game_DrwPlayerShadow(GameInfo *game, Plyr *plyr)
{
    RwFrame *frame;
    RwFrame *sdw_frame;
    RpClump *clump;
    RpClump *sdw_clump;
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec v;
    MagMtx mtx;    // unused as well
    MagMtx *mtx_p;
    MagMtx *sdw_mtx_p;
    int i;    // unused as well

    SET_VECTOR(&v, plyr->p.x, plyr->p.y + 1.0f, plyr->p.z);
    if (!UTL_IsInScreen(&v, 1.5f)) {
        return;
    }

    game->plyr_disp = 1;

    SET_VECTOR(&v, plyr->p.x, plyr->p.y + 0.01f, plyr->p.z);
    if (CLS_HitCheck(&game_drw_plyr_cls, &game->cam.p, &v)) {
        return;
    }
    clump = ANM_GetHObject(plyr->pd->no)->Clumps;
    sdw_clump = ANM_GetHObject(plyr->pd->no + 16)->Clumps;
    if (clump && sdw_clump) {
        game_atomic_cnt = 0;

        RpAnimClumpForAllSequences(clump, game_SetMatrixCB, "ready_a");

        game_atomic_num = game_atomic_cnt;
        frame = RpClumpGetFrame(clump);
        mtx_p = RwFrameGetMatrix(frame);
        game_MulShadowMtx(mtx_p, plyr->swing.ry, &plyr->r, 0);
        game_atomic_cnt = 0;
        sdw_frame = RpClumpGetFrame(sdw_clump);
        sdw_mtx_p = RwFrameGetMatrix(sdw_frame);
        *sdw_mtx_p = *mtx_p;
        RwMatrixUpdate(sdw_mtx_p);
        RwFrameUpdateObjects(sdw_frame);
        RpAnimClumpForAllSequences(sdw_clump, game_GetMatrixCB, "default");
        RwFrameUpdateObjects(sdw_frame);
        RpBoneClumpSkinUpdate(sdw_clump);
        RpClumpRender(sdw_clump);

        game_DrwClub(game, plyr->pd->no, 0);
    }
}

/*
================
game_DrwBoneUpdate

Moves the player to a frame of his motion, and the transparent player with him
================
*/
void game_DrwBoneUpdate(GameInfo *game, Plyr *plyr, int mode)
{
    RwFrame *frame;
    RwFrame *trans_frame;
    RpClump *clump;
    RpClump *trans_clump;
    MagMtx mtx;
    MagMtx *mtx_p;
    MagMtx *trans_mtx_p;

    PLYR_TodPlayFrame(plyr, mode);
    UTL_InitMatrix(&mtx);
    UTL_WorldTranslate(&mtx);
    PLYR_SetMatrix(plyr, &mtx, plyr->spnt[plyr->spnt_slct].swing.motion_type);
    clump = ANM_GetHObject(plyr->pd->no)->Clumps;
    if (!clump) {
        // nothing under this test in the release
    }

    frame = RpClumpGetFrame(clump);
    mtx_p = RwFrameGetMatrix(frame);
    *mtx_p = mtx;
    RwMatrixUpdate(mtx_p);
    RwFrameUpdateObjects(frame);
    RpBoneClumpSkinUpdate(clump);

    game_atomic_cnt = 0;

    RpAnimClumpForAllSequences(clump, game_SetMatrixCB, "ready_a");

    game_atomic_num = game_atomic_cnt;
    trans_clump = ANM_GetHObject(plyr->pd->no + 8)->Clumps;
    if (!trans_clump) {
        return;
    }
    trans_frame = RpClumpGetFrame(trans_clump);
    trans_mtx_p = RwFrameGetMatrix(trans_frame);
    *trans_mtx_p = *mtx_p;
    RwMatrixUpdate(trans_mtx_p);
    RwFrameUpdateObjects(trans_frame);
    game_atomic_cnt = 0;
    RpAnimClumpForAllSequences(trans_clump, game_GetMatrixCB, "default");
    RwFrameUpdateObjects(trans_frame);
    RpBoneClumpSkinUpdate(trans_clump);
}

/*
================
game_DrwPlayerImage

Draws the transparent player that shows the swing; below 0 in red.
BUG: col_trans_count goes up to 5, one behind the end of col_trans
================
*/
void game_DrwPlayerImage(GameInfo *game, Plyr *plyr, int alpha)
{
    RpClump *clump;
    static MagCol col_red = { 120, 64, 64, 160 };
    static MagCol col_trans[5] = {
        { 32, 32, 32, 120 },
        { 64, 64, 64, 120 },
        { 128, 128, 128, 120 },
        { 192, 192, 192, 120 },
        { 255, 255, 255, 120 }
    };
    static int col_trans_count = 0;
    int idx;

    if (game->plyr_disp == 0) {
        return;
    }
    idx = plyr->pd->no + 8;
    clump = ANM_GetHObject(idx)->Clumps;
    if (!clump) {
        return;
    }
    if (alpha < 0) {
        UTL_ChangeColor(clump, &col_red);
    } else if (alpha < 255) {
        if (++col_trans_count >= 6) {
            col_trans_count = 0;
        }
        col_trans[col_trans_count].alpha = alpha;
        UTL_ChangeColor(clump, &col_trans[col_trans_count]);
    }
    RpClumpRender(clump);
    game_DrwClub(game, idx, alpha);
}

/*
================
game_HumanClumpDestroy
================
*/
void game_HumanClumpDestroy(GameInfo *game)
{
    int i;
    int j;
    int pl;
    int idx;
    RpClump *clump;

    for (pl = 0; pl < game->player_num; pl++) {
        for (i = 0; i < 3; i++) {
            idx = game->plyr_ary[pl].pd->no + tmd_top_tbl[i];
            clump = ANM_GetHObject(idx)->Clumps;
            if (clump) {
                RpClumpDestroy(clump);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            RpClumpDestroy(game_club_clump[i][j][CLUB_WOOD_1]);
            RpClumpDestroy(game_club_clump[i][j][CLUB_IRON_3]);
            RpClumpDestroy(game_club_clump[i][j][CLUB_PUTTER]);
        }
    }
    RwResourcesEmptyArena();
}

/*
================
game_InitLoadInfo
================
*/
void game_InitLoadInfo(void)
{
    int i;
    int j;

    for (i = 0; i <= 0; i++) {
        for (j = 0; j < 3; j++) {
            game_ball_clump[i][j] = NULL;
        }
    }
}

/*
================
game_LoadBallData

Reads the models of the ball, the tee peg and the markers
================
*/
void game_LoadBallData(GameInfo *game, int ball_type)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char tmpfile[128];
    RwFrame *ballFrame;    // unused as well
    u_long128 *adr;
    u_long128 *p;
    RwMemory Memory;
    RwStream *stream;
    static MagCol col_shadow = { 64, 64, 64, 128 };
    static int ball_clump_exist_tbl[1][3] = { { 1, 1, 1 } };

    for (i = 0; i < 3; i++) {
        if (game_ball_clump[ball_type][i]) {
            return;
        }
    }
    adr = MAGSYS_GetMrgFileAdr("ball.pak");
    MAGSYS_SetTextureAndFilePath(tmpfile, ".");
    adr++;

    for (i = 0; i < 3; i++) {
        if (ball_clump_exist_tbl[ball_type][i] == 0) {
            continue;
        }
        Memory.start = (RwUInt8 *) &adr[1];
        Memory.length = (int) &adr[*(u_int *) adr >> 4] - (int) adr;
        stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &Memory);
        if (stream) {
            if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
                game_ball_clump[ball_type][i] = RpClumpStreamRead(stream);
                if (i == 0) {
                    UTL_ChangeColor(game_ball_clump[ball_type][i], &col_shadow);
                }
            }
            MAGSYS_RwStreamClose(stream, &Memory);
        }
        adr += (*(u_int *) adr >> 4) + 1;
    }

    Memory.start = (RwUInt8 *) &adr[1];
    Memory.length = (int) &adr[*(u_int *) adr >> 4] - (int) adr;
    stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &Memory);
    if (stream) {
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            tee_peg_clump = RpClumpStreamRead(stream);
        }
        MAGSYS_RwStreamClose(stream, &Memory);
    }

    adr = MAGSYS_GetMrgFileAdr("mark.pak");
    for (i = 0; i < game->player_num; i++) {
        p = UTL_Unpak(adr, game->plyr_ary[i].pd->no);
        game_mark_clump[i] = NULL;
        Memory.start = (RwUInt8 *) p;
        Memory.length = *((RwUInt32 *) p - 4);
        stream = MAGSYS_RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &Memory);
        if (stream) {
            if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
                game_mark_clump[i] = RpClumpStreamRead(stream);
            }
            MAGSYS_RwStreamClose(stream, &Memory);
        }
    }
}

/*
================
game_BallDestroy
================
*/
void game_BallDestroy(GameInfo *game)
{
    int i;
    int j;
    RpClump **clump_p;

    for (i = 0; i <= 0; i++) {
        for (j = 0; j < 3; j++) {
            clump_p = &game_ball_clump[i][j];
            if (*clump_p) {
                RpClumpDestroy(*clump_p);
                *clump_p = NULL;
            }
        }
    }
    if (tee_peg_clump) {
        RpClumpDestroy(tee_peg_clump);
    }

    for (i = 0; i < game->player_num; i++) {
        clump_p = &game_mark_clump[i];
        if (*clump_p) {
            RpClumpDestroy(*clump_p);
            *clump_p = NULL;
        }
    }

    for (i = 0; i < 16; i++) {
        clump_p = &game->shot_img_clump[i];
        if (*clump_p) {
            RpClumpDestroy(*clump_p);
            *clump_p = NULL;
        }
    }
    RwResourcesEmptyArena();
}

/*
================
game_DrwMarker

A marker lies on the green in place of a ball
================
*/
void game_DrwMarker(GameInfo *game, Ball *ball, int plyr_idx)
{
    MagMtx *mtx;
    RpClump *clump;
    RwFrame *frame;

    clump = game_mark_clump[plyr_idx];
    frame = RpClumpGetFrame(clump);
    mtx = RwFrameGetMatrix(frame);
    if (mtx) {
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        UTL_Translate(mtx, &ball->p);
        UTL_TurnVMatrix(mtx, &ball->hit.Normal);
        UTL_RotateX(mtx, -90.0f);
        UTL_Scale(mtx, 1.5f);
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpClumpRender(clump);
    }
}

/*
================
game_DrwBallSub

Draws a ball at pos, a little larger than it is when it is far away.
BUG: p has no value. guess: its x was the size of the ball on the screen
================
*/
void game_DrwBallSub(GameInfo *game, Ball *ball, MagVec *pos, int shadow)
{
    MagVec p3d;
    MagVec p2d;
    MagVec p;
    MagVec op;
    MagMtx *mtx;
    RwFrame *frame;
    RpClump *clump;
    int lod;
    float k;
    float ballDrawSize;

    UTL_TransRWCoord(&p3d, pos);
    UTL_Trans2D(&p2d, &p3d);

    if (game->phase == GAME_PHASE_BACK_SWING || game->phase == GAME_PHASE_BACK_SWING_START || game->calg.alg_no == GAME_CAM_DOWN_SWING) {
        lod = 2;
    } else {
        lod = UTL_GetCamScale(p3d.z) < 300.0f ? 2 : 1;
    }

    clump = game_ball_clump[ball->type][lod];
    frame = RpClumpGetFrame(clump);
    mtx = RwFrameGetMatrix(frame);
    if (mtx) {
        if (p3d.z > 0.0f && fabsf(p2d.x) < p.x + 336.0f && fabsf(p2d.y) < p.x + 240.0f) {
            UTL_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            if (ball->buried) {
                SET_VECTOR(&op, pos->x, pos->y + 0.0f, pos->z);
            } else if (ball->p.x == game->tee_p.x && ball->p.z == game->tee_p.z) {
                SET_VECTOR(&op, pos->x, pos->y + 0.037f + 0.021f, pos->z);    // on the peg; 0.021f is the ball's radius
            } else {
                SET_VECTOR(&op, pos->x, pos->y + 0.015f, pos->z);
            }
            UTL_Translate(mtx, &op);
            UTL_RotateZXY(mtx, &ball->r);

            ballDrawSize = UTL_GetCamScale(p3d.z);
            k = (ballDrawSize + 360.0f) / 2.0f / ballDrawSize;

            if (k > 1.0f) {
                UTL_Scale(mtx, (k + 0.5f) / 1.5f);
            }

            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(clump);
        }
    }
}

/*
================
game_DrwBall

Draws all balls in play, and the tee peg for a tee shot
================
*/
void game_DrwBall(GameInfo *game)
{
    int i;
    int mt;
    Ball *ball;
    MagVec *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwFrame *frame;    // unused as well
    MagMtx *mtx;    // unused as well

    if (game->phase < GAME_PHASE_PL_MOUNT || game->phase >= GAME_PHASE_EXIT) {
        return;
    }
    mt = MEM_SetType(MAGSYS_MEMTYPE_DRW_BALL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    game_SetBallLight(game);
    for (i = 0; i < game->player_num; i++) {
        if (game->plyr_ary[i].ballInPlay == 1) {
            ball = &game->plyr_ary[i].drwBall;
            if (ball->attr == L_GREEN && ball->stat == BALL_STAT_STOP && game->drw_turn != i) {
                game_DrwMarker(game, ball, i);
            } else {
                game_DrwBallSub(game, ball, &ball->p, 0);
            }
        }
    }
    MEM_SetType(mt);
    ball = &game->cur_plyr->ball;
    if ((ball->p.x == game->tee_p.x && ball->p.z == game->tee_p.z)
            || (ball->shot_p.x == game->tee_p.x && ball->shot_p.z == game->tee_p.z)) {
        UTL_DrwClump(tee_peg_clump, &game->tee_peg_drw_p, &game->tee_peg_drw_r);
    }
}

/*
================
game_DrwBallShadow

Draws the shadows of all balls in play. A ball below the height of its ground gets a new one first
================
*/
void game_DrwBallShadow(GameInfo *game)
{
    int i;
    int mt;
    Ball *ball;
    RpClump *clump;
    RwFrame *frame;
    RwMatrix *mtx;
    MagVec op;
    Cls tmp_cls;

    if (game->phase < GAME_PHASE_PL_MOUNT || game->phase >= GAME_PHASE_EXIT) {
        return;
    }
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    mt = MEM_SetType(MAGSYS_MEMTYPE_DRW_BALL);
    for (i = 0; i < game->player_num; i++) {
        if (game->plyr_ary[i].ballInPlay == 0) {
            continue;
        }
        ball = &game->plyr_ary[i].drwBall;
        if (ball->attr == L_GREEN && ball->stat == BALL_STAT_STOP && game->drw_turn != i) {
            continue;
        }
        if (!UTL_IsInScreen(&ball->p, 1.0f)) {
            continue;
        }
        if (ball->gy > ball->p.y) {
            tmp_cls.tri = NULL;
            tmp_cls.layer = NULL;
            CLS_GetPlayerHeight(&tmp_cls, &ball->p, 1.0f);
            if (tmp_cls.APos.y < 0.0f) {
                CLS_GetPlayerHeight(&tmp_cls, &ball->p, 0.0f);
            }
            ball->gy = tmp_cls.APos.y;
            ball->gy_nml = tmp_cls.Normal;
        }
        clump = game_ball_clump[ball->type][0];
        frame = RpClumpGetFrame(clump);
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            UTL_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            SET_VECTOR(&op, ball->p.x + 0.01f, ball->gy + 0.001f, ball->p.z + 0.01f);
            UTL_Translate(mtx, &op);
            UTL_TurnVMatrix(mtx, &ball->gy_nml);
            UTL_RotateX(mtx, -90.0f);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(clump);
        }
    }
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    MEM_SetType(mt);
}

/*
================
game_DrwBallInfo

For tests; not called
================
*/
void game_DrwBallInfo(GameInfo *game)
{
    int attr;

    DBG_FontPrint(NULL, 270, 12, "P(%+7.2f %+7.2f %+7.2f)", game->cur_plyr->ball.p.x, game->cur_plyr->ball.p.y,
            game->cur_plyr->ball.p.z);
    attr = game->cur_plyr->ball.attr;
    if (attr < L_ETCHARD) {
        DBG_FontPrint(NULL, 270, 24, "Attr [%s]", CORS_GetAttrNameStr(game->cur_plyr->ball.attr));
    } else {
        DBG_FontPrint(NULL, 270, 24, "Attr [SKY]");
    }
}

/*
================
game_DrwPlayer

Draws the player. In the swing the transparent one comes first
================
*/
void game_DrwPlayer(GameInfo *game)
{
    Plyr *plyr;
    float alpha;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float k;    // unused as well

    plyr = game->cur_plyr;
    game_SetCharaLight(game);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);

    if (game->phase >= GAME_PHASE_BALL_IMAGE) {
        ANM_ShowObject(plyr->pd->no);
        ANM_ShowObject(plyr->pd->no + 8);
    }
    if (ANM_IsTodPlay(plyr->pd->no)) {
        if ((game->phase == GAME_PHASE_BACK_SWING || game->calg.alg_no == GAME_CAM_DOWN_SWING) && ANM_IsTodPlay(plyr->pd->no + 8)) {
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
            if (plyr->swing.swing_image_alpha > 0.0f) {
                game_DrwPlayerImage(game, plyr, (int) plyr->swing.swing_image_alpha);
            }
        }
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);

        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
        game_DrwPlayerModel(game, plyr, plyr->pd->no, game->pause == 0);
    }
}

/*
================
game_DrwImage

Draws the path of the ball for the shot as it is aimed, as a row of small pictures. They leave out places that are too
close to the last one on the screen
================
*/
void game_DrwImage(GameInfo *game)
{
    RpClump *clump;
    RwFrame *frame;
    RwMatrix *mtx;
    PlyrSpnt *spnt;
    Ball *ball;
    MagVec *p;
    MagVec *pp;
    MagVec v;
    MagVec vv;
    MagVec vvv;
    MagVec v2;
    float k;
    float k2;
    float k3;
    float d;
    int i;
    int j;
    int anm;
    static float r = 0.0f;
    static int cubeAlpha = 0;
    static int ballStopTime;
    MagCol col;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    spnt = &game->cur_plyr->spnt[game->cur_plyr->spnt_slct];
    ball = &spnt->swing.ball;
    clump = game->cube_clump;

    if (game->phase == GAME_PHASE_BALL_IMAGE) {
        for (i = 0; i < 1500; i++) {
            ballPos[i] = *TRC_PlayPos(spnt->no, i);
        }
        ballStopTime = MIN(1500, ball->time);
    }

    if (game->phase < GAME_PHASE_PL_INIT || game->phase >= GAME_PHASE_PL_GIVE_UP) {
        return;
    }
    switch (game->phase) {
    case GAME_PHASE_BALL_IMAGE:
        cubeAlpha = 200;
        break;
    case GAME_PHASE_DOWN_SWING:
        if (game->cur_plyr->swing.club == CLUB_PUTTER) {
            cubeAlpha = 0;
        } else {
            cubeAlpha = 200;
        }
        break;
    default:
        cubeAlpha = 0;
    }
    if (game->calg.alg_no == GAME_CAM_I_BESTSHOT_0 || game->calg.alg_no == GAME_CAM_I_BESTSHOT_1) {
        cubeAlpha = 0;
    }
    if (cubeAlpha <= 0) {
        return;
    }

    LGT_DisableAll();

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);

    if (spnt->swing.club == CLUB_PUTTER) {
        k2 = 0.03f;
    } else {
        k2 = 0.12f;
    }
    anm = 0;
    SET_VECTOR(&vv, 99999.0f, 99999.0f, 99999.0f);
    p = &ballPos[0];
    for (i = j = 1; i < ballStopTime; i++) {
        pp = p;
        p = &ballPos[i];
        UTL_TransRWCoord(&v, p);
        if (v.z <= 0.0f) {
            continue;
        }

        UTL_Trans2D(&v, &v);
        if (fabsf(v.x) - 1.0f < 320.0f && fabsf(v.y) - 1.0f < 224.0f) {
            k = v.z / 50.0f;

            k3 = k2;
            vvv.x = vv.x - v.x;
            vvv.y = vv.y - v.y;
            d = vvv.x * vvv.x + vvv.y * vvv.y;
            if (d < 256.0f && ++j < 60) {
                if (spnt->swing.club != CLUB_PUTTER) {
                    continue;
                } else if (d < 16.0f) {
                    continue;
                }
            } else if (k > 0.5f) {
                k3 = k2 * k / 0.5f;
                if (k > 1.0f) {
                    i += (int) k;
                    if (i < 0 || i > ballStopTime) {
                        i = ballStopTime;
                    }
                }
            }
            if (k < 0.015f) {
                continue;
            }

            clump = game->shot_img_clump[(game->timer / 2 - anm + 1500) % 16];
            if (!clump) {
                continue;
            }
            anm = (anm + 1) % 16;
            frame = RpClumpGetFrame(clump);
            mtx = RwFrameGetMatrix(frame);
            UTL_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            UTL_Translate(mtx, p);

            RwV3dSub(&v2, &game->cam.p, p);
            UTL_NormalVector(&v2, &v2);
            UTL_TurnVMatrix(mtx, &v2);
            UTL_RotateX(mtx, 180.0f);
            UTL_Scale(mtx, k3);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(clump);
            r += 0.1f;
            if (r >= 180.0f) {
                r -= 360.0f;
            }
            vv = v;
            j = 0;
        }
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
}

/*
================
game_DrwShotPnt

For tests; not called. Shows the shot points with what is chosen for them
================
*/
void game_DrwShotPnt(GameInfo *game)
{
    RpClump *clump;
    RwFrame *frame;
    RwMatrix *mtx;
    PlyrSpnt *spnt;
    Ball *ball;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec *p;    // unused as well
    MagVec v;
    int i;
    static char *club_name[15] =
            { "1W", "3W", "4W", "5W", "3I", "4I", "5I", "6I", "7I", "8I", "9I", "PW", "SW", "AW", "PT" };
    static char *shot_name[5] = { "ST", "DR", "FD", "HI", "LO" };

    if (game->phase != GAME_PHASE_BALL_IMAGE) {
        return;
    }
    if (game->cur_plyr->spnt_num < 2 || game->cur_plyr->ball.attr == L_GREEN) {
        return;
    }
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
    clump = game->cube_clump;
    frame = RpClumpGetFrame(clump);
    mtx = RwFrameGetMatrix(frame);
    for (i = 0; i < game->cur_plyr->spnt_num; i++) {
        spnt = &game->cur_plyr->spnt[i];
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        UTL_Translate(mtx, &spnt->pos);
        if (i == game->cur_plyr->spnt_slct) {
            SET_VECTOR(&v, 1.0f, 16.0f, 1.0f);
        } else {
            SET_VECTOR(&v, 1.0f, 3.0f, 1.0f);
        }
        UTL_ScaleV(mtx, &v);

        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpClumpRender(clump);
        if (i == game->cur_plyr->spnt_slct) {
            SET_VECTOR(&v, 0.0f, 3.0f, 0.0f);
            RwV3dAdd(&v, &v, &spnt->pos);
            UTL_TransRWCoord(&v, &v);
            UTL_Trans2D(&v, &v);
            if (v.z > 0.0f) {
                DBG_FontPrint(NULL, (int) (v.x + 320.0f), (int) (v.y + 200.0f), "%s %s",
                        club_name[spnt->swing.club], shot_name[spnt->type]);
                DBG_FontPrint(NULL, (int) (v.x + 320.0f), (int) (v.y + 212.0f), "%dY %3d%",
                        (int) (spnt->dist / 0.914f), (int) (spnt->swing.img_pow * 100.0f));
                DBG_FontPrint(NULL, (int) (v.x + 320.0f), (int) (v.y + 224.0f), "%3d %3d%",
                        (int) (spnt->pos.x / 0.914f), (int) (spnt->pos.z / 0.914f));
                DBG_FontPrint(NULL, (int) (v.x + 320.0f), (int) (v.y + 236.0f), "%3d %3d%", (int) spnt->pos.x,
                        (int) spnt->pos.z);
                DBG_FontPrint(NULL, (int) (v.x + 320.0f), (int) (v.y + 248.0f), "%3d %3d%",
                        (int) (spnt->swing.ball.drop_p.x / 0.914f), (int) (-spnt->swing.ball.drop_p.z / 0.914f));
            }
        }
    }
}

/*
================
game_LoadRadar

Reads the picture of the hole for the map
================
*/
void game_LoadRadar(GameInfo *game)
{
    char fname[64];

    strcpy(fname, "cdrom0:/r_cors ");
    fname[strlen(fname) - 1] = game->course + '1';
    strcat(fname, "/r_c ");
    fname[strlen(fname) - 1] = game->course + '1';
    strcat(fname, "h ");
    fname[strlen(fname) - 1] = UTL_GetHoleNoChar(game->hole);
    strcat(fname, ".png");
    UTL_ReadBmpTex(&game->radar_spr.raster, "", fname, NULL);
    if (!game->radar_spr.raster) {
        return;
    }
    SET_COLOR(&game->radar_spr.col, 255, 255, 255, 255);
    game_SetRadarSize(game);
}

/*
================
game_ReleaseRadar

Not called
================
*/
void game_ReleaseRadar(GameInfo *game)
{
    if (game->radar_spr.raster) {
        RwRasterDestroy(game->radar_spr.raster);
        game->radar_spr.raster = NULL;
    }
}

/*
================
game_LoadLight

Reads the hole's 20 lights, 0 to 9 for the players and 10 to 19 for the balls; 0 and 10 have no direction. The players'
first one always gets the same values
================
*/
void game_LoadLight(GameInfo *game)
{
    RwRGBAReal col;
    static char fn[128];
    static char tmp_str[16];
    float *buf;
    float *p;
    int i;
    int mt;

    strcpy(fn, "cdrom0:/rwcourse/c ");
    fn[strlen(fn) - 1] = game->course + '1';
    strcat(fn, "h ");
    fn[strlen(fn) - 1] = UTL_GetHoleNoChar(game->hole);
    strcat(fn, "/chara.lgt");
    printf("Load Light File '%s'...\n", fn);
    mt = MEM_SetType(MAGSYS_MEMTYPE_LGT);
    buf = MAGSYS_LoadFileHeapSize(fn, 896);
    if (!buf) {
        // nothing under this test in the release
    }
    MEM_SetType(mt);
    p = buf;
    for (i = 0; i < 20; i++) {
        if (i == 0) {
            p[1] = 255.0f;
            p[2] = 70.0f;
            p[3] = 65.0f;
            p[4] = 65.0f;
        }
        game->lgt[i]->col.alpha = (u_int) p[1];
        game->lgt[i]->col.red = (u_int) p[2];
        game->lgt[i]->col.green = (u_int) p[3];
        game->lgt[i]->col.blue = (u_int) p[4];
        game->lgt[i]->v.x = p[5];
        game->lgt[i]->v.y = p[6];
        game->lgt[i]->v.z = p[7];
        col.red = game->lgt[i]->col.red / 255.0f;
        col.green = game->lgt[i]->col.green / 255.0f;
        col.blue = game->lgt[i]->col.blue / 255.0f;
        LGT_SetColor(game->lgt[i], col.red, col.green, col.blue);
        if (i > 0) {
            LGT_SetDirPos(game->lgt[i], &game->lgt[i]->v, NULL);
        }
        p += 8;
    }
    MEM_Free(buf);
}

/*
================
game_SetCharaLight

Turns on the players' lights. Their directions go with the camera
================
*/
void game_SetCharaLight(GameInfo *game)
{
    int i;
    MagVec v;
    MagMtx mtx;

    LGT_DisableAll();
    LGT_Enable(game->lgt[GAME_LGT_CHARA_AMBIENT]);
    UTL_InitMatrix(&mtx);

    UTL_RotateZXY(&mtx, &game->cam.r);

    for (i = GAME_LGT_CHARA_DIRECTION_TOP; i <= GAME_LGT_CHARA_DIRECTION_END; i++) {
        UTL_Transform(&mtx, &v, &game->lgt[i]->v);
        LGT_SetDirPos(game->lgt[i], &v, NULL);
        LGT_Enable(game->lgt[i]);
    }
}

/*
================
game_SetBallLight

Turns on the balls' lights. Their directions go with the camera
================
*/
void game_SetBallLight(GameInfo *game)
{
    int i;
    MagVec v;
    MagMtx mtx;

    LGT_DisableAll();
    LGT_Enable(game->lgt[GAME_LGT_BALL_AMBIENT]);
    UTL_InitMatrix(&mtx);
    UTL_RotateZXY(&mtx, &game->cam.r);
    for (i = GAME_LGT_BALL_DIRECTION_TOP; i <= GAME_LGT_BALL_DIRECTION_END; i++) {
        UTL_Transform(&mtx, &v, &game->lgt[i]->v);
        LGT_SetDirPos(game->lgt[i], &v, NULL);
        LGT_Enable(game->lgt[i]);
    }
}

/*
================
game_GetFirstAtomicCB

Not used
================
*/
RpAtomic *game_GetFirstAtomicCB(RpAtomic *atom, void *data)
{
    *(RpAtomic **) data = atom;
    return NULL;
}

/*
================
game_DrwMorph

For tests; not called, and there is no morph_clump. Goes through the shapes of a model
================
*/
void game_DrwMorph(GameInfo *game)
{
    RwFrame *frame;
    RwV3d v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RpInterpolator *interp;
    RpGeometry *geo;
    MagMtx *mtx;
    int num;
    int start;
    int end;
    int a;
    static float time = 0.0f;

    if (!game->morph_clump || !game->morph_atomic) {
        return;
    }

    geo = RpAtomicGetGeometry(game->morph_atomic);
    num = RpGeometryGetNumMorphTargets(geo);
    interp = RpAtomicGetInterpolator(game->morph_atomic);
    start = (int) floor(time);
    if (start >= num) {
        a = start / num;
        start %= num;
        time -= a * num;
    }
    end = (start + 1) % num;
    RpInterpolatorSetStartMorphTarget(interp, start);
    RpInterpolatorSetEndMorphTarget(interp, end);
    RpInterpolatorSetValue(interp, time - start);
    time += 1.0f;

    frame = RpClumpGetFrame(game->morph_clump);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        UTL_Scale(mtx, 1.0f);
        UTL_Translate(mtx, &game->morph_p);
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpClumpRender(game->morph_clump);
    }
}

/*
================
game_DrwTestCube

For tests; not called
================
*/
void game_DrwTestCube(GameInfo *game, MagVec *p, MagVec *r)
{
    RwFrame *frame;
    MagMtx *mtx;
    RpClump *res;

    frame = RpClumpGetFrame(game->cube_clump);
    mtx = RwFrameGetMatrix(frame);
    if (mtx) {
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        UTL_Translate(mtx, p);
        UTL_RotateZXY(mtx, r);
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        res = RpClumpRender(game->cube_clump);
    }
}

/*
================
game_LoadTestCube

Reads the cube of the tests, which game_DrwLightCube and game_DrwShotPnt use. Without it the game stops here.
BUG: clump has no value if the file has no clump in it
================
*/
void game_LoadTestCube(GameInfo *game)
{
    char tmpfile[256];
    RwStream *stream;
    RpClump *clump;

    game->cube_clump = NULL;
    MAGSYS_SetTextureAndFilePath(tmpfile, "testcobe.dff");
    stream = MAGSYS_RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, tmpfile);
    if (stream) {
        printf("))) Testcobe Stream Open (((\n");
        if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
            printf("))) Testcobe Stream Read (((\n");
            clump = RpClumpStreamRead(stream);
        }
        if (clump) {
            game->cube_clump = clump;
            printf("@@@@@@@@ <%s> read ok...\n", tmpfile);
        }
        MAGSYS_RwStreamClose(stream, tmpfile);
    }
    if (!game->cube_clump) {
        for (;;) {
        }
    }
    game->morph_clump = NULL;
    game->morph_atomic = NULL;
}

/*
================
game_ReadCorsMrg

Starts to load a hole's file. Returns -1 if there is none
================
*/
int game_ReadCorsMrg(GameInfo *game, int hole)
{
    char fname[64];
    int mode;

    strcpy(fname, "cdrom0:/cors ");
    fname[strlen(fname) - 1] = game->course + '1';
    strcat(fname, "/c ");
    fname[strlen(fname) - 1] = game->course + '1';
    strcat(fname, "h ");
    fname[strlen(fname) - 1] = UTL_GetHoleNoChar(hole);
    strcat(fname, ".mrg");

    mode = 0;

    if (MAGSYS_LoadFile(fname, game->mrg_file_buf, mode) < 0) {
        printf("--- file '%s' could not open.\n", fname);
        return -1;
    }
    return 0;
}

/*
================
game_DrwProcVcnt

For tests; not called. Counts down on the screen as a frame takes longer
================
*/
void game_DrwProcVcnt(void)
{
    static char str[7];
    int i;
    int v;
    float time;

    time = DBG_TimeGet(0) / 256.0f;
    strcpy(str, "-54321");
    v = (int) (-0.5f + (time - 3.0f) * 60.0f / 1000.0f);
    if (v < 0) {
        v = 0;
    } else if (v >= 6) {
        v = 5;
    }
    for (i = 0; i < 5 - v; i++) {
        str[i] = ' ';
    }
    DBG_FontPrint(NULL, 580, 12, str);
}

/*
================
game_DrwCamInfo

For tests; not called
================
*/
void game_DrwCamInfo(Calg *calg)
{
    Ball *ball;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (calg) {
        if (calg->cam) {
            DBG_FontPrint(NULL, 10, 12, "P (%+8.2f %+8.2f %+8.2f)", calg->cam->p.x, calg->cam->p.y, calg->cam->p.z);
            DBG_FontPrint(NULL, 10, 24, "R (%+8.2f %+8.2f %+8.2f)", calg->cam->r.x, calg->cam->r.y, calg->cam->r.z);
        }
        if (calg->tgt_p) {
            DBG_FontPrint(NULL, 10, 36, "T (%+8.2f %+8.2f %+8.2f)", calg->tgt_p->x, calg->tgt_p->y, calg->tgt_p->z);
        }
    }
}

/*
================
game_DrwExpInfo

For tests; not called. The player's practice in the five kinds of shot
================
*/
void game_DrwExpInfo(Plyr *plyr)
{
    DBG_FontPrint(NULL, 500, 36, "ST (%6.2f)", plyr->pd->Straight.JyukuExp);
    DBG_FontPrint(NULL, 500, 48, "DR (%6.2f)", plyr->pd->Draw.JyukuExp);
    DBG_FontPrint(NULL, 500, 60, "FD (%6.2f)", plyr->pd->Fade.JyukuExp);
    DBG_FontPrint(NULL, 500, 72, "HI (%6.2f)", plyr->pd->High.JyukuExp);
    DBG_FontPrint(NULL, 500, 84, "LO (%6.2f)", plyr->pd->Low.JyukuExp);
}

/*
================
game_DrwLgtInfo

For tests; not called. Shows the hole's lights and lets the second debug pad change them. Start writes them to a file on
the host, select reads it
================
*/
void game_DrwLgtInfo(GameInfo *game)
{
    RwRGBAReal col;
    Ipt *ipt;
    float rx;
    float ry;
    float cd;
    MagMtx mtx;
    int fd;
    int i;
    char fn[128];
    float buf[8];
    char c;
    static RwV2d v2d;

    if (game->drw_init_stat < GAME_DRW_INIT_STAT_END) {
        return;
    }
    ipt = IPT_dbg_pad2;

    c = game->hole < 9 ? game->hole + '1' : game->hole - 9 + 'a';
    if (ipt->btn_e & 0x800) {
        sprintf(fn, "host0:/o2ex/share/array/nfs/golf/test/shimokura/course/c%1dh%c/lights/c%1dh%c.lgt",
                game->course + 1, c, game->course + 1, c);
        printf("Save File '%s'...\n", fn);
        fd = sceOpen(fn, 0x602);    // for writing, as a new file
        for (i = 0; i < 20; i++) {
            buf[0] = i;
            buf[1] = game->lgt[i]->col.alpha;
            buf[2] = game->lgt[i]->col.red;
            buf[3] = game->lgt[i]->col.green;
            buf[4] = game->lgt[i]->col.blue;
            buf[5] = game->lgt[i]->v.x;
            buf[6] = game->lgt[i]->v.y;
            buf[7] = game->lgt[i]->v.z;
            sceWrite(fd, buf, 32);
        }
        sceClose(fd);
        return;
    } else if (ipt->btn_e & 0x100) {
        sprintf(fn, "host0:/o2ex/share/array/nfs/golf/test/shimokura/course/c%1dh%c/lights/c%1dh%c.lgt",
                game->course + 1, c, game->course + 1, c);
        printf("Load File '%s'...\n", fn);
        fd = sceOpen(fn, 1);    // for reading
        for (i = 0; i < 20; i++) {
            sceRead(fd, buf, 32);
            game->lgt[i]->col.alpha = (u_int) buf[1];
            game->lgt[i]->col.red = (u_int) buf[2];
            game->lgt[i]->col.green = (u_int) buf[3];
            game->lgt[i]->col.blue = (u_int) buf[4];
            game->lgt[i]->v.x = buf[5];
            game->lgt[i]->v.y = buf[6];
            game->lgt[i]->v.z = buf[7];
            col.red = game->lgt[i]->col.red / 255.0f;
            col.green = game->lgt[i]->col.green / 255.0f;
            col.blue = game->lgt[i]->col.blue / 255.0f;
            LGT_SetColor(game->lgt[i], col.red, col.green, col.blue);
            if (i > 0) {
                LGT_SetDirPos(game->lgt[i], &game->lgt[i]->v, NULL);
            }
        }
        sceClose(fd);
        return;
    }

    if (ipt->btn_e & 4) {
        if (--opr_lgt < 0) {
            opr_lgt = GAME_LGT_BALL_DIRECTION_END;
        }
    } else if (ipt->btn_e & 8) {
        if (++opr_lgt > GAME_LGT_BALL_DIRECTION_END) {
            opr_lgt = GAME_LGT_CHARA_AMBIENT;
        }
    }
    col = *RpLightGetColor(game->lgt[opr_lgt]->rp_lgt);
    if (!(ipt->btn & 0x20)) {
        if (ipt->btn_e & 0x1000) {
            if (--lgt_csr < 0) {
                lgt_csr = 2;
            }
        } else if (ipt->btn_e & 0x4000) {
            if (++lgt_csr >= 3) {
                lgt_csr = 0;
            }
        }

        if (ipt->btn_e & 0x10) {
            switch (lgt_csr) {
            case 0:
                cd = col.red;
                break;
            case 1:
                cd = col.green;
                break;
            case 2:
                cd = col.blue;
                break;
            }
            col.red = col.green = col.blue = cd;
            LGT_SetColor(game->lgt[opr_lgt], col.red, col.green, col.blue);
        } else {
            cd = 0.0f;
            if (ipt->btn & 0x2000) {
                cd = 0.01f;
            } else if (ipt->btn & 0x8000) {
                cd = -0.01f;
            }
            if (cd != 0.0f) {
                switch (lgt_csr) {
                case 0:
                    col.red = MIN(1.0f, MAX(0.0f, col.red + cd));
                    break;
                case 1:
                    col.green = MIN(1.0f, MAX(0.0f, col.green + cd));
                    break;
                case 2:
                    col.blue = MIN(1.0f, MAX(0.0f, col.blue + cd));
                    break;
                }
                LGT_SetColor(game->lgt[opr_lgt], col.red, col.green, col.blue);
            }
        }
    } else if (opr_lgt && opr_lgt != GAME_LGT_BALL_AMBIENT) {
        rx = ry = 0.0f;
        if (ipt->btn & 0x2000) {
            ry = 1.0f;
        } else if (ipt->btn & 0x8000) {
            ry = -1.0f;
        } else if (ipt->btn & 0x1000) {
            rx = -1.0f;
        } else if (ipt->btn & 0x4000) {
            rx = 1.0f;
        }
        if (rx != 0.0f || ry != 0.0f) {
            cd = RAD2DEG(atan2f(game->lgt[opr_lgt]->v.x, game->lgt[opr_lgt]->v.z));
            UTL_InitMatrix(&mtx);
            UTL_RotateY(&mtx, ry + cd);
            UTL_RotateX(&mtx, rx);
            UTL_RotateY(&mtx, -cd);
            UTL_Transform(&mtx, &game->lgt[opr_lgt]->v, &game->lgt[opr_lgt]->v);
            LGT_SetDirPos(game->lgt[opr_lgt], &game->lgt[opr_lgt]->v, NULL);
        }
    }
    DBG_FontPrint(NULL, 10, 220, "LgtNo:%2d", opr_lgt);
    DBG_FontPrint(NULL, 30, 260, " R:%4.2f", col.red);
    DBG_FontPrint(NULL, 30, 280, " G:%4.2f", col.green);
    DBG_FontPrint(NULL, 30, 300, " B:%4.2f", col.blue);
    if (opr_lgt > 0) {
        DBG_FontPrint(NULL, 30, 320, "Rotate");
        DBG_FontPrint(NULL, 50, 340, " X:%4.2f", game->lgt[opr_lgt]->v.x);
        DBG_FontPrint(NULL, 50, 360, " Y:%4.2f", game->lgt[opr_lgt]->v.y);
        DBG_FontPrint(NULL, 50, 380, " Z:%4.2f", game->lgt[opr_lgt]->v.z);
    }
    DBG_FontPrint(NULL, 20, lgt_csr * 20 + 260, "*");
}

/*
================
game_DrwLightCube

For tests; not called. Shows the directions of the lights as cubes around the player and the ball
================
*/
void game_DrwLightCube(GameInfo *game)
{
    RwRGBAReal col;
    int i;
    Lgt *lgt;
    RwFrame *frame;
    MagMtx *mtx;
    MagVec p;
    float k;

    frame = RpClumpGetFrame(game->cube_clump);
    mtx = RwFrameGetMatrix(frame);
    if (!mtx) {
        return;
    }
    for (i = 0; i < 20; i++) {
        if (i == 0 || i == 10) {
            continue;
        }
        lgt = game->lgt[i];
        col = *RpLightGetColor(lgt->rp_lgt);
        if (col.red == 0.0f && col.blue == 0.0f && col.green == 0.0f) {
            continue;
        }
        UTL_InitMatrix(mtx);
        UTL_WorldTranslate(mtx);
        if (i < 10) {
            PLYR_SetMatrix(&game->plyr_ary[0], mtx, game->plyr_ary[0].playing_motion);
            UTL_RotateY(mtx, -90.0f);
            SET_VECTOR(&p, 0.0f, 1.0f, 0.0f);
            k = 1.0f;
        } else {
            SET_VECTOR(&p, 0.0f, 0.1f, 0.0f);
            k = 0.1f;
        }
        UTL_Translate(mtx, &p);
        RwMatrixTransform(mtx, RwFrameGetMatrix(lgt->frame), rwCOMBINEPRECONCAT);
        SET_VECTOR(&p, 0.0f, 0.0f, -1.0f);
        UTL_Translate(mtx, &p);
        if (i == opr_lgt) {
            UTL_Scale(mtx, k * 0.1f);
        } else {
            UTL_Scale(mtx, k * 0.03f);
        }
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(frame);
        RpClumpRender(game->cube_clump);
    }
}

/*
================
game_DrwClubAdjParam

For tests; not called
================
*/
void game_DrwClubAdjParam(GameInfo *game)
{
    MagVec *p;
    MagVec *r;
    Plyr *plyr;
    int no;
    int m;

    if (game->drw_init_stat < GAME_DRW_INIT_STAT_END) {
        return;
    }
    if (game->club_adjust == 0) {
        return;
    }
    plyr = game->cur_plyr;
    no = plyr->pd->no;
    m = plyr->spnt[plyr->spnt_slct].swing.motion_type;

    DBG_FontPrint(NULL, 300, 60, "Motion Type = %d", m);
    p = &club_adj[no][m].p;
    DBG_FontPrint(NULL, 300, 80, "P:(%9.4f %9.4f %9.4f)", p->x, p->y, p->z);
    r = &club_adj[no][m].r;
    DBG_FontPrint(NULL, 300, 100, "R:(%9.4f %9.4f %9.4f)", r->x, r->y, r->z);
}

/*
================
game_DrwClsCheck

For tests; not called. Shows what the camera looks at, what is under it, or how high the ground is
================
*/
void game_DrwClsCheck(GameInfo *game)
{
    MagVec p;
    MagVec p2;
    Cls cls;
    int res;
    RpClump *clump;
    RwFrame *frame;
    MagMtx *mtx_p;
    MagMtx mtx;

    if (game->calg.alg_no != CALG_PAD_CONTROL) {
        return;
    }
    cls.layer = NULL;
    cls.tri = NULL;
    if (IPT_dbg_pad2->btn == 4) {
        p2 = game->cam.p;
        p = p2;
        p.y += 1.0f;
        p2.y = -5.0f;
        res = CLS_HitCheck(&cls, &p, &p2);
    } else if (IPT_dbg_pad2->btn == 8) {
        res = (int) CLS_GetPlayerHeight(&cls, &game->cam.p, 0.0f);
    } else {
        SET_VECTOR(&p, 0.0f, 0.0f, 50.0f);
        UTL_InitMatrix(&mtx);
        UTL_Translate(&mtx, &game->cam.p);
        UTL_RotateZXY(&mtx, &game->cam.r);
        UTL_Transform(&mtx, &p, &p);
        res = CLS_HitCheck(&cls, &game->cam.p, &p);
    }
    DBG_FontPrint(NULL, 50, 100, "%d", res);
    if (res) {
        clump = game_ball_clump[0][1];
        frame = RpClumpGetFrame(clump);
        mtx_p = RwFrameGetMatrix(frame);
        UTL_InitMatrix(mtx_p);
        UTL_WorldTranslate(mtx_p);
        UTL_Translate(mtx_p, &cls.APos);
        UTL_TurnVMatrix(mtx_p, &cls.Normal);
        UTL_RotateX(mtx_p, -90.0f);
        SET_VECTOR(&p, 4.0f, 40.0f, 4.0f);
        UTL_ScaleV(mtx_p, &p);
        RwMatrixUpdate(mtx_p);
        RwFrameUpdateObjects(frame);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
        RpClumpRender(clump);
        DBG_FontPrint(NULL, 50, 120, "%2d (%6.2f %6.2f %6.2f)", cls.attr, cls.APos.x, cls.APos.y, cls.APos.z);
    }
}

/*
================
game_DrwSpntFont

Shows the text of the chosen shot point and the distance in yards, over the point or, with the view from above, at the
bottom. The first pass measures the two lines, the second draws them. A "\a" begins the distance, which has a colour.
NOTE: lowcase is always 1. Both rows of width_tbl are the same
================
*/
void game_DrwSpntFont(GameInfo *game)
{
    LocalSpr lsp;
    char *str;
    char *test = "TEST";
    int i;
    int j;
    int cg;
    int spnt_idx;
    int size;
    int lowcase;
    float x;
    float y;
    float sx;
    float sy;
    float x2;
    float k;
    float width;
    float width2;
    float tmp;
    MagVec v;
    PlyrSpnt *spnt;
    static char width_tbl[2][41] = {
        {
            29, 28, 24, 28, 23, 23, 28, 29, 13, 25, 26, 24, 36, 28, 28, 27, 28, 28, 26, 24, 27, 27, 36, 26, 25, 25,
            16, 16, 25, 12, 27, 14, 27, 27, 29, 27, 27, 27, 27, 27, 25
        },
        {
            29, 28, 24, 28, 23, 23, 28, 29, 13, 25, 26, 24, 36, 28, 28, 27, 28, 28, 26, 24, 27, 27, 36, 26, 25, 25,
            16, 16, 25, 12, 27, 14, 27, 27, 29, 27, 27, 27, 27, 27, 25
        }
    };
    int dist;
    char num_buf[6];
    char str_buf[128];
    MagCol col;
    int color_flag;

    width = 0.0f;
    width2 = 0.0f;

    color_flag = 0;

    if (game->phase != GAME_PHASE_BALL_IMAGE) {
        return;
    }
    spnt = &game->cur_plyr->spnt[game->cur_plyr->spnt_slct];
    if (game->cur_plyr->spnt_num < 2 && spnt->swing.club == CLUB_PUTTER) {
        return;
    }
    spnt_idx = spnt->datSpntIdx;
    str = DAT_GetShotPntTbl(game->course, game->hole)[spnt_idx].explanation;

    tmp = UTL_GetDistanceXZ(&spnt->swing.ball.stop_p, &game->cur_plyr->ball.p);
    dist = (int) ((int) tmp / 0.914f);
    sprintf(num_buf, "\n\a%dy", dist);
    strcpy(str_buf, str);
    strcat(str_buf, num_buf);

    if (dist >= 220) {
        col.red = 255;
        col.green = 50;
        col.blue = 50;
        col.alpha = 255;
    } else if (dist >= 180) {
        col.red = 255;
        col.green = 255;
        col.blue = 0;
        col.alpha = 255;
    } else {
        col.red = 255;
        col.green = 255;
        col.blue = 255;
        col.alpha = 255;
    }

    if (game->adrsViewSlct == GAME_ADRSVIEW_SHTPOINT) {
        size = 0;
        sx = 320.0f;

        sy = 380.0f;
        k = 1.0f;
    } else {
        size = 1;
        SET_VECTOR(&v, 0.0f, 3.0f, 0.0f);
        RwV3dAdd(&v, &v, &spnt->pos);
        UTL_TransRWCoord(&v, &v);
        if (v.z < 0.1f) {
            return;
        }

        UTL_Trans2D(&v, &v);
        sx = v.x + 320.0f - 32.0f;
        sy = v.y + 224.0f;
        k = 0.6f;
    }
    for (j = 0; j < 2; j++) {
        x2 = sx;
        x = sx - width / 2.0f;
        y = sy;
        for (i = 0; str_buf[i]; i++) {
            cg = str_buf[i];
            lowcase = 1;
            if (cg == ',') {
                cg = 26;
            } else if (cg == '.') {
                cg = 27;
            } else if (cg == '?') {
                cg = 28;
            } else if (cg == '!') {
                cg = 29;
            } else if (cg >= 'A' && cg <= 'Z') {
                cg -= 'A';
            } else if (cg >= 'a' && cg <= 'z') {
                if (cg == 'y') {
                    cg = 40;
                } else {
                    cg -= 'a';
                    lowcase = 1;
                }
            } else if (cg >= '0' && cg <= '9') {
                cg = atoi((char *) &cg) + 30;    // cg is a string here: the digit and three zeros
            } else if (cg == '\n') {
                if (size == 1) {
                    x2 = x;
                    x = sx - width / 2.0f;
                    y += k * 24.0f;
                }
                continue;
            } else if (cg == '\a') {
                x2 = x;
                x = sx - width2 / 2.0f;
                y += k * 24.0f;

                if (j > 0) {
                    color_flag = 1;
                }
                continue;
            } else {
                x += k * 16.0f;
                continue;
            }

            if (j > 0) {
                SPR_SetSprInfo(0, cg, &lsp);
                if (color_flag == 1) {
                    lsp.col = col;
                }
                if (size == 0) {
                    SPR_NormSpr(&lsp, 255, 0, x, y);
                } else {
                    SPR_ScaleSpr(&lsp, 255, x, y, k, k);
                }
            }
            x += width_tbl[lowcase][cg] * k;
        }
        if (j == 0) {
            width = MAX(x, x2) - sx;
            width2 = MIN(x, x2) - sx;
        }
    }
}

/*
================
RWIM2DVERTEXSetScreen
================
*/
static inline void RWIM2DVERTEXSetScreen(RwSky2DVertex *v2d, float x, float y, float z)
{
    v2d->u.els.scrVertex.x = x;
    v2d->u.els.scrVertex.y = y;
    v2d->u.els.scrVertex.z = z;
}

/*
================
RWIM2DVERTEXSetUV
================
*/
static inline void RWIM2DVERTEXSetUV(RwSky2DVertex *v2d, float u, float v)
{
    RwReal nearClip;
    RwReal recipZ;

    nearClip = RwCameraGetNearClipPlane(CAM_GetCurrent()->rw_cam);
    recipZ = 1.0f / nearClip;
    v2d->u.els.u = u;
    v2d->u.els.v = v;
    v2d->u.els.recipZ = recipZ;
}

/*
================
game_DrwSprZ

Draws a sprite at a depth: x and y are in the picture, z is the distance from the camera. Not called
================
*/
void game_DrwSprZ(LocalSpr *sp, int alpha, float x, float y, float z, float k)
{
    MagVec points[4];
    MagVec trans;
    RwSky2DVertex v2d[4];
    float uvbox[4];
    float fk;
    float fmin;
    float fmax;
    float fc;
    float nc;
    int i;
    int mt;
    Cam *cam;

    mt = MEM_SetType(MAGSYS_MEMTYPE_VULD);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sp->raster);

    cam = CAM_GetCurrent();
    fmin = RwIm2DGetNearScreenZ();
    fmax = RwIm2DGetFarScreenZ();
    fc = RwCameraGetFarClipPlane(cam->rw_cam);
    nc = RwCameraGetNearClipPlane(cam->rw_cam);
    fk = (fmax - fmin) / (fc - nc);
    z = fmin + fk * fc * (1.0f - nc / (z - 0.1f));

    SET_VECTOR(&trans, x, y, z);

    SET_VECTOR(&points[0], 0.0f - sp->w / 2.0f, 0.0f - sp->h, 0.0f);
    SET_VECTOR(&points[1], sp->w / 2.0f + 0.0f, 0.0f - sp->h, 0.0f);
    SET_VECTOR(&points[2], 0.0f - sp->w / 2.0f, 0.0f, 0.0f);
    SET_VECTOR(&points[3], sp->w / 2.0f + 0.0f, 0.0f, 0.0f);

    for (i = 0; i < 4; i++) {
        RwV3dScale(&points[i], &points[i], k);
        RwV3dAdd(&points[i], &points[i], &trans);
    }
    for (i = 0; i < 4; i++) {
        RWIM2DVERTEXSetScreen(&v2d[i], points[i].x, points[i].y, points[i].z);
        RwIm2DVertexSetIntRGBA(&v2d[i], sp->col.red, sp->col.green, sp->col.blue, alpha);
    }
    uvbox[0] = sp->u / RwRasterGetWidth(sp->raster);
    uvbox[1] = sp->w / RwRasterGetWidth(sp->raster) + uvbox[0];
    uvbox[2] = sp->v / RwRasterGetHeight(sp->raster);
    uvbox[3] = sp->h / RwRasterGetHeight(sp->raster) + uvbox[2];
    RWIM2DVERTEXSetUV(&v2d[0], uvbox[0], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[1], uvbox[1], uvbox[2]);
    RWIM2DVERTEXSetUV(&v2d[2], uvbox[0], uvbox[3]);
    RWIM2DVERTEXSetUV(&v2d[3], uvbox[1], uvbox[3]);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v2d, 4);
    MEM_SetType(mt);
}

/*
================
game_DrwHoleLoading

Shows the picture of the hole while it loads, in two halves, with the word "loading". Two holes share a file: c1h0102.mrg
has c1h01l.bmp and c1h01r.bmp for the first hole, c1h02l.bmp and c1h02r.bmp for the second
================
*/
void game_DrwHoleLoading(GameInfo *game)
{
    static char *pathName[3] = { "cors1/", "cors2/", "cors3/" };
    static char *pakFileName[3][18] = {
        {
            "c1h0102.mrg", "c1h0304.mrg", "c1h0506.mrg", "c1h0708.mrg", "c1h0910.mrg", "c1h1112.mrg",
            "c1h1314.mrg", "c1h1516.mrg", "c1h1718.mrg"
        },
        {
            "c2h0102.mrg", "c2h0304.mrg", "c2h0506.mrg", "c2h0708.mrg", "c2h0910.mrg", "c2h1112.mrg",
            "c2h1314.mrg", "c2h1516.mrg", "c2h1718.mrg"
        },
        {
            "c3h0102.mrg", "c3h0304.mrg", "c3h0506.mrg", "c3h0708.mrg", "c3h0910.mrg", "c3h1112.mrg",
            "c3h1314.mrg", "c3h1516.mrg", "c3h1718.mrg"
        }
    };
    static RWFASTSPRITE spr[3];
    char path[64];
    char fname[64];
    char tmpfile[128];
    char *p1;
    char *p2;
    int course;
    int hole;
    Cam t_cam;
    Cam *cam;

    cam = NULL;

    course = game->course;
    hole = game->hole;

    strcpy(path, "cdrom0:/");

    strcat(path, pathName[course]);
    strcpy(fname, pakFileName[course][hole / 2]);
    strcpy(tmpfile, path);
    strcat(tmpfile, fname);
    MAGSYS_ConvCdFname(tmpfile, 0);

    if (MAGSYS_ReadMrgFile(tmpfile, 0x180000) < 0) {
        printf("--- file %s could not open.\n", tmpfile);
        return;
    }

    if (!game->calg.cam) {
        cam = &t_cam;
        CAM_Init(cam);
    } else {
        cam = game->calg.cam;
    }
    CAM_SetCurrent(cam);
    CAM_Clear();
    CAM_Begin();

    SPR_SetDefaultRenderState();

    if (hole % 2 == 0) {
        p1 = tmpfile;
        strncpy(tmpfile, fname, 5);
        p1 += 5;
        strcpy(p1, "l.bmp");
    } else {
        p1 = tmpfile;
        p2 = fname;
        strncpy(tmpfile, fname, 3);
        p1 += 3;
        p2 += 5;
        strncpy(p1, p2, 2);
        p1 += 2;
        strcpy(p1, "l.bmp");
    }
    printf("left side file name = %s\n", tmpfile);
    spr[0].raster = NULL;
    UTL_ReadBmpTex(&spr[0].raster, path, tmpfile, NULL);
    spr[0].col.red = 255;
    spr[0].col.green = 255;
    spr[0].col.blue = 255;
    spr[0].col.alpha = 255;
    spr[0].p0.x = 1.0f;
    spr[0].p0.y = 0.0f;
    spr[0].p0.z = 0.0f;
    spr[0].p1.x = 320.0f;
    spr[0].p1.y = 447.0f;
    spr[0].p1.z = 0.0f;
    spr[0].w = 320.0f;
    spr[0].h = 448.0f;
    spr[0].u = 0.0f;
    spr[0].v = 0.0f;

    p1 = tmpfile;
    p1 += 5;
    strcpy(p1, "r.bmp");
    printf("right side file name = %s\n", tmpfile);
    spr[1].raster = NULL;
    UTL_ReadBmpTex(&spr[1].raster, path, tmpfile, NULL);
    spr[1].col.red = 255;
    spr[1].col.green = 255;
    spr[1].col.blue = 255;
    spr[1].col.alpha = 255;
    spr[1].p0.x = 320.0f;
    spr[1].p0.y = 0.0f;
    spr[1].p0.z = 0.0f;
    spr[1].p1.x = 639.0f;
    spr[1].p1.y = 447.0f;
    spr[1].p1.z = 0.0f;
    spr[1].w = 320.0f;
    spr[1].h = 448.0f;
    spr[1].u = 0.0f;
    spr[1].v = 0.0f;

    strcpy(tmpfile, "loading.png");
    spr[2].raster = NULL;
    UTL_ReadBmpTex(&spr[2].raster, path, tmpfile, NULL);

    spr[2].col.red = 255;
    spr[2].col.green = 255;
    spr[2].col.blue = 255;
    spr[2].col.alpha = 255;
    spr[2].p0.x = 316.0f;
    spr[2].p0.y = 366.0f;
    spr[2].p0.z = 0.0f;
    spr[2].p1.x = 639.0f;
    spr[2].p1.y = 391.0f;
    spr[2].p1.z = 0.0f;
    spr[2].w = 324.0f;
    spr[2].h = 32.0f;
    spr[2].u = 0.0f;
    spr[2].v = 0.0f;

    RWSortFastSprite(&spr[0]);
    RWSortFastSprite(&spr[1]);
    RWSortFastSprite(&spr[2]);

    CAM_End();
    CAM_ShowRaster();

    MAGSYS_ReleaseMrgFile();
    RwRasterDestroy(spr[0].raster);
    RwRasterDestroy(spr[1].raster);
    RwRasterDestroy(spr[2].raster);
    if (!game->calg.cam) {
        CAM_Term(cam);
    }
}

/*
================
game_DrwInit

Loads one part of what a hole needs, by drw_init_stat. 0 to 4 are for the round; every hole begins at 5
================
*/
void game_DrwInit(GameInfo *game)
{
    RpWorld *new_world;
    int i;
    int j;
    int mrg_flag;

    switch (game->drw_init_stat) {
    case GAME_DRW_INIT_STAT_CAM:
        CORS_SetClsBuf(game->mrg_file_buf);
        printf("\n++++++++ Spr Buff Size = %x ++++++++\n\n", 0x460000 - 1856000);    // see game_InitWork
        CAM_Init(&game->cam);
        CALG_Init(&game->calg, &game->cam);
        game_DrwInitShot(game);

        game->calg.ptr[0] = game;
        game->calg.tgt_p = &game->plyr_ary[0].ball.p;
        game->calg.tgt_v = &game->plyr_ary[0].ball.velocity;
        game->calg.tgt_r = &game->plyr_ary[0].ball.r;
        game->drw_init_stat = GAME_DRW_INIT_STAT_CHARA;
        break;
    case GAME_DRW_INIT_STAT_CHARA:
        i = MEM_SetType(MAGSYS_MEMTYPE_CHARA_INIT);
        game_DrwInitChara(game);
        if (MAGSYS_ReadMrgFile("cdrom0:/ball.mrg", 0x180000) < 0) {
            printf("--- file 'ball.mrg' could not open.\n");
        }
        game_DrwInitClub(game);
        ANM_InitManTod();
        MEM_SetType(i);

        game->drw_init_stat = GAME_DRW_INIT_STAT_EFCT;
        break;
    case GAME_DRW_INIT_STAT_EFCT:
        i = MEM_SetType(MAGSYS_MEMTYPE_LENZ_FLARE);
        game_LnzLoadData(game);
        MEM_SetType(i);

        game_LoadImage(game);
        game_EfcLoadData(game);
        game->drw_init_stat = GAME_DRW_INIT_STAT_BALL;
        break;
    case GAME_DRW_INIT_STAT_BALL:
        game_InitLoadInfo();
        i = MEM_SetType(MAGSYS_MEMTYPE_BALL);
        game_LoadBallData(game, 0);
        MEM_SetType(i);
        game->drw_init_stat = GAME_DRW_INIT_STAT_CUBE;
        break;
    case GAME_DRW_INIT_STAT_CUBE:
        i = MEM_SetType(MAGSYS_MEMTYPE_CUBE);
        game_LoadTestCube(game);
        CORS_ReadKusa();
        MEM_SetType(i);
        MAGSYS_ReleaseMrgFile();
        game->drw_init_stat = GAME_DRW_INIT_STAT_CORS;
        break;
    case GAME_DRW_INIT_STAT_CORS:
        mrg_flag = 0;

        RwResourcesEmptyArena();
        if (game->cors_mrg_load == 0) {
            if (!game_ReadCorsMrg(game, game->hole)) {
                game->cors_mrg_load = 1;
            } else {
                // nothing under this test in the release
            }
        }

        if (game->cors_mrg_load == 1) {
            while (!MAGSYS_IsLoadFileEnd()) {
                ;
            }

            game->cors_mrg_load = 2;
        }
        if (game->cors_mrg_load != 1) {
            MAGSYS_SetMrgFileAdr(game->mrg_file_buf);
            mrg_flag = 1;
        }

        new_world = CORS_DataChange(game->course, game->hole, mrg_flag, game->stx_file_buf, 1044000);

        if (new_world && new_world != GLB_world) {
            CAM_ChangeWorld(GLB_world, new_world);
            GLB_world = new_world;
        }

        game->drw_init_stat = GAME_DRW_INIT_STAT_LGT;
        break;
    case GAME_DRW_INIT_STAT_LGT:
        game->lgt[GAME_LGT_CHARA_AMBIENT] = LGT_CreateAmbient(GLB_world);

        for (i = 1; i < 20; i++) {
            game->lgt[i] = LGT_CreateDirectional(GLB_world);
            if (i >= 2) {
                LGT_SetColor(game->lgt[i], 0.0f, 0.0f, 0.0f);
            }
        }
        game_LoadRadar(game);
        game_LoadLight(game);
        CORS_MoveClsBuf();

        MAGSYS_ReleaseMrgFile2();

        game->drw_init_stat = GAME_DRW_INIT_STAT_OTHER;
        break;
    case GAME_DRW_INIT_STAT_OTHER:
        for (j = 0; j < GOLF_PLAYER_MAX; j++) {
            for (i = 0; i < 10; i++) {
                SET_VECTOR(&club_adj2[j][i].p, 0.0f, 0.0f, 0.0f);
                SET_VECTOR(&club_adj2[j][i].r, 0.0f, 0.0f, 0.0f);
            }
        }

        game->calg.next_alg_no = CALG_PAD_CONTROL;
        game->drw_init_stat = GAME_DRW_INIT_STAT_END;
        if (game->morph_clump) {
            RpWorldAddClump(GLB_world, game->morph_clump);
        }
        break;
    }
}

/*
================
game_DrwInitShot

Gets the camera ready for a shot
================
*/
void game_DrwInitShot(GameInfo *game)
{
    CALG_Init(&game->calg, &game->cam);

    game_CamInit(game);
    game_drw_ball_cls.tri = NULL;
    game_drw_plyr_cls.tri = NULL;
    game_drw_ball_cls.layer = NULL;
    game_drw_plyr_cls.layer = NULL;
}

/*
================
game_DrwExec

Draws a frame
================
*/
void game_DrwExec(GameInfo *game)
{
    static float cnt = 0.0f;
    float z;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static MagVec r;
    static MagVec p;
    int i;
    int mt;
    int disp;

    if (cnt == 0.0f) {
        p.x = 0.0f;
        p.y = 10.65f;
        p.z = 0.0f;
        r.x = 0.0f;
        r.y = 0.0f;
        r.z = 0.0f;
    }
    if (!game->disp) {
        return;
    }
    CAM_SetCurrent(game->calg.cam);
    CAM_Clear();
    i = MEM_SetType(MAGSYS_MEMTYPE_CAM);
    CAM_Begin();
    MEM_SetType(i);
    if (game->drw_init_stat == GAME_DRW_INIT_STAT_END) {
        game->plyr_disp = 0;
        CORS_SetPinDrawSw(game->cur_plyr->drwBall.pin_exist);
        disp = 0;

        if (!game_ChkGroundFairwayGreen(game)) {
            CORS_DrwGreenFairway();
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
            disp = 1;
        } else {
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
        }

        game_SetShadowRenderState();
        DBG_TimeStart(4);
        game_DrwPlayerShadow(game, game->cur_plyr);
        DBG_TimeEnd(4);
        if (!disp) {
            CORS_DrwGreenFairway();
        }
        DBG_TimeStart(5);
        CORS_Drw();
        DBG_TimeEnd(5);

        DBG_TimeStart(6);
        CORS_DrwTree(0);
        if (game->kusa_drw) {
            CORS_DrwKusa();
        }
        DBG_TimeEnd(6);
        CORS_DrwSandStorm();
        game_DrwBallShadow(game);
        mt = MEM_SetType(MAGSYS_MEMTYPE_DRW_PLAYER);
        DBG_TimeStart(7);
        game_DrwPlayer(game);
        DBG_TimeEnd(7);
        DBG_TimeStart(8);
        MEM_SetType(mt);
        game_DrwBall(game);
        if (game->course == 2 && (game->hole == 16 || game->hole == 17)) {
            CORS_DrwTree(1);
        }
        game_EfcDrwEffect(game);

        game_LnzDrwData(game);

        mt = MEM_SetType(MAGSYS_MEMTYPE_DRW_IMAGE);
        game_DrwImage(game);
        MEM_SetType(mt);

        DBG_TimeEnd(8);

        DBG_TimeStart(9);
        SPR_SetDefaultRenderState();
        TSK_Exec(GAME_TSK_SPR);

        game_DrwSpntFont(game);

        DBG_TimeEnd(9);
    }
    DBG_TimeStart(10);

    DBG_TimeEnd(10);
    DBG_TimeStart(11);
    CAM_End();
    CAM_ShowRaster();
    DBG_TimeEnd(11);
}
