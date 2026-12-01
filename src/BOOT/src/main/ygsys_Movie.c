// @range 0x08865CB0-0x08865D40
/* original file: src\main\ygsys_Movie.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of sndapi.c: movie playback */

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

/* Plays a PMF with the configured BGM volume (silent when muted). */
int YgSys_Movie_PlayFile(const char *path, unsigned int flags, int arg)
{
    int vol = YgSys_SndGetVolume(0) * 0x8000 / 15;
    if (YgSys_SndIsSilent())
        vol = 0;
    return movie_play_simple2(path, flags | 1, vol, arg);
}
