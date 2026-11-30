// @range 0x08839F50-0x0883CEB0
// @data 0x088EE050-0x088EE0A4
// @rodata 0x0887539C-0x0887544C
/* GE display lists: a double-buffered heap with a jump table of 16 layers at the start of each
   half (a layer's list is spliced in by a JUMP from the previous one), and one function per GE
   state or primitive that builds the command words on the stack and appends them with EhGe_SetRegs
   (which records the default of each opcode for EhGe_Recover). */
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

void EhPad_SetPowerHold(int mode)
{
    dl_mode = mode;
}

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

/* Reserves `bytes` inside the list (jumped over) and moves *list past them. */
#ifdef __MWERKS__
void EhPckt_GuGetMemory(unsigned int **list, int bytes)
#else /* port: the callers use the reserved bytes, the result of EhGe_SetRegs that mwcc leaves in $v0 */
unsigned int *EhPckt_GuGetMemory(unsigned int **list, int bytes)
#endif
{
    unsigned int *l = *list;
    unsigned int *end = l + (bytes + 3) / 4 + 8;
    unsigned int cmd[2] = { 0 };

    cmd[0] = (((unsigned int)end & 0xFF000000) >> 24 & 0xF) << 16 | 0x10000000;
    cmd[1] = ADDR(0x08000000, end);
#ifdef __MWERKS__
    EhGe_SetRegs(l, cmd, 2);
    *list = end;
#else
    l = EhGe_SetRegs(l, cmd, 2);
    *list = end;
    return l;
#endif
}

/* Forma que bate (rodada 33, busca conjunta de forma x ordem das instruções): sx antes de sy, a borda direita
   num temporário próprio (`right`) e o -1 de x numa instrução separada, y numa expressão só. */
unsigned int *EhPckt_GuEnable(unsigned int *list, int state)
{
    SysConf *c = &EhSceGuWork;
    unsigned int cmd[4] = { 0 };
    int op = 0;
    unsigned int y;
    unsigned int x;

    switch (state) {
    case 0:
        op = 0x22;
        break;
    case 1:
        op = 0x23;
        break;
    case 2:
        {
            int sy;
            int sx;
            int right;

            sx = c->scissor_x;
            sy = c->scissor_y;
            cmd[3] = sy << 10;
            right = sx + c->scissor_w;
            x = right - 1;
            y = (sy + c->scissor_h - 1) << 10;
            cmd[0] = cmd[3] | 0xD4000000 | sx;
        }
        cmd[1] = y | 0xD5000000 | x;
        cmd[2] = 0x15000000;
        cmd[3] = y | 0x16000000 | x;
        list = EhGe_SetRegs(list, cmd, 4);
        c->scissor_on = 1;
        break;
    case 3:
        op = 0x24;
        break;
    case 4:
        op = 0x21;
        break;
    case 5:
        op = 0x1D;
        break;
    case 6:
        op = 0x20;
        break;
    case 7:
        op = 0x1F;
        break;
    case 8:
        op = 0x1C;
        break;
    case 9:
        op = 0x1E;
        break;
    case 10:
        op = 0x17;
        break;
    case 11:
        op = 0x18;
        break;
    case 12:
        op = 0x19;
        break;
    case 13:
        op = 0x1A;
        break;
    case 14:
        op = 0x1B;
        break;
    case 15:
        op = 0x25;
        break;
    case 16:
        op = 0x26;
        break;
    case 17:
        op = 0x27;
        break;
    case 18:
        op = 0x28;
        break;
    case 19:
        op = 0x51;
        break;
    case 20:
        op = 0x38;
        break;
    case 21:
        cmd[0] = c->tfunc_comp << 8 | 0xC9010000 | c->tfunc;
        list = EhGe_SetRegs(list, cmd, 1);
        c->tfunc_double = 1;
        break;
    }
    if (op != 0) {
        cmd[0] = op << 24 | 1;
        list = EhGe_SetRegs(list, cmd, 1);
    }
    return list;
}

unsigned int *EhPckt_GuDisable(unsigned int *list, int state)
{
    SysConf *c = &EhSceGuWork;
    unsigned int cmd[4] = { 0 };
    unsigned int x;
    int op = 0;
    unsigned int y;

    switch (state) {
    case 0:
        op = 0x22;
        break;
    case 1:
        op = 0x23;
        break;
    case 2:
        x = c->width - 1;
        y = (c->height - 1) << 10;
        cmd[0] = 0xD4000000;
        cmd[1] = y | 0xD5000000 | x;
        cmd[2] = 0x15000000;
        cmd[3] = y | 0x16000000 | x;
        list = EhGe_SetRegs(list, cmd, 4);
        c->scissor_on = 0;
        break;
    case 3:
        op = 0x24;
        break;
    case 4:
        op = 0x21;
        break;
    case 5:
        op = 0x1D;
        break;
    case 6:
        op = 0x20;
        break;
    case 7:
        op = 0x1F;
        break;
    case 8:
        op = 0x1C;
        break;
    case 9:
        op = 0x1E;
        break;
    case 10:
        op = 0x17;
        break;
    case 11:
        op = 0x18;
        break;
    case 12:
        op = 0x19;
        break;
    case 13:
        op = 0x1A;
        break;
    case 14:
        op = 0x1B;
        break;
    case 15:
        op = 0x25;
        break;
    case 16:
        op = 0x26;
        break;
    case 17:
        op = 0x27;
        break;
    case 18:
        op = 0x28;
        break;
    case 19:
        op = 0x51;
        break;
    case 20:
        op = 0x38;
        break;
    case 21:
        cmd[0] = c->tfunc_comp << 8 | 0xC9000000 | c->tfunc;
        list = EhGe_SetRegs(list, cmd, 1);
        c->tfunc_double = 0;
        break;
    }
    if (op != 0) {
        cmd[0] = op << 24;
        list = EhGe_SetRegs(list, cmd, 1);
    }
    return list;
}

/* VTYPE, the index buffer when the vertex type has one, the vertex buffer and PRIM. */
unsigned int *EhPckt_GuDrawArray(unsigned int *list, int prim, unsigned int vtype, int count, void *indices, void *vertices)
{
    unsigned int cmd[6] = { 0 };
    int n;

    n = 0;
    cmd[n++] = ADDR(0x12000000, vtype);
    if (vtype & 0x1800) {
        cmd[n++] = BASE(indices);
        cmd[n++] = ADDR(0x02000000, indices);
    }
    cmd[n++] = BASE(vertices);
    cmd[n++] = ADDR(0x01000000, vertices);
    cmd[n++] = prim << 16 | 0x04000000 | count;
    return EhGe_SetRegs(list, cmd, n);
}

/* Same with `times` PRIM commands over consecutive vertices. */
unsigned int *EhPckt_GuDrawArrayN(unsigned int *list, int prim, unsigned int vtype, int count, int times, void *indices, void *vertices)
{
    unsigned int cmd[5] = { 0 };
    int n;
    int i;
    unsigned int *p;

    n = 0;
    cmd[n++] = ADDR(0x12000000, vtype);
    if (vtype & 0x1800) {
        cmd[n++] = BASE(indices);
        cmd[n++] = ADDR(0x02000000, indices);
    }
    cmd[n++] = BASE(vertices);
    cmd[n++] = ADDR(0x01000000, vertices);
    p = EhGe_SetRegs(list, cmd, n);
    for (i = 0; i < times; i++) {
        p = EhGe_SetReg1(p, prim << 16 | 0x04000000 | count);
    }
    return p;
}

/* Bezier patch (BEZIER). */
unsigned int *EhPckt_GuDrawBezier(unsigned int *list, unsigned int vtype, int ucount, int vcount, void *indices, void *vertices)
{
    unsigned int cmd[6] = { 0 };
    int n;

    n = 0;
    cmd[n++] = ADDR(0x12000000, vtype);
    if (vtype & 0x1800) {
        cmd[n++] = BASE(indices);
        cmd[n++] = ADDR(0x02000000, indices);
    }
    cmd[n++] = BASE(vertices);
    cmd[n++] = ADDR(0x01000000, vertices);
    cmd[n++] = vcount << 8 | 0x05000000 | ucount;
    return EhGe_SetRegs(list, cmd, n);
}

/* Spline surface (SPLINE). */
unsigned int *EhPckt_GuDrawSpline(unsigned int *list, unsigned int vtype, int ucount, int vcount, int uedge, int vedge, void *indices, void *vertices)
{
    unsigned int cmd[6] = { 0 };
    int n;

    n = 0;
    cmd[n++] = ADDR(0x12000000, vtype);
    if (vtype & 0x1800) {
        cmd[n++] = BASE(indices);
        cmd[n++] = ADDR(0x02000000, indices);
    }
    cmd[n++] = BASE(vertices);
    cmd[n++] = ADDR(0x01000000, vertices);
    cmd[n++] = ucount | (vcount << 8 | (vedge << 18 | 0x06000000 | uedge << 16));
    return EhGe_SetRegs(list, cmd, n);
}

unsigned int *EhPckt_GuPatchDivide(unsigned int *list, int u, int v)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = v << 8 | 0x36000000 | u;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuPatchPrim(unsigned int *list, int prim)
{
    unsigned int cmd[1] = { 0 };

    if (prim == 0) {
        cmd[0] = 0x37000002;
    } else if (prim == 2) {
        cmd[0] = 0x37000001;
    } else {
        cmd[0] = 0x37000000;
    }
    return EhGe_SetRegs(list, cmd, 1);
}

typedef struct SpriteVtx {
    unsigned short u, v;
    short x, y, z;
} SpriteVtx;

/* One sprite (two vertices inlined after a JUMP), the texture rectangle mirrored by flip_uv
   (1 u, 2 v, 3 both) and the screen rectangle by flip_xy (1 y, 2 both, 3 x); sizes come from
   EhPckt_GuSpriteMode. */
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy)
{
    SpriteVtx vt[2];
    unsigned int cmd[11] = { 0 };
    unsigned short t;
    short ts;

    vt[0].u = u;
    vt[0].v = v;
    vt[1].u = u + EhSceGuWork.sprite_size[0];
    vt[1].v = v + EhSceGuWork.sprite_size[1];
    vt[0].x = x;
    vt[0].y = y;
    vt[1].x = x + EhSceGuWork.sprite_size[2];
    vt[1].y = y + EhSceGuWork.sprite_size[3];
    vt[0].z = z;
    vt[1].z = z;
    if (flip_uv == 0) {
    } else if (flip_uv == 1) {
        t = vt[0].u;
        vt[0].u = vt[1].u;
        vt[1].u = t;
    } else if (flip_uv == 2) {
        t = vt[0].v;
        vt[0].v = vt[1].v;
        vt[1].v = t;
    } else if (flip_uv == 3) {
        t = vt[0].u;
        vt[0].u = vt[1].u;
        vt[1].u = t;
        t = vt[0].v;
        vt[0].v = vt[1].v;
        vt[1].v = t;
    }
    if (flip_xy == 0) {
    } else if (flip_xy == 1) {
        ts = vt[0].y;
        vt[0].y = vt[1].y;
        vt[1].y = ts;
    } else if (flip_xy == 2) {
        ts = vt[0].x;
        vt[0].x = vt[1].x;
        vt[1].x = ts;
        ts = vt[0].y;
        vt[0].y = vt[1].y;
        vt[1].y = ts;
    } else if (flip_xy == 3) {
        ts = vt[0].x;
        vt[0].x = vt[1].x;
        vt[1].x = ts;
    }
    cmd[0] = BASE((char *)list + 0x1C);
    cmd[1] = ADDR(0x08000000, (char *)list + 0x1C);
    memcpy(&cmd[2], vt, 0x14);
    cmd[7] = 0x12800102;
    cmd[8] = BASE((char *)list + 8);
    cmd[9] = ADDR(0x01000000, (char *)list + 8);
    cmd[10] = 0x04060002;
    return EhGe_SetRegs(list, cmd, 11);
}

unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h)
{
    EhSceGuWork.sprite_size[0] = tw;
    EhSceGuWork.sprite_size[1] = th;
    EhSceGuWork.sprite_size[2] = w;
    EhSceGuWork.sprite_size[3] = h;
    return list;
}

/* Opens a primitive whose vertex count is patched by EhPckt_GuEndObject. */
unsigned int *EhPckt_GuBeginObject(unsigned int *list, unsigned int vtype, int prim, void *indices, void *vertices)
{
    SysConf *c = &EhSceGuWork;
    unsigned int cmd[8] = { 0 };
    int n = 0;
    unsigned int ib = vtype >> 11 & 3;

    cmd[n++] = ib << 11 | 0x12000000 | (vtype >> 7 & 3) << 7;
    if (ib != 0) {
        cmd[n++] = BASE(indices);
        cmd[n++] = ADDR(0x02000000, indices);
    }
    cmd[n++] = BASE(vertices);
    cmd[n++] = ADDR(0x01000000, vertices);
    cmd[n++] = prim | 0x07000000;
    c->prim = &cmd[n++];
    *c->prim = 0x10000000;
    cmd[n++] = 0x09000000;
    return EhGe_SetRegs(list, cmd, n);
}

unsigned int *EhPckt_GuEndObject(unsigned int *list)
{
    unsigned int *p = EhSceGuWork.prim;

    p[0] = ((unsigned int)list >> 24 & 0xF) << 16 | 0x10000000;
    p[1] = ADDR(0x09000000, list);
    EhSceGuWork.prim = 0;
    return list;
}

/* Bone matrix `index` (BOFS + 12 BONE). */
unsigned int *EhPckt_GuBoneMatrix(unsigned int *list, int index, float *m)
{
    unsigned int cmd[14] = { 0xFF000000 };
    unsigned int *u = (unsigned int *)m;

    cmd[1] = index * 12 | 0x2A000000;
    cmd[2] = (u[0] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[3] = (u[1] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[4] = (u[2] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[5] = (u[4] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[6] = (u[5] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[7] = (u[6] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[8] = (u[8] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[9] = (u[9] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[10] = (u[10] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[11] = (u[12] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[12] = (u[13] >> 8 & 0xFFFFFF) | 0x2B000000;
    cmd[13] = (u[14] >> 8 & 0xFFFFFF) | 0x2B000000;
    return EhGe_SetRegs(list, cmd, 14);
}

unsigned int *EhPckt_GuMorphWeight(float w, unsigned int *list, int index)
{
    unsigned int cmd[2] = { 0xFF000000 };

    cmd[1] = (index + 0x2C) << 24 | (*(unsigned int *)&w >> 8 & 0xFFFFFF);
    return EhGe_SetRegs(list, cmd, 2);
}

/* Loads a matrix straight into the list: 0 projection (4x4), 1 world, 2 view, 3 texture (4x3). */
unsigned int *EhPckt_GuSetMatrix(unsigned int *list, int type, float *m)
{
    unsigned int *u = (unsigned int *)m;
    unsigned int *p;
    unsigned int op;
    int i;

    switch (type) {
    
    case 0:
        *list = 0x3E000000;
        p = list + 1;
        for (i = 0; i < 16; i++) {
            *p++ = *u++ >> 8 | 0x3F000000;
        }
        break;
    case 1:
        *list = 0x3C000000;
        p = list + 1;
        op = 0x3D;
        goto m43;
    case 2:
        *list = 0x3A000000;
        p = list + 1;
        op = 0x3B;
        goto m43;
    case 3:
        *list = 0x40000000;
        p = list + 1;
        op = 0x41;
    m43:
        op <<= 24;
        p[0] = op | u[0] >> 8;
        p[1] = op | u[1] >> 8;
        p[2] = op | u[2] >> 8;
        p[3] = op | u[4] >> 8;
        p[4] = op | u[5] >> 8;
        p[5] = op | u[6] >> 8;
        p[6] = op | u[8] >> 8;
        p[7] = op | u[9] >> 8;
        p[8] = op | u[10] >> 8;
        p[9] = op | u[12] >> 8;
        p[10] = op | u[13] >> 8;
        p[11] = op | u[14] >> 8;
        p += 12;
        break;
    default:
        return list;
    }
    return p;
}

/* Depth range (sceGuDepthRange): viewport Z scale/center and the min/max Z clamp. */
unsigned int *EhPckt_GuDepthRange(unsigned int *list, int near, int far)
{
    unsigned int cmd[4] = { 0 };
    float center;
    float scale;
    int sum;
    int half;

    sum = far + near;
    half = sum / 2;
    center = half;
    scale = far - (half + sum % 2);
    cmd[0] = (FBITS(scale) & 0xFFFFFF) | 0x44000000;
    cmd[1] = (FBITS(center) & 0xFFFFFF) | 0x47000000;
    cmd[2] = ADDR(0xD6000000, ALLEGREX_MIN(near, far));
    cmd[3] = ADDR(0xD7000000, ALLEGREX_MAX(near, far));
    list = EhGe_SetRegs(list, cmd, 4);
    EhSceGuWork.near_z = near;
    EhSceGuWork.far_z = far;
    return list;
}

/* Same range with the center moved by `bias`. */
unsigned int *EhPckt_GuDepthOffset(unsigned int *list, int bias)
{
    unsigned int cmd[4] = { 0 };
    float center;
    float scale;
    int near = EhSceGuWork.near_z;
    int far = EhSceGuWork.far_z;
    int sum;
    int half;

    sum = far + near;
    half = sum / 2;
    center = half;
    scale = far - (half + sum % 2);
    center += bias;
    cmd[0] = (FBITS(scale) & 0xFFFFFF) | 0x44000000;
    cmd[1] = (FBITS(center) & 0xFFFFFF) | 0x47000000;
    cmd[2] = ADDR(0xD6000000, ALLEGREX_MIN(near, far));
    cmd[3] = ADDR(0xD7000000, ALLEGREX_MAX(near, far));
    return EhGe_SetRegs(list, cmd, 4);
}

unsigned int *EhPckt_GuViewport(unsigned int *list, int cx, int cy, int w, int h)
{
    float x = cx;
    float y = cy;
    float sx = w / 2;
    float sy = -h / 2;
    unsigned int cmd[4] = { 0 };

    cmd[0] = FBITS(sx) | 0x42000000;
    cmd[1] = FBITS(sy) | 0x43000000;
    cmd[2] = FBITS(x) | 0x45000000;
    cmd[3] = FBITS(y) | 0x46000000;
    return EhGe_SetRegs(list, cmd, 4);
}

unsigned int *EhPckt_GuOffset(unsigned int *list, int x, int y)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = x << 4 | 0x4C000000;
    cmd[1] = y << 4 | 0x4D000000;
    return EhGe_SetRegs(list, cmd, 2);
}

/* Material ambient (with alpha), diffuse and specular from one color. */
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color)
{
    unsigned int cmd[4] = { 0 };
    unsigned int rgb = color & 0xFFFFFF;

    cmd[0] = rgb | 0x55000000;
    cmd[1] = color >> 24 | 0x58000000;
    cmd[2] = rgb | 0x56000000;
    cmd[3] = rgb | 0x57000000;
    return EhGe_SetRegs(list, cmd, 4);
}

/* Light `n`: position/direction and type (sceGuLight). */
unsigned int *EhPckt_GuLight(unsigned int *list, int n, int type, int comp, float *pos)
{
    unsigned int cmd[4] = { 0 };
    unsigned int *u = (unsigned int *)pos;
    int k = n * 3;
    unsigned int c;

    cmd[0] = u[0] >> 8 | (k + 0x63) << 24;
    cmd[1] = u[1] >> 8 | (k + 0x64) << 24;
    cmd[2] = u[2] >> 8 | (k + 0x65) << 24;
    cmd[3] = (n + 0x5F) << 24;
    switch (comp) {
    case 2:
        c = 0;
        break;
    case 6:
        c = 1;
        break;
    case 8:
        c = 2;
        break;
    }
    cmd[3] |= type << 8 | c;
    return EhGe_SetRegs(list, cmd, 4);
}

/* Light `n` ambient (1), diffuse (2) or specular (4) color (sceGuLightColor). */
unsigned int *EhPckt_GuLightColor(unsigned int *list, int n, int comp, unsigned int color)
{
    unsigned int cmd[1] = { 0 };
    int op;

    op = n * 3 + 0x8F;
    cmd[0] = color & 0xFFFFFF;
    switch (comp) {
    case 1:
        break;
    case 2:
        op += 1;
        break;
    case 4:
        op += 2;
        break;
    }
    cmd[0] |= op << 24;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Light `n` spot direction, exponent and cutoff (sceGuLightSpot). */
unsigned int *EhPckt_GuLightSpot(float exponent, float cutoff, unsigned int *list, int n, float *dir)
{
    unsigned int cmd[5] = { 0 };
    unsigned int *u = (unsigned int *)dir;

    cmd[0] = FBITS(exponent);
    cmd[1] = FBITS(cutoff);
    cmd[2] = u[0] >> 8;
    cmd[3] = u[1] >> 8;
    cmd[4] = u[2] >> 8;
    switch (n) {
    case 0:
        cmd[0] |= 0x87000000;
        cmd[1] |= 0x8B000000;
        cmd[2] |= 0x6F000000;
        cmd[3] |= 0x70000000;
        cmd[4] |= 0x71000000;
        break;
    case 1:
        cmd[0] |= 0x88000000;
        cmd[1] |= 0x8C000000;
        cmd[2] |= 0x72000000;
        cmd[3] |= 0x73000000;
        cmd[4] |= 0x74000000;
        break;
    case 2:
        cmd[0] |= 0x89000000;
        cmd[1] |= 0x8D000000;
        cmd[2] |= 0x75000000;
        cmd[3] |= 0x76000000;
        cmd[4] |= 0x77000000;
        break;
    case 3:
        cmd[0] |= 0x8A000000;
        cmd[1] |= 0x8E000000;
        cmd[2] |= 0x78000000;
        cmd[3] |= 0x79000000;
        cmd[4] |= 0x7A000000;
        break;
    }
    return EhGe_SetRegs(list, cmd, 5);
}

/* Light `n` attenuation (sceGuLightAtt). */
unsigned int *EhPckt_GuLightAtt(float a, float b, float c, unsigned int *list, int n)
{
    unsigned int cmd[3] = { 0 };

    n *= 3;
    cmd[0] = FBITS(a) | (n + 0x7B) << 24;
    cmd[1] = FBITS(b) | (n + 0x7C) << 24;
    cmd[2] = FBITS(c) | (n + 0x7D) << 24;
    return EhGe_SetRegs(list, cmd, 3);
}

unsigned int *EhPckt_GuLightMode(unsigned int *list, int mode)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = mode | 0x5E000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuAmbient(unsigned int *list, unsigned int color)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = color & 0xFFFFFF | 0x5C000000;
    cmd[1] = color >> 24 | 0x5D000000;
    return EhGe_SetRegs(list, cmd, 2);
}

unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = color & 0xFFFFFF | 0x55000000;
    cmd[1] = color >> 24 | 0x58000000;
    return EhGe_SetRegs(list, cmd, 2);
}

unsigned int *dl_specular_power(float p, unsigned int *list)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = FBITS(p) | 0x5B000000;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Material ambient (1, with alpha), diffuse (2) or specular (4) color (sceGuMaterial). */
unsigned int *EhPckt_GuMaterial(unsigned int *list, int comp, unsigned int color)
{
    unsigned int cmd[2] = { 0 };
    int n;
    unsigned int rgb;

    rgb = color & 0xFFFFFF;
    cmd[1] = color >> 24 | 0x58000000;
    cmd[0] = rgb;
    n = 1;
    switch (comp) {
    case 1:
        n = 2;
        cmd[0] = rgb | 0x55000000;
        break;
    case 2:
        cmd[0] = rgb | 0x56000000;
        break;
    case 4:
        cmd[0] = rgb | 0x57000000;
        break;
    }
    return EhGe_SetRegs(list, cmd, n);
}

unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular)
{
    unsigned int cmd[4] = { 0 };

    cmd[0] = emissive & 0xFFFFFF | 0x54000000;
    cmd[1] = diffuse & 0xFFFFFF | 0x56000000;
    cmd[2] = ambient & 0xFFFFFF | 0x55000000;
    cmd[3] = specular & 0xFFFFFF | 0x57000000;
    return EhGe_SetRegs(list, cmd, 4);
}

unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int comps)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = comps | 0x53000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuShadeModel(unsigned int *list, int mode)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = mode | 0x50000000;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Front face (sceGuFrontFace: 0x9B gets 1 for counter-clockwise). */
unsigned int *EhPckt_GuFrontFace(unsigned int *list, int cw)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = !cw | 0x9B000000;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Texture image of mip level `mip`: address, buffer width, log2 of the size, TFLUSH. */
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr)
{
    unsigned int cmd[4] = { 0 };
    int lw;
    int lh;

    for (lw = 0; lw < 10; lw++) {
        if (w == 1 << lw) {
            break;
        }
    }
    for (lh = 0; lh < 10; lh++) {
        if (h == 1 << lh) {
            break;
        }
    }
    cmd[0] = (unsigned int)addr & 0xFFFFFF | 0xA0000000;
    cmd[1] = ((unsigned int)addr >> 24 & 0xFF) << 16 | 0xA8000000 | tbw;
    cmd[2] = lh << 8 | 0xB8000000 | lw;
    cmd[3] = 0xCB000000;
    /* the level-0 words, then the opcode moved to level `mip` (&= and |= as two statements: it matches) */
    cmd[0] &= 0xFFFFFF;
    cmd[0] |= (mip + 0xA0) << 24;
    cmd[1] &= 0xFFFFFF;
    cmd[1] |= (mip + 0xA8) << 24;
    cmd[2] &= 0xFFFFFF;
    cmd[2] |= (mip + 0xB8) << 24;
    return EhGe_SetRegs(list, cmd, 4);
}

unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle)
{
    unsigned int cmd[3] = { 0, 0, 0xCB000000 };

    cmd[0] = swizzle | (maxmips << 16 | 0xC2000000 | a2 << 8);
    cmd[1] = psm | 0xC3000000;
    list = EhGe_SetRegs(list, cmd, 3);
    EhSceGuWork.tex_psm = psm;
    return list;
}

unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = mag << 8 | 0xC6000000 | min;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = func | (EhSceGuWork.tfunc_double << 16 | 0xC9000000 | comp << 8);
    list = EhGe_SetRegs(list, cmd, 1);
    EhSceGuWork.tfunc = func;
    EhSceGuWork.tfunc_comp = comp;
    return list;
}

unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = v << 8 | 0xC7000000 | u;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Mipmap level mode and bias (sceGuTexLevelMode). */
unsigned int *EhPckt_GuTexLevelMode(float bias, unsigned int *list, int mode)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = (int)(bias * 16.0f) << 16 | 0xC8000000 | mode;
    return EhGe_SetRegs(list, cmd, 1);
}

/* Texture LOD slope (sceGuTexSlope). */
unsigned int *EhPckt_GuTexSlope(float f, unsigned int *list)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = FBITS(f) | 0xD0000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuTexMapMode(unsigned int *list, int mode, int a, int b)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = EhSceGuWork.tex_proj << 8 | 0xC0000000 | mode;
    cmd[1] = b << 8 | 0xC1000000 | a;
    list = EhGe_SetRegs(list, cmd, 2);
    EhSceGuWork.tex_map = mode;
    return list;
}

unsigned int *EhPckt_GuTexProjMapMode(unsigned int *list, int mode)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = mode << 8 | 0xC0000000 | EhSceGuWork.tex_map;
    list = EhGe_SetRegs(list, cmd, 1);
    EhSceGuWork.tex_proj = mode;
    return list;
}

unsigned int *dl_tex_offset(float u, float v, unsigned int *list)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = FBITS(u) | 0x4A000000;
    cmd[1] = FBITS(v) | 0x4B000000;
    return EhGe_SetRegs(list, cmd, 2);
}

unsigned int *dl_tex_scale(float u, float v, unsigned int *list)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = FBITS(u) | 0x48000000;
    cmd[1] = FBITS(v) | 0x49000000;
    return EhGe_SetRegs(list, cmd, 2);
}

unsigned int *EhPckt_GuTexEnvColor(unsigned int *list, unsigned int slope)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = slope & 0xFFFFFF | 0xCA000000;
    return EhGe_SetRegs(list, cmd, 1);
}

/* TSYNC */
unsigned int *EhPckt_GuTexSync(unsigned int *list)
{
    unsigned int cmd[1] = { 0xCC000000 };

    return EhGe_SetRegs(list, cmd, 1);
}

/* TFLUSH */
unsigned int *EhPckt_GuTexFlush(unsigned int *list)
{
    unsigned int cmd[1] = { 0xCB000000 };

    return EhGe_SetRegs(list, cmd, 1);
}

/* CLUT address and load of `n` blocks of 8 entries (sceGuClutLoad). */
unsigned int *EhPckt_GuClutLoad(unsigned int *list, int n, void *clut)
{
    unsigned int cmd[3] = { 0 };

    cmd[0] = ADDR(0xB0000000, clut);
    cmd[1] = ((unsigned int)clut >> 24 & 0xFF) << 16 | 0xB1000000;
    cmd[2] = n | 0xC4000000;
    return EhGe_SetRegs(list, cmd, 3);
}

unsigned int *EhPckt_GuClutMode(unsigned int *list, int psm, int shift, int mask, int start)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = psm | (shift << 2 | (start << 16 | 0xC5000000 | mask << 8));
    return EhGe_SetRegs(list, cmd, 1);
}

/* Fog (sceGuFog): far, 1 / (far - near), color. */
unsigned int *EhPckt_GuFog(float near, float far, unsigned int *list, unsigned int color)
{
    unsigned int cmd[3] = { 0 };
    float d;

    d = 1.0f / (far - near);
    cmd[0] = color & 0xFFFFFF | 0xCF000000;
    cmd[1] = FBITS(far) | 0xCD000000;
    cmd[2] = FBITS(d) | 0xCE000000;
    return EhGe_SetRegs(list, cmd, 3);
}

/* Scissor and region; only emitted while the scissor test is on (EhPckt_GuEnable 2 applies it). */
unsigned int *EhPckt_GuScissor(unsigned int *list, int x, int y, int w, int h)
{
    unsigned int cmd[4] = { 0 };
    unsigned int y1;
    unsigned int x1;

    cmd[0] = y << 10 | 0xD4000000 | x;
    x1 = x + w - 1;
    y1 = (y + h - 1) << 10;
    cmd[1] = y1 | 0xD5000000 | x1;
    cmd[2] = y << 10 | 0x15000000 | x;
    cmd[3] = y1 | 0x16000000 | x1;
    EhSceGuWork.scissor_x = x;
    EhSceGuWork.scissor_y = y;
    EhSceGuWork.scissor_w = w;
    EhSceGuWork.scissor_h = h;
    if (EhSceGuWork.scissor_on != 0) {
        list = EhGe_SetRegs(list, cmd, 4);
    }
    return list;
}

/* Color test function, reference and mask (sceGuColorFunc). */
unsigned int *EhPckt_GuColorFunc(unsigned int *list, int func, unsigned int color, unsigned int mask)
{
    unsigned int cmd[3] = { 0 };

    cmd[0] = func | 0xD8000000;
    cmd[1] = color & 0xFFFFFF | 0xD9000000;
    cmd[2] = mask & 0xFFFFFF | 0xDA000000;
    return EhGe_SetRegs(list, cmd, 3);
}

unsigned int *EhPckt_GuAlphaFunc(unsigned int *list, int func, int ref, int mask)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = func | (mask << 16 | 0xDB000000 | ref << 8);
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuStencilFunc(unsigned int *list, int fail, int zfail, int zpass)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = fail | (zpass << 16 | 0xDC000000 | zfail << 8);
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuStencilOp(unsigned int *list, int func, int ref, int mask)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = func | (mask << 16 | 0xDD000000 | ref << 8);
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuDepthFunc(unsigned int *list, int func)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = func | 0xDE000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuDepthMask(unsigned int *list, int mask)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = mask | 0xE7000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix)
{
    unsigned int cmd[3] = { 0 };

    cmd[0] = src | (op << 8 | 0xDF000000 | dst << 4);
    cmd[1] = srcfix & 0xFFFFFF | 0xE0000000;
    cmd[2] = dstfix & 0xFFFFFF | 0xE1000000;
    return EhGe_SetRegs(list, cmd, 3);
}

/* 4x4 dither matrix (sceGuSetDither). */
unsigned int *EhPckt_GuSetDither(unsigned int *list, int *m)
{
    unsigned int cmd[4] = { 0 };

    cmd[0] = m[0] & 0xF | ((m[1] & 0xF) << 4 | ((m[3] & 0xF) << 12 | 0xE2000000 | (m[2] & 0xF) << 8));
    cmd[1] = m[4] & 0xF | ((m[5] & 0xF) << 4 | ((m[7] & 0xF) << 12 | 0xE3000000 | (m[6] & 0xF) << 8));
    cmd[2] = m[8] & 0xF | ((m[9] & 0xF) << 4 | ((m[11] & 0xF) << 12 | 0xE4000000 | (m[10] & 0xF) << 8));
    cmd[3] = m[12] & 0xF | ((m[13] & 0xF) << 4 | ((m[15] & 0xF) << 12 | 0xE5000000 | (m[14] & 0xF) << 8));
    return EhGe_SetRegs(list, cmd, 4);
}

unsigned int *EhPckt_GuLogicalOp(unsigned int *list, int op)
{
    unsigned int cmd[1] = { 0 };

    cmd[0] = op | 0xE6000000;
    return EhGe_SetRegs(list, cmd, 1);
}

unsigned int *EhPckt_GuPixelMask(unsigned int *list, unsigned int mask)
{
    unsigned int cmd[2] = { 0 };

    cmd[0] = mask & 0xFFFFFF | 0xE8000000;
    cmd[1] = mask >> 24 | 0xE9000000;
    return EhGe_SetRegs(list, cmd, 2);
}

unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color)
{
    EhSceGuWork.clear_color = color;
    return list;
}

unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s)
{
    EhSceGuWork.clear_stencil = s;
    return list;
}

unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z)
{
    EhSceGuWork.clear_depth = z;
    return list;
}

/* Clears with sprites in clear mode (sceGuClear): one full-screen sprite, or 8 strips of 64
   pixels with the fast flag (0x10). */
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags)
{
    SysConf *c = &EhSceGuWork;
    int nv = 2;
    unsigned int cmd[64];
    int j;
    unsigned int *v;
    int x;
    int i;
    unsigned int a;

    for (j = 0; j < 64; j++) {
        cmd[j] = 0;
    }
    if (flags & 0x10) {
        nv = 0x10;
    }
    a = (unsigned int)(list + nv * 3) + 8;
    cmd[0] = a >> 8 & 0xFF0000 | 0x10000000;
    cmd[1] = a & 0xFFFFFF | 0x08000000;
    if (flags & 0x10) {
        /* the invariant words written in full in the loop (with col/st locals the registers differ) */
        for (i = 0, v = cmd, x = 0; i < 8; ) {
            v[2] = c->clear_depth << 24 | c->clear_color & 0xFFFFFF;
            v[3] = x;
            v[4] = (unsigned short)c->clear_stencil;
            v[5] = c->clear_depth << 24 | c->clear_color & 0xFFFFFF;
            v[6] = ++i << 6 | 0x01100000;
            v[7] = (unsigned short)c->clear_stencil;
            v += 6;
            x += 0x40;
        }
    } else {
        cmd[2] = c->clear_depth << 24 | c->clear_color & 0xFFFFFF;
        cmd[4] = (unsigned short)c->clear_stencil;
        cmd[7] = cmd[4];
        cmd[3] = 0;
        cmd[5] = cmd[2];
        cmd[6] = 0x011001E0;
    }
    cmd[nv * 3 + 2] = (flags & 7) << 8 | 0xD3000001;
    cmd[nv * 3 + 3] = 0x1280011C;
    cmd[nv * 3 + 4] = (unsigned int)(list + 2) >> 8 & 0xFF0000 | 0x10000000;
    cmd[nv * 3 + 5] = (unsigned int)(list + 2) & 0xFFFFFF | 0x01000000;
    cmd[nv * 3 + 6] = nv | 0x04060000;
    cmd[nv * 3 + 7] = 0xD3000000;
    return EhGe_SetRegs(list, cmd, nv * 3 + 8);
}

/* Block transfer (sceGuCopyImage). */
unsigned int *EhPckt_GuCopyImage(unsigned int *list, int psm, int sx, int sy, int w, int h, int srcw, void *src, int dx, int dy, int dstw, void *dst)
{
    unsigned int cmd[8] = { 0 };

    cmd[0] = ADDR(0xB2000000, src);
    cmd[1] = ((unsigned int)src >> 24 & 0xFF) << 16 | 0xB3000000 | srcw;
    cmd[2] = sy << 10 | 0xEB000000 | sx;
    cmd[3] = ADDR(0xB4000000, dst);
    cmd[4] = ((unsigned int)dst >> 24 & 0xFF) << 16 | 0xB5000000 | dstw;
    cmd[5] = dy << 10 | 0xEC000000 | dx;
    cmd[6] = (h - 1) << 10 | 0xEE000000 | w - 1;
    cmd[7] = (psm == 3) | 0xEA000000;
    return EhGe_SetRegs(list, cmd, 8);
}
