// @range 0x08829184-0x0882923C
/* original file: common\efscrsys\efs_tex.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of ptcl_draw.c */
#include "psp.h"
#include "libc.h"
#include "ehfcmd.h"

typedef struct EhfNodeCtx {
    int pad[2];
    void *ehp;                         /* +0x08 archive of the EHF file */
} EhfNodeCtx;

typedef struct EhfNodeX {              /* EhfNode with its owner */
    int frame;
    int unk4;
    float time;
    EhfNodeCtx *ctx;                   /* +0x0C */
} EhfNodeX;


extern void *_binary_dummy_gim_bin;          /* 0x088745B0: an embedded GIM file (default texture) */

unsigned int *EfsNode_GetPckt(void);
void EfsNode_SetPckt(unsigned int *list);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int rgba);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *EhGimPckt_SetTextureFrame(unsigned int *list, void *gim, int frame);
void *EhFolder_SearchFile(void *ehp, void *name, int flags);

/* 0x101: texture (name resolved to the GIM at load, none: the default), frame, function and wrap. */
int Efs_Tex_Setup(void *inst, EhfNodeX *node, EhfCmd *cmd, int phase)
{
    void **a = cmd->a.p;

    void *tex;
    unsigned int *list;

    switch (phase) {
    case 0:
        tex = a[0];
        a[0] = EhFolder_SearchFile(node->ctx->ehp, tex, 0);
        return 0;
    case 5: {
        tex = a[0];
        if (tex == 0) {
            tex = _binary_dummy_gim_bin;
        }
        list = EfsNode_GetPckt();
        list = EhGimPckt_SetTextureFrame(list, tex, (int)a[1]);
        list = EhPckt_GuTexFunc(list, (int)a[2], (int)a[3]);
        list = EhPckt_GuTexWrap(list, (int)a[4], (int)a[5]);
        EfsNode_SetPckt(list);
        return 0;
    }
    }
    return 0;
}
