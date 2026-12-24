// ipt.c -- the pads, through Sony's pad library
//
// There are two pads, in slot 0 of the two ports; main in kernelRW/kernel.c opens them.
// The meanings given for the library's numbers come from knowledge of the library, not from a header.

#include "common.h"

static int ipt_WaitReady(int port);

Ipt IPT_pad[2];           // what the game reads
Ipt IPT_pre_pad[2];       // the same one call earlier
Ipt IPT_pad_buf[2][8];    // the last eight readings of each pad, the newest first
Ipt *IPT_menu_pad;
Ipt *IPT_dbg_pad;
Ipt *IPT_dbg_pad2;
unsigned char ipt_scepad[32];
unsigned char ipt_id[2];
unsigned char ipt_enable[2];
unsigned char ipt_discon[2];
unsigned char ipt_act_direct[2][6];
unsigned char ipt_act_align[2][6];
unsigned char ipt_pad_buf_chk[2][8];    // 1: IPT_Exec has used that reading
static int ipt_vblank_call;
static int ipt_exec;

/*
================
IPT_InitMdul

With vblank_call the pads are read by IPT_VBlankExec at every vertical blank, otherwise by IPT_Exec
================
*/
void IPT_InitMdul(int vblank_call)
{
    int port;
    int i;

    for (port = 0; port < 2; port++) {
        IPT_CheckPad(port);
        IPT_pad[port].sys_timer = IPT_pad[port].sys_timer2 = 0;
        for (i = 0; i < 8; i++) {
            ipt_pad_buf_chk[port][i] = 0;
        }
    }
    IPT_menu_pad = IPT_pad;
    IPT_dbg_pad = IPT_pad;
    IPT_dbg_pad2 = &IPT_pad[1];
    ipt_vblank_call = vblank_call;
    ipt_exec = 0;
}

/*
================
IPT_InitTerm

Does nothing, and nothing calls it
================
*/
void IPT_InitTerm(void)
{
}

/*
================
IPT_SetVibMode

Tells a pad that has motors which bytes of ipt_act_direct drive them. Returns 0 if it has none
================
*/
int IPT_SetVibMode(int port)
{
    int vib_id;

    ipt_WaitReady(port);
    vib_id = scePadInfoMode(port, 0, 2, 0);
    if (vib_id) {
        ipt_WaitReady(port);
        while (scePadSetActAlign(port, 0, ipt_act_align[port]) != 1) {
            ipt_WaitReady(port);
        }
        return 1;
    } else {
        return 0;
    }
}

/*
================
IPT_CheckPad

Sets a pad up after it was connected. Reads the table of its modes, too, but makes no use of it
================
*/
void IPT_CheckPad(int port)
{
    unsigned char ipt_tmp_id[8];
    int j;
    int n;

    ipt_enable[port] = 1;
    ipt_discon[port] = 1;
    for (j = 0; j < 6; j++) {
        ipt_act_align[port][j] = j < 2 ? j : 0xFF;
    }
    memset(IPT_pad_buf[port], 0, sizeof(Ipt));
    IPT_pad_buf[port][0].rpt_wait = 30;
    IPT_pad_buf[port][0].rpt_interval = 10;
    IPT_pad[port] = IPT_pad_buf[port][0];
    memset(&IPT_pre_pad[port], 0, sizeof(Ipt));

    if (ipt_WaitReady(port) < 0) {
        return;
    }
    ipt_discon[port] = 0;
    n = scePadInfoMode(port, 0, 4, -1);
    for (j = 0; j < n; j++) {
        ipt_WaitReady(port);
        ipt_tmp_id[j] = scePadInfoMode(port, 0, 4, j);
    }
}

/*
================
IPT_VBlankExec

Reads the pads into IPT_pad_buf. Beside the 16 buttons of the pad, btn has the sticks as buttons: 0x10000 to 0x80000 are up,
down, left and right of the left stick, 0x100000 to 0x800000 those of the right one. btn_e are the buttons that are newly
pressed; btn_r are those too, and repeats the directions while they are held
================
*/
void IPT_VBlankExec(void)
{
    unsigned long tmp;
    unsigned long tmp2;
    int id;
    int port;
    int len;
    int i;
    Ipt *ipt;

    if (ipt_exec) {
        return;
    }
    for (port = 0; port < 2; port++) {
        if (!ipt_enable[port]) {
            continue;
        }
        len = scePadRead(port, 0, ipt_scepad);
        if (len > 0) {
            for (i = 7; i > 0; i--) {
                IPT_pad_buf[port][i] = IPT_pad_buf[port][i - 1];
                ipt_pad_buf_chk[port][i] = ipt_pad_buf_chk[port][i - 1];
            }
            ipt_pad_buf_chk[port][0] = 0;
            ipt = IPT_pad_buf[port];

            ipt->btn = ipt->btn_e = ipt->btn_r = 0;
            ipt->ax = ipt->ay = ipt->az = ipt->ax2 = ipt->ay2 = ipt->az2 = 0;
            memset(ipt->prssr, 0, sizeof(ipt->prssr));
            if (!ipt_discon[port]) {
                tmp = ipt_scepad[3] | (ipt_scepad[2] << 8);
                tmp ^= 0xFFFF;

                id = ipt_id[port];
                if (id == 5 || id == 7) {    // an analog controller, or a Dual Shock
                    // the first ten readings of the sticks don't count
                    if (ipt->sys_timer < 10) {
                        ipt->sys_timer++;
                    } else {
                        ipt->ax = ipt_scepad[6] + 128;
                        ipt->ay = ipt_scepad[7] + 128;
                        ipt->ax2 = ipt_scepad[4] + 128;
                        ipt->ay2 = ipt_scepad[5] + 128;
                    }
                } else {
                    ipt->sys_timer = 0;
                }
                if (abs(ipt->ax) >= 64) {
                    tmp |= ipt->ax > 0 ? 0x80000 : 0x40000;
                }
                if (abs(ipt->ay) >= 64) {
                    tmp |= ipt->ay > 0 ? 0x20000 : 0x10000;
                }
                if (abs(ipt->ax2) >= 64) {
                    tmp |= ipt->ax2 > 0 ? 0x800000 : 0x400000;
                }
                if (abs(ipt->ay2) >= 64) {
                    tmp |= ipt->ay2 > 0 ? 0x200000 : 0x100000;
                }
                ipt->btn |= tmp;
                ipt->btn_e = ~IPT_pad_buf[port][1].btn & ipt->btn;
                memcpy(ipt->prssr, &ipt_scepad[8], sizeof(ipt->prssr));

                tmp &= 0xFF000;
                tmp2 = IPT_pad_buf[port][1].btn & 0xFF000;
                ipt->btn_r = ipt->btn_e;
                if (tmp == tmp2 && ipt->rpt_interval) {
                    if (++ipt->rpt_timer > ipt->rpt_wait) {
                        if ((ipt->rpt_timer - ipt->rpt_wait) % ipt->rpt_interval == 0) {
                            ipt->btn_r |= tmp;
                        }
                    }
                } else {
                    ipt->rpt_timer = 0;
                }
            }
        }
    }
}

/*
================
IPT_Exec

Puts together in IPT_pad what the pads did since the last call, and looks for new pads once in 30 calls
================
*/
void IPT_Exec(void)
{
    int port;
    int old;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    Ipt *ipt;

    ipt_exec = 1;
    for (port = 0; port < 2; port++) {
        ipt = IPT_pad_buf[port];
        if (!scePadGetState(port, 0)) {
            ipt_discon[port] = 1;
        }
        if (ipt_discon[port]) {
            if (ipt->sys_timer < 30) {
                ipt->sys_timer++;
            } else {
                IPT_CheckPad(port);
                ipt->sys_timer = 0;
            }
        }
        if (!ipt_discon[port]) {
            ipt_id[port] = scePadInfoMode(port, 0, 1, 0);
        }
    }
    // BUG: port is past the last pad here
    if (!ipt_vblank_call || ipt_pad_buf_chk[port][0]) {
        ipt_exec = 0;
        IPT_VBlankExec();
        ipt_exec = 1;
    }
    for (port = 0; port < 2; port++) {
        ipt = &IPT_pad[port];
        IPT_pre_pad[port] = *ipt;
        *ipt = IPT_pad_buf[port][0];
        ipt->btn = 0;
        ipt->btn_e = 0;
        ipt->btn_r = 0;

        for (i = 0; i < 8; i++) {
            if (ipt_pad_buf_chk[port][i]) {
                break;
            } else {
                ipt->btn |= IPT_pad_buf[port][i].btn;
                ipt->btn_e |= IPT_pad_buf[port][i].btn_e;
                ipt->btn_r |= IPT_pad_buf[port][i].btn_r;
                ipt_pad_buf_chk[port][i] = 1;
            }
        }
    }

    ipt_exec = 0;
}

/*
================
ipt_WaitReady

Asks 1000 times at most for a state in which the pad takes commands. Returns -1 if there is no pad or it stays busy
================
*/
static int ipt_WaitReady(int port)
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
IPT_SetAct

Drives the motors: act0 switches the small one, act1 is the strength of the big one
================
*/
int IPT_SetAct(int port, unsigned char act0, unsigned char act1)
{
    ipt_act_direct[port][0] = act0;
    ipt_act_direct[port][1] = act1;
    if (scePadSetActDirect(port, 0, ipt_act_direct[port]) == 1) {
        return 1;
    }
    return 0;
}

/*
================
IPT_SetPadEnable
================
*/
void IPT_SetPadEnable(int port, int enable_sw)
{
    ipt_enable[port] = enable_sw;
}

/*
================
IPT_GetAllPadBtn

The buttons of all enabled pads together: with edge the newly pressed ones
================
*/
int IPT_GetAllPadBtn(int edge)
{
    int port;
    int btn;

    btn = 0;
    for (port = 0; port < 2; port++) {
        if (ipt_enable[port]) {
            btn |= edge ? IPT_pad[port].btn_e : IPT_pad[port].btn;
        }
    }
    return btn;
}
