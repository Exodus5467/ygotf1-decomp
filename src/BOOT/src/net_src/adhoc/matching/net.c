// @range 0x0886B51C-0x0886BEE0
// @data 0x088F0B74-0x088F0B78
// @rodata 0x088EB0DC-0x088EB0E8
/* original file: src\net_src\adhoc\matching\net.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of net_match.c and the start of net_ctl.c: adhoc network control */

#include "psp.h"
#include "libc.h"
#include "net.h"
void dbg_printf(const char *fmt, ...);
int memcmp2(const void *a, const void *b, int n);
unsigned int rand_next(void);
int sceKernelCreateMbx(const char *name, unsigned int attr, void *opt);
int sceKernelDeleteMbx(int mbx);
int sceKernelSendMbx(int mbx, void *msg);
int sceKernelPollMbx(int mbx, void **msg);
int sceNetEtherNtostr(unsigned char *mac, char *out);
int sceNetAdhocctlGetNameByAddr(unsigned char *mac, void *name);
int sceNetAdhocctlGetParameter(void *param);
int sceNetAdhocMatchingInit(int memsize);
int sceNetAdhocMatchingTerm(void);
int sceNetAdhocMatchingCreate(int mode, int maxpeers, unsigned short port, int bufsize, unsigned int hellodelay, unsigned int pingdelay, int initcount, unsigned int msgdelay, void (*cb)(int, int, unsigned char *, int, void *));
int sceNetAdhocMatchingDelete(int id);
int sceNetAdhocMatchingStart(int id, int evthpri, int evthstack, int inthpri, int inthstack, int optlen, void *opt);
int sceNetAdhocMatchingStop(int id);
int sceNetAdhocMatchingSelectTarget(int id, unsigned char *mac, int optlen, void *opt);
int sceNetAdhocMatchingCancelTargetWithOpt(int id, unsigned char *mac, int optlen, void *opt);
int sceNetAdhocMatchingSetHelloOpt(int id, int optlen, void *opt);
void lAdh_UpdateDelivery(int i);
void matching_stop(void);
void matching_term(void);
int matching_parent_select(unsigned char *mac);
int get_minfo_id(unsigned char *mac);
void child_handler(NetEvent *ev);
void parent_handler(NetEvent *ev);
int randomize_group_name(unsigned char *out);
int get_random_num(int lo, int hi);
void matching_event_dispatcher(int id, int event, unsigned char *mac, int optlen, void *opt);
extern unsigned char game_group_name[8];     /* 0x08E20084 */

/* Uniform integer in [lo, hi]. */
int get_random_num(int lo, int hi)
{
    unsigned int r;

    if (hi == lo) {
        return lo;
    }
    r = rand_next() / (0x7FFFFFFFU / (hi - lo + 1) + 1);
    return r + lo;
}

int get_bssid(unsigned char *mac)
{
    char str[8];
    unsigned char param[0x8C];
    int r = sceNetAdhocctlGetParameter(param);

    if (r >= 0) {
        sceNetEtherNtostr((unsigned char *)str, (char *)mac);
    }
    return r;
}

/* 1..8 random capital letters. */
int randomize_group_name(unsigned char *out)
{
    unsigned int n = get_random_num(1, 8);
    unsigned int i;

    memset(out, 0, 8);
    for (i = 0; i < n; i++) {
        out[i] = get_random_num('A', 'Z');
    }
    return 0;
}

extern unsigned int netctl_flags;      /* 0x08E309F8 handler events, bit per event */
extern int error_code;               /* 0x08E309FC */
extern unsigned char ptp_buf[];        /* 0x08E30A00 int count, then 6-byte MACs */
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

int handlerId = -1;
static int (*const net_dialog_func[3])(void *) = { utility_net_connect, utility_net_create, utility_net_join };

void clear_evf(void)
{
    netctl_flags = 0;
    error_code = 0;
}

void adhocctl_handler(int event, int error, void *arg)
{
    if (event == 0) {
        error_code = error;
        netctl_flags |= 1;
    } else if (event == 1) {
        error_code = 0;
        netctl_flags |= 2;
    } else if (event == 2) {
        error_code = 0;
        netctl_flags |= 4;
    } else if (event == 3) {
        error_code = 0;
        netctl_flags |= 8;
    } else if (event == 4) {
        error_code = 0;
        netctl_flags |= 0x10;
    }
}

int polling_error(void)
{
    if (netctl_flags & 1) {
        netctl_flags &= ~1;
        return error_code;
    }
    return 0;
}

int net_init(void)
{
    int r;

    r = sceNetInit(0x20000, 0x28, 0, 0x28, 0);
    if (r >= 0 && (r = sceNetAdhocInit()) >= 0 && (r = sceNetAdhocctlInit(0x1C00, 0x30, &net_product)) >= 0) {
        clear_evf();
        r = sceNetAdhocctlAddHandler(adhocctl_handler, 0);
        if (r >= 0) {
            handlerId = r;
            memset(&net.hello, 0, 0x94);
            net.hello.max_peers = 9;
            return 0;
        }
    }
    net_term();
    return -1;
}

void net_term(void)
{
    if (handlerId >= 0) {
        sceNetAdhocctlDelHandler(handlerId);
        handlerId = -1;
    }
    sceNetAdhocctlTerm();
    sceNetAdhocTerm();
    sceNetTerm();
}

int net_scan(void)
{
    int r;

    netctl_flags = 0;
    r = sceNetAdhocctlScan();
    if (r < 0) {
        change_state(0);
    } else {
        switch (net.state) {
        case 1:
            change_state(2);
            break;
        }
    }
    return r;
}

int net_connect(void)
{
    int r = net_dialog_func[0](0);

    if (r < 0) {
        change_state(-1);
    } else {
        change_state(5);
    }
    return r;
}

/* JP has no state 0x24 (the localized builds added the net_finish path: 0x24 -> 0x25 -> net_finish) */
int net_disconnect(void)
{
    net_delete_ptp();
    matching_term();
    YgAdh_Game_net_term();
    if (sceNetAdhocctlDisconnect() >= 0) {
        switch (net.state) {
        case 0x12:
            change_state(7);
            break;
        case 0x13:
            change_state(9);
            break;
        case 0x21:
            change_state(0x22);
            break;
#if VERSION >= VERSION_US
        case 0x24:
            change_state(0x25);
            break;
#endif
        }
    }
    return 0;
}

int check_adhocctl_scan_completed(void)
{
    int r = 0;
    int st;

    if ((netctl_flags & 1) || (netctl_flags & 8)) {
        r = sceNetAdhocctlGetState(&st);
        if (r >= 0 && st != 2) {
            r = polling_error();
            if (r < 0) {
                r = utility_msgdialog(r);
                if (r >= 0) {
                    change_state(10);
                }
            } else {
                change_state(3);
            }
        }
    }
    return r;
}

int check_adhocctl_connect_completed(void)
{
    unsigned char mac[8];
    int res = 0;
    int r = 0;

    utility_check_connect_completed(&res);
    if (res > 0) {
        switch (net.state) {
        case 5:
            sceWlanGetEtherAddr(mac);
            memcpy(net.mac, mac, 6);
            r = matching_start();
            if (r < 0) {
                change_state(0x21);
            } else {
                change_state(0xB);
            }
            break;
        case 8:
            r = YgAdh_Game_net_init();
            if (r < 0) {
                change_state(0x21);
            } else {
                change_state(0x1F);
            }
            break;
        }
    } else if (res < 0) {
        net.failed = 1;
    }
    return r;
}

int check_adhocctl_disconnect_completed(void)
{
    int r;
    int st;

    r = sceNetAdhocctlGetState(&st);
    if (r >= 0 && st == 0) {
        switch (net.state) {
        case 9:
            change_state(0);
            break;
        case 0x22:
            change_state(-1);
            break;
#if VERSION >= VERSION_US
        case 0x25:
            net_finish();
            break;
#endif
        case 7:
            if (net.hello.role == 1) {
                r = net_dialog_func[1](game_group_name);
            } else {
                r = net_dialog_func[2](game_group_name);
            }
            if (r < 0) {
                change_state(0);
            } else {
                change_state(8);
            }
            break;
        }
    }
    return r;
}

int check_adhocctl_connected_error(void)
{
    int r = polling_error();

    if (r != 0) {
        r = utility_msgdialog(r);
        if (r >= 0) {
            change_state(10);
        }
    }
    return r;
}

int check_error_dialog_closed(void)
{
    int res = 0;

    utility_check_msgdialog_completed(&res);
    if (res != 0) {
#if VERSION >= VERSION_US
        if (net.state == 0x26) {
            change_state(-1);
        } else {
            change_state(0x21);
        }
#else
        change_state(0x21);
#endif
        net.failed = 1;
    }
    return 0;
}

/* Exported: one frame of the ad hoc state machine. JP has no states 0x24-0x26 */
int net_update(void)
{
    switch (net.state) {
    case 1:
        net_scan();
        break;
    case 2:
        check_adhocctl_scan_completed();
        break;
    case 4:
        net_connect();
        break;
    case 5:
    case 8:
        check_adhocctl_connect_completed();
        break;
    case 0x13:
    case 0x12:
    case 0x21:
#if VERSION >= VERSION_US
    case 0x24:
#endif
        net_disconnect();
        break;
    case 7:
    case 9:
    case 0x22:
#if VERSION >= VERSION_US
    case 0x25:
#endif
        check_adhocctl_disconnect_completed();
        break;
    case 0x1F:
        YgAdh_Game_send_recv();
        break;
    case 10:
#if VERSION >= VERSION_US
    case 0x26:
#endif
        check_error_dialog_closed();
        break;
    default:
        net_update_multi_player();
        break;
    }
    if (net.state >= 11) {
        process_matching_event();
        check_adhocctl_connected_error();
    }
    return 0;
}
