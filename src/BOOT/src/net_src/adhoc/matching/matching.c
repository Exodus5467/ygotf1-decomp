// @range 0x0886A6EC-0x0886AC20
// @data 0x088F0908-0x088F0AD4
/* original file: src\net_src\adhoc\matching\matching.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of net_match.c: adhoc matching requests */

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

int mevent_mbxid = -1;

/* Guest side: matching in client mode. */
int matching_start_to_enter_room(void)
{
    int r;

    net.hello.role = 0;
    r = sceNetAdhocMatchingCreate(2, net.hello.max_peers, 1, 0x400, 2000000, 2000000, 3, 500000, matching_event_dispatcher);
    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingCreate() failed. ret = 0x%x\n", r);
    } else {
        net.match_id = r;
        r = sceNetAdhocMatchingStart(r, 0x36, 0x1C00, 0x36, 0, 0x94, &net.hello);
        if (r < 0) {
            dbg_printf("sceNetAdhocMatchingStart() failed. ret = 0x%x\n", r);
        } else {
            return 0;
        }
    }
    matching_stop();
    return r;
}

/* Host side: random group name, matching in host mode. */
int matching_restart_to_create_room(void)
{
    int r;

    matching_stop();
    net.hello.role = 1;
    randomize_group_name(game_group_name);
    r = sceNetAdhocMatchingCreate(1, net.hello.max_peers, 1, 0x400, 2000000, 2000000, 3, 500000, matching_event_dispatcher);
    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingCreate() failed. ret = 0x%x\n", r);
    } else {
        net.match_id = r;
        net.hello.guests = 1;
        r = sceNetAdhocMatchingStart(r, 0x36, 0x1C00, 0x36, 0, 0x94, &net.hello);
        if (r < 0) {
            dbg_printf("sceNetAdhocMatchingStart() failed. ret = 0x%x\n", r);
        } else {
            return 0;
        }
    }
    matching_stop();
    return r;
}

void matching_stop(void)
{
    int r;

    if (net.match_id >= 0) {
        r = sceNetAdhocMatchingStop(net.match_id);
        if (r < 0) {
            dbg_printf("sceNetAdhocMatchingStop() failed. ret = 0x%x\n", r);
        }
        r = sceNetAdhocMatchingDelete(net.match_id);
        if (r < 0) {
            dbg_printf("sceNetAdhocMatchingDelete() failed. ret = 0x%x\n", r);
        }
        net.match_id = 0;
    }
}

int matching_start(void)
{
    int r;

    net.peers_seen = 0;
    r = sceKernelCreateMbx("Mevent", 0, 0);
    if (r < 0) {
        dbg_printf("sceKernelCreaeMbx() failed. ret = 0x%x\n", r);
    } else {
        mevent_mbxid = r;
        memset(minfo, 0, 0x5C4);
        r = sceNetAdhocMatchingInit(0x8000);
        if (r < 0) {
            dbg_printf("sceNetAdhocMatchingInit() failed. ret = 0x%x\n", r);
        } else {
            r = matching_start_to_enter_room();
            if (r >= 0) {
                return 0;
            }
        }
    }
    matching_term();
    return r;
}

void matching_term(void)
{
    void *msg;
    int r;

    matching_stop();
    r = sceNetAdhocMatchingTerm();
    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingTerm() failed. ret = 0x%x\n", r);
    }
    if (mevent_mbxid >= 0) {
        while (sceKernelPollMbx(mevent_mbxid, &msg) >= 0) {
        }
        sceKernelDeleteMbx(mevent_mbxid);
        mevent_mbxid = -1;
    }
    net.peers_seen = 0;
}

/* Guest: ask to join host `i`. */
int matching_select(int i)
{
    int r = sceNetAdhocMatchingSelectTarget(net.match_id, minfo[i].mac, 0x94, &net.hello);

    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingSelectTarget() failed. ret = 0x%x\n", r);
    } else if (minfo[i].state == 2) {
        minfo[i].state = 4;
        net.peer_sel = i;
    }
    return 0;
}

int matching_cancel(int i)
{
    int opt = 0;
    int r = sceNetAdhocMatchingCancelTargetWithOpt(net.match_id, minfo[i].mac, 4, &opt);

    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingCancelTargetWithOpt() failed. ret = 0x%x\n", r);
    } else {
        minfo[i].state = 2;
        net.peer_sel = -1;
    }
    change_state(0xB);
    return 0;
}

int matching_cancel_parent(int i)
{
    int opt = 0;
    int r = sceNetAdhocMatchingCancelTargetWithOpt(net.match_id, minfo[i].mac, 4, &opt);

    if (r < 0) {
        dbg_printf("sceNetAdhocMatchingCancelTargetWithOpt() failed. ret = 0x%x\n", r);
    } else {
        minfo[i].state = 0;
    }
    return 0;
}
