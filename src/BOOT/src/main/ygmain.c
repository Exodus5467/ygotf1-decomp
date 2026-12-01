// @range 0x0883DD58-0x0883DF04
// @data 0x088EE0D8-0x088EE2E8
/* original file: src\main\ygmain.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of main.c: main, exit, the init configuration */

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
