// cdrom.c -- loads files from the disc, whole or through RenderWare's file functions, and reads merge files
//
// A merge file holds many small files, packed as UTL_Unpak reads them: the size of each stands 16 bytes in front of it. Its
// first entry is a list of names, one to a line, that ends with a '_'; the file at place i of the list is entry i + 1. While a
// merge file is set, its files are found before those on the disc.
//
// Data in it may be packed; "CMPR" or "CMP3" in front says so. A count byte n above 0 is followed by n bytes to copy, one below
// 0 by what to repeat -n times: one byte in CMPR, three in CMP3. A count of 0 ends the data.
//
// Files on the disc are looked up in a table of their places first.

#include "common.h"

#define MAP_FILE_NUM 193    // our name

// files on the disc, with their first and last sectors and their lengths in sectors
MAPFile mapFile[MAP_FILE_NUM] = {
    { "\\MOV\\GOLFSHU.PSS;1", 37, 33525, 33489 },
    { "\\MOV\\GOLFOPEN.PSS;1", 33526, 61926, 28401 },
    { "\\MOV\\MAGI.PSS;1", 61927, 65775, 3849 },
    { "\\MOV\\RWSPLASH.PSS;1", 65776, 69288, 3513 },
    { "\\SOUND\\DATA\\PLAY1.INT;1", 69289, 91578, 22290 },
    { "\\SOUND\\DATA\\GOLFENG2.VGS;1", 91579, 95242, 3664 },
    { "\\SOUND\\DATA\\PLAY2.INT;1", 95243, 112714, 17472 },
    { "\\SOUND\\DATA\\PLAY3.INT;1", 112715, 135392, 22678 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.BDS;1", 135393, 136065, 673 },
    { "\\SOUND\\JAMDATA\\GOLFSHHN.BDS;1", 136066, 136171, 106 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.HDS;1", 136172, 136181, 10 },
    { "\\SOUND\\JAMDATA\\GOLFSHHN.HDS;1", 136182, 136184, 3 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.SQS;1", 136185, 136186, 2 },
    { "\\CORS1\\C1H0102.MRG;1", 136187, 136368, 182 },
    { "\\CORS1\\C1H7.MRG;1", 136369, 137743, 1375 },
    { "\\CORS1\\C1H9.MRG;1", 137744, 139775, 2032 },
    { "\\CORS1\\C1H8.MRG;1", 139776, 141570, 1795 },
    { "\\CORS1\\C1H3.MRG;1", 141571, 143194, 1624 },
    { "\\CORS1\\C1HA.MRG;1", 143195, 144810, 1616 },
    { "\\CORS1\\C1HC.MRG;1", 144811, 146724, 1914 },
    { "\\CORS1\\C1HD.MRG;1", 146725, 148261, 1537 },
    { "\\CORS1\\C1HE.MRG;1", 148262, 150380, 2119 },
    { "\\CORS1\\C1H0708.MRG;1", 150381, 150559, 179 },
    { "\\CORS1\\C1H0910.MRG;1", 150560, 150729, 170 },
    { "\\CORS1\\C1H1112.MRG;1", 150730, 150926, 197 },
    { "\\CORS1\\C1H1314.MRG;1", 150927, 151124, 198 },
    { "\\CORS1\\C1H0304.MRG;1", 151125, 151320, 196 },
    { "\\CORS1\\C1H0506.MRG;1", 151321, 151506, 186 },
    { "\\CORS1\\C1H1516.MRG;1", 151507, 151702, 196 },
    { "\\CORS1\\C1H1718.MRG;1", 151703, 151883, 181 },
    { "\\CORS1\\C1H2.MRG;1", 151884, 153434, 1551 },
    { "\\CORS1\\C1HF.MRG;1", 153435, 155055, 1621 },
    { "\\CORS1\\C1HG.MRG;1", 155056, 156580, 1525 },
    { "\\CORS1\\C1H5.MRG;1", 156581, 158701, 2121 },
    { "\\CORS1\\C1HH.MRG;1", 158702, 160144, 1443 },
    { "\\CORS1\\C1HI.MRG;1", 160145, 162375, 2231 },
    { "\\CORS1\\C1H4.MRG;1", 162376, 164592, 2217 },
    { "\\CORS1\\C1H6.MRG;1", 164593, 166383, 1791 },
    { "\\CORS1\\C1H1.MRG;1", 166384, 168580, 2197 },
    { "\\CORS1\\C1HB.MRG;1", 168581, 170398, 1818 },
    { "\\CORS2\\C2H1.MRG;1", 170399, 172272, 1874 },
    { "\\CORS2\\C2H2.MRG;1", 172273, 174232, 1960 },
    { "\\CORS2\\C2H3.MRG;1", 174233, 176252, 2020 },
    { "\\CORS2\\C2H4.MRG;1", 176253, 177767, 1515 },
    { "\\CORS2\\C2H5.MRG;1", 177768, 179605, 1838 },
    { "\\CORS2\\C2H6.MRG;1", 179606, 181482, 1877 },
    { "\\CORS2\\C2H7.MRG;1", 181483, 183283, 1801 },
    { "\\CORS2\\C2H8.MRG;1", 183284, 185091, 1808 },
    { "\\CORS2\\C2H9.MRG;1", 185092, 187056, 1965 },
    { "\\CORS2\\C2HA.MRG;1", 187057, 188508, 1452 },
    { "\\CORS2\\C2HB.MRG;1", 188509, 190275, 1767 },
    { "\\CORS2\\C2HC.MRG;1", 190276, 192197, 1922 },
    { "\\CORS2\\C2HD.MRG;1", 192198, 193871, 1674 },
    { "\\CORS2\\C2HE.MRG;1", 193872, 195683, 1812 },
    { "\\CORS2\\C2HF.MRG;1", 195684, 197212, 1529 },
    { "\\CORS2\\C2HG.MRG;1", 197213, 199011, 1799 },
    { "\\CORS2\\C2HH.MRG;1", 199012, 201179, 2168 },
    { "\\CORS2\\C2HI.MRG;1", 201180, 203034, 1855 },
    { "\\CORS2\\C2H0102.MRG;1", 203035, 203207, 173 },
    { "\\CORS2\\C2H0304.MRG;1", 203208, 203404, 197 },
    { "\\CORS2\\C2H0506.MRG;1", 203405, 203597, 193 },
    { "\\CORS2\\C2H0708.MRG;1", 203598, 203792, 195 },
    { "\\CORS2\\C2H0910.MRG;1", 203793, 203980, 188 },
    { "\\CORS2\\C2H1112.MRG;1", 203981, 204177, 197 },
    { "\\CORS2\\C2H1314.MRG;1", 204178, 204368, 191 },
    { "\\CORS2\\C2H1516.MRG;1", 204369, 204559, 191 },
    { "\\CORS2\\C2H1718.MRG;1", 204560, 204737, 178 },
    { "\\CORS3\\C3H1.MRG;1", 204738, 206371, 1634 },
    { "\\CORS3\\C3H2.MRG;1", 206372, 207833, 1462 },
    { "\\CORS3\\C3H3.MRG;1", 207834, 209314, 1481 },
    { "\\CORS3\\C3H4.MRG;1", 209315, 211000, 1686 },
    { "\\CORS3\\C3H5.MRG;1", 211001, 212591, 1591 },
    { "\\CORS3\\C3H6.MRG;1", 212592, 214233, 1642 },
    { "\\CORS3\\C3HB.MRG;1", 214234, 216127, 1894 },
    { "\\CORS3\\C3HI.MRG;1", 216128, 217907, 1780 },
    { "\\CORS3\\C3H9.MRG;1", 217908, 219553, 1646 },
    { "\\CORS3\\C3HA.MRG;1", 219554, 221494, 1941 },
    { "\\CORS3\\C3HH.MRG;1", 221495, 223180, 1686 },
    { "\\CORS3\\C3HF.MRG;1", 223181, 224837, 1657 },
    { "\\CORS3\\C3HD.MRG;1", 224838, 226502, 1665 },
    { "\\CORS3\\C3HE.MRG;1", 226503, 228189, 1687 },
    { "\\CORS3\\C3HC.MRG;1", 228190, 230104, 1915 },
    { "\\CORS3\\C3HG.MRG;1", 230105, 231594, 1490 },
    { "\\CORS3\\C3H0910.MRG;1", 231595, 231765, 171 },
    { "\\CORS3\\C3H1112.MRG;1", 231766, 231962, 197 },
    { "\\CORS3\\C3H1516.MRG;1", 231963, 232160, 198 },
    { "\\CORS3\\C3H1718.MRG;1", 232161, 232337, 177 },
    { "\\CORS3\\C3H8.MRG;1", 232338, 234108, 1771 },
    { "\\CORS3\\C3H0102.MRG;1", 234109, 234300, 192 },
    { "\\CORS3\\C3H0304.MRG;1", 234301, 234489, 189 },
    { "\\CORS3\\C3H0506.MRG;1", 234490, 234686, 197 },
    { "\\CORS3\\C3H0708.MRG;1", 234687, 234875, 189 },
    { "\\CORS3\\C3H1314.MRG;1", 234876, 235066, 191 },
    { "\\CORS3\\C3H7.MRG;1", 235067, 237087, 2021 },
    { "\\TEXTURES\\OPENING.MRG;1", 237088, 238754, 1667 },
    { "\\TEXTURES\\SAME\\BACK.PNG;1", 238755, 239118, 364 },
    { "\\TEXTURES\\SAME\\T01_ALL.PNG;1", 239119, 239495, 377 },
    { "\\TEXTURES\\SAME\\TK01_STR.PNG;1", 239496, 239868, 373 },
    { "\\TEXTURES\\SAME\\TK02_REI.PNG;1", 239869, 240242, 374 },
    { "\\TEXTURES\\MEM\\MS2\\MSG22.PNG;1", 240243, 240255, 13 },
    { "\\TEXTURES\\MEM\\MS2\\MSG23.PNG;1", 240256, 240261, 6 },
    { "\\TEXTURES\\MEM\\MS2\\MSG24.PNG;1", 240262, 240275, 14 },
    { "\\TEXTURES\\MEM\\MS2\\MSG25.PNG;1", 240276, 240282, 7 },
    { "\\TEXTURES\\MEM\\MS2\\MSG26.PNG;1", 240283, 240288, 6 },
    { "\\TEXTURES\\MEM\\MS2\\MSG27.PNG;1", 240289, 240293, 5 },
    { "\\TEXTURES\\MEM\\MS2\\MSG28.PNG;1", 240294, 240303, 10 },
    { "\\TEXTURES\\MEM\\MS2\\MSG29.PNG;1", 240304, 240320, 17 },
    { "\\TEXTURES\\MEM\\MS2\\MSG30.PNG;1", 240321, 240336, 16 },
    { "\\TEXTURES\\MEM\\MS2\\MSG31.PNG;1", 240337, 240352, 16 },
    { "\\TEXTURES\\MEM\\MS2\\MSG32.PNG;1", 240353, 240370, 18 },
    { "\\TEXTURES\\MEM\\MS2\\MSG33.PNG;1", 240371, 240384, 14 },
    { "\\TEXTURES\\MEM\\MS2\\MSG34.PNG;1", 240385, 240391, 7 },
    { "\\TEXTURES\\MEM\\MS2\\MSG35.PNG;1", 240392, 240397, 6 },
    { "\\TEXTURES\\MEM\\MS2\\MSG36.PNG;1", 240398, 240402, 5 },
    { "\\TEXTURES\\MEM\\MS2\\MSG37.PNG;1", 240403, 240406, 4 },
    { "\\TEXTURES\\MEM\\MS2\\MSG38.PNG;1", 240407, 240413, 7 },
    { "\\TEXTURES\\MEM\\MS2\\MSG39.PNG;1", 240414, 240436, 23 },
    { "\\TEXTURES\\MEM\\MS2\\MSG40.PNG;1", 240437, 240455, 19 },
    { "\\TEXTURES\\MEM\\MS2\\MSG41.PNG;1", 240456, 240474, 19 },
    { "\\TEXTURES\\MEM\\MS2\\MSG42.PNG;1", 240475, 240489, 15 },
    { "\\TEXTURES\\MEM\\MS2\\MSG43.PNG;1", 240490, 240509, 20 },
    { "\\TEXTURES\\MEM\\MS2\\MSG44.PNG;1", 240510, 240516, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG00.PNG;1", 240517, 240523, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG01.PNG;1", 240524, 240536, 13 },
    { "\\TEXTURES\\MEM\\MS1\\MSG02.PNG;1", 240537, 240543, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG03.PNG;1", 240544, 240561, 18 },
    { "\\TEXTURES\\MEM\\MS1\\MSG04.PNG;1", 240562, 240578, 17 },
    { "\\TEXTURES\\MEM\\MS1\\MSG05.PNG;1", 240579, 240597, 19 },
    { "\\TEXTURES\\MEM\\MS1\\MSG06.PNG;1", 240598, 240616, 19 },
    { "\\TEXTURES\\MEM\\MS1\\MSG07.PNG;1", 240617, 240634, 18 },
    { "\\TEXTURES\\MEM\\MS1\\MSG08.PNG;1", 240635, 240652, 18 },
    { "\\TEXTURES\\MEM\\MS1\\MSG09.PNG;1", 240653, 240669, 17 },
    { "\\TEXTURES\\MEM\\MS1\\MSG10.PNG;1", 240670, 240679, 10 },
    { "\\TEXTURES\\MEM\\MS1\\MSG11.PNG;1", 240680, 240689, 10 },
    { "\\TEXTURES\\MEM\\MS1\\MSG12.PNG;1", 240690, 240705, 16 },
    { "\\TEXTURES\\MEM\\MS1\\MSG13.PNG;1", 240706, 240720, 15 },
    { "\\TEXTURES\\MEM\\MS1\\MSG14.PNG;1", 240721, 240738, 18 },
    { "\\TEXTURES\\MEM\\MS1\\MSG15.PNG;1", 240739, 240755, 17 },
    { "\\TEXTURES\\MEM\\MS1\\MSG16.PNG;1", 240756, 240768, 13 },
    { "\\TEXTURES\\MEM\\MS1\\MSG17.PNG;1", 240769, 240781, 13 },
    { "\\TEXTURES\\MEM\\MS1\\MSG18.PNG;1", 240782, 240796, 15 },
    { "\\TEXTURES\\MEM\\MS1\\MSG19.PNG;1", 240797, 240820, 24 },
    { "\\TEXTURES\\MEM\\MS1\\MSG20.PNG;1", 240821, 240844, 24 },
    { "\\TEXTURES\\MEM\\MS1\\MSG21.PNG;1", 240845, 240850, 6 },
    { "\\STX\\GAME.STX;1", 240851, 241179, 329 },
    { "\\STX\\H_PRE.STX;1", 241180, 241399, 220 },
    { "\\STX\\TOUR.STX;1", 241400, 241506, 107 },
    { "\\STX\\JOUI.STX;1", 241507, 241652, 146 },
    { "\\STX\\LEAD.STX;1", 241653, 241819, 167 },
    { "\\STX\\SEI.STX;1", 241820, 241951, 132 },
    { "\\STX\\TEST.STX;1", 241952, 242024, 73 },
    { "\\STX\\BACK1.STX;1", 242025, 242197, 173 },
    { "\\STX\\LEADER.STX;1", 242198, 242289, 92 },
    { "\\STX\\SCORE.STX;1", 242290, 242324, 35 },
    { "\\STX\\CUP.STX;1", 242325, 242604, 280 },
    { "\\STX\\BACK2.STX;1", 242605, 242763, 159 },
    { "\\STX\\BACK3.STX;1", 242764, 242899, 136 },
    { "\\IOP\\IOPRP153.IMG;1", 242900, 242940, 41 },
    { "\\IOP\\SIO2MAN.IRX;1", 242941, 242945, 5 },
    { "\\IOP\\PADMAN.IRX;1", 242946, 242965, 20 },
    { "\\IOP\\MCMAN.IRX;1", 242966, 243003, 38 },
    { "\\IOP\\MCSERV.IRX;1", 243004, 243006, 3 },
    { "\\IOP\\LIBSD.IRX;1", 243007, 243019, 13 },
    { "\\IOP\\SDRDRV.IRX;1", 243020, 243023, 4 },
    { "\\IOP\\MODMIDI.IRX;1", 243024, 243033, 10 },
    { "\\IOP\\MODHSYN.IRX;1", 243034, 243052, 19 },
    { "\\IOP\\MODMSIN.IRX;1", 243053, 243054, 2 },
    { "\\IOP\\CSLSYS.IRX;1", 243055, 243092, 38 },
    { "\\IOP\\CSLSTR.IRX;1", 243093, 243120, 28 },
    { "\\IOP\\CDVDFSV.IRX;1", 243121, 243129, 9 },
    { "\\IOP\\CDVDMAN.IRX;1", 243130, 243142, 13 },
    { "\\IOP\\ILINK.IRX;1", 243143, 243210, 68 },
    { "\\IOP\\ILSOCK.IRX;1", 243211, 243217, 7 },
    { "\\IOP\\MODDELAY.IRX;1", 243218, 243220, 3 },
    { "\\IOP\\MODMONO.IRX;1", 243221, 243223, 3 },
    { "\\IOP\\MODSSYN.IRX;1", 243224, 243226, 3 },
    { "\\IOP\\MTAPMAN.IRX;1", 243227, 243231, 5 },
    { "\\IOP\\RSPU2DRV.IRX;1", 243232, 243297, 66 },
    { "\\IOP\\USBD.IRX;1", 243298, 243311, 14 },
    { "\\IOP\\ADPCM.IRX;1", 243312, 243332, 21 },
    { "\\IOP\\MEM2MB.IRX;1", 243333, 243333, 1 },
    { "\\ICON1.ICO;1", 243334, 243342, 9 },
    { "\\SYSTEM.CNF;1", 243343, 243343, 1 },
    { "\\DUMMY.BMP;1", 243344, 243344, 1 },
    { "\\CHAR0.MRG;1", 243345, 243914, 570 },
    { "\\CHAR1.MRG;1", 243915, 244510, 596 },
    { "\\CHAR2.MRG;1", 244511, 245150, 640 },
    { "\\CHAR3.MRG;1", 245151, 245776, 626 },
    { "\\CHAR4.MRG;1", 245777, 246389, 613 },
    { "\\CHAR5.MRG;1", 246390, 247074, 685 },
    { "\\CHAR6.MRG;1", 247075, 247646, 572 },
    { "\\BALL.MRG;1", 247647, 248479, 833 },
    { "\\SLPS_200.37;1", 248480, 251193, 2714 }
};
static void *read_buf[3] = { NULL };
static void *read_ptr[3] = { NULL };
static char **dummy_file_tbl = NULL;
static RwFileFunctions org_file_functions;
static unsigned long read_size[3];
sceCdlFILE loading_fp;
sceCdRMode loading_cdr_mode;
void *loading_adr;
int loading_flag;
static char dummy_fname[128];
static void *dummy_file_buf;
static void *dummy_read_ptr;
static char mrg_fname[128];
static void *mrg_file_buf;
static void *mrg_read_ptr;
static size_t mrg_read_size;
static int mrg_cmp_type;
static int mrg_ext_size;
static char *mrg_tmp_ext_buf_p;
static int mrg_tmp_ext_size;
static int mrg_read_cnt;
static u_long128 *mrg_read_top;
static char mrg_tmp_ext_buf[1024];
int file_exist;

/*
================
MAGSYS_InitFileSystem
================
*/
void MAGSYS_InitFileSystem(void)
{
    int i;

    dummy_file_tbl = NULL;
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    mrg_read_ptr = NULL;
    for (i = 0; i < 3; i++) {
        read_buf[i] = NULL;
        read_ptr[i] = NULL;
    }
    loading_flag = 0;
}

/*
================
MAGSYS_ReadDummyFile

Loads the file that takes the place of every file in the dummy list. Returns -1 if it is missing
================
*/
int MAGSYS_ReadDummyFile(char *fname)
{
    strcpy(dummy_fname, fname);
    dummy_file_buf = MAGSYS_LoadFileHeapSize(dummy_fname, 128);
    return !dummy_file_buf ? -1 : 0;
}

/*
================
MAGSYS_ReleaseDummyFile

Nobody calls it. This, MAGSYS_SetDummyFileList and MAGSYS_SetMrgFileAdr should return an int, but have no return statement
================
*/
int MAGSYS_ReleaseDummyFile(void)
{
    MEM_Free(dummy_file_buf);
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    dummy_read_ptr = NULL;
}

/*
================
MAGSYS_SetDummyFileList
================
*/
int MAGSYS_SetDummyFileList(char **list)
{
    dummy_file_tbl = list;
}

/*
================
MAGSYS_IsDummyFile

Looks fname up in the dummy list, which ends with an empty name. Case and the direction of slashes don't count
================
*/
int MAGSYS_IsDummyFile(RwChar *fname)
{
    int i;
    int j;
    char *tbl;

    if (dummy_file_tbl) {
        for (i = 0;; i++) {
            tbl = dummy_file_tbl[i];
            if (*tbl == '\0') {
                return 0;
            }
            for (j = 0; j < strlen(fname); j++) {
                if ((tbl[j] == '\\' && fname[j] == '/') || (tbl[j] == '/' && fname[j] == '\\')) {
                    continue;
                }

                if (toupper(tbl[j]) != toupper(fname[j])) {
                    break;
                }
            }
            if (j == strlen(fname)) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
MAGSYS_ReadMrgFile

Loads a merge file of at most size bytes into memory of its own. Returns -1 if it is missing
================
*/
int MAGSYS_ReadMrgFile(char *fname, int size)
{
    strcpy(mrg_fname, fname);
    mrg_file_buf = MAGSYS_LoadFileHeapSize(mrg_fname, size);
    return !mrg_file_buf ? -1 : 0;
}

/*
================
MAGSYS_ReadMrgFile2

Loads a merge file into buf. size isn't used. Nobody calls it
================
*/
int MAGSYS_ReadMrgFile2(char *fname, void *buf, int size)
{
    strcpy(mrg_fname, fname);
    if (MAGSYS_LoadFile(mrg_fname, buf, 1) <= 0) {
        mrg_file_buf = NULL;
        return -1;
    } else {
        mrg_file_buf = buf;
        return 0;
    }
}

/*
================
MAGSYS_SetMrgFileAdr

Sets a merge file that is in memory already
================
*/
int MAGSYS_SetMrgFileAdr(void *buf)
{
    mrg_file_buf = buf;
}

/*
================
MAGSYS_ReleaseMrgFile
================
*/
int MAGSYS_ReleaseMrgFile(void)
{
    MEM_Free(mrg_file_buf);
    return MAGSYS_ReleaseMrgFile2();
}

/*
================
MAGSYS_ReleaseMrgFile2

Like MAGSYS_ReleaseMrgFile, but leaves the memory to the caller
BUG: returns a value that was never set
================
*/
int MAGSYS_ReleaseMrgFile2(void)
{
    int res;

    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    return res;
}

/*
================
MAGSYS_GetMrgFileIdx

Finds a file in the merge file by its name without folders; case doesn't count. Returns -1 if it isn't there
================
*/
int MAGSYS_GetMrgFileIdx(RwChar *fname)
{
    int i;
    int j;
    int e1;
    int e2;
    char *tbl;

    if (mrg_file_buf) {
        for (i = j = 0; fname[i]; i++) {
            if (fname[i] == '/' || fname[i] == '\\') {
                j = i + 1;
            }
        }
        fname = &fname[j];
        tbl = (char *) UTL_Unpak(mrg_file_buf, 0);
        for (i = 0;; i++) {
            if (*tbl == '_') {
                return -1;
            }

            // j ends as the length of the name if it is the same, and as 0 if not
            for (j = 0;; j++) {
                e1 = e2 = 0;
                if (tbl[j] == '\r' || tbl[j] == '\n') {
                    e1 = 1;
                }
                if (fname[j] == '\0') {
                    e2 = 1;
                }
                if (e1 || e2) {
                    if (!e1 || !e2) {
                        j = 0;
                    }
                    break;
                } else if (toupper(tbl[j]) != toupper(fname[j])) {
                    j = 0;
                    break;
                }
            }
            if (j > 0) {
                return i;
            }
            while (*tbl != '\r' && *tbl != '\n') {
                tbl++;
            }
            while (*tbl == '\r' || *tbl == '\n') {
                tbl++;
            }
        }
    }
    return -1;
}

/*
================
MAGSYS_GetMrgFileAdr

Returns where a file of the merge file starts. BUG: for a file that isn't there, it returns where the list of names starts
================
*/
void *MAGSYS_GetMrgFileAdr(RwChar *fname)
{
    return UTL_Unpak(mrg_file_buf, MAGSYS_GetMrgFileIdx(fname) + 1);
}

/*
================
magsys_SearchSectorTbl

Looks a file's place on the disc up in mapFile. Leaves dst alone if it isn't there
================
*/
void magsys_SearchSectorTbl(sceCdlFILE *dst, char *fname)
{
    int i;
    int n;

    n = MAP_FILE_NUM;
    for (i = 0; i < n; i++) {
        if (!strcmp(mapFile[i].pszFileName, fname)) {
            dst->lsn = mapFile[i].ulStartSector;
            dst->size = mapFile[i].ulSectorLength * 2048;
        }
    }
}

/*
================
MAGSYS_ConvCdFname

Turns fname into the form that the disc needs: backslashes, upper case, and a backslash after "cdrom0:". With flag, the version
number is added at the end
================
*/
void MAGSYS_ConvCdFname(char *fname, int flag)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; fname[i]; i++) {
        if (fname[i] == ':') {
            break;
        }
    }
    if (!fname[i]) {
        i = 0;
    }
    for (; fname[i]; i++) {
        if (fname[i] == '/') {
            fname[i] = '\\';
        } else {
            fname[i] = toupper(fname[i]);
        }
    }
    if (!strncmp(fname, "cdrom0:", 7) && fname[7] != '\\') {
        for (i = strlen(fname); i >= 7; i--) {
            fname[i + 1] = fname[i];
        }
        fname[7] = '\\';
    }
    if (flag) {
        if (fname[strlen(fname) - 2] != ';') {
            strcat(fname, ";1");
        }
    }
}

/*
================
MAGSYS_AddFilePath
================
*/
void MAGSYS_AddFilePath(char *outfile, char *filename)
{
    strcpy(outfile, "cdrom0:/");
    strcat(outfile, filename);
    MAGSYS_ConvCdFname(outfile, 0);
}

/*
================
MAGSYS_LoadFile

Loads a file to adr, which must have room for whole sectors of 2048 bytes. If mode is 0, a file from the disc is still being read on
return: see MAGSYS_IsLoadFileEnd. Returns the size, rounded up to sectors for a file from the disc, or 0 if there is no such file
================
*/
int MAGSYS_LoadFile(char *fname, void *adr, int mode)
{
    char tmp[128];
    u_int sectors;
    u_int size;
    int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    int i;

    if (MAGSYS_IsDummyFile(fname)) {
        if (dummy_file_buf) {
            memcpy(adr, dummy_file_buf, 128);
            return 128;
        }
        return 0;
    }
    i = MAGSYS_GetMrgFileIdx(fname);
    if (i >= 0) {
        printf("- - - - MAGSYS_LoadFile as MrgFile(fname:%s) + + + +\n", fname);

        if (mrg_read_ptr) {
            for (;;) {
                ;
            }
        }
        mrg_read_top = mrg_read_ptr = UTL_Unpak(mrg_file_buf, i + 1);
        mrg_read_size = *((size_t *) mrg_read_ptr - 4);
        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_cnt = 0;
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = magsys_DecordCmpRun(adr, -1);
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = magsys_DecordCmpRun(adr, -1);
        } else {
            memcpy(adr, mrg_read_ptr, mrg_read_size);
            size = mrg_read_size;
        }
        mrg_read_ptr = NULL;
        return size;
    }

    while (!MAGSYS_IsLoadFileEnd()) {
        ;
    }

    if (!strncmp(fname, "cdrom0:", 7)) {
        strcpy(tmp, &fname[7]);
    } else {
        strcpy(tmp, fname);
    }
    MAGSYS_ConvCdFname(tmp, 1);

    printf("+ + + + MAGSYS_LoadFile(fname:%s) + + + +\n", tmp);

    loading_cdr_mode.trycount = 0;
    loading_cdr_mode.spindlctrl = 1;
    loading_cdr_mode.datapattern = 0;
    loading_fp.size = 0;

    magsys_SearchSectorTbl(&loading_fp, tmp);

    if (loading_fp.size == 0) {
        do {
            ret = sceCdDiskReady(0);
        } while (ret != 2);    // 2: the drive is ready

        printf("Search Filename: %s\n", tmp);

        ret = sceCdSearchFile(&loading_fp, tmp);
        if (!ret) {
            printf("file '%s' could not open in MAGSYS_LoadFile.(ret=%d)\n", tmp, ret);
            return 0;
        }
    }
    loading_adr = adr;
    magsys_LoadFileStart();
    sectors = (loading_fp.size + 2047) / 2048;
    if (mode) {
        while (!MAGSYS_IsLoadFileEnd()) {
            ;
        }
    }
    size = sectors * 2048;

    return size;
}

/*
================
magsys_LoadFileStart

Starts reading loading_fp to loading_adr. The last byte is set to 0x99 first, to see later whether it was read
================
*/
void magsys_LoadFileStart(void)
{
    int sectors;
    int ret;

    sectors = (loading_fp.size + 2047) / 2048;
    ((u_char *) loading_adr)[sectors * 2048 - 1] = 0x99;

    do {
        do {
            ret = sceCdDiskReady(0);
        } while (ret != 2);    // 2: the drive is ready
        ret = sceCdRead(loading_fp.lsn, sectors, loading_adr, &loading_cdr_mode);
    } while (!ret);
    loading_flag = 1;
}

/*
================
MAGSYS_IsLoadFileEnd

Returns 1 when no file is being read any more. Starts again after an error, or if the last byte is still 0x99
================
*/
int MAGSYS_IsLoadFileEnd(void)
{
    int sectors;
    int err;

    if (!loading_flag) {
        return 1;
    }
    if (!sceCdSync(1)) {
        err = sceCdGetError();
        if (err == 0) {
            sectors = (loading_fp.size + 2047) / 2048;
            if (((u_char *) loading_adr)[0] == 0x99) {
                printf("noting...\n");
            }
            if (((u_char *) loading_adr)[sectors * 2048 - 1] != 0x99) {
                loading_flag = 0;
                return 1;
            } else {
                printf("GET)check adr = %x\n", (u_int) loading_adr + sectors * 2048 - 1);
            }
        } else {
            printf("get error = %d\n", err);
        }

        loading_flag = 0;
        magsys_LoadFileStart();
        printf("retry...\n");
    }
    return 0;
}

/*
================
MAGSYS_LoadFileHeapSize

Loads a file of at most size bytes into memory of its own, which then shrinks to the file's size. Returns NULL if there is no
such file
================
*/
void *MAGSYS_LoadFileHeapSize(char *filename, int size)
{
    void *fptr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int read_size;
    void *p;

    p = MEM_Alloc(-1, MAGSYS_MEMTYPE_CD_HEAP, (size + 2047) & ~2047);
    read_size = MAGSYS_LoadFile(filename, p, 1);
    if (read_size <= 0) {
        printf("file '%s' read error.\n", filename);
        MEM_Free(p);
        return NULL;
    }
    MEM_ReAlloc(p, read_size);

    return p;
}

/*
================
MAGSYS_LoadIrx

Loads and starts a module of the IOP from the folder iop
================
*/
int MAGSYS_LoadIrx(char *fname)
{
    char tmp_fname[128];

    strcpy(tmp_fname, "cdrom0:/iop/");

    strcat(tmp_fname, fname);
    MAGSYS_ConvCdFname(tmp_fname, 1);
    return sceSifLoadModule(tmp_fname, 0, NULL);
}

/*
================
MAGSYS_RwStreamOpen
================
*/
RwStream *MAGSYS_RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, void *data)
{
    return RwStreamOpen(type, accessType, data);
}

/*
================
MAGSYS_RwStreamClose
================
*/
RwBool MAGSYS_RwStreamClose(RwStream *stream, void *data)
{
    return RwStreamClose(stream, data);
}

/*
================
MAGSYS_Fexist

name starts with a device of 7 characters, such as "cdrom0:"
BUG: a file that isn't in mapFile leaves fp.size as it was in memory, so the answer for it is a matter of luck
================
*/
RwBool MAGSYS_Fexist(RwChar *name)
{
    char tmp[128];
    sceCdlFILE fp;
    int ret;

    if (MAGSYS_IsDummyFile(name)) {
        return TRUE;
    } else if (MAGSYS_GetMrgFileIdx(name) >= 0) {
        return TRUE;
    }

    strcpy(tmp, &name[7]);
    MAGSYS_ConvCdFname(tmp, 1);

    magsys_SearchSectorTbl(&fp, tmp);
    if (fp.size == 0) {
        return FALSE;
    } else {
        return TRUE;
    }

    // can't be reached
    do {
        ret = sceCdDiskReady(0);
    } while (ret != 2);    // 2: the drive is ready
    ret = sceCdSearchFile(&fp, tmp);

    if (ret == 0 || fp.size == 0) {
        ret = 0;
    } else {
        ret = 1;
    }

    return ret;
}

/*
================
MAGSYS_Fopen

Reads the whole file into memory, unless it is in memory already. Returns a number instead of a pointer: 0x7FFF for the dummy
file, 0x7FFD less the index for a file of the merge file, and 1 to 3 for a file from the disc. Returns NULL if there is no
such file, and stops the program if three files are open
================
*/
void *MAGSYS_Fopen(RwChar *name, RwChar *access)
{
    char tmp[128];
    char tmp2[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sceCdlFILE fp;
    sceCdRMode mode;
    u_int sectors;
    int ret;
    int fid;
    int rfd;    // unused as well
    int err;
    int i;
    int mt;

    if (read_buf[0] && read_buf[1] && read_buf[2]) {
        printf("### file not closed open error ###\n");
        for (;;) {
            ;
        }
    }
    if (MAGSYS_IsDummyFile(name)) {
        if (dummy_file_buf) {
            dummy_read_ptr = dummy_file_buf;
            return (void *) 0x7FFF;
        }
        return NULL;
    }
    i = MAGSYS_GetMrgFileIdx(name);
    if (i >= 0) {
        printf("- - - - RwFopen as MrgFile(fname:%s acss:%s) + + + +\n", name, access);

        if (mrg_read_ptr) {
            for (;;) {
                ;
            }
        }
        mrg_read_ptr = UTL_Unpak(mrg_file_buf, i + 1);
        mrg_read_size = *((size_t *) mrg_read_ptr - 4);
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else {
            mrg_cmp_type = 0;
        }
        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_top = mrg_read_ptr;
        mrg_read_cnt = 0;
        return (void *) (0x7FFD - i);
    }

    for (fid = 0; fid < 3; fid++) {
        if (!read_buf[fid]) {
            break;
        }
    }

    strcpy(tmp, &name[7]);
    MAGSYS_ConvCdFname(tmp, 1);

    printf("+ + + + RwFopen(fname:%s acss:%s) + + + +\n", tmp, access);

    mode.trycount = 0;
    mode.spindlctrl = 1;
    mode.datapattern = 0;
    fp.size = 0;

    magsys_SearchSectorTbl(&fp, tmp);

    if (fp.size == 0) {
        do {
            ret = sceCdDiskReady(0);
        } while (ret != 2);    // 2: the drive is ready

        printf("Search Filename: %s\n", tmp);

        ret = sceCdSearchFile(&fp, tmp);
        if (!ret) {
            printf("file '%s' could not open.(ret=%d)\n", tmp, ret);
            return NULL;
        }
    }
    sectors = (fp.size + 2047) / 2048;
    mt = MEM_SetType2(MAGSYS_MEMTYPE_CD);
    read_size[fid] = sectors * 2048;
    read_buf[fid] = MEM_Alloc(-1, -1, read_size[fid]);
    MEM_SetType2(mt);
    if (!read_buf[fid]) {
        printf("### malloc error ###\n");
        for (;;) {
            ;
        }
    }
    printf("fread malloc = %x\n", sectors * 2048);

    do {
        do {
            ((u_char *) read_buf[fid])[sectors * 2048 - 1] = 0x99;

            do {
                do {
                    ret = sceCdDiskReady(0);
                } while (ret != 2);    // 2: the drive is ready
                ret = sceCdRead(fp.lsn, (fp.size + 2047) / 2048, read_buf[fid], &mode);
            } while (ret);    // BUG: repeats while the read could be started. magsys_LoadFileStart has `!ret`
            ret = sceCdSync(0);
            err = sceCdGetError();
        } while (err);
    } while (((u_char *) read_buf[fid])[sectors * 2048 - 1] == 0x99);

    read_ptr[fid] = read_buf[fid];

    return (void *) (fid + 1);
}

/*
================
MAGSYS_Fclose
================
*/
int MAGSYS_Fclose(void *fptr)
{
    int fid;

    fid = (int) fptr - 1;

    if (fid == 0x7FFE) {
        return 0;
    }

    printf("\n");

    if (fid >= 0x7000) {
        mrg_read_ptr = NULL;
        return 0;
    } else if (fid >= 3) {
        return sceClose(fid - 3);
    }
    MEM_Free(read_buf[fid]);
    read_buf[fid] = NULL;

    return 0;
}

/*
================
MAGSYS_Fread

Returns the number of bytes, not of items
================
*/
size_t MAGSYS_Fread(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    int cnt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int d;    // unused as well
    size_t s;
    size_t s2;    // unused as well
    size_t s3;    // unused as well
    size_t total;
    u_long128 *top;

    s = size * count;
    fid = (int) fptr - 1;
    if (fid == 0x7FFE) {
        memcpy(adr, dummy_read_ptr, s);
        dummy_read_ptr = (char *) dummy_read_ptr + s;
    } else {
        if (fid >= 0x7000) {
            printf("R");

            if (mrg_cmp_type == 0) {
                // BUG: the number of bytes read is compared with the address of the file's end, so reading past it is never
                // noticed
                top = mrg_read_top;
                total = *((size_t *) top - 4);
                if (mrg_ext_size + s > (u_int) top + total) {
                    s = (u_int) top + total - mrg_ext_size;
                }
                memcpy(adr, mrg_read_ptr, s);
                mrg_read_ptr = (char *) mrg_read_ptr + s;
                mrg_ext_size += s;
            } else {
                s = magsys_DecordCmpRun(adr, s);
            }
        } else {
            if (!read_buf[fid]) {
                return -1;
            }

            printf("r");

            if ((u_int) read_ptr[fid] + s > (u_int) read_buf[fid] + read_size[fid]) {
                s = (u_int) read_buf[fid] + read_size[fid] - (u_int) read_ptr[fid];
            }
            memcpy(adr, read_ptr[fid], s);
            read_ptr[fid] = (char *) read_ptr[fid] + s;
        }
    }
    return s;
}

/*
================
MAGSYS_Fwrite

guess: for files opened with sceOpen, numbered from 4. MAGSYS_Fopen doesn't open any
================
*/
size_t MAGSYS_Fwrite(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    size_t s;

    fid = (int) fptr - 1;
    if (fid < 3) {
        return -1;
    }
    fid -= 3;
    s = size * count;
    return sceWrite(fid, adr, s);
}

/*
================
MAGSYS_Fgets

This, MAGSYS_Fputs, MAGSYS_Fseek and MAGSYS_Fflush call the functions that RenderWare had before. BUG: fptr is a number from
MAGSYS_Fopen, which those can't know
================
*/
RwChar *MAGSYS_Fgets(RwChar *bufer, int maxLen, void *fptr)
{
    printf("+ + + + RwFgets(buf:0x%08x maxlen:%d fp:0x%08x) + + + +\n", bufer, maxLen, fptr);

    return org_file_functions.rwfgets(bufer, maxLen, fptr);
}

/*
================
MAGSYS_Fputs
================
*/
int MAGSYS_Fputs(RwChar *bufer, void *fptr)
{
    printf("+ + + + RwFputs(buf:0x%08x fp:0x%08x) + + + +\n", bufer, fptr);

    return org_file_functions.rwfputs(bufer, fptr);
}

/*
================
MAGSYS_Feof

BUG: a file of the merge file that isn't packed never ends: the address of its end is compared with the number of bytes read. At the
end of a packed one, read_ptr and read_buf are read far outside the arrays, because fid is no index for them
================
*/
int MAGSYS_Feof(void *fptr)
{
    int fid;
    int total;
    u_long128 *top;

    fid = (int) fptr - 1;
    if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            top = UTL_Unpak(mrg_file_buf, 0x7FFD - fid);
            total = *((int *) top - 4);
            if ((u_int) top + total > mrg_ext_size) {
                return 0;
            }
        } else {
            if (*(char *) mrg_read_ptr) {
                return 0;
            }
        }
    } else if (fid == 0x7FFE) {
        return 1;
    }
    if ((u_int) read_ptr[fid] >= (u_int) read_buf[fid] + read_size[fid]) {
        return 1;
    }
    return 0;
}

/*
================
MAGSYS_Fseek
================
*/
int MAGSYS_Fseek(void *fptr, long offset, int origin)
{
    printf("+ + + + RwFseek(fp:0x%08x ofst:%d orgn:%d) + + + +\n", fptr, offset, origin);

    return org_file_functions.rwfseek(fptr, offset, origin);
}

/*
================
MAGSYS_Fflush
================
*/
int MAGSYS_Fflush(void *fptr)
{
    printf("+ + + + RwFflush(fp:0x%08x) + + + +\n", fptr);

    return org_file_functions.rwfflush(fptr);
}

/*
================
MAGSYS_RwChgFileInterface

Has RenderWare read its files through the functions above
================
*/
void MAGSYS_RwChgFileInterface(RwFileFunctions *p)
{
    if (!p) {
        printf("++++++ No File interface ++++++\n");
        return;
    }

    org_file_functions = *p;
    p->rwfexist = MAGSYS_Fexist;
    p->rwfopen = MAGSYS_Fopen;
    p->rwfclose = MAGSYS_Fclose;
    p->rwfread = MAGSYS_Fread;
    p->rwfwrite = MAGSYS_Fwrite;
    p->rwfgets = MAGSYS_Fgets;
    p->rwfputs = MAGSYS_Fputs;
    p->rwfeof = MAGSYS_Feof;
    p->rwfseek = MAGSYS_Fseek;
    p->rwfflush = MAGSYS_Fflush;
    dummy_file_tbl = NULL;
    file_exist = 0;
}

/*
================
MAGSYS_FileExist

Nobody calls it, and nobody reads file_exist
================
*/
void MAGSYS_FileExist(int flag)
{
    file_exist = flag;
}

/*
================
magsys_DecordCmpRun

Unpacks the next s bytes at mrg_read_ptr to adr, or all of them if s is negative. What a count leaves over is kept in
mrg_tmp_ext_buf for the next call. Returns the number of bytes
================
*/
int magsys_DecordCmpRun(void *adr, int s)
{
    int s2;
    int s3;
    int cnt;
    int d;

    if (s < 0) {
        s = 0x10000000;
    }
    s2 = s;

    if (mrg_tmp_ext_size > 0) {
        s3 = s2 > mrg_tmp_ext_size ? mrg_tmp_ext_size : s2;
        memcpy(adr, mrg_tmp_ext_buf_p, s3);
        adr = (char *) adr + s3;
        s2 -= s3;
        mrg_tmp_ext_size -= s3;
        mrg_tmp_ext_buf_p += s3;
    }
    if (s2 > 0) {
        if (mrg_cmp_type == 1) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = *(char *) mrg_read_ptr;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    s3 = cnt > s2 ? s2 : cnt;
                    memset(adr, d, s3);
                    adr = (char *) adr + s3;

                    // BUG: mrg_tmp_ext_size isn't set, so the next call doesn't know of these bytes
                    if (cnt > s2) {
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        memset(mrg_tmp_ext_buf, d, cnt - s2);
                    }
                    s2 -= s3;
                }
            } while (s2 > 0);
        } else if (mrg_cmp_type == 2) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = ((u_char *) mrg_read_ptr)[0] | (((u_char *) mrg_read_ptr)[1] << 8) |
                        (((u_char *) mrg_read_ptr)[2] << 16);
                    mrg_read_ptr = (char *) mrg_read_ptr + 3;
                    for (; cnt > 0 && s2 > 0; cnt--) {
                        if (s2 < 3) {
                            if (s2 == 1) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 8) & 0xFF;
                                mrg_tmp_ext_buf[1] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 2;
                            } else if (s2 == 2) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                *(char *) adr = (d >> 8) & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 1;
                            }
                        } else {
                            ((char *) adr)[0] = d & 0xFF;
                            ((char *) adr)[1] = (d >> 8) & 0xFF;
                            ((char *) adr)[2] = (d >> 16) & 0xFF;
                            adr = (char *) adr + 3;
                            s2 -= 3;
                        }
                    }

                    mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                    for (; cnt > 0; cnt--) {
                        *(mrg_tmp_ext_buf_p + mrg_tmp_ext_size) = d & 0xFF;
                        *(mrg_tmp_ext_buf_p + mrg_tmp_ext_size + 1) = (d >> 8) & 0xFF;
                        *(mrg_tmp_ext_buf_p + mrg_tmp_ext_size + 2) = (d >> 16) & 0xFF;
                        mrg_tmp_ext_size += 3;
                    }
                }
            } while (s2 > 0);
        }
    }
    return s;
}
