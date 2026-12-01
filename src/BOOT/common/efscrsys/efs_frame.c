// @range 0x08822FE4-0x0882315C
/* original file: common\efscrsys\efs_frame.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of ehf_cmd.c: frame control commands */

#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"
extern unsigned int *gEfsEfscr_pvOpenedPacket;     /* 0x088FA000 list saved by command 0xA */

/* 4: children only within frames [arg0, arg1), relative to arg0. */
int Efs_FrameControl(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int *a;

    if (phase != 5) {
        return 0;
    }
    a = cmd->a.i;
    if (node->frame < a[0] || node->frame >= a[1]) {
        return 1;
    }
    node->frame -= a[0];
    node->time = FRAME16(node);
    return 0;
}

/* 5: past arg1, loops back over [arg0, arg1). */
int Efs_FrameLoop(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int *a;
    int end;
    int f;

    if (phase != 5) {
        return 0;
    }
    a = cmd->a.i;
    end = a[1];
    f = node->frame;
    if (f >= end) {
        node->frame = a[0] + (f - end) % (end - a[0]);
        node->time = FRAME16(node);
    }
    return 0;
}

/* 6: holds at frame arg0. */
int Efs_FrameStop(void *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    int v;

    if (phase != 5) {
        return 0;
    }
    v = cmd->a.i[0];
    if (node->frame >= v) {
        node->frame = v;
        node->unk4 = 0;
        node->time = FRAME16(node);
    }
    return 0;
}

/* 7: frames counted from the first frame the command was reached. */
int Efs_FrameReminder(int *ctx, EhfNode *node, EhfCmd *cmd, int phase)
{
    switch (phase) {
    case 1:
        return 4;
    case 2:
        *ctx = -1;
        return 4;
    case 5:
        if (*ctx < 0) {
            *ctx = node->frame;
        }
        node->frame -= *ctx;
        node->time = FRAME16(node);
        return 0;
    }
    return 0;
}
