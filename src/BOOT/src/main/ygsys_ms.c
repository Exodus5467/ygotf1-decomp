// @range 0x08865D40-0x08868DC8
// @data 0x088F073C-0x088F07AC
// @rodata 0x088EAFE0-0x088EB050
/* original file: src\main\ygsys_ms.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of sndapi.c, savedata.c and msd.c: memory stick save data */

#include "psp.h"
#include "libc.h"
#include "game.h"
#include "ehfile.h"
#include "ehsys.h"
#include "movie.h"
#include "region.h"
int EhFile_NbReadPartially(int dir, const char *name, void *buf, int offset, int size, EhfileCallback cb, void *arg);
int EhModule_Load(int id);
int EhModule_IsAllLoaded(void);
typedef struct SndCallbacks {          /* handed to Snd_Init; Snd_InitHookParam fills the rest */
    int (*read)(void *name, void *buf, int size, int off);
    void *(*alloc)(int size);
    void (*free)(void *p);
    void *unk0C;
    void *unk10;
} SndCallbacks;
typedef struct SndChannelSlot {        /* queued voice for one player slot, 4 per slot */
    int state;                         /* 0 queued, 1 playing */
    int se_id;
    int delay;                         /* frames before the next one */
    int pad;
} SndChannelSlot;
typedef struct SndChannel {            /* 0x80 */
    SndChannelSlot q[8];
} SndChannel;
extern unsigned int g_sndflag;          /* 0x08C1FCF8 bit0: muted */
extern void *g_sndheap_handle;                  /* 0x08C1FCFC current heap for sound data */
extern void *g_sndheap_syshandle;             /* 0x08C1FD00 the 2 MB heap created by YgSys_SndInit */
extern unsigned char g_sndheap_buf[];    /* 0x08C1FD40 */
typedef struct SndChannelTab {         /* 0x08C1FAE8, 0x210: one table, indexed from its base in the original */
    int active[4];                     /* queue length per player slot */
    SndChannel ch[4];                  /* 0x08C1FAF8 */
} SndChannelTab;
extern SndChannelTab s_CvCue;
extern unsigned char _binary_sysmsg_bin_end[];    /* 0x088B7DE0 "SHDS" sound bank configuration */
void *EhHeap_Create(void *mem, unsigned int size);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
void Snd_UnLoadPackDataAll(int cmd, int flag);
unsigned int Snd_DataAllInFileOffsetFromPackNo(unsigned int g);
void Snd_InitHookParam(SndCallbacks *cb);
void Snd_Init(void *cfg, SndCallbacks *cb);
int Snd_InitUseAllInFile(int a, int b);
void Snd_ReqChangeAtracChannel(int a, int b);
void Snd_SetSystemVolume(int ch, int vol, int time);
void Snd_SetSystemMasterVolume(int vol, int time);
void Sndi_LoadPackDataParam(int a, int b, int c, int d);
void Snd_UnLoadPackData(int x, int flag);
void Snd_PlayBGM(int id, int id2, int pos, int loop, int flags);
int Snd_PlaySE(int id, int pan, int c);
int Snd_GetTopSndIDInsidePacFromPacID(int obj);
int Snd_Stop(int x, int ms);
void Snd_StopAll(int cmd, int arg);
int Snd_GetPlayingNumBGM();
int Snd_GetPlayingNumSE();
int Snd_SetMuteBGM(int vol, int time);
int Snd_SetMute(unsigned int h, int vol, int time);
int Snd_GetAtracWaveVolumeVoice(int handle, signed char dt);
unsigned int Snd_GetPlayingInfo(int handle);
int Snd_GetAssignData(unsigned int g);
int Snd_FileReadEndCallback(void *obj, int a);
void YgSys_SndSetVolume(int ch, int vol);
SysConfig *YgSys_GetOption(void);
int YgSys_GetChrPatternID(int ch, int *kind_out);
int YgSys_GetChrVoiceKind(int c);
unsigned short YgSys_GetAssignButton(int flag);
int lSnd_FileReadStart(void *name, void *buf, int size, int off);
int lSnd_FileReadEndCB(void *arg, int result);
void *lSndMemAlloc(int size);
void lSndMemFree(void *p);
int lSnd_FileSeekEndCB(void *buf, int result);
int YgSys_SndGetCvPack_BasicID(unsigned int chr, unsigned int variant);
int YgSys_SndGetCvPack_Kind(void);
int YgSys_SndGetCvPack_UseID(unsigned int chr, unsigned int variant);
int YgSys_SndPlaySE2(int obj, int idx);
int YgSys_SndGetPlayingInfo();
int YgSys_SndStop(int x);
int YgSys_SndPlaySE(int id);

/* Save-data game id: region code + "0001". */
void YgSys_Ms_GetDirName(char *out)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        strcpy(out, "ULJM05151");
        break;
    case 1:
        strcpy(out, "ULUS10136");
        break;
    case 2: case 3: case 4: case 5: case 6:
#if VERSION >= VERSION_EU
        strcpy(out, "ULES00600");
#else
        strcpy(out, "SLPS10000");
#endif
        break;
    }
    strcat(out, "0001");
}

void YgSys_Ms_GetDirPath(char *out)
{
    char id[32];

    strcpy(out, "ms0:PSP/SAVEDATA/");
    YgSys_Ms_GetDirName(id);
    strcat(out, id);
}

/* Reads a whole file from the save-data directory; 1 when `size` bytes were read. */
int YgSys_Ms_ReadDirect(const char *name, void *buf, int size)
{
    char path[64];
    int fd, n;

    YgSys_Ms_GetDirPath(path);
    strcat(path, "/");
    strcat(path, name);
    strcat(path, "");
    fd = sceIoOpen(path, 0x2030001, 0);
    if (fd < 0)
        return 0;
    n = sceIoRead(fd, buf, size);
    sceIoClose(fd);
    if (n < 0 || n != size)
        return 0;
    return 1;
}

/* Common sceUtility dialog parameters: language, button swap, sysmsg ids of the four buttons. */
void lMs_UtilityInitBase(int *p, int base)
{
    int lang;

    p[0] = base;
    switch (YgSys_GetLang()) {
    case 0: lang = 0; break;
    case 2: lang = 4; break;
    case 3: lang = 2; break;
    case 4: lang = 5; break;
    case 5: lang = 3; break;
    case 1:
    default: lang = 1; break;
    }
    p[1] = lang;
    if (YgSys_GetAssignButton(0) == 0x2000)
        p[2] = 0;
    else
        p[2] = 1;
    p[3] = 0x11;
    p[4] = 0x13;
    p[5] = 0x12;
    p[6] = 0x10;
}

char savedata_data0[] = "DATA0";   /* named: also read by the save-data asm after this file */

/* Fills the save-data game name / save name / file name of a sceUtilitySavedata param block. */
void lMs_UtilitySetTitles(char *p)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        strcat(p + 0x3C, "ULJM05151");
        break;
    case 1:
        strcat(p + 0x3C, "ULUS10136");
        break;
    case 2: case 3: case 4: case 5: case 6:
#if VERSION >= VERSION_EU
        strcat(p + 0x3C, "ULES00600");
#else
        strcat(p + 0x3C, "SLPS10000");
#endif
        break;
    default:
        strcat(p + 0x3C, "ULUS10136");
        break;
    }
    strcpy(p + 0x4C, "0001");
    *(int *)(p + 0x60) = 0;
    strcpy(p + 0x64, savedata_data0);
}

#include "savedata.h"
extern char s_size32Str[8];               /* 0x08E1FD40 */
extern void *msd_heap;                 /* 0x08E1FD70 */
extern SaveParam *msd_param;           /* 0x08E1FD74 */
extern void *msd_data;                 /* 0x08E1FD78 */
extern void *msd_pack;                 /* 0x08E1FD7C */
extern void *msd_buffer;               /* 0x08E1FD80 */
extern unsigned char s_secID[16];      /* 0x088EAFD0 */
extern char savedata_data0[];          /* "DATA0", defined in sndapi.c */
unsigned short *YgSys_GetSysMessage(int i);
void sceCccUTF16toUTF8(char *dst, int size, unsigned short *src);
int YgSys_GetParentalLevel(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
int EhFolder_GetFileSize(void *pack, const char *name);
unsigned int YgSys_GetPersonalInfoSize(void);
int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
int sceUtilityMsgDialogInitStart(void *p);
int sceUtilitySavedataInitStart(void *p);

/* SFO texts: title, save title, detail from sysmsg 0xC..0xF. */
void lMs_Utility_InitSysFile(SaveSfo *sfo)
{
    sceCccUTF16toUTF8(sfo->title, 0x80, YgSys_GetSysMessage(0xC));
    sceCccUTF16toUTF8(sfo->savedata_title, 0x80, YgSys_GetSysMessage(0xD));
    sceCccUTF16toUTF8(msd_param->title_buf, 0x80, YgSys_GetSysMessage(0xE));
    sceCccUTF16toUTF8(sfo->detail, 0x400, YgSys_GetSysMessage(0xF));
    sfo->parental_level = YgSys_GetParentalLevel();
    sfo->unk[0] = 4;
}

void lMs_Utility_InitIconParam(void)
{
    SaveParam *p = msd_param;
    SaveNewData *nd = &msd_param->new_buf;

    p->icon0.buf = EhFolder_SearchFile(msd_pack, "icon0.png", 0);
    p->icon0.size = p->icon0.bufsize = EhFolder_GetFileSize(msd_pack, "icon0.png");
    p->pic1.buf = EhFolder_SearchFile(msd_pack, "pic1.png", 0);
    p->pic1.size = p->pic1.bufsize = EhFolder_GetFileSize(msd_pack, "pic1.png");
    nd->icon0 = p->icon0;
    nd->title = msd_param->title_buf;
    p->new_data = nd;
}

void lMs_Utility_MsgDialog(int msg)
{
    unsigned char *d = msd_param->dialog;

    memset(d, 0, 0x244);
    lMs_UtilityInitBase((int *)d, 0x244);
    *(int *)(d + 0x34) = 0;
    *(int *)(d + 0x38) = msg;
    sceUtilityMsgDialogInitStart(d);
}

void lMs_UtilityTerm(void)
{
    if (msd_param != 0) {
        EhHeap_Free(msd_heap, msd_param);
        msd_param = 0;
    }
    if (msd_data != 0) {
        EhHeap_Free(msd_heap, msd_data);
        msd_data = 0;
    }
    if (msd_pack != 0) {
        EhHeap_Free(msd_heap, msd_pack);
        msd_pack = 0;
    }
    if (msd_buffer != 0) {
        EhHeap_Free(msd_heap, msd_buffer);
        msd_buffer = 0;
    }
}

/* Message text for dialog `msg`, with the save code (8 bytes) or "!" where the message has %s/%c. */
void lMs_UtilityGetMsg(int msg, unsigned short *out)
{
    unsigned short code[8];
#if VERSION >= VERSION_EU
    int i;
#endif

    switch (msg) {
    case 1:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122, 0x2122);
        break;
    case 2:
    case 3:
    case 4:
        memset(code, 0, 0x10);
#if VERSION >= VERSION_EU
        for (i = 0; i < 8; i++)
            code[i] = s_size32Str[i];
#else
        code[0] = s_size32Str[0];
        code[1] = s_size32Str[1];
        code[2] = s_size32Str[2];
        code[3] = s_size32Str[3];
        code[4] = s_size32Str[4];
        code[5] = s_size32Str[5];
        code[6] = s_size32Str[6];
        code[7] = s_size32Str[7];
#endif
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122, code);
        break;
    case 5:
        memset(code, 0, 0x10);
#if VERSION >= VERSION_EU
        for (i = 0; i < 8; i++)
            code[i] = s_size32Str[i];
#else
        code[0] = s_size32Str[0];
        code[1] = s_size32Str[1];
        code[2] = s_size32Str[2];
        code[3] = s_size32Str[3];
        code[4] = s_size32Str[4];
        code[5] = s_size32Str[5];
        code[6] = s_size32Str[6];
        code[7] = s_size32Str[7];
#endif
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), code);
        break;
    case 8:
    case 10:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122);
        break;
    case 6:
    case 7:
    case 9:
    case 11:
    case 25:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg));
        break;
    }
}

#define SAVE_COMMON(MODE, OVERWRITE)                              \
    memset(msd_param, 0, 0x600);                                  \
    lMs_UtilityInitBase((int *)p, 0x600);                        \
    p->mode = MODE;                                               \
    p->overwrite = OVERWRITE;                                     \
    lMs_UtilitySetTitles((char *)p);                               \
    p->data_buf = msd_data;                                       \
    p->data_size = 0x10000;                                       \
    p->data_buf_size = 0x10000

#define SAVE_LIST_TAIL()                                          \
    q = msd_param;                                                \
    p->size_info = q->size_info_buf;                              \
    q->size_info_buf[0] = 1;                                      \
    q->size_info_buf[1] = 0;                                      \
    r = msd_param;                                                \
    e = &r->list;                                                 \
    *(SaveListEntry **)&q->size_info_buf[2] = e;                  \
    r->list.a = 0x10000;                                          \
    r->list.b = 0;                                                \
    strcpy(e->name, savedata_data0)

/* Mode 8: list save. */
void lMs_UtilityInit_GetSize(void)
{
    SaveParam *p = msd_param;
    SaveParam *q, *r;
    SaveListEntry *e;

    SAVE_COMMON(8, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    p->utility_data = msd_param->util_data;
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    SAVE_LIST_TAIL();
    sceUtilitySavedataInitStart(p);
}

/* Mode 0x16: size query of the list save. */
void lMs_UtilityInit_Check(void)
{
    SaveParam *p = msd_param;
    SaveParam *q, *r;
    SaveListEntry *e;

    SAVE_COMMON(0x16, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    SAVE_LIST_TAIL();
    sceUtilitySavedataInitStart(p);
}

/* Mode 0: autoload. */
void lMs_UtilityInit_Load(void)
{
    SaveParam *p = msd_param;

    SAVE_COMMON(0, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    p->focus = 3;
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}

/* Mode 3: save, copying the whole system state into the data buffer. */
void lMs_UtilityInit_Save(void)
{
    SaveParam *p = msd_param;

    SAVE_COMMON(3, 1);
    memcpy(p->data_buf, YgSys_GetPersonalInfoPtr(), YgSys_GetPersonalInfoSize());
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}

/* Mode 7: delete. */
void lMs_UtilityInit_Delete(void)
{
    SaveParam *p = msd_param;

    memset(msd_param, 0, 0x600);
    lMs_UtilityInitBase((int *)p, 0x600);
    p->mode = 7;
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}

extern unsigned short msd_mode;        /* 0x08E1FD48 operation, see YgSys_Ms_UtilityAct */
extern unsigned short msd_dialog;      /* 0x08E1FD4A 1 savedata utility, 2 message dialog */
extern unsigned short msd_box_result;  /* 0x08E1FD4C last YgSys_SysMsg_Draw result */
extern unsigned short msd_state;       /* 0x08E1FD4E */
extern unsigned short msd_wait;        /* 0x08E1FD50 */
extern unsigned short msd_next[6];     /* 0x08E1FD54 next state per msgbox result; [5] also after waits */
extern int msd_pack_ready;             /* 0x08E1FD60 */
extern int msd_box_busy;               /* 0x08E1FD64 */
extern int msd_status;                 /* 0x08E1FD68 utility status */
extern int msd_result;                 /* 0x08E1FD6C 2 ok, 3 failed/cancelled */
int EhFile_GetFileSize(int dir, const char *name);
int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *), void *arg);
void EhFolder_CreateFromMemory(int slot, void *pack);
void YgSys_SoftResetDisable(int v);
void YgSys_SetGameData(int v);
void sceGuSync(int a, int b);
int YgSys_SysMsg_Init(unsigned short *text, void *heap, int type, int flag);
int YgSys_SysMsg_Draw(int *pad);
int YgSys_SysMsg_FinishRequest(void);
int sceUtilitySavedataGetStatus(void);
int sceUtilitySavedataShutdownStart(void);
int sceUtilitySavedataUpdate(int n);
int sceUtilityMsgDialogGetStatus(void);
int sceUtilityMsgDialogShutdownStart(void);
int sceUtilityMsgDialogUpdate(int n);
#define SAVE_MAGIC VER(0x10001, 0x10002)
/* Message box with sysmsg text `msg`. */
#define MSD_BOX(msg, type)                                  \
    memset(msd_buffer, 0, 0x200);                           \
    lMs_UtilityGetMsg(msg, msd_buffer);                   \
    YgSys_SysMsg_Init(msd_buffer, msd_heap, type, 0);             \
    msd_box_busy = 1

/* Mode 3: autoload at boot, no message unless the data is broken. */
#if VERSION >= VERSION_US  /* JP has no autoload */
int msd_run_autoload(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        lMs_UtilityInit_Load();
        msd_dialog = 1;
        msd_state++;
        break;
    case 1:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7];
            if (err == 2) {
                msd_state = 0;
                break;
            }
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                if (*(int *)p->data_buf != SAVE_MAGIC) {
                    msd_state = 98;
                    msd_result = 3;
                } else {
                    memcpy(YgSys_GetPersonalInfoPtr(), p->data_buf, YgSys_GetPersonalInfoSize());
                    YgSys_IsUpdatedPersonalInfo();
                    YgSys_SetGameData(1);
                    msd_state = 98;
                    msd_result = 2;
                }
                break;
            case 0x80110327:
            case 0x80110321:
            case 0x80110322:
            case 0x8011032A:
            case 0x80110325:
            default:
                msd_state = 98;
                msd_result = 3;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}
#endif

/* Mode 2: check that the save exists (size query). */
int lMs_UtilityAct_Check2(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 98;
                msd_result = 2;
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 5;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 4;
                break;
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        msd_status = sceUtilityMsgDialogGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            msd_state = msd_next[5];
            break;
        case 3:
            sceUtilityMsgDialogShutdownStart();
            break;
        }
        break;
    case 4:
        MSD_BOX(10, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 3;
        break;
    case 5:
        MSD_BOX(0xB, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 3;
        break;
    case 6:
        MSD_BOX(0x19, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 3;
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 1: start a new game. Lists the saves first to read the save code, then warns when a save
   already exists or the card is full. */
int lMs_UtilityAct_Check(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 94;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7];
            if (err == 2) {
                msd_state = 1;
                break;
            }
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
#if VERSION >= VERSION_US  /* JP falls through */
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 98;
                msd_result = 2;
                break;
#endif
            case 0x80110327:
                if (((int *)p->size_info)[9] != 0) {
                    msd_next[2] = 4;
                } else {
                    msd_result = 2;
                    msd_next[2] = 98;
                }
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                break;
            case 0x8011032A:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 0;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 5;
                break;
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        msd_status = sceUtilityMsgDialogGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            msd_state = msd_next[5];
            break;
        case 3:
            sceUtilityMsgDialogShutdownStart();
            break;
        }
        break;
    case 4:
        MSD_BOX(2, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 5:
        MSD_BOX(4, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 6:
        MSD_BOX(5, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 94:
        lMs_UtilityInit_GetSize();
        msd_dialog = 1;
        msd_state++;
        break;
    case 95:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            if (p->base[7] == 2) {
                msd_state = 94;
            } else {
                memcpy(s_size32Str, (unsigned char *)p->utility_data + 0x14, 8);
                msd_state = 1;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

#define MSD_POLL_DIALOG()                                   \
    msd_status = sceUtilityMsgDialogGetStatus();            \
    if (msd_status == 4 || msd_status == 1 || msd_status == 2) { \
        break;                                              \
    }                                                       \
    switch (msd_status) {                                   \
    case 0:                                                 \
        msd_dialog = 0;                                     \
        msd_state = msd_next[5];                            \
        break;                                              \
    case 3:                                                 \
        sceUtilityMsgDialogShutdownStart();                 \
        break;                                              \
    }

/* Modes 4 and 7: load the save (7 skips the closing "loaded" message). */
int lMs_UtilityAct_Load(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 9;
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 8;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        lMs_UtilityInit_Load();
        msd_dialog = 1;
        msd_state++;
        break;
    case 4:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                if (*(int *)p->data_buf != SAVE_MAGIC) {
                    YgSys_SysMsg_FinishRequest();
                    lMs_Utility_MsgDialog(0x80110326);
                    msd_dialog = 2;
                    msd_state = 5;
                    msd_next[5] = 6;
                    break;
                }
                memcpy(YgSys_GetPersonalInfoPtr(), p->data_buf, YgSys_GetPersonalInfoSize());
                YgSys_IsUpdatedPersonalInfo();
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_next[2] = 10;
                msd_state = 97;
                if (msd_mode == VER(6, 7)) {
                    msd_result = 2;
                    msd_next[2] = 98;
                }
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 8;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 6:
        MSD_BOX(6, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 3;
        break;
    case 7:
        MSD_BOX(10, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 8:
        MSD_BOX(0xB, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 9:
        MSD_BOX(8, 0);
        msd_next[5] = 3;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 10:
        MSD_BOX(9, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 2;
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 5: save. Asks before overwriting; on a full card offers to delete the old save. */
int lMs_UtilityAct_Save(void)
{
    SaveParam *p = msd_param;
    int res;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 3;
                break;
            case 0x80110327:
                if (((int *)p->size_info)[9] != 0) {
                    msd_next[2] = 8;
                } else {
                    msd_next[2] = 3;
                }
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        lMs_UtilityInit_Save();
        msd_dialog = 1;
        msd_state++;
        break;
    case 4:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            res = p->base[7];
            err = res == 2 ? p->abort_status : res;
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_IsUpdatedPersonalInfo();
                msd_result = 2;
                msd_state = 98;
                break;
            case 1:
                if (res == 2) {
                    msd_box_busy = 1;
                    msd_next[5] = 6;
                    msd_wait = 0x10;
                    msd_state = 96;
                } else {
                    msd_result = 3;
                    msd_state = 98;
                }
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                if (p->base[7] == 2) {
                    msd_next[5] = 6;
                } else {
                    msd_next[5] = 98;
                    msd_result = 3;
                }
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 6:
        MSD_BOX(7, 2);
        msd_result = 3;
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        break;
    case 7:
        MSD_BOX(10, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 8:
        MSD_BOX(3, 2);
        msd_next[3] = 10;
        msd_next[4] = 6;
        msd_state = 97;
        break;
    case 10:
        lMs_UtilityInit_Delete();
        msd_dialog = 1;
        msd_state++;
        break;
    case 11:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            switch (err) {
            case 0:
            case 0x80110347:
            case 1:
                msd_state = 6;
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 6: delete the save. */
int lMs_UtilityAct_Delete(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        YgSys_SysMsg_FinishRequest();
        lMs_UtilityInit_Delete();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            msd_result = 2;
            switch (err) {
            case 0:
            case 0x80110347:
            case 1:
                msd_result = 2;
                msd_state = 98;
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 98;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

static int lMs_LoadIconCB(void *arg)
{
    msd_pack_ready = 1;
    EhFolder_CreateFromMemory(0, msd_pack);
    return 1;
}

/* Exported: start save-data operation `mode` (see YgSys_Ms_UtilityAct) with buffers from `heap`. */
int YgSys_Ms_UtilityInit(int mode, void *heap)
{
    int size;

    memset(&msd_mode, 0, 0x3C);
    msd_mode = mode;
    msd_heap = heap;
    msd_buffer = EhHeap_Alloc(heap, 0x200);
    if (msd_buffer == 0) {
        return 0;
    }
    size = EhFile_GetFileSize(6, "msd.ehp");
    msd_pack = EhHeap_Alloc(msd_heap, size);
    if (msd_pack == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    msd_param = EhHeap_Alloc(msd_heap, 0x950);
    if (msd_param == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    memset(msd_param, 0, 0x950);
    msd_data = EhHeap_Alloc(msd_heap, 0x10000);
    if (msd_data == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    if (msd_pack != 0) {
        EhFile_NbRead(6, "msd.ehp", msd_pack, size, lMs_LoadIconCB, msd_pack);
    }
    msd_state = 0;
    return 1;
}

/* Exported: run one frame of the operation; returns 1 while busy, then msd_result. */
int YgSys_Ms_UtilityAct(void)
{
    int r;

    if (msd_pack != 0 && msd_pack_ready == 0) {
        r = 1;
    } else {
        switch (msd_mode) {
        case 1:
            r = lMs_UtilityAct_Check();
            break;
        case 2:
            r = lMs_UtilityAct_Check2();
            break;
#if VERSION >= VERSION_US
        case 3:
            r = msd_run_autoload();
            break;
#endif
        case VER(3, 4):
        case VER(6, 7):
            r = lMs_UtilityAct_Load();
            break;
        case VER(4, 5):
            r = lMs_UtilityAct_Save();
            break;
        case VER(5, 6):
            r = lMs_UtilityAct_Delete();
            break;
        default:
            r = 1;
            break;
        }
    }
    if (r == 1) {
        YgSys_SoftResetDisable(1);
    } else {
        YgSys_SoftResetDisable(0);
    }
    return r;
}

/* Exported: per-frame draw-side update of the message box and the utility dialogs. */
void YgSys_Ms_UtilityDraw(void)
{
    if (msd_box_busy != 0) {
        msd_box_result = YgSys_SysMsg_Draw(0);
        if (msd_box_result != 1) {
            msd_box_busy = 0;
        }
    }
    sceGuSync(0, 0);
    switch (msd_status) {
    case 2:
        if (msd_dialog == 1) {
            sceUtilitySavedataUpdate(2);
        } else {
            sceUtilityMsgDialogUpdate(2);
        }
        break;
    }
}
