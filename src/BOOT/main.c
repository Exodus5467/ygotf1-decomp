// @range 0x0883DD58-0x0883E670
// @data 0x088EE0D8-0x088EE2F4
/* BOOT entry after the C runtime: init order, the frame loop, soft reset, the loading overlay and
   small accessors of the game globals. YgSys_SetMovieFlag stays in asm (`@asm`). */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"
#include "game.h"
int YgSys_IsSoftResetDisable(void);
void EhFileUMD_CreatePathTable(int pool_size);

void movie_destroy_force(void);
void YgAdh_CreateFpl(void);
int EfScrSys_RegistToEhsys(void);
int YgFont_Init(int);
int YgFont_SetPckt(int);
void EhPad_SetPowerHold(int);
void EhGum_SetMatrixStack(void *, int, int, int, int);
int YgSys_SndInit(void);
void YgAdh_Update(void);
void YgSys_SndCvCue_Act(void);
void Snd_Main(void);
void YgSys_SndCvCue_Reset(void);
void YgSys_SetDefaultLang(void);
int YgSys_GetBoxStatus(int id);
void YgSys_SetBoxStatus(int id, int value);
void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_SetPtr(void *base);
void *EhPckt_GetPtr(void);
void EhPckt_Close(void *list);
void sceGuClearColor(int);
void sceGuClearDepth(int);
void sceGuClearStencil(int);
void sceGuClear(int);
void EhfDraw_SetCurrentFrame(void *ehf, int frame);
void EhfDraw_SetLoopRange(void *ehf, int a, int b);
unsigned int *EhGe_GetInfo(void);
void *EhfDraw_SetupViewPre(void *ctx);
void *EhfDraw_DrawParam(void *ctx, void *ehf, void *frame);
void *EhfDraw_SetupViewPost(void *ctx);
void YgSys_SetTutolial(int);
void YgSys_SetMessageSpeed(int);
void YgSys_SetDuelActionSpeed(int);
void YgSys_SetDuelOption(int which, int on);
void YgSys_SndSetVolume(int channel, int vol);
void EhFolder_CreateFromMemory(int slot, void *pack);
void *EhHeap_Create(void *mem, int size);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
extern unsigned char lView_MatrixStack[];   /* 0x08905780 */

static int exitFunction(int arg1, int arg2, void *common);
void lSoftReset(void);
void YgSys_InitApplication(void);
void YgSys_SetLoading(int on);
void YgSys_SubProc(void);
static void lYgSys_DrawLoading(void);
void lYgSys_InitGameSetting(void); /* also called from YgSys_InitPersonalInfo (asm) */
void YgSys_srandRTC(void);

const char *lEhMain_FileTypeList[] = {
    "disc0:/PSP_GAME/USRDIR/module/",
    "disc0:/PSP_GAME/USRDIR/kmodule/",
    "disc0:/PSP_GAME/USRDIR/gmodule/",
    "disc0:/PSP_GAME/USRDIR/",
    "disc0:/PSP_GAME/USRDIR/duel/",
    "disc0:/PSP_GAME/USRDIR/duelsys/",
    "disc0:/PSP_GAME/USRDIR/main/",
    "disc0:/PSP_GAME/USRDIR/snd/",
    0,
};

ModTableEntry USER_MODULES[] = {
    { 8, 2, "libduel_eng.prx", 0, 0 },
    { 9, 2, "libduel_draw.prx", 0, 0 },
    { 10, 2, "libdeck_swap.prx", 0, 0 },
    { 11, 2, "libtutorial.prx", 0, 0 },
    { 0, 0, 0, 0, 0 },
};

SysInitCfg lEhMain_esip = { lEhMain_FileTypeList, 1, 0, { lEhMain_PacketArea, 0x15C000 }, 0, 30 };

static int exitFunction(int arg1, int arg2, void *common)
{
    movie_destroy_force();
    sceKernelExitGame();
    return 0;
}

/* L+R+Start+Select with no I/O pending: relaunch the game */
void lSoftReset(void)
{
    PadState *pad = EhPad_Get();

    if (EhFile_IsNbReading())
        return;
    if ((pad->b.dir_rep & 0x309) != 0x309)
        return;
    if (YgSys_IsSoftResetDisable())
        return;
    sceKernelLoadExec("disc0:/PSP_GAME/SYSDIR/BOOT.BIN", 0);
}

void main(void)
{
    SceUID cb;

    free(malloc(0x10));
    YgAdh_CreateFpl();
    sceUmdActivate(1, "disc0:");
    sceUmdWaitDriveStat(0x20);
    EhFileUMD_CreatePathTable(0x10000);
    EhSys_Init(&lEhMain_esip);
    EfScrSys_RegistToEhsys();
    YgFont_Init(0);
    YgFont_SetPckt(4);
    EhPad_SetPowerHold(1);
    EhGum_SetMatrixStack(lView_MatrixStack, 4, 4, 0x40, 4);
    EhSys_VSync();
    EhModule_RegistUserPrx(USER_MODULES);
    YgSys_SndInit();
    YgSys_InitApplication();
    YgSys_SetLoading(1);
    EhScript_Init("libtitle", 2, 0);
    cb = sceKernelCreateCallback("EXIT_CALLBACK", exitFunction, 0);
    sceKernelRegisterExitCallback(cb);
    for (;;) {
        EhScript_Process(); /* run the scene for one frame */
        YgSys_SubProc();
        EhSys_MainProc();
        YgAdh_Update();
        EhSys_VSync();
        lSoftReset();
    }
}

unsigned char *lYgSys_GetModeShiftWorkPtr(void)
{
    return gYgSys.info;
}

unsigned int YgSys_IsDebugFlag(unsigned int mask)
{
    return gYgSys.sysflags & mask;
}

void YgSys_SetDebugFlag(int on, unsigned int mask)
{
    if (on)
        gYgSys.sysflags |= mask;
    else
        gYgSys.sysflags &= ~mask;
}

int YgSys_IsExtra(unsigned int bit)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    return (s->flags & (1 << bit)) != 0;
}

void YgSys_SetExtra(unsigned int bit)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    s->flags |= 1 << bit;
}

void YgSys_InitDuelFrame(void)
{
    gYgSys.frame_counter = 0;
}

unsigned int YgSys_GetDuelFrame(void)
{
    return gYgSys.frame_counter;
}

unsigned int YgSys_rand(void)
{
    return rand_next();
}

void YgSys_srandRTC(void)
{
    unsigned long long tick;

    sceRtcGetCurrentTick(&tick);
    srand((unsigned int)tick);
}

void YgSys_SubProc(void)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s->play_counter < 0xFFFFFFFFF) /* 9 F's in the original: promotes to 64-bit */
        s->play_counter++;
    if (!YgSys_GetBoxStatus(0x1B) && s->play_counter >= 0x20F580) /* 20 hours at 30 fps */
        YgSys_SetBoxStatus(0x1B, 2);
    gYgSys.frame_counter++;
    if (gYgSys.overlay_enabled)
        lYgSys_DrawLoading();
    YgSys_SndCvCue_Act();
    Snd_Main();
}

void YgSys_SetNetActiveState(int v) { gYgSys.var_a98 = v; }
int YgSys_IsNetActive(void) { return gYgSys.var_a98; }
void YgSys_SetGameData(int v) { gYgSys.var_a94 = v; }
int YgSys_IsGameData(void) { return gYgSys.var_a94; }
void YgSys_SoftResetDisable(int v) { gYgSys.var_a90 = v; }
int YgSys_IsSoftResetDisable(void) { return gYgSys.var_a90; }
void YgSys_SetAutoDuel(int v) { gYgSys.var_a8c = v; }
int YgSys_IsAutoDuel(void) { return gYgSys.var_a8c; }

/* Some cards map to fixed event slots, others to `kind`-relative ones. O original guarda os 22 blocos mortos dos
   case (modo sem limpeza): o gatilho sem código é a chamada, sem uso do resultado, de um static inline com
   `if (s == 0) return 0;` como único conteúdo do case 0x18c8 (rodada 35, ver docs/matching.md). */
static inline int stat_save_ok(SysSave *s)
{
    if (s == 0) {
        return 0;
    }
    return 1;
}

void YgSys_SetMovieFlag(int card_id, int kind)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    switch (card_id) {
    case 0x18c8: stat_save_ok(s); break;
    case 0x1956: kind += 2; break;
    case 0x1943: kind += 4; break;
    case 0x19ef: kind += 6; break;
    case 0x18fa: kind += 8; break;
    case 0x17ef: kind += 10; break;
    case 0x1955: kind += 12; break;
    case 0x17ee: kind += 14; break;
    case 0x198c: kind += 16; break;
    case 0x1951: kind += 18; break;
    case 0x18fc: kind += 20; break;
    case 0x18fd: kind += 22; break;
    case 0x18ab: kind += 24; break;
    case 0x1894: kind += 26; break;
    case 0x1895: kind += 28; break;
    case 0x1788: kind += 30; break;
    case 0x1441: kind += 32; break;
    case 0x19f8: kind += 34; break;
    case 0x19a5: kind += 36; break;
    case 0x19a4: kind += 38; break;
    case 0x19a3: kind += 40; break;
    case 0xFBB: kind = 42; break;
    case 0x1468: kind = 43; break;
    default: return;
    }
    s->event_seen[kind] = 1;
}

void YgSys_SetPackFlag(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    s->flag_3e38[i] = 1;
}

/* Static display list that draws the loading animation on layer 0 */
void YgSys_SetLoading(int on)
{
    void *base;
    unsigned int size;
    int n;

    if (on) {
        if (gYgSys.overlay_enabled)
            return;
        EhPckt_SetPtr(base = EhPckt_Open(0, &size)); /* written inside the call: matches */
        sceGuStart(2, base, size);
        sceGuClearColor(0);
        sceGuClearDepth(0);
        sceGuClearStencil(0);
        sceGuClear(0x17);
        base = EhPckt_GetPtr();
        n = sceGuFinish();
        EhPckt_Close((unsigned char *)base + n - 8);
        EhfDraw_SetCurrentFrame(gYgSys.loading_ehf, 0);
        EhfDraw_SetLoopRange(gYgSys.loading_ehf, 0, 0x35);
        gYgSys.overlay_enabled = 1;
    } else if (gYgSys.overlay_enabled) {
        gYgSys.overlay_enabled = 0;
    }
}

static void lYgSys_DrawLoading(void)
{
    unsigned int frame[24];
    void *ctx;

    memset(frame, 0, sizeof frame);
    frame[0] = *EhGe_GetInfo();
    ctx = EhPckt_Open(4, 0);
    ctx = EhfDraw_SetupViewPre(ctx);
    ctx = EhfDraw_DrawParam(ctx, gYgSys.loading_ehf, frame);
    ctx = EhfDraw_SetupViewPost(ctx);
    EhPckt_Close(ctx);
}

void lYgSys_InitGameSetting(void)
{
    YgSys_SetTutolial(1);
    YgSys_SetMessageSpeed(0);
    YgSys_SetDuelActionSpeed(1);
    YgSys_SetDuelOption(0, 1);
    YgSys_SetDuelOption(2, 1);
    YgSys_SetDuelOption(3, 0);
    YgSys_SndSetVolume(0, 12);
    YgSys_SndSetVolume(1, 12);
    YgSys_SndSetVolume(2, 12);
}

void YgSys_InitApplication(void)
{
    EhFolder_CreateFromMemory(0, _binary_cname_bin);
    EhFolder_CreateFromMemory(0, _binary_interface_bin);
    EhFolder_CreateFromMemory(0, _binary_interface_bin_end);
    EhFolder_CreateFromMemory(0, pack_loading);
    EhFolder_CreateFromMemory(0, _binary_sysmsg_bin);
    memset(&gYgSys, 0, sizeof gYgSys);
    YgSys_SndCvCue_Reset();
    gYgSys.heap = EhHeap_Create(gYgHeap, 0x4000);
    YgSys_srandRTC();
    gYgSys.rand_state = rand_next();
    gYgSys.loading_ehf = EhFolder_SearchFile(pack_loading, "loading.ehf", 0);
    YgSys_SetDefaultLang();
    lYgSys_InitGameSetting();
}
