// @range 0x0883CEB0-0x0883D708
// @data 0x088EE0A4-0x088EE0C8
/* System glue: display defaults, the "ehscript" scene thread (one gmodule at a time, cooperative
   with BOOT's main loop), init order and the per-scene state stack. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"

int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg);
int lEhScript_ThreadMain(SceSize args, void *argp);
static int lEhScript_ModuleRead_FinishCB(void *arg, int module_id);

void Eh_sceGuWorkInit(void)
{
    memset(&EhSceGuWork, 0, sizeof EhSceGuWork);
    EhSceGuWork.width = 480;
    EhSceGuWork.height = 272;
    EhSceGuWork.scissor_x = 0;
    EhSceGuWork.scissor_y = 0;
    EhSceGuWork.scissor_w = 480;
    EhSceGuWork.scissor_h = 272;
    EhSceGuWork.scissor_on = 0;
    EhSceGuWork.tfunc = 0;
    EhSceGuWork.tfunc_comp = 1;
    EhSceGuWork.tfunc_double = 0;
    EhSceGuWork.tex_map = 0;
    EhSceGuWork.tex_proj = 0;
    EhSceGuWork.clear_depth = 0;
    EhSceGuWork.clear_color = 0;
    EhSceGuWork.clear_stencil = 0;
    EhSceGuWork.tex_psm = 0;
    EhSceGuWork.near_z = 50000;
    EhSceGuWork.far_z = 10000;
    EhSceGuWork.prim = 0;
    EhSceGuWork.sprite_size[0] = 16;
    EhSceGuWork.sprite_size[1] = 16;
    EhSceGuWork.sprite_size[2] = 16;
    EhSceGuWork.sprite_size[3] = 16;
}

int EhScript_Init(const char *name, int dir, void (*static_fn)(void))
{
    EhscriptCtx *c = &lEhScript_esl;
    int prio;

    memset(c, 0, sizeof *c);
    c->dir = dir;
    c->prev_name[0] = 0;
    c->state = 1;
    if (name)
        EhScript_SetNextScript(name);
    else
        EhScript_SetNextScriptStatic(static_fn);
    prio = sceKernelGetThreadCurrentPriority();
    c->thread = sceKernelCreateThread("ehscript", lEhScript_ThreadMain, prio + 1, 0x4000, 0, 0);
    c->main_thread = -1;
    sceKernelStartThread(c->thread, 100, c);
    c->main_thread = sceKernelGetThreadId();
    sceKernelSleepThread();
    sceKernelSuspendThread(c->thread);
    c->main_thread = -1;
    return 1;
}

/* main loop: run the scene thread for one frame */
int EhScript_Process(void)
{
    lEhScript_esl.main_thread = sceKernelGetThreadId();
    sceKernelResumeThread(lEhScript_esl.thread);
    sceKernelSleepThread();
    sceKernelSuspendThread(lEhScript_esl.thread);
    lEhScript_esl.main_thread = -1;
    return 1;
}

int EhScript_RegisterScript(int (*main_fn)(void), int (*exit_fn)(void), void *data)
{
    lEhScript_esl.main_fn = main_fn;
    lEhScript_esl.exit_fn = exit_fn;
    lEhScript_esl.data = data;
    return 1;
}

int EhScript_SetNextScript(const char *name)
{
    strcpy(lEhScript_esl.name, name);
    strcat(lEhScript_esl.name, ".prx");
    return 1;
}

int EhScript_SetNextScriptStatic(void (*fn)(void))
{
    EhscriptCtx *c = &lEhScript_esl;

    strcpy(lEhScript_esl.name, "staticmodule");
#ifdef __MWERKS__ /* lê o código MIPS de fn: só faz sentido na PSP */
    if ((*(unsigned int *)fn & 0xFC000000) == 0x08000000) { /* function starting with a `j`: thunk, refuse */
        asm { addi $v0, $ra, 0 } /* stray instruction in the original */
        fn = 0;
    }
#endif
    c->static_fn = fn;
    return 1;
}

void EhScript_BlockScript(void)
{
    sceKernelWakeupThread(lEhScript_esl.main_thread);
}

int lEhScript_ThreadMain(SceSize args, void *argp)
{
    EhscriptCtx *c;
    int start_status;
    int stop_status;

    for (;;) {
        c = &lEhScript_esl;
        switch (c->state) {
        case 1:
            c->state = 2;
            if (strcmp(c->name, "staticmodule") == 0) {
                c->static_fn();
            } else {
                c->module_id = 0;
                EhFile_NbReadModule(c->dir, c->name, lEhScript_ModuleRead_FinishCB, c);
            }
            break;
        case 2:
            if (c->module_id == 0)
                break;
            sceKernelStartModule(c->module_id, 0, 0, &start_status, 0);
            /* fallthrough */
        case 3:
            strcpy(c->prev_name, c->name);
            c->state = 5;
            c->name[0] = 0;
            c->static_fn = 0;
            c->main_fn(); /* the whole scene runs inside this call */
            goto running;  /* falls into case 5; written this way so case 4 keeps its place (matches) */
        case 4:
            break;
        case 5:
        running:
            if (c->name[0] != 0) { /* a next scene was requested */
                c->exit_fn();
                c->prev_name[0] = 0;
                c->main_fn = 0;
                c->exit_fn = 0;
                c->data = 0;
                if (c->module_id > 0) {
                    sceKernelStopModule(c->module_id, 0, 0, &stop_status, 0);
                    sceKernelUnloadModule(c->module_id);
                    c->module_id = 0;
                }
                c->state = 1;
            }
            break;
        }
        sceKernelWakeupThread(c->main_thread);
    }
}

static int lEhScript_ModuleRead_FinishCB(void *arg, int module_id)
{
    if (module_id <= 0)
        return 0;
    ((EhscriptCtx *)arg)->module_id = module_id;
    return 1;
}

int EhSys_Init(SysInitCfg *cfg)
{
    EhGe_Init(cfg->gfx_mode, cfg->fps == 30 ? 30 : 60);
    EhFile_Init(&cfg->dirs);
    EhModule_Init(cfg->modmgr_arg1, cfg->modmgr_arg2);
    EhPckt_Init(&cfg->lEhMain_PacketArea);
    EhPad_Init();
    EhGimMng_Init();
    return 1;
}

int EhSys_VSync(void)
{
    EhGe_Flip();
    EhPckt_Exec();
    EhPad_VSync();
    return 1;
}

int EhSys_MainProc(void)
{
    SysStateStack *ss = &lEhSys_esl;

    if (ss->st[ss->index].update)
        ss->st[ss->index].update();
    return ss->st[ss->index].id;
}

int EhSys_ChangeMode(int id, int (*update)(void), int (*exit)(void))
{
    SysStateStack *ss = &lEhSys_esl;
    int prev = ss->st[ss->index].id;

    if (ss->st[ss->index].exit)
        ss->st[ss->index].exit();
    ss->st[ss->index].id = id;
    ss->st[ss->index].update = update;
    ss->st[ss->index].exit = exit;
    return prev;
}

int EhSys_PushMode(int id, int (*update)(void), int (*exit)(void))
{
    int prev = lEhSys_esl.st[lEhSys_esl.index].id;

    lEhSys_esl.index++;
    lEhSys_esl.st[lEhSys_esl.index].id = id;
    lEhSys_esl.st[lEhSys_esl.index].update = update;
    lEhSys_esl.st[lEhSys_esl.index].exit = exit;
    return prev;
}

int EhSys_PopMode(void)
{
    SysStateStack *ss = &lEhSys_esl;
    int prev = ss->st[ss->index].id;

    if (ss->st[ss->index].exit)
        ss->st[ss->index].exit();
    ss->st[ss->index].id = -1;
    ss->st[ss->index].update = 0;
    ss->st[ss->index].exit = 0;
    ss->index--;
    return prev;
}

int EhSys_GetMode(void)
{
    return lEhSys_esl.st[lEhSys_esl.index].id;
}

int (*EhSys_GetProc(void))(void)
{
    return lEhSys_esl.st[lEhSys_esl.index].update;
}
