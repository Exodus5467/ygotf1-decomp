// @range 0x0886AC20-0x0886B51C
// @data 0x088F0AD4-0x088F0B74
// @rodata 0x088EB068-0x088EB0DC
/* original file: src\net_src\adhoc\matching\matching_handler.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of net_match.c: matching event handlers */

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

extern int mevent_mbxid;

/* Matching callback (matching thread): queue the event for process_matching_event. */
void matching_event_dispatcher(int id, int event, unsigned char *mac, int optlen, void *opt)
{
    static char *names[] = { "NONE", "HELLO", "REQUEST", "LEAVE", "DENY", "CANCEL", "ACCEPT",
                             "ESTABLISHED", "TIMEOUT", "ERROR", "BYE" };
    char str[20];
    unsigned char *slot;

    sceNetEtherNtostr(mac, str);
    dbg_printf("%s from %s\n", names[event], str);
    slot = s_achMBoxBuf + net.ev_pos;
    if (memcmp2(slot, "\0\0\0\0", 4) != 0) {
        return;
    }
    memcpy(slot, "mbox", 4);
    memset(slot + 4, 0, 0xAC);
    net.ev_pos += 0xB0;
    if (net.ev_pos > 0xFF50) {
        net.ev_pos = 0;
    }
    ((NetEvent *)(slot + 4))->event = event;
    memcpy(((NetEvent *)(slot + 4))->mac, mac, 6);
    ((NetEvent *)(slot + 4))->optlen = optlen;
    switch (event) {
    case 1:
        if (optlen == 0x94) {
            memcpy(((NetEvent *)(slot + 4))->opt, opt, optlen);
        }
        break;
    case 6:
        if (optlen == 8) {
            memcpy(((NetEvent *)(slot + 4))->opt, opt, optlen);
        }
        break;
    case 3:
    case 4:
    case 5:
        if (optlen == 4) {
            memcpy(((NetEvent *)(slot + 4))->opt, opt, optlen);
        }
        break;
    case 2:
        if (optlen == 0x94) {
            memcpy(((NetEvent *)(slot + 4))->opt, opt, optlen);
        }
        break;
    }
    sceKernelSendMbx(mevent_mbxid, slot + 4);
}

/* Per frame: handle every queued matching event. */
void process_matching_event(void)
{
    NetEvent *ev;

    for (;;) {
        if (sceKernelPollMbx(mevent_mbxid, (void **)&ev) < 0) {
            break;
        }
        if (net.hello.role == 1) {
            parent_handler(ev);
        } else {
            child_handler(ev);
        }
        memset((char *)ev - 4, 0, 0xB0);
    }
}

/* Removes peer i, shifting the rest down. */
int clear_minfo(int i)
{
    NetPeer *p = &minfo[i];

    memset(p, 0, 0xA4);
    p->state = 0;
    for (; i < 8; i++) {
        memcpy(&minfo[i], &minfo[i + 1], 0xA4);
    }
    memset(&minfo[8], 0, 0xA4);
    minfo[8].state = 0;
    net.peers_seen--;
    return 0;
}

/* Index of the peer with `mac`, adding it when there is room; -1 when full. */
int get_minfo_id(unsigned char *mac)
{
    NetPeer *p;
    int i;

#if VERSION >= VERSION_EU
    for (i = 0; i < 9; i++) {
        unsigned char *m;
        p = &minfo[i];
        m = p->mac;
        if (memcmp2(m, mac, 6) == 0) {
            return i;
        }
        if (p->state == 0) {
            p->state = 1;
            memcpy(m, mac, 6);
            sceNetAdhocctlGetNameByAddr(mac, &p->hello);
            net.peers_seen++;
            return i;
        }
    }
#else
    for (i = 0, p = minfo; i < 9; i++, p++) {
        if (memcmp2(p->mac, mac, 6) == 0) {
            return i;
        }
        if (p->state == 0) {
            p = &minfo[i];
            p->state = 1;
            memcpy(p->mac, mac, 6);
            sceNetAdhocctlGetNameByAddr(mac, &p->hello);
            net.peers_seen++;
            return i;
        }
    }
#endif
    return -1;
}

void child_handler(NetEvent *ev)
{
    NetPeer *p;
    int i;

    if (ev->event == 1 && ev->optlen == 0x94 && ((NetHello *)ev->opt)->role != 1) {
        return;
    }
    if ((i = get_minfo_id(ev->mac)) >= 0) {
        switch (ev->event) {
        case 1:
            p = &minfo[i];
            if (p->state != 5) {
                p->state = 2;
                memcpy(p->mac, ev->mac, 6);
                if (ev->optlen == 0x94) {
                    memcpy(&p->hello, ev->opt, 0x94);
                }
                minfo[i].timeout = 0xF0;
            }
            break;
        case 4:
            if (net.state == 0xD && i == net.peer_sel) {
                clear_minfo(i);
                change_state(0x11);
            }
            break;
        case 6:
            if (ev->optlen == 8) {
                memcpy(game_group_name, ev->opt, 8);
            }
            break;
        case 7:
            memcpy(net.host_mac, ev->mac, 6);
            p = &minfo[i];
            net.target = &p->hello;
            p->state = 5;
            change_state(0x14);
            break;
        case 10:
            if (net.state - 0x14U < 2 && i == net.peer_sel) {
                clear_minfo(i);
                change_state(0x11);
                break;
            }
            if (minfo[i].state == 5) {
                break;
            }
        case 8:
            clear_minfo(i);
            if (i == net.peer_sel) {
                switch (net.state) {
                case 0xD:
                case 0x14:
                case 0x15:
                    change_state(0x11);
                    break;
                }
            }
            break;
        case 2:
        case 3:
        case 5:
        case 9:
            break;
        }
    }
}

void parent_handler(NetEvent *ev)
{
    int opt1;
    int opt2;
    NetPeer *p;
    int i;

    if (net.state - 0x16U <= 3) {
        return;
    }
    if ((i = get_minfo_id(ev->mac)) < 0) {
        if (ev->event == 2) {
            opt1 = 2;
            sceNetAdhocMatchingCancelTargetWithOpt(net.match_id, ev->mac, 4, &opt1);
        }
        return;
    }
    switch (ev->event) {
    case 2:
        if (net.state != 0x1E) {
            opt2 = 2;
            sceNetAdhocMatchingCancelTargetWithOpt(net.match_id, minfo[i].mac, 4, &opt2);
        } else {
            p = &minfo[i];
            memcpy(p->mac, ev->mac, 6);
            memcpy(&p->hello, ev->opt, 0x94);
            matching_parent_select(ev->mac);
            p->state = 3;
        }
        break;
    case 7:
        net.target = &net.hello;
        minfo[i].state = 5;
        lAdh_UpdateDelivery(i);
        net.hello.guests++;
        sceNetAdhocMatchingSetHelloOpt(net.match_id, 0x94, &net.hello);
        break;
    case 3:
    case 5:
        if (minfo[i].state == 3) {
            clear_minfo(i);
            break;
        }
    case 8:
    case 10:
        if (minfo[i].state != 6) {
            if (minfo[i].state == 5) {
                net.hello.guests--;
                sceNetAdhocMatchingSetHelloOpt(net.match_id, 0x94, &net.hello);
            }
            clear_minfo(i);
        }
        break;
    case 0:
    case 1:
    case 4:
    case 6:
    case 9:
        break;
    }
}
