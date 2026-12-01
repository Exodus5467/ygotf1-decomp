// @range 0x0886A12C-0x0886A608
// @data 0x088F07C8-0x088F07D4
// @rodata 0x088EB050-0x088EB068
/* original file: src\net_src\adhoc\matching\utility.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of net_main.c: network utility dialogs */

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
