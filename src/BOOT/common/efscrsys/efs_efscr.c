// @range 0x08822F84-0x08822FE4
/* original file: common\efscrsys\efs_efscr.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of ehf_cmd.c */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
extern unsigned int *gEfsEfscr_pvOpenedPacket;     /* 0x088FA000 list saved by command 0xA */

/* 0xA: draws the children into layer arg0, then returns to the previous list. */
int Efs_EfScrSetVif(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    switch (phase) {
    case 5:
        gEfsEfscr_pvOpenedPacket = EhPckt_Open(cmd->a.i[0], 0);
        return 0x80000000;
    case 6:
        EhPckt_Close(gEfsEfscr_pvOpenedPacket);
        gEfsEfscr_pvOpenedPacket = 0;
        return 0;
    }
    return 0;
}
