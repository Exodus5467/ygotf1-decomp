// @range 0x0886BEE0-0x0886C904
// @data 0x088F0B78-0x088F0C94
// @rodata 0x088EB0E8-0x088EB110
/* original file: src\net_src\adhoc\matching\net_multi_player.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of net_ctl.c: multi-player matching */

#include "psp.h"
#include "libc.h"
#include "net.h"
extern unsigned int netctl_flags;      /* 0x08E309F8 handler events, bit per event */
extern int error_code;               /* 0x08E309FC */
extern unsigned char ptp_buf[];        /* 0x08E30A00 int count, then 6-byte MACs */
extern unsigned char game_group_name[8];     /* 0x08E20084 group name / matching opt data */
void dbg_printf(const char *fmt, ...);
int memcmp2(const void *a, const void *b, int n);
long long sceKernelGetSystemTimeWide(void);
int sceNetInit(int poolsize, int calloutprio, int calloutstack, int netintrprio, int netintrstack);
int sceNetTerm(void);
int sceNetAdhocInit(void);
int sceNetAdhocTerm(void);
int sceNetAdhocctlInit(int stacksize, int priority, void *product);
int sceNetAdhocctlTerm(void);
int sceNetAdhocctlAddHandler(void (*handler)(int, int, void *), void *arg);
int sceNetAdhocctlDelHandler(int id);
int sceNetAdhocctlScan(void);
int sceNetAdhocctlDisconnect(void);
int sceNetAdhocctlGetState(int *state);
int sceNetAdhocMatchingSelectTarget(int id, unsigned char *mac, int optlen, void *opt);
int sceNetAdhocPtpListen(unsigned char *mac, unsigned short port, unsigned int bufsize, unsigned int delay, int count, int queue, int unk);
int sceNetAdhocPtpOpen(unsigned char *src, unsigned short sport, unsigned char *dst, unsigned short dport, unsigned int bufsize, unsigned int delay, int count, int unk);
int sceNetAdhocPtpAccept(int id, unsigned char *mac, unsigned short *port, unsigned int timeout, int nonblock);
int sceNetAdhocPtpConnect(int id, unsigned int timeout, int nonblock);
int sceNetAdhocPtpSend(int id, void *data, int *len, unsigned int timeout, int nonblock);
int sceNetAdhocPtpRecv(int id, void *data, int *len, unsigned int timeout, int nonblock);
int sceNetAdhocPtpFlush(int id, unsigned int timeout, int nonblock);
int sceNetAdhocPtpClose(int id, int unk);
int sceWlanGetEtherAddr(unsigned char *mac);
void net_term(void);
int utility_net_connect(void *arg);
int utility_net_create(void *arg);
int utility_net_join(void *arg);
int utility_check_connect_completed(int *result);
int utility_msgdialog(int code);
void utility_check_msgdialog_completed(int *result);
int matching_start(void);
void matching_term(void);
int matching_restart_to_create_room(void);
void process_matching_event(void);
void clear_minfo(int i);
void net_finish(void);
int YgAdh_Game_net_init(void);
int YgAdh_Game_net_term(void);
int YgAdh_Game_send_recv(void);
void net_delete_ptp(void);
void net_create_listen_socket(void);
void net_create_connect_socket(void);
int net_connect_socket(void);
int net_send_members_ptp(void);
int net_flush_members_ptp(void);
int net_recv_members_ptp(void);
int net_update_multi_player(void);

int ptp_sock_id0 = -1;
int ptp_sock_id = -1;

int matching_parent_select(unsigned char *mac)
{
    int r = sceNetAdhocMatchingSelectTarget(net.match_id, mac, 8, game_group_name);

    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingSelectTarget() failed. ret = 0x%x\n", r);
    }
    return r;
}

void net_create_listen_socket(void)
{
    if (ptp_sock_id0 < 0) {
        ptp_sock_id0 = sceNetAdhocPtpListen(net.mac, 0x42, 0x4000, 200000, 200000, 1, 0);
        if (ptp_sock_id0 < 0) {
            dbg_printf("sceNetAdhocPtpListen() failed. ret = 0x%x\n", ptp_sock_id0);
            YgAdh_StartErrorDialog();
        } else {
            change_state(0x15);
        }
    }
}

void net_create_connect_socket(void)
{
    int i;

    if (ptp_sock_id0 < 0) {
        for (i = 0; i < 9; i++) {
            if (minfo[i].state == 5) {
                break;
            }
        }
        if (i == 9) {
            change_state(0x12);
        } else {
            net.ptp_peer = i;
            ptp_sock_id0 = sceNetAdhocPtpOpen(net.mac, 0, minfo[i].mac, 0x42, 0x4000, 200000, 200000, 0);
            if (ptp_sock_id0 < 0) {
                dbg_printf("sceNetAdhocPtpOpen() failed. ret = 0x%x\n", ptp_sock_id0);
                YgAdh_StartErrorDialog();
            } else {
                change_state(0x17);
            }
            net.t_open = sceKernelGetSystemTimeWide();
        }
    }
}

void net_delete_ptp(void)
{
    if (ptp_sock_id >= 0) {
        sceNetAdhocPtpClose(ptp_sock_id, 0);
    }
    ptp_sock_id = -1;
    if (ptp_sock_id0 >= 0) {
        sceNetAdhocPtpClose(ptp_sock_id0, 0);
    }
    ptp_sock_id0 = -1;
}

int net_connect_socket(void)
{
    int r;

    if (net.state != 0x17) {
        return 0;
    }
    if ((unsigned long long)(sceKernelGetSystemTimeWide() - net.t_open) > 5000000) {
        clear_minfo(net.ptp_peer);
        net_delete_ptp();
        change_state(0x16);
        return 0;
    }
    r = sceNetAdhocPtpConnect(ptp_sock_id0, 0, 1);
    if (r == 0x80410709) {
        return 0;
    }
    if (r == 0x80410718) {
        net_delete_ptp();
        change_state(0x1C);
        net.t_retry = sceKernelGetSystemTimeWide();
        return 0;
    }
    if (r < 0) {
        dbg_printf("sceNetAdhocPtpConnect() failed. ret = 0x%x\n", r);
    }
    if (r < 0) {
        YgAdh_StartErrorDialog();
    } else {
        change_state(0x18);
    }
    return r;
}

int net_send_members_ptp(void)
{
    int len = 0;
    int n;
    NetPeer *p;
    int r;
    int i;

    if (net.state != 0x18) {
        return 0;
    }
    memset(net.macs, 0, 0x36);
    memcpy(ptp_buf + 4, net.mac, 6);
    memcpy(net.macs[0], net.mac, 6);
    n = 1;
    for (i = 0; i < 9; i++) {
        if (minfo[i].state != 5 && minfo[i].state != 6) {
        } else {
            memcpy(ptp_buf + 4 + n * 6, minfo[i].mac, 6);
            memcpy(net.macs[n], minfo[i].mac, 6);
            n++;
        }
    }
    if (n < 1) {
        return 0;
    }
    memcpy(ptp_buf, &n, 4);
    net.peer_count = n;
    len = n * 6 + 4;
    r = sceNetAdhocPtpSend(ptp_sock_id0, ptp_buf, &len, 0, 1);
    if (r == 0x80410709) {
        return 0;
    }
    if (r < 0) {
        dbg_printf("sceNetAdhocPtpSend() failed. ret = 0x%x\n", r);
    } else {
        net.t_open = sceKernelGetSystemTimeWide();
    }
    if (r < 0) {
        YgAdh_StartErrorDialog();
    } else {
        change_state(0x19);
    }
    return r;
}

int net_flush_members_ptp(void)
{
    int r;

    if (net.state != 0x19) {
        return 0;
    }
    if ((unsigned long long)(sceKernelGetSystemTimeWide() - net.t_open) > 5000000) {
        clear_minfo(net.ptp_peer);
        net_delete_ptp();
        change_state(0x16);
        return 0;
    } else {
        r = sceNetAdhocPtpFlush(ptp_sock_id0, 0, 1);
        if (r == 0x80410709) {
            return 0;
        }
        if (r < 0) {
            dbg_printf("sceNetAdhocPtpFlush() failed. ret = 0x%x\n", r);
        } else {
            minfo[net.ptp_peer].state = 6;
        }
        net_delete_ptp();
        if (r < 0) {
            YgAdh_StartErrorDialog();
        } else {
            change_state(0x16);
        }
    }
    return r;
}

int net_recv_members_ptp(void)
{
    unsigned char mac[6];
    int len;
    int n;
    int i;
    int r;

    if (net.state != 0x15) {
        return 0;
    }
    if (ptp_sock_id < 0) {
        r = sceNetAdhocPtpAccept(ptp_sock_id0, mac, 0, 0, 1);
        if (r == 0x80410709) {
            return 0;
        }
        if (r < 0) {
            goto done;
        }
        if (memcmp2(minfo[net.peer_sel].mac, mac, 6) != 0) {
            return 0;
        }
        ptp_sock_id = r;
    }
    len = 0x4000;
    r = sceNetAdhocPtpRecv(ptp_sock_id, ptp_buf, &len, 0, 1);
    if (r == 0x80410709) {
        return 0;
    }
    if (r < 0) {
        goto done;
    }
    if (len < 4) {
        return 0;
    }
    memcpy(&n, ptp_buf, 4);
    r = n;
    if (r <= 0) {
        return 0;
    }
    memset(net.macs, 0, 0x36);
    for (i = 0; i < n; i++) {
        memcpy(net.macs[i], ptp_buf + (unsigned int)i * 6 + 4, 6);
    }
    net.peer_count = n;
done:
    if (r < 0) {
        YgAdh_StartErrorDialog();
    } else {
        change_state(0x12);
    }
    return r;
}

int net_update_multi_player(void)
{
    switch (net.state) {
    case 0x1D:
        if (matching_restart_to_create_room() < 0) {
            change_state(0x13);
        } else {
            change_state(0x1E);
        }
        break;
    case 0x14:
        net_create_listen_socket();
        break;
    case 0x15:
        net_recv_members_ptp();
        break;
    case 0x16:
        net_create_connect_socket();
        break;
    case 0x17:
        net_connect_socket();
        break;
    case 0x18:
        net_send_members_ptp();
        break;
    case 0x19:
        net_flush_members_ptp();
        break;
    case 0x1A:
    case 0x1B:
        break;
    case 0x1C:
        if (++net.retry >= 0x1E) {
            change_state(0x23);
        } else if ((unsigned long long)(sceKernelGetSystemTimeWide() - net.t_retry) > 200000) {
            change_state(0x16);
            net.t_open = sceKernelGetSystemTimeWide();
        }
        break;
    }
    return 0;
}
