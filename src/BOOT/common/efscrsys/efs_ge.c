// @range 0x0882315C-0x088231D0
/* original file: common\efscrsys\efs_ge.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of ehf_cmd.c: raw GE commands */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
extern unsigned int *gEfsEfscr_pvOpenedPacket;     /* 0x088FA000 list saved by command 0xA */

/* 0xC: copies the arguments (GE words) into the saved list. */
int Efs_GeSetCMDs(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    unsigned int *p;

    switch (phase) {
    case 5:
        p = EfsNode_GetPckt();
        memcpy(p, cmd->a.i, cmd->argc << 2);
        EfsNode_SetPckt(p + cmd->argc);
        return 0;
    }
    return 0;
}

int Efs_GeRecover(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    return 0;
}
