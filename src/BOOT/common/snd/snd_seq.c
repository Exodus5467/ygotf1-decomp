// @range 0x08868DC8-0x08868E40
/* original file: common\snd\snd_seq.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of net_main.c: the sequencer thread */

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
