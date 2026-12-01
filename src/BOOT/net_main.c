// @range 0x08868DC8-0x0886A6EC
// @data 0x088F07AC-0x088F0908
// @rodata 0x088EB050-0x088EB068
/* Ad hoc front end: the state-entry hook, the peer and scan lists shown by the lobby screens,
   the per-frame driver called from main (pad/UMD watchdogs, link watchdog), the functions the
   gmodules call, the netconf / message dialogs and the net module loading. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "snd.h"
#include "net.h"

typedef struct NetScanEntry {          /* 0x40: one joined player as listed by the host */
    int valid;
    int joined;                        /* also in s_YPRM.picked */
    int index;                         /* 1.. among the picked ones */
    int tag;                           /* hello.ver_id */
    unsigned char name[0x30];
} NetScanEntry;

typedef struct NetScan {               /* 0x08E1FDCC */
    int count;                         /* +0x000 */
    NetScanEntry e[9];                 /* +0x004 */
    unsigned char macs[9][6];          /* +0x244 */
    unsigned char pad27a[2];
    int npicked;                       /* +0x27C */
    unsigned char picked[9][6];        /* +0x280 */
} NetScan;

typedef struct NetPeerInfo {           /* 0x3C, lobby view of a NetPeer */
    int valid;
    unsigned char name[0x30];
    unsigned char ver[5];
    unsigned char pad35;
    unsigned short ver_id;
} NetPeerInfo;

typedef struct NetWatch {
    int seen;
    int miss;
} NetWatch;

typedef struct SceNetAdhocctlPeerInfo {
    void *next;
    char nickname[128];
    unsigned char mac[6];
    unsigned char pad[2];
    unsigned int unk;
    unsigned long long timestamp;
} SceNetAdhocctlPeerInfo;

extern int snd_SeqEvtID;               /* 0x08E1FD84 */
extern int s_DeliveryCard;              /* 0x08E1FD88 */
extern int s_DeliveryEnter;               /* 0x08E1FD8C */
extern unsigned int g_YGADH_frame_count;   /* 0x08E1FD90 */
extern int s_HoldFplID;               /* 0x08E1FD94 */
extern int net_umd_count;              /* 0x08E1FD98 */
extern int net_pad_count;              /* 0x08E1FD9C */
extern int net_wait;                   /* 0x08E1FDA0 */
extern int s_AliveMembers;                  /* 0x08E1FDA4 */
extern int s_IsCheckKeepAlive;               /* 0x08E1FDA8 */
extern NetWatch s_WATCH[4];      /* 0x08E1FDAC */
extern NetScan s_YPRM;               /* 0x08E1FDCC */
extern unsigned char game_group_name[8];     /* 0x08E20084 */
extern SndList snd_ListPlayerSeq;          /* 0x08C1AFE0 */
extern int snd_SeqSemaID;                   /* 0x08C1B044 */

SceNetAdhocctlAdhocId net_product = { 0, "ULJM05151" };

int memcmp2(const void *a, const void *b, int n);
void dbg_printf(const char *fmt, ...);
long long sceKernelGetSystemTimeWide(void);
int sceKernelCreateFpl(const char *name, int part, int attr, unsigned int size, unsigned int blocks, void *opt);
int sceKernelDeleteFpl(int fpl);
int sceUmdGetDriveStat(void);
int sceNetAdhocctlGetPeerInfo(unsigned char *mac, int size, SceNetAdhocctlPeerInfo *info);
int sceUtilityNetconfInitStart(void *p);
int sceUtilityNetconfGetStatus(void);
int sceUtilityNetconfUpdate(int n);
int sceUtilityNetconfShutdownStart(void);
int sceUtilityMsgDialogInitStart(void *p);
int sceUtilityMsgDialogGetStatus(void);
int sceUtilityMsgDialogUpdate(int n);
int sceUtilityMsgDialogShutdownStart(void);
int sceUtilityLoadNetModule(int module);
int sceUtilityUnloadNetModule(int module);
void sceGuSync(int a, int b);
int YgSys_IsNetActive(void);
void YgSys_SetNetActiveState(int v);
int YgSys_GetLang(void);
unsigned short YgSys_GetAssignButton(int flag);
unsigned short *YgSys_GetSysMessage(int i);
void sceCccUTF16toUTF8(char *dst, int size, unsigned short *src);
void *Snd_FndGetNextListObject(SndList *l, void *node);
void net_delete_ptp(void);
void net_update(void);
int matching_select(int i);
int matching_cancel(int i);
int matching_cancel_parent(int i);
int clear_minfo(int i);
int net_init(void);
void net_term(void);
void lAdh_UpdateLockAddr(void);
int lAdh_GetLockAddrIndex(unsigned char *mac);
void lAdh_DeleteLockAddr(int i);
void lAdh_check_alive_game_players(void);
int load_required_modules(void);
int unload_required_modules(void);
void YgAdh_CreateFpl(void);
void YgAdh_DeleteFpl(void);
int utility_get_lang(void);
int utility_get_button(void);
int utility_msgdialog_sysmsg(int msg);
void YgAdh_ChangeState(int s);
int YgAdh_GetState(void);
int utility_update_netconf(void);
int utility_update_msgdialog(void);

/* Sound side: wakes on the event flag and walks the idle list under the sound semaphore. */
int Snd_SeqThreadMain(unsigned int args, void *argp)
{
    void *p;

    for (;;) {
        if (sceKernelWaitEventFlag(snd_SeqEvtID, 1, 0x11, 0, 0) != 0) {
            continue;
        }
        sceKernelWaitSema(snd_SeqSemaID, 1, 0);
        p = 0;
        for (;;) {
            p = Snd_FndGetNextListObject(&snd_ListPlayerSeq, p);
            switch ((int)p) {
            case 0:
                goto out;
            }
        }
    out:
        sceKernelSignalSema(snd_SeqSemaID, 1);
    }
}

void change_state(int s)
{
    int i;

    switch (s) {
    case 0xB:
        net_delete_ptp();
        break;
    case 0x1F:
        for (i = 0; i < net.peer_count; i++) {
            if (memcmp2(net.mac, net.macs[i], 6) == 0) {
                net.self = i;
            }
        }
        memset(s_WATCH, 0, 0x20);
        s_IsCheckKeepAlive = 1;
        s_AliveMembers = net.peer_count;
        break;
    }
    net.state = s;
    net.unk0a0 = 0;
}

/* Counts guests that run our version (host side). */
void lAdh_UpdateDelivery(int i)
{
    if (net.hello.ver[0] == 1) {
        s_DeliveryEnter++;
        if (net.hello.ver_id == minfo[i].hello.ver_id) {
            s_DeliveryCard++;
        }
    }
}

/* 1 when `mac` belongs to a joined peer. */
int lAdh_IsAliveAddr(unsigned char *mac)
{
    int i;
    NetPeer *p;

    for (i = 0, p = minfo; i < 9; i++, p++) {
        if (p->state == 5 && memcmp2(mac, p->mac, 6) == 0) {
            return 1;
        }
    }
    return 0;
}

void lAdh_DeleteLockAddr(int i)
{
    int j;

    if (s_YPRM.npicked == 0 || s_YPRM.npicked <= i) {
        return;
    }
    for (j = i; j < 8; j++) {
        memcpy(s_YPRM.picked[j], s_YPRM.picked[j + 1], 6);
    }
    memset(s_YPRM.picked[8], 0, 6);
    s_YPRM.npicked--;
}

int lAdh_GetLockAddrIndex(unsigned char *mac)
{
    int i;

    for (i = 0; i < s_YPRM.npicked; i++) {
        if (memcmp2(mac, s_YPRM.picked[i], 6) == 0) {
            return i;
        }
    }
    return -1;
}

void lAdh_UpdateLockAddr(void)
{
    int i;

    for (i = 0; i < s_YPRM.npicked; i++) {
        if (lAdh_IsAliveAddr(s_YPRM.picked[i]) == 0) {
            lAdh_DeleteLockAddr(i);
        }
    }
}

void lAdh_check_alive_group(void)
{
    int i = 0;
    NetPeer *p = minfo;

    do {
        if (p->state == 2) {
            if (p->timeout <= 0) {
                clear_minfo(i);
            } else {
                p->timeout--;
            }
        }
        i++;
        p++;
    } while (i < 9);
}

/* Host lobby: rebuild s_YPRM from the joined peers. */
void lAdh_create_parent_room_members(void)
{
    NetScanEntry *e;
    int i;
    int picked;
    NetPeer *p;

    lAdh_UpdateLockAddr();
    s_YPRM.count = 0;
    picked = 1;
    for (i = 0, p = minfo; i < 9; i++, p++) {
        if (p->state == 5) {
            e = &s_YPRM.e[s_YPRM.count];
            e->valid = 1;
            if (lAdh_GetLockAddrIndex(p->mac) >= 0) {
                e->joined = 1;
                e->index = picked;
                picked++;
            } else {
                e->joined = 0;
                e->index = 0;
            }
            e->tag = p->hello.ver_id;
            memcpy(e->name, p->hello.name, 0x30);
            memcpy(s_YPRM.macs[s_YPRM.count], p->mac, 6);
            s_YPRM.count++;
        }
    }
}

/* Link watchdog while the game runs: every other player must stay visible. */
void lAdh_check_alive_game_players(void)
{
    SceNetAdhocctlPeerInfo info;
    int i;
    NetWatch *w;
    int r;

    if (net.peer_count < 2) {
        goto fail;
    }
    s_AliveMembers = 0;
    for (i = 0; i < net.peer_count; i++) {
        if (i == net.self) {
            s_AliveMembers++;
        } else {
            r = sceNetAdhocctlGetPeerInfo(net.macs[i], 0x98, &info);
            w = &s_WATCH[i];
            if (r == 0x80410716) {
                w->miss++;
                if (w->seen != 0) {
                    if (w->miss >= 150) {
                        goto fail;
                    }
                } else if (w->miss >= 300) {
                    goto fail;
                }
            } else {
                if (r != 0) {
                    goto fail;
                }
                w->seen = 1;
                w->miss = 0;
                if ((unsigned long long)(sceKernelGetSystemTimeWide() - info.timestamp) >= 5000000) {
                    goto fail;
                }
            }
            s_AliveMembers++;
        }
    }
    return;
fail:
    if (s_IsCheckKeepAlive != 0) {
        YgAdh_StartErrorDialog();
    }
}

/* Called from main every frame while ad hoc is on. */
void YgAdh_Update(void)
{
    PadState *pad = EhPad_Get();

    if (YgSys_IsNetActive() == 0) {
        return;
    }
    g_YGADH_frame_count++;
    sceGuSync(0, 0);
    switch (net.state) {
    case 5:
    case 8:
        utility_update_netconf();
        break;
    case 10:
    case 0x26:
        utility_update_msgdialog();
        break;
    case 0x24:
    case 0x25:
    case 0x21:
    case 0x22:
    case -1:
        break;
    default:
        if (pad->b.down & 1) {
            if (++net_pad_count >= 90) {
                change_state(0x24);
                net_pad_count = 0;
            }
        } else {
            net_pad_count = 0;
        }
        if (sceUmdGetDriveStat() & 0xD) {
            if (++net_umd_count >= 900) {
                change_state(0x24);
                net_umd_count = 0;
            }
        } else {
            net_umd_count = 0;
        }
        break;
    }
    net_update();
    switch (net.state) {
    case 0xB:
        lAdh_check_alive_group();
        break;
    case 0x1E:
        lAdh_create_parent_room_members();
        break;
    case 0x15:
        net_wait++;
        switch (minfo[net.peer_sel].state) {
        case 0:
            if (net_wait++ >= 150) {
                change_state(0x11);
            }
            break;
        case 5:
            net_wait = 0;
            break;
        }
        break;
    case 0x1F:
        lAdh_check_alive_game_players();
        break;
    }
}

int get_bssid(unsigned char *mac);

int YgAdh_GetBssStr(unsigned char *mac)
{
    return get_bssid(mac);
}

/* Exported. */
void YgAdh_GetMemberAddr(int i, char *out)
{
    strcpy(out, (char *)net.macs[i]);
}

void YgAdh_GetLocalAddr(char *out)
{
    strcpy(out, (char *)net.mac);
}

int YgAdh_Game_GetAliveMembers(void)
{
    return s_AliveMembers;
}

void YgAdh_Game_SetKeepAliveCheck(int on)
{
    s_IsCheckKeepAlive = on;
}

/* Exported: load the net modules and start sceNetAdhocctl; 1 on success. */
int YgAdh_Init(void)
{
    if (YgSys_IsNetActive() != 0) {
        return 0;
    }
    YgAdh_DeleteFpl();
    if (load_required_modules() < 0) {
        return 0;
    }
    memset(game_group_name, 0, 8);
    memset(&net, 0, 0x110);
    memset(minfo, 0, 0x33E4);
    change_state(0);
    if (net_init() < 0) {
        return 0;
    }
    YgSys_SetNetActiveState(1);
#if VERSION >= VERSION_US
    net_umd_count = 0;
    net_pad_count = 0;
#endif
    return 1;
}

/* Exported: stop ad hoc and unload the modules. */
int YgAdh_Term(void)
{
    int r;

    if (YgSys_IsNetActive() == 0) {
        return 0;
    }
    YgSys_SetNetActiveState(0);
    net_term();
    r = unload_required_modules();
    YgAdh_CreateFpl();
    return r >= 0;
}

int YgAdh_GetState(void)
{
    return net.state;
}

void YgAdh_ChangeState(int s)
{
    change_state(s);
}

/* Exported: hosts in hello state (guest lobby). */
void YgAdh_Lobby_GetGroupList(int *out)
{
    NetPeerInfo *e;
    int i;
    NetPeer *p;
    int *q;

    memset(out, 0, 0x220);
    if (YgAdh_GetState() != 0xB) {
        return;
    }
    for (i = 0, p = minfo, q = out; i < 9; i++, p++, q += 15) {
        if (p->state == 2) {
            e = (NetPeerInfo *)(q + 1);
            e->valid = 1;
            memcpy(e->name, p->hello.name, 0x30);
            e->ver[0] = p->hello.ver[0];
            e->ver[1] = p->hello.ver[1];
            e->ver[2] = p->hello.ver[2];
            e->ver[3] = p->hello.ver[3];
            e->ver[4] = p->hello.ver[4];
            e->ver_id = p->hello.ver_id;
            (*out)++;
        }
    }
}

/* Exported: become host with our lobby info. */
int YgAdh_Lobby_CreateGroup(NetPeerInfo *me)
{
    if (YgAdh_GetState() != 0xB) {
        return 0;
    }
    memcpy(net.hello.name, me->name, 0x30);
    net.hello.ver[0] = me->ver[0];
    net.hello.ver[1] = me->ver[1];
    net.hello.ver[2] = me->ver[2];
    net.hello.ver[3] = me->ver[3];
    net.hello.ver[4] = me->ver[4];
    net.hello.ver_id = me->ver_id;
    memset(&s_YPRM, 0, 0x2B8);
    s_DeliveryCard = 0;
    s_DeliveryEnter = 0;
    YgAdh_ChangeState(0x1D);
    return 1;
}

/* Exported: ask host i to let us in. */
int YgAdh_Lobby_EnterGroup(int i, NetScanEntry *me)
{
    if (YgAdh_GetState() != 0xB) {
        return 0;
    }
    if (minfo[i].state != 2) {
        return 0;
    }
    memset(net.hello.name, 0, 0x80);
    memcpy(net.hello.name, me->name, 0x30);
    matching_select(i);
    change_state(0xD);
    return 1;
}

int YgAdh_Lobby_EnterGroup2(int i, unsigned short *me)
{
    if (YgAdh_GetState() != 0xB) {
        return 0;
    }
    if (minfo[i].state != 2) {
        return 0;
    }
    memset(net.hello.name, 0, 0x80);
    memcpy(net.hello.name, me + 2, 0x30);
    net.hello.ver_id = *me;
    matching_select(i);
    change_state(0xD);
    return 1;
}

/* Exported (host lobby): the scan list. */
void YgAdh_Parent_GetMemberList(int *out)
{
    NetScanEntry *d;
    int i;

    memset(out, 0, 0x244);
    if (YgAdh_GetState() != 0x1E) {
        return;
    }
    for (i = 0; i < s_YPRM.count; i++) {
        d = (NetScanEntry *)(out + 1);
        d->valid = s_YPRM.e[i].valid;
        d->joined = s_YPRM.e[i].joined;
        d->index = s_YPRM.e[i].index;
        d->tag = s_YPRM.e[i].tag;
        memcpy(d->name, s_YPRM.e[i].name, 0x30);
        out += 0x10;
    }
}

/* Exported (host lobby): toggle player i in the picked list. */
void YgAdh_Parent_LockOnMember(int i)
{
    unsigned char *mac;
    int r;
    int n;

    if (YgAdh_GetState() != 0x1E || s_YPRM.count <= i) {
        return;
    }
    mac = s_YPRM.macs[i];
    r = lAdh_GetLockAddrIndex(mac);
    if (r >= 0) {
        lAdh_DeleteLockAddr(r);
    } else if (s_YPRM.npicked < 8) {
        n = s_YPRM.npicked;
        s_YPRM.npicked = n + 1;
        memcpy(s_YPRM.picked[n], mac, 6);
    }
}

/* Exported (host): drop joined players that were not picked and start the PTP handshake. */
void YgAdh_Parent_EnterGameGroup(void)
{
    int i;
    NetPeer *p;

    lAdh_UpdateLockAddr();
    for (i = 0, p = minfo; i < 9; i++, p++) {
        if (p->state == 5 && lAdh_GetLockAddrIndex(p->mac) < 0) {
            matching_cancel_parent(i);
        }
    }
    net.retry = 0;
    YgAdh_ChangeState(0x16);
}

/* Exported (guest): which players the host reports, as a scan list. */
void YgAdh_Child_GetMemberList(int *out)
{
    int *e;
    int i;
    NetPeer *p;
    int j;
    int *q;

    memset(out, 0, 0x244);
    if (YgAdh_GetState() != 0x15) {
        return;
    }
    for (i = 0, p = minfo; i < 9; i++, p++) {
        if (memcmp2(net.host_mac, p->mac, 6) == 0) {
            for (j = 0, q = out; j < 9; j++, q += 0x10) {
                e = q + 1;
                if (j < p->hello.guests) {
                    (*out)++;
                    *e = 1;
                }
            }
        }
    }
}

/* Exported (guest): our host's lobby info. */
void YgAdh_Child_GetParentInfo(NetPeerInfo *out)
{
    memset(out, 0, 0x3C);
    out->valid = 1;
    memcpy(out->name, minfo[net.peer_sel].hello.name, 0x30);
    out->ver[0] = minfo[net.peer_sel].hello.ver[0];
    out->ver[1] = minfo[net.peer_sel].hello.ver[1];
    out->ver[2] = minfo[net.peer_sel].hello.ver[2];
    out->ver[3] = minfo[net.peer_sel].hello.ver[3];
    out->ver[4] = minfo[net.peer_sel].hello.ver[4];
}

int YgAdh_Child_Cancel(void)
{
    matching_cancel(net.peer_sel);
    return 1;
}

void YgAdh_StartErrorDialog(void)
{
    if (utility_msgdialog_sysmsg(0x16) < 0) {
        change_state(0x21);
    } else {
        change_state(10);
    }
}

void net_finish(void)
{
    if (utility_msgdialog_sysmsg(0x1A) < 0) {
        change_state(0x26);
    } else {
        change_state(10);
    }
}

/* Reserve the memory the net modules need while ad hoc is off. */
void YgAdh_CreateFpl(void)
{
    int opt[2];

    opt[0] = 8;
    opt[1] = 0x40;
    s_HoldFplID = sceKernelCreateFpl("ygadh_hold", 2, 0, 0x5F000, 1, opt);
}

void YgAdh_DeleteFpl(void)
{
    sceKernelDeleteFpl(s_HoldFplID);
}

void YgAdh_GetDeliveryInfo(int *seen, int *match)
{
    *seen = s_DeliveryEnter;
    *match = s_DeliveryCard;
}

/* sceUtility language from the game language. */
int utility_get_lang(void)
{
    switch (YgSys_GetLang()) {
    case 0:
        return 0;
    case 2:
        return 4;
    case 3:
        return 2;
    case 4:
        return 5;
    case 5:
        return 3;
    case 1:
    default:
        return 1;
    }
}

int utility_get_button(void)
{
    return YgSys_GetAssignButton(0) != 0x2000;
}

typedef struct NetconfAdhoc {
    char group[8];
    int timeout;
} NetconfAdhoc;

typedef struct UtilBase {              /* pspUtilityDialogCommon */
    int size;
    int language;
    int buttonSwap;
    int graphicsThread;
    int accessThread;
    int fontThread;
    int soundThread;
    int result;
    int reserved[4];
} UtilBase;

typedef struct NetconfData {           /* 0x40 */
    UtilBase base;
    int action;                        /* +0x30 */
    NetconfAdhoc *adhoc;               /* +0x34 */
    int unk38[2];
} NetconfData;

typedef struct MsgDialog {             /* 0x244 */
    UtilBase base;
    int unk30;
    int mode;                          /* +0x34 0 error code, 1 text */
    int error;                         /* +0x38 */
    char text[0x200];                  /* +0x3C */
    int options;
    int button;
} MsgDialog;

#define NETCONF ((NetconfData *)net.netconf)
#define CONF ((NetconfAdhoc *)net.adhoc_conf)
#define DIALOG ((MsgDialog *)net.dialog)

int utility_init_netconf(int action, char *group)
{
    memset(NETCONF, 0, 0x40);
    NETCONF->base.size = 0x40;
    NETCONF->base.buttonSwap = utility_get_button();
    NETCONF->base.language = utility_get_lang();
    NETCONF->base.graphicsThread = 0x11;
    NETCONF->base.accessThread = 0x13;
    NETCONF->base.fontThread = 0x12;
    NETCONF->base.soundThread = 0x10;
    NETCONF->action = action;
    memset(CONF, 0, 0xC);
    if (group != 0) {
        memcpy(CONF->group, group, 8);
    } else {
        strcpy(CONF->group, "YuGiOhVs");
    }
    CONF->timeout = 0x14;
    NETCONF->adhoc = CONF;
    return sceUtilityNetconfInitStart(NETCONF);
}

int utility_update_netconf(void)
{
    int r = 0;

    switch (sceUtilityNetconfGetStatus()) {
    case 2:
        r = sceUtilityNetconfUpdate(2);
        break;
    }
    return r;
}

int utility_net_connect(char *group)
{
    return utility_init_netconf(2, group);
}

int utility_net_create(char *group)
{
    return utility_init_netconf(4, group);
}

int utility_net_join(char *group)
{
    return utility_init_netconf(5, group);
}

int utility_check_connect_completed(int *result)
{
    int st = sceUtilityNetconfGetStatus();

    if (st >= 0) {
        switch (st) {
        case 3:
            st = sceUtilityNetconfShutdownStart();
            break;
        case 0:
            switch (NETCONF->base.result) {
            case 0:
                *result = 1;
                break;
            case 2:
                *result = -1;
                YgAdh_StartErrorDialog();
                break;
            default:
                *result = -1;
                change_state(-1);
                break;
            }
            break;
        }
    }
    return st;
}

int utility_msgdialog(int code)
{
    memset(DIALOG, 0, 0x244);
    DIALOG->base.size = 0x244;
    DIALOG->base.buttonSwap = utility_get_button();
    DIALOG->base.language = utility_get_lang();
    DIALOG->base.graphicsThread = 0x11;
    DIALOG->base.accessThread = 0x13;
    DIALOG->base.fontThread = 0x12;
    DIALOG->base.soundThread = 0x10;
    DIALOG->error = code;
    DIALOG->mode = 0;
    return sceUtilityMsgDialogInitStart(DIALOG);
}

int utility_update_msgdialog(void)
{
    int r = 0;

    switch (sceUtilityMsgDialogGetStatus()) {
    case 2:
        r = sceUtilityMsgDialogUpdate(2);
        break;
    }
    return r;
}

void utility_check_msgdialog_completed(int *result)
{
    int st = sceUtilityMsgDialogGetStatus();

    if (st >= 0) {
        switch (st) {
        case 3:
            sceUtilityMsgDialogShutdownStart();
            break;
        case 0:
            if (DIALOG->base.result == 0) {
                *result = 1;
            } else {
                *result = -1;
            }
            break;
        }
    }
}

int utility_msgdialog_sysmsg(int msg)
{
    memset(DIALOG, 0, 0x244);
    DIALOG->base.size = 0x244;
    DIALOG->base.buttonSwap = utility_get_button();
    DIALOG->base.language = utility_get_lang();
    DIALOG->base.graphicsThread = 0x11;
    DIALOG->base.accessThread = 0x13;
    DIALOG->base.fontThread = 0x12;
    DIALOG->base.soundThread = 0x10;
    DIALOG->error = 0;
    DIALOG->mode = 1;
    sceCccUTF16toUTF8(DIALOG->text, 0x40, YgSys_GetSysMessage(msg));
    return sceUtilityMsgDialogInitStart(DIALOG);
}

int load_required_modules(void)
{
    int r = sceUtilityLoadNetModule(1);

    if (r < 0) {
        dbg_printf("sceUtilityLoadNetModule(SCE_UTILITY_NET_MODULE_COMMON) failed. ret = 0x%x\n", r);
    } else {
        r = sceUtilityLoadNetModule(2);
        if (r < 0) {
            dbg_printf("sceUtilityLoadNetModule(SCE_UTILITY_NET_MODULE_ADHOC) failed. ret = 0x%x\n", r);
        } else {
            return r;
        }
    }
    unload_required_modules();
    return r;
}

int unload_required_modules(void)
{
    int r = sceUtilityUnloadNetModule(2);

    if (r < 0) {
        dbg_printf("sceUtilityUnloadNetModule(SCE_UTILITY_NET_MODULE_ADHOC) failed. ret = 0x%x\n", r);
    }
    r = sceUtilityUnloadNetModule(1);
    if (r < 0) {
        dbg_printf("sceUtilityUnloadNetModule(SCE_UTILITY_NET_MODULE_COMMON) failed. ret = 0x%x\n", r);
    }
    return r;
}
