// @range 0x08865260-0x08866068
// @data 0x088F04AC-0x088F078C
// @rodata 0x088EAFE0-0x088EB030
/* Game-side sound glue: heap and loader callbacks handed to the sound library (0x0885C688..0x08865260,
   still asm), the BGM/SE API exported to the gmodules (thin wrappers), character voice tables,
   per-player voice channels, YgSys_Movie_PlayFile with the configured volume, and the save-data path helpers
   (game id ULUS10136 + "0001", ms0:/PSP/SAVEDATA). */
#include "psp.h"
#include "libc.h"
#include "game.h"
#include "ehfile.h"
#include "ehsys.h"
#include "movie.h"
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

/* Character voice table: (character, variant) -> base sound id; the list ends with character 0x98. */
unsigned short voice_pairs[190] = {   /* {chr, variant, id, 0} records ending with chr 0x98, then 4 bytes of padding */
    0x2, 0x0, 0x5D, 0x0, 0x3, 0x0, 0x60, 0x0,
    0x4, 0x0, 0x63, 0x0, 0x5, 0x0, 0x66, 0x0,
    0x6, 0x0, 0xE1, 0x0, 0x6, 0x1, 0x69, 0x0,
    0x7, 0x0, 0x6C, 0x0, 0x8, 0x0, 0x6F, 0x0,
    0x9, 0x0, 0x72, 0x0, 0xA, 0x0, 0x75, 0x0,
    0xB, 0x0, 0x78, 0x0, 0xC, 0x0, 0x7B, 0x0,
    0xC, 0x1, 0xDB, 0x0, 0xD, 0x0, 0x7E, 0x0,
    0xD, 0x1, 0xD2, 0x0, 0xE, 0x0, 0x81, 0x0,
    0xF, 0x0, 0x84, 0x0, 0x10, 0x0, 0x87, 0x0,
    0x10, 0x1, 0x87, 0x0, 0x11, 0x0, 0x8A, 0x0,
    0x12, 0x0, 0xD5, 0x0, 0x12, 0x1, 0x8D, 0x0,
    0x12, 0x2, 0xDE, 0x0, 0x13, 0x0, 0x90, 0x0,
    0x14, 0x0, 0x93, 0x0, 0x15, 0x0, 0x96, 0x0,
    0x16, 0x0, 0x99, 0x0, 0x17, 0x0, 0x9C, 0x0,
    0x18, 0x0, 0x9F, 0x0, 0x18, 0x1, 0xD8, 0x0,
    0x19, 0x0, 0xA2, 0x0, 0x1A, 0x0, 0xA5, 0x0,
    0x1B, 0x0, 0xA8, 0x0, 0x1C, 0x0, 0xAB, 0x0,
    0x1D, 0x0, 0xAE, 0x0, 0x1E, 0x0, 0xB1, 0x0,
    0x1F, 0x0, 0xB4, 0x0, 0x20, 0x0, 0xB7, 0x0,
    0x21, 0x0, 0xBA, 0x0, 0x22, 0x0, 0xBD, 0x0,
    0x23, 0x0, 0xC0, 0x0, 0x24, 0x0, 0xC3, 0x0,
    0x25, 0x0, 0xC6, 0x0, 0x26, 0x0, 0xC9, 0x0,
    0x27, 0x0, 0xCC, 0x0, 0x28, 0x0, 0xCF, 0x0,
    0x98, 0x0, 0x0, 0x0, 0x0, 0x0,
};
unsigned short voice_tbl_a[15][4] = {
    { 0xE4, 0x0, 0x1, 0x0 }, { 0xE7, 0x0, 0x2, 0x0 }, { 0xEA, 0x0, 0x3, 0x0 }, { 0xED, 0x0, 0x4, 0x0 },
    { 0xF0, 0x0, 0x5, 0x0 }, { 0xF3, 0x0, 0x6, 0x0 }, { 0xF6, 0x0, 0x7, 0x0 }, { 0xF9, 0x0, 0x8, 0x0 },
    { 0xFC, 0x0, 0x9, 0x0 }, { 0xFF, 0x0, 0xA, 0x0 }, { 0x102, 0x0, 0xB, 0x0 }, { 0x105, 0x0, 0xC, 0x0 },
    { 0x108, 0x0, 0xD, 0x0 }, { 0x10B, 0x0, 0xE, 0x0 }, { 0x10E, 0x0, 0x0, 0x0 },
};
unsigned short voice_tbl_b[15][4] = {
    { 0x111, 0x0, 0x1, 0x0 }, { 0x114, 0x0, 0x2, 0x0 }, { 0x117, 0x0, 0x3, 0x0 }, { 0x11A, 0x0, 0x4, 0x0 },
    { 0x11D, 0x0, 0x5, 0x0 }, { 0x120, 0x0, 0x6, 0x0 }, { 0x123, 0x0, 0x7, 0x0 }, { 0x126, 0x0, 0x8, 0x0 },
    { 0x129, 0x0, 0x9, 0x0 }, { 0x12C, 0x0, 0xA, 0x0 }, { 0x12F, 0x0, 0xB, 0x0 }, { 0x132, 0x0, 0xC, 0x0 },
    { 0x135, 0x0, 0xD, 0x0 }, { 0x138, 0x0, 0xE, 0x0 }, { 0x13B, 0x0, 0x0, 0x0 },
};
unsigned short voice_tbl_c[10] = { 0x13E, 0x0, 0x1, 0x0, 0x141, 0x0, 0x2, 0x0, 0x144, 0x0 };

void YgSys_SndHeap_Change(void *heap)
{
    Snd_UnLoadPackDataAll(-0x105, 1);
    g_sndheap_handle = heap;
}

void YgSys_SndHeap_Resume(void)
{
    Snd_UnLoadPackDataAll(-0x105, 1);
    g_sndheap_handle = g_sndheap_syshandle;
}

/* Sound library read callback: reads from psp_snddat.bin (or the named file) in dir 7 (snd/). */
int lSnd_FileReadStart(void *name, void *buf, int size, int off)
{
    void *arg = name;

    if (off == -1 || (int)name >= 0x08000000)   /* a real file name: read it whole */
        off = 0;
    else
        name = "psp_snddat.bin";                   /* a bank id: read psp_snddat.bin at `off` */
    return EhFile_NbReadPartially(7, name, buf, off, size, (EhfileCallback)lSnd_FileReadEndCB, arg);
}

int lSnd_FileReadEndCB(void *arg, int result)
{
    if (result <= 0)
        return 0;
    Snd_FileReadEndCallback(arg, 0);
    return 1;
}

void *lSndMemAlloc(int size)
{
    return EhHeap_Alloc(g_sndheap_handle, size);
}

void lSndMemFree(void *p)
{
    EhHeap_Free(g_sndheap_handle, p);
}

/* Loads the bank header of psp_snddat.bin into the sound heap. */
void YgSys_SndSeekPack(unsigned int g)
{
    unsigned int off = Snd_DataAllInFileOffsetFromPackNo(g);
    void *buf = EhHeap_Alloc(g_sndheap_handle, 0x40);
    EhFile_NbReadPartially(7, "psp_snddat.bin", buf, off, 0, (EhfileCallback)lSnd_FileSeekEndCB, buf);
}

int lSnd_FileSeekEndCB(void *buf, int result)
{
    if (result < 0)
        return 0;
    EhHeap_Free(g_sndheap_handle, buf);
    return 1;
}

/* Loads the codec modules, creates the 2 MB sound heap and starts the sound thread. */
void YgSys_SndInit(void)
{
    SndCallbacks cb;

    EhModule_Load(3);
    EhModule_Load(7);
    EhModule_Load(6);
    while (!EhModule_IsAllLoaded())
        EhSys_VSync();
    g_sndflag = 0;
    g_sndheap_handle = EhHeap_Create(g_sndheap_buf, 0x200000);
    g_sndheap_syshandle = g_sndheap_handle;
    Snd_InitHookParam(&cb);
    cb.read = lSnd_FileReadStart;
    cb.alloc = lSndMemAlloc;
    cb.free = lSndMemFree;
    Snd_Init(_binary_sysmsg_bin_end, &cb);
    Snd_InitUseAllInFile(0, 0);
    Snd_ReqChangeAtracChannel(2, 2);
    YgSys_SndSetVolume(0, 12);
    YgSys_SndSetVolume(1, 12);
    YgSys_SndSetVolume(2, 12);
}

int YgSys_SndGetVolume(int i)
{
    SysConfig *c = YgSys_GetOption();

    return c->bytes3[i];
}

/* Config volume 0..15 for channel 0 BGM, 1 SE, 2 voice (muted outside Japanese). */
void YgSys_SndSetVolume(int ch, int vol)
{
    SysConfig *c = YgSys_GetOption();

    c->bytes3[ch] = vol;
    if (vol != 0)
        vol = vol * 8 + 7;
    switch (ch) {
    case 0:
        Snd_SetSystemVolume(0, vol, 200);
        break;
    case 1:
        Snd_SetSystemVolume(1, vol, 200);
        break;
    case 2:
#if VERSION == VERSION_JP
        Snd_SetSystemVolume(2, vol, 200);
#else
        if (YgSys_GetLang() == 0)
            Snd_SetSystemVolume(2, vol, 200);
        else
            Snd_SetSystemVolume(2, 0, 200);
#endif
        break;
    }
}

void YgSys_SndSilentON(void)
{
    g_sndflag |= 1;
    Snd_SetSystemMasterVolume(0, 0);
}

void YgSys_SndSilentOFF(void)
{
    g_sndflag &= ~1;
    Snd_SetSystemMasterVolume(0x7F, 0);
}

int YgSys_SndIsSilent(void)
{
    return (g_sndflag & 1) != 0;
}

void YgSys_SndLoadPack(int x)
{
    Sndi_LoadPackDataParam(x, 0, x, 0);
}

void YgSys_SndUnLoadPack(int x)
{
    Snd_UnLoadPackData(x, 1);
}

void YgSys_SndUnLoadPackAll(void)
{
    Snd_UnLoadPackDataAll(-0x105, 1);
}

void YgSys_SndUnLoadBGMAll(void)
{
    Snd_UnLoadPackDataAll(-0x106, 1);
}

void YgSys_SndPlayBGM(int id)
{
    Snd_PlayBGM(id, id, 0, -1, 0);
}

void YgSys_SndPlayBGM_FadeIn(int id, int pos)
{
    Snd_PlayBGM(id, id, pos, -1, 0);
}

int YgSys_SndPlaySE(int id)
{
    return Snd_PlaySE(id, 0, 0);
}

int YgSys_SndPlaySE_FadeIn(int id, int pan)
{
    return Snd_PlaySE(id, pan, 0);
}

/* Plays voice `idx` of a sound object (base id from the bank). */
int YgSys_SndPlaySE2(int obj, int idx)
{
    int base = Snd_GetTopSndIDInsidePacFromPacID(obj);
    if (base < 0)
        return 0;
    return Snd_PlaySE(base + idx, 0, 0);
}

int YgSys_SndStop(int x)
{
    return Snd_Stop(x, 0);
}

int YgSys_SndStop_FadeOut(int x, int ms)
{
    return Snd_Stop(x, ms);
}

void YgSys_SndStopAll(void)        { Snd_StopAll(-0x105, 0); }
void YgSys_SndStopAll_FadeOut(int arg)   { Snd_StopAll(-0x105, arg); }
void YgSys_SndStopBGMAll(void)        { Snd_StopAll(-0x106, 0); }
void YgSys_SndStopBGMAll_FadeOut(int arg)            { Snd_StopAll(-0x106, arg); }
void YgSys_SndStopSEAll(void)        { Snd_StopAll(-0x109, 0); }
void YgSys_SndStopSEAll_FadeOut(int arg)   { Snd_StopAll(-0x109, arg); }
void YgSys_SndStopSEOnly(void)          { Snd_StopAll(-0x107, 0); }
void YgSys_SndStopSEOnly_FadeOut(int arg)   { Snd_StopAll(-0x107, arg); }
void YgSys_SndStopVOICEOnly(void)          { Snd_StopAll(-0x108, 0); }
void YgSys_SndStopVOICEOnly_FadeOut(int arg)   { Snd_StopAll(-0x108, arg); }
int YgSys_SndGetPlayingNumBGM()              { return Snd_GetPlayingNumBGM(); }
int YgSys_SndGetPlayingNumSE()               { return Snd_GetPlayingNumSE(); }
int YgSys_SndSetMuteBGM(int vol, int time)                 { return Snd_SetMuteBGM(vol, time); }
int YgSys_SndSetMute(unsigned int h, int vol, int time) { return Snd_SetMute(h, vol, time); }
int YgSys_SndGetWaveVolumeVoice(int handle, signed char dt)           { return Snd_GetAtracWaveVolumeVoice(handle, dt); }
int YgSys_SndGetPlayingInfo(int handle)                      { return Snd_GetPlayingInfo(handle); }
int YgSys_SndGetAssignData(unsigned int g)                 { return Snd_GetAssignData(g); }
int YgSys_SndGetTopID(int obj)     { return Snd_GetTopSndIDInsidePacFromPacID(obj); }

/* Voice base id for a character: 0..0x28 use the pair list, 0x29.. derive from the charmap group. */
int YgSys_SndGetCvPack_BasicID(unsigned int chr, unsigned int variant)
{
    unsigned short *p;
    unsigned int c;
    int group, sub;

    if ((int)chr < 0x29) {
        for (p = voice_pairs; *p != 0x98; p += 4) {
            if (*p == (int)chr && p[1] == variant)
                return p[2];
        }
    } else {
        group = YgSys_GetChrPatternID(chr, 0);
        sub = YgSys_GetChrVoiceKind(chr);
        if (group == 1000 && sub < 3)
            return voice_tbl_c[sub * 4];
        if (group >= 100 && sub < 15) {
            if (group < 400)
                return voice_tbl_a[sub][0];
            if (group < 500)
                return voice_tbl_b[sub][0];
        }
    }
    return 0;
}

/* 0 single, 1 both partners set, 2 tag mode flag. */
int YgSys_SndGetCvPack_Kind(void)
{
    GameState *gs = YgSys_GetDuelSettingPtr();
    int r;

    if (gs->partner_mode == 2)
        r = 2;
    else if (gs->slot[0].type > 1) {
        if (gs->slot[1].type < 2)
            r = 0;
        else
            r = 1;
    } else
        r = 0;
    return r;
}

int YgSys_SndGetCvPack_UseID(unsigned int chr, unsigned int variant)
{
    int id = YgSys_SndGetCvPack_BasicID(chr, variant);
    if (id == 0)
        return 0;
    return id + YgSys_SndGetCvPack_Kind();
}

/* Sound id for voice `arg` of the character in player slot `slot`, 0 when none. */
int YgSys_SndGetDuelVoiceID(int slot, int arg)
{
    PlayerSlot *p = &YgSys_GetDuelSettingPtr()->slot[slot];
    int id = YgSys_SndGetCvPack_UseID(p->type, p->type2);
    if (id == 0)
        return 0;
    id = Snd_GetTopSndIDInsidePacFromPacID(id);
    if (id != 0)
        return id + arg;
    return 0;
}

int YgSys_SndPlayDuelVoice(int slot, int arg)
{
    int obj = YgSys_GetDuelSettingPtr()->slot[slot].voice_obj;
    if (obj == 0)
        return 0;
    return YgSys_SndPlaySE2(obj, arg);
}

void YgSys_SndCvCue_Reset(void)
{
    memset(&s_CvCue, 0, sizeof(SndChannelTab));
}

/* Queues voice `se` of the slot's character with a delay (frames) after the previous one. */
int YgSys_SndEntryDuelVoice(int slot, int se, int delay)
{
    PlayerSlot *p = &YgSys_GetDuelSettingPtr()->slot[slot];
    int *n;
    SndChannelSlot *q;

    if (p->voice_obj == 0)
        return 0;
    n = &s_CvCue.active[slot];
    if (*n >= 8)
        return 0;
    q = &s_CvCue.ch[slot].q[*n];
    q->state = 0;
    q->delay = delay;
    q->se_id = se + Snd_GetTopSndIDInsidePacFromPacID(p->voice_obj);
    (*n)++;
    return 1;
}

/* Sound id at the head of the slot's queue, 0 when empty. */
int YgSys_SndGetDuelVoice_PlayingID(int slot)
{
    int *act = &s_CvCue.active[slot];

    if (*act != 0)
        return *(int *)((char *)&s_CvCue + (slot << 7) + 20);  /* ch[slot].q[0].se_id */
    return 0;
}

/* Stops the slot's current voice. */
void YgSys_SndCancelDuelVoice(int slot)
{
    int *act = &s_CvCue.active[slot];
    SndChannel *c;

    if (*act == 0)
        return;
    c = &s_CvCue.ch[slot];
    if (c->q[0].state != 0 && YgSys_SndGetPlayingInfo(c->q[0].se_id) != 0)
        YgSys_SndStop(c->q[0].se_id);
    *act = 0;
}

/* Per frame: starts the queued voice of each slot, advances the queue when it ends. */
void YgSys_SndCvCue_Act(void)
{
    int i;
    int slot;
    SndChannelSlot *q;

    for (slot = 0; slot < 4; slot++) {
        if (s_CvCue.active[slot] == 0)
            continue;
        q = s_CvCue.ch[slot].q;
        if (q->state == 0) {
            YgSys_SndPlaySE(q->se_id);
            q->state = 1;
        } else if (YgSys_SndGetPlayingInfo(q->se_id) == 0) {
            if (q->delay != 0) {
                q->delay--;
            } else {
                for (i = 1; i < 8; i++)
                    memcpy(&s_CvCue.ch[slot].q[i - 1], &s_CvCue.ch[slot].q[i], 0x10);
                s_CvCue.active[slot]--;
            }
        }
    }
}

/* Plays a PMF with the configured BGM volume (silent when muted). */
int YgSys_Movie_PlayFile(const char *path, unsigned int flags, int arg)
{
    int vol = YgSys_SndGetVolume(0) * 0x8000 / 15;
    if (YgSys_SndIsSilent())
        vol = 0;
    return movie_play_simple2(path, flags | 1, vol, arg);
}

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
        strcpy(out, "SLPS10000");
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
        strcat(p + 0x3C, "SLPS10000");
        break;
    default:
        strcat(p + 0x3C, "ULUS10136");
        break;
    }
    strcpy(p + 0x4C, "0001");
    *(int *)(p + 0x60) = 0;
    strcpy(p + 0x64, savedata_data0);
}
