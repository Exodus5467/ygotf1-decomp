// @range 0x08839F5C-0x0883A43C
/* original file: common\ehsys\ehpckt.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of dl.c
   Display-list packets: init, exec, open/close of the layered sub-lists. */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "allegrex.h"
typedef struct DlState {               /* 0x089055F4 */
    unsigned int heap;                 /* uncached */
    int size;                          /* +0x04 both halves */
    unsigned int *sent;                /* +0x08 list handed to the GE */
    int used;                          /* +0x0C bytes of the last frame */
    int half;                          /* +0x10 */
    unsigned int *buf;                 /* +0x14 current half */
    unsigned int *jumps;               /* +0x18 16 BASE/JUMP pairs + FINISH/END */
    int cur;                           /* +0x1C */
    unsigned int *lists[16];           /* +0x20 write position of each layer */
    void *cur_list_base;               /* +0x60 */
    int flag;                          /* +0x64 */
} DlState;
extern int dl_mode;                    /* 0x08905570 */
extern char dl_send_arg[];             /* 0x08905574 */
extern DlState dl;                     /* 0x089055F4 */
#define BASE(p) (((unsigned int)(p) >> 24 & 0xF) << 16 | 0x10000000)
#define ADDR(op, p) (((unsigned int)(p) & 0xFFFFFF) | (op))
#define FBITS(f) (*(unsigned int *)&(f) >> 8)
unsigned int *EhGe_SetRegs(unsigned int *list, unsigned int *words, int n);
unsigned int *EhGe_SetReg1(unsigned int *list, unsigned int cmd);
int sceGuSendList(int mode, void *list, int a2, int a3, void *arg);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
void Efs_Prim_LocalInit(void);
void sceKernelDcacheWritebackInvalidateAll(void);
int lEhPckt_InitPacket(int half);
int lEhPckt_FinishPacket(void);

int EhPckt_Init(HeapSpec *h)
{
    dl.heap = ALLEGREX_UNCACHED((unsigned int)h->addr);
    dl.size = h->size;
    lEhPckt_InitPacket(0);
    dl.sent = 0;
    Eh_sceGuWorkInit();
    return 1;
}

int EhPckt_Exec(void)
{
    lEhPckt_FinishPacket();
    dl.sent = dl.buf;
    sceGuSendList(0, dl.buf, 0, 4, dl_send_arg);
    lEhPckt_InitPacket(dl.half == 0);
    return 1;
}

/* Starts half `half` of the heap: empty layers, FINISH/END after the jump table, and the list of
   layer 0 opened right after it. */
int lEhPckt_InitPacket(int half)
{
    DlState *const d = &dl;
    unsigned int *j;
    unsigned int *p;
    int i;
    unsigned int *l;

    dl.jumps = dl.buf = (unsigned int *)(dl.heap + dl.size / 2 * half);
    j = dl.jumps;
    for (i = 0, l = (unsigned int *)d; i < 16; i++) {
        j[0] = 0;
        j[1] = 0;
        l[8] = 0;                      /* d->lists[i] */
        j += 2;
        l++;
    }
    j[0] = 0x0F000000;
    j[1] = 0x0C000000;
    j[2] = 0;
    j[3] = 0;
    p = (unsigned int *)((char *)d->buf + ((char *)(j + 4) - (char *)d->jumps));
    d->jumps[0] = BASE(p);
    d->jumps[1] = ADDR(0x08000000, p);
    sceGuStart(2, p, (char *)d->buf + d->size / 2 - (char *)p);
    d->lists[0] = p + (((unsigned int)sceGuFinish() >> 2) - 2);
    d->half = half;
    d->cur = 0;
    Efs_Prim_LocalInit();
    return 1;
}

/* Before sending: the END of the current layer becomes the frame size, and every jump-table
   entry jumps over the layers that were never opened. */
int lEhPckt_FinishPacket(void)
{
    DlState *const d = &dl;
    unsigned int *e;
    unsigned int *n;
    unsigned int *l;
    int i;

    dl.used = (char *)(dl.lists[dl.cur] + 2) - (char *)dl.buf;
    for (i = 15; i >= 0; i--) {
        e = d->jumps + i * 2;
        n = e + 2;
        l = d->lists[i];
        if (l == 0) {
            if (*n != 0) {
                e[0] = n[0];
                e[1] = n[1];
            } else {
                e[0] = 0;
                e[1] = 0;
            }
        } else if (*n != 0) {
            l[0] = n[0];
            d->lists[i][1] = n[1];
        } else {
            l[0] = BASE(n);
            d->lists[i][1] = ADDR(0x08000000, n);
        }
    }
    sceKernelDcacheWritebackInvalidateAll();
    return 1;
}

/* Switches to layer `layer`: the current one is closed with a JUMP back into the chain and the new
   one resumes where it stopped (or starts at the jump table). Returns where to write. */
unsigned int *EhPckt_Open(int layer, int *size)
{
    DlState *const d = &dl;
    unsigned int *p;
    unsigned int *e;

    dl.flag = 1;
    if (dl.cur == layer) {
        return d->lists[layer];
    }
    d->lists[d->cur][0] = 0;
    d->lists[d->cur][1] = 0;
    p = d->lists[d->cur] + 2;
    if (d->lists[layer] == 0) {
        e = d->jumps + layer * 2;
        e[0] = BASE(p);
        e[1] = ADDR(0x08000000, p);
    } else {
        d->lists[layer][0] = BASE(p);
        d->lists[layer][1] = ADDR(0x08000000, p);
    }
    d->cur = layer;
    if (size != 0) {
        *size = d->size / 2 - ((char *)p - (char *)d->buf);
    }
    return p;
}

int EhPckt_Close(unsigned int *list)
{
    dl.flag = 0;
    dl.lists[dl.cur] = list;
    return 1;
}

void EhPckt_SetPtr(void *p)
{
    dl.cur_list_base = p;
}

void *EhPckt_GetPtr(void)
{
    return dl.cur_list_base;
}

/* Pads with zeros to a 64-byte boundary. */
unsigned int *EhPckt_Align64(unsigned int *list)
{
    while ((unsigned int)list & 0x3F) {
        *list++ = 0;
    }
    return list;
}

int EhPckt_GetCurType(void)
{
    return dl.cur;
}

int EhPckt_Dbg_GetIsOpened(void)
{
    return dl.flag;
}
