// @range 0x0883D33C-0x0883D708
/* original file: common\ehsys\ehsys.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of sys.c
   Init order and the per-scene state stack. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"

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
