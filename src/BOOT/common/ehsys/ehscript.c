// @range 0x0883CFA8-0x0883D33C
// @data 0x088EE0A4-0x088EE0C8
/* original file: common\ehsys\ehscript.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the middle of sys.c
   The "ehscript" scene thread: one gmodule at a time, cooperative with BOOT's main loop. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"

int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg);
int lEhScript_ThreadMain(SceSize args, void *argp);
static int lEhScript_ModuleRead_FinishCB(void *arg, int module_id);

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
#ifdef __MWERKS__ /* reads the MIPS code of fn: only makes sense on the PSP */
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
