// @range 0x08804A0C-0x08805EC4
// @gcc 0x08804A0C-0x08805EC4
/* libgu of the Sony SDK (GCC; names from the export NIDs): display-list contexts, frame/draw/depth
   buffers, the state bits and the first state commands. Nearly every function reaches the libgu
   globals through %hi/%lo, so they stay in the split asm and the C below is under NON_MATCHING;
   it writes the same GE words, which is what the PC port needs to replace. */
/* not psp.h: it declares sceGuStart as void for its callers, the library returns an int */
typedef int SceUID;
SceUID sceKernelCreateEventFlag(const char *name, int attr, int bits, void *opt);
int sceKernelDeleteEventFlag(SceUID evf);
int sceKernelClearEventFlag(SceUID evf, unsigned int bits);
int sceKernelWaitEventFlag(SceUID evf, unsigned int bits, unsigned int wait, unsigned int *out, unsigned int *timeout);
int sceDisplaySetMode(int mode, int width, int height);
int sceDisplaySetFrameBuf(void *top, int buffer_width, int format, int sync);
void *sceGeEdramGetAddr(void);

int sceGuFinishId(unsigned int id);
int _sceGuUpdateStallAddr(void);
int sceGeContinue(void);

#ifdef NON_MATCHING /* GCC: every function loads the libgu globals through %hi/%lo */
#include "libgu.h"


/* gu_set_display_hooks: around the buffer swap, and on the display and draw buffer changes */
typedef struct GuHooks {               /* 0x088F1248 */
    void (*swap_pre)(void);
    void (*swap_post)(void);
    void (*disp)(int psm, int w, int h);
    void (*draw)(int psm, unsigned int fbp, int fbw);
} GuHooks;

#if defined(__mips__) && !defined(__MWERKS__) /* the SDK's GCC (libgu_gcc.c): the original objects, by address */
extern GuCallbacks intrParam;
extern GuHooks gu_hooks;
#else
GuSettings g_Libgu;
GuCallbacks intrParam;
GuHooks gu_hooks;
#endif

void _sceGuResetGlobalVariables(void);
#ifdef __GNUC__
/* reached by jal from sceGuDispBuffer: a separate function in the library, not inlined */
void gu_set_display_mode(int psm, int width, int height, unsigned int dispbp, int fbw) __attribute__((noinline));
#endif
int sceGeSetCallback(void *cb);
int sceGeUnsetCallback(int cbid);
int sceGeListEnQueue(const void *list, void *stall, int cbid, void *arg);
int sceGeListEnQueueHead(const void *list, void *stall, int cbid, void *arg);
int sceGeListSync(int qid, int mode);
int sceGeDrawSync(int mode);
int sceGeListUpdateStallAddr(int qid, void *stall);
int sceGeBreak(int mode, void *p);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int flags);
void _sceGuCallbackSignal(int id, void *arg);
void _sceGuCallbackFinish(int id, void *arg);
void sceGuSetDither(const int *matrix);
void sceGuPatchDivide(unsigned int ulevel, unsigned int vlevel);
void sceGuColorMaterial(int components);
void sceGuTexFlush(void);
void sceGuTexScale(float u, float v);
void sceGuSpecular(float power);
void gu_update_stall_list(void);

extern const unsigned int initList[]; /* 0x08872B78, the GE init list of the library (.data); gfx.c has its own lEhGe_InitParam */
#if defined(__mips__) && !defined(__MWERKS__)
extern unsigned int g_SignalCallStack[256];  /* 0x088F1258 */
#else
static unsigned int g_SignalCallStack[256];
#endif
extern unsigned int gu_break_param[];  /* 0x088F0CD0 */

static void gu_push(unsigned int w)
{
    *g_Libgu.list->cur++ = w;
}

/* The object's .rodata (0x08872EF0-0x08872F78): this, the event flag name of sceGuInit, the dither matrix, the
   jump tables of sceGuFinishId and sceGuSync; its .rodata.cst4 (the 1.0f of sceGuStart) is at 0x088EB110. Both
   are linked from libgu_gcc.c (round 42: sceGuFinishId matches). With the definitions below in this order the
   object's .rodata comes out identical (round 36). */
typedef struct GuListArg {             /* sceGeListEnQueue argument (PspGeListArgs: size, context, stack count, stacks) */
    int size;
    void *context;
    int nstacks;
    unsigned int *stacks;
} GuListArg;
const GuListArg g_ListOptImmediate = { 16, 0, 32, g_SignalCallStack };

int sceGuInit(void)
{
    struct {
        void (*signal)(int, void *);
        void *signal_arg;
        void (*finish)(int, void *);
        void *finish_arg;
    } cb;
    int r;

    if (g_Libgu.initialized) {
        return 0x80000020;
    }
    g_Libgu.edram = (unsigned int)sceGeEdramGetAddr();
    _sceGuResetGlobalVariables();
    r = sceKernelCreateEventFlag("SceGuSignal", 0x200, 1, 0);
    if (r < 0) {
        return r;
    }
    intrParam.event_flag = r;
    cb.signal = _sceGuCallbackSignal;
    cb.signal_arg = &intrParam;
    cb.finish = _sceGuCallbackFinish;
    cb.finish_arg = &intrParam;
    r = sceGeSetCallback(&cb);
    if (r < 0) {
        sceKernelDeleteEventFlag(intrParam.event_flag);
        intrParam.event_flag = -1;
        return r;
    }
    g_Libgu.ge_cb = r;
    r = sceGeListEnQueue(initList, 0, -1, 0);
    if (r < 0) {
        sceKernelDeleteEventFlag(intrParam.event_flag);
        sceGeUnsetCallback(g_Libgu.ge_cb);
        g_Libgu.ge_cb = intrParam.event_flag = -1;
        return r;
    }
    g_Libgu.ge_list = r;
    sceGeListSync(r, 0);
    sceGeDrawSync(0);
    g_Libgu.initialized = 1;
    return 0;
}

/* the 4x4 dither matrix of the first sceGuStart */
#ifdef __GNUC__
__attribute__((aligned(8)))
#endif
const int gu_dither_default[16] = { -4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2 };

/* Opens context cid on list (cid 0 is the GE list, 3/4 call lists, the others are built
   uncached and cleared to the next 64 bytes). */
int sceGuStart(int cid, void *list, int arg)
{
    int flags;

    if (!g_Libgu.initialized) {
        g_Libgu.list = 0;
        return 0x80000001;
    }
    flags = sceKernelCpuSuspendIntr();
    if (g_Libgu.lists[cid].next >= 0) {
        sceKernelCpuResumeIntr(flags);
        g_Libgu.list = 0;
        return 0x80000021;
    }
    g_Libgu.lists[cid].next = g_Libgu.cid;
    g_Libgu.list = &g_Libgu.lists[cid];
    g_Libgu.cid = cid;
    sceKernelCpuResumeIntr(flags);
    if (cid - 3U < 2) {
        g_Libgu.list->start = (unsigned int *)PSP_PHYS(list);
        g_Libgu.list->cur = (unsigned int *)PSP_PHYS(list);
        g_Libgu.list->arg = arg;
    } else {
        g_Libgu.list->start = (unsigned int *)PSP_UNCACHED_PHYS(list);
        g_Libgu.list->cur = (unsigned int *)PSP_UNCACHED_PHYS(list);
        g_Libgu.list->arg = arg;
        if (((unsigned int)list >> 30 & 1) == 0) {
            flags = sceKernelCpuSuspendIntr();
#ifdef __mips__
            __builtin_allegrex_cache(0x1B, list);
#endif
            for (;;) {
                GuList *l = g_Libgu.list;
                unsigned int *p = l->cur;

                if (((unsigned int)p & 0x3F) == 0) {
                    break;
                }
                l->cur = p + 1;
                *p = 0;
            }
            sceKernelCpuResumeIntr(flags);
        }
    }
    if (g_Libgu.cid == 0) {
        int r;

        intrParam.signal_count = 0;
        r = sceGeListEnQueue(g_Libgu.list->start, g_Libgu.list->cur, g_Libgu.ge_cb, (void *)&g_ListOptImmediate);
        if (r < 0) {
            return r;
        }
        g_Libgu.ge_list = r;
    }
    if (!g_Libgu.started) {
        sceGuSetDither(gu_dither_default);
        sceGuPatchDivide(16, 16);
        sceGuColorMaterial(7);
        sceGuSpecular(1.0f);
        sceGuTexScale(1.0f, 1.0f);
        g_Libgu.started = 1;
    }
    if (g_Libgu.cid == 0 && g_Libgu.fbw != 0) {
        int psm = g_Libgu.psm;
        int w = g_Libgu.width;
        int h = g_Libgu.height;
        unsigned int w0, w1, w2;

        g_Libgu.list->fbp_psm = psm;
        g_Libgu.list->disp_w = w;
        g_Libgu.list->disp_h = h;
        w1 = (g_Libgu.draw_fbp & 0xFFFFFF) | 0x9C000000;
        w0 = g_Libgu.psm | 0xD2000000;
        w2 = ((g_Libgu.draw_fbp >> 24) & 0xF) << 16 | g_Libgu.fbw | 0x9D000000;
        gu_push(w0);
        gu_push(w1);
        gu_push(w2);
    }
    return 0;
}

/* Closes the current context: FINISH/END for the GE list, RET or (call mode 1) a signal for call
   lists, then pops to the previous context. Returns the size in bytes. */
int sceGuFinishId(unsigned int id)
{
    GuList *l = g_Libgu.list;
    int size;
    int flags;
    int prev;
    unsigned int fid = id & 0xFFFF;

    if (l->obj_depth != 0) {
        return 0x80000021;
    }
    switch (g_Libgu.cid) {
    case 0: {
        int r;

        gu_push(fid | 0x0F000000);
        gu_push(0x0C000000);
        r = _sceGuUpdateStallAddr();
        if (r < 0) {
            return r;
        }
        break;
    }
    case 2:
    case 4:
        gu_push(fid | 0x0F000000);
        gu_push(0x0C000000);
        break;
    case 1:
    case 3:
        if (g_Libgu.call_mode == 1) {
            gu_push(0x0E120000);
            gu_push(0x0C000000);
        } else {
            gu_push(0x0B000000);
        }
        break;
    default:
        return 0x80000107;
    }
    size = (char *)g_Libgu.list->cur - (char *)g_Libgu.list->start;
    flags = sceKernelCpuSuspendIntr();
    prev = g_Libgu.lists[g_Libgu.cid].next;
    g_Libgu.lists[g_Libgu.cid].next = -1;
    g_Libgu.cid = prev;
    if (prev < 0) {
        g_Libgu.list = 0;
    } else {
        g_Libgu.list = &g_Libgu.lists[prev];
    }
    sceKernelCpuResumeIntr(flags);
    return size;
}

/* Waits until the GE has raised signal id (or 16 signals arrived). */
int sceGuSignalSync(unsigned short id)
{
    int r;

    for (;;) {
        int i = 0;

        do {
            if (i >= intrParam.signal_count) {
                break;
            }
            if ((unsigned short)intrParam.signals[i] == id) {
                return 0;
            }
            i++;
        } while (i < 16);
        r = sceKernelWaitEventFlag(intrParam.event_flag, 1, 0, 0, 0);
        if (r < 0) {
            return r;
        }
        r = sceKernelClearEventFlag(intrParam.event_flag, 0xFFFFFFFE);
        if (r < 0) {
            return r;
        }
    }
}

/* CALL of a list (call mode 1: through a signal) */
int sceGuCallList(const void *list)
{
    unsigned int p = (unsigned int)list;

    if (g_Libgu.call_mode == 1) {
        int r;

        gu_push(((p & 0xFFFFFFF) >> 16) | 0x0E110000);
        gu_push((p & 0xFFFF) | 0x0C000000);
        r = _sceGuUpdateStallAddr();
        if (r < 0) {
            return r;
        }
    } else {
        gu_push((((p & 0xFFFFFFF) >> 24) << 16) | 0x10000000);
        gu_push((p & 0xFFFFFF) | 0x0A000000);
    }
    return 0;
}

int sceGuSendList(int mode, const void *list, int a2, int a3, int a4)
{
    int arg[4];
    int r;

    intrParam.signal_count = 0;
    arg[0] = 16;
    arg[1] = a2;
    arg[2] = a3;
    arg[3] = a4;
    if (mode == 1) {
        r = sceGeListEnQueueHead(list, 0, g_Libgu.ge_cb, arg);
    } else {
        r = sceGeListEnQueue(list, 0, g_Libgu.ge_cb, arg);
    }
    if (r < 0) {
        return r;
    }
    g_Libgu.send_list = r;
    return 0;
}

/* display mode and (when the display is on) the displayed frame buffer */
void gu_set_display_mode(int psm, int width, int height, unsigned int dispbp, int fbw)
{
    if (gu_hooks.disp != 0) {
        gu_hooks.disp(psm, width, height);
    }
    g_Libgu.width = width;
    g_Libgu.height = height;
    g_Libgu.disp_fbp = dispbp;
    g_Libgu.psm = psm;
    if (g_Libgu.fbw == 0) {
        g_Libgu.fbw = fbw;
    }
    g_Libgu.fbw = fbw;
    sceDisplaySetMode(0, g_Libgu.width, g_Libgu.height);
    if (g_Libgu.display_on == 1) {
        sceDisplaySetFrameBuf((void *)(g_Libgu.edram + g_Libgu.disp_fbp), fbw, psm, 1);
    }
}

/* swaps draw and display buffers; returns the new draw buffer */
unsigned int sceGuSwapBuffers(void)
{
    unsigned int t;

    if (gu_hooks.swap_pre != 0) {
        gu_hooks.swap_pre();
    }
    t = g_Libgu.disp_fbp;
    g_Libgu.disp_fbp = g_Libgu.draw_fbp;
    g_Libgu.draw_fbp = t;
    if (g_Libgu.display_on == 1) {
        sceDisplaySetFrameBuf((void *)(g_Libgu.edram + g_Libgu.disp_fbp), g_Libgu.fbw, g_Libgu.psm, 0);
    }
    if (gu_hooks.swap_post != 0) {
        gu_hooks.swap_post();
    }
    if (gu_hooks.draw != 0) {
        gu_hooks.draw(g_Libgu.psm, g_Libgu.draw_fbp, g_Libgu.fbw);
    }
    return g_Libgu.draw_fbp;
}

/* sceGuDrawBuffer: FRAMEBUFPIXFORMAT, FRAMEBUFPTR, FRAMEBUFWIDTH; copied into every context */
void gu_DrawBuffer(int psm, unsigned int fbp, int fbw)
{
    int i;
    unsigned int w0, w1, w2;

    if (gu_hooks.draw != 0) {
        gu_hooks.draw(psm, fbp, fbw);
    }
    w1 = (fbp & 0xFFFFFF) | 0x9C000000;
    w0 = psm | 0xD2000000;
    w2 = ((fbp >> 24) & 0xF) << 16 | fbw | 0x9D000000;
    gu_push(w0);
    gu_push(w1);
    gu_push(w2);
    for (i = 0; i < 5; i++) {
        GuList *l = &g_Libgu.lists[i];
        int w = g_Libgu.width;
        int h = g_Libgu.height;

        l->disp_w = w;
        l->disp_h = h;
        l->fbp_psm = psm;
    }
    g_Libgu.psm = psm;
    g_Libgu.draw_fbp = fbp;
    g_Libgu.fbw = fbw;
    if (g_Libgu.depth_fbp == 0 && g_Libgu.height != 0) {
        g_Libgu.depth_fbp = fbp + g_Libgu.height * fbw * 4;
    }
    if (g_Libgu.depth_w == 0) {
        g_Libgu.depth_w = fbw;
    }
}

/* sceGuSetAllStatus: one bit per state 0..21 */
void sceGuSetAllStatus(unsigned int status)
{
    int i;

    for (i = 0; i < 22; i++) {
        if ((status >> i) & 1) {
            sceGupSetStatus(g_Libgu.list, i, 1);
            g_Libgu.states |= 1 << i;
        } else {
            sceGupSetStatus(g_Libgu.list, i, 0);
            g_Libgu.states &= ~(1 << i);
        }
    }
}

/* DITH0..3: a 4x4 matrix of 4-bit values */
void sceGuSetDither(const int *m)
{
    gu_push((m[3] & 0xF) << 12 | (m[2] & 0xF) << 8 | (m[1] & 0xF) << 4 | (m[0] & 0xF) | 0xE2000000);
    gu_push((m[7] & 0xF) << 12 | (m[6] & 0xF) << 8 | (m[5] & 0xF) << 4 | (m[4] & 0xF) | 0xE3000000);
    gu_push((m[11] & 0xF) << 12 | (m[10] & 0xF) << 8 | (m[9] & 0xF) << 4 | (m[8] & 0xF) | 0xE4000000);
    gu_push((m[15] & 0xF) << 12 | (m[14] & 0xF) << 8 | (m[13] & 0xF) << 4 | (m[12] & 0xF) | 0xE5000000);
}

/* closes the innermost sceGuBeginObject: patches its BASE/BJUMP to the current position */
int sceGuEndObject(void)
{
    GuList *l = g_Libgu.list;
    unsigned int cur;
    unsigned int *p;
    int i = l->obj_depth - 1;

    if (i < 0) {
        return 0x80000025;
    }
    cur = (unsigned int)l->cur;
    p = l->obj_stack[i];
    l->obj_depth = i;
    p[0] = (((cur & 0xFFFFFFF) >> 24) << 16) | 0x10000000;
    p[1] = (cur & 0xFFFFFF) | 0x09000000;
    if (g_Libgu.cid == 0) {
        int r = sceGeListUpdateStallAddr(g_Libgu.ge_list, (void *)cur);

        if (r < 0) {
            return r;
        }
    }
    return 0;
}

void sceGuPatchDivide(unsigned int ulevel, unsigned int vlevel)
{
    gu_push(vlevel << 8 | ulevel | 0x36000000);
}

void sceGuColorMaterial(int components)
{
    gu_push((components & 7) | 0x53000000);
}

/* SPECULAR power (float24) */
void sceGuSpecular(float power)
{
    union {
        float f;
        unsigned int i;
    } u;

    u.f = power;
    gu_push(u.i >> 8 | 0x5B000000);
}

void sceGuTexScale(float u, float v)
{
    union {
        float f;
        unsigned int i;
    } a, b;

    a.f = u;
    b.f = v;
    gu_push(a.i >> 8 | 0x48000000);
    gu_push(b.i >> 8 | 0x49000000);
}

/* installs the four display hooks and calls the two buffer ones with the current settings */
void gu_set_display_hooks(void (*pre)(void), void (*post)(void), void (*disp)(int, int, int),
                          void (*draw)(int, unsigned int, int))
{
    gu_hooks.swap_pre = pre;
    gu_hooks.swap_post = post;
    gu_hooks.disp = disp;
    gu_hooks.draw = draw;
    disp(g_Libgu.psm, g_Libgu.width, g_Libgu.height);
    draw(g_Libgu.psm, g_Libgu.draw_fbp, g_Libgu.fbw);
}

int sceGuTerm(void)
{
    if (!g_Libgu.initialized) {
        return 0x80000001;
    }
    sceKernelDeleteEventFlag(intrParam.event_flag);
    sceGeUnsetCallback(g_Libgu.ge_cb);
    intrParam.event_flag = -1;
    g_Libgu.ge_cb = -1;
    g_Libgu.list = 0;
    g_Libgu.initialized = 0;
    return 0;
}
#endif

#ifndef __MWERKS__ /* PSP: libgu_gcc.c */
int sceGuFinish(void)
{
    return sceGuFinishId(0);
}
#else
int sceGuFinish(void);
#endif

#ifdef NON_MATCHING /* GCC: libgu globals through %hi/%lo */
/* reserves size bytes in the list behind a JUMP */
void *sceGuGetMemory(int size)
{
    unsigned int *p = g_Libgu.list->cur;
    unsigned int next = (unsigned int)p + ((size + 3) & ~3) + 8;

    g_Libgu.list->cur = (unsigned int *)next;
    *p++ = (((next & 0xFFFFFFF) >> 24) << 16) | 0x10000000;
    *p++ = (next & 0xFFFFFF) | 0x08000000;
    return p;
}

/* aligned block in the list: BASE/JUMP written at the old position (it overlaps the block when
   the position is already aligned) */
void *sceGuGetAlignedMemory(int align, int size)
{
    unsigned int *cur = g_Libgu.list->cur;
    unsigned int p = (((unsigned int)cur - 1) | (align - 1)) + 1;
    unsigned int next = p + ((size + 3) & ~3);

    cur[0] = (((next >> 24) & 0xF) << 16) | 0x10000000;
    cur[1] = (next & 0xFFFFFF) | 0x08000000;
    g_Libgu.list->cur = (unsigned int *)next;
    return (void *)p;
}

/* bytes written in the current list */
int sceGuCheckList(void)
{
    return (char *)g_Libgu.list->cur - (char *)g_Libgu.list->start;
}

/* current write position; *left = bytes left before the list's arg limit */
unsigned int *sceGuBeginPacket(int *left)
{
    if (left != 0) {
        GuList *l = g_Libgu.list;
        char *start = (char *)l->start;
        char *cur = (char *)l->cur;

        *left = l->arg - (cur - start);
    }
    return g_Libgu.list->cur;
}

void sceGuEndPacket(unsigned int *cur)
{
    g_Libgu.list->cur = cur;
}

/* SIGNAL behavior/value through the context, then stall update */
void sceGuSignal(int behavior, int signal)
{
    sceGupSignal(g_Libgu.list, behavior, signal & 0xFFFF);
    _sceGuUpdateStallAddr();
}

/* sceGuSetCallback: 1 = signal, 4 = finish; returns the previous one */
void *sceGuSetCallback(int which, void (*cb)(int))
{
    void (*old)(int) = 0;

    switch (which) {
    case 1:
        old = intrParam.signal;
        intrParam.signal = cb;
        break;
    case 4:
        old = intrParam.finish;
        intrParam.finish = cb;
        break;
    }
    return (void *)old;
}

int sceGuBreak(int mode)
{
    return sceGeBreak(mode, gu_break_param);
}
#endif

#ifndef __MWERKS__ /* PSP: libgu_gcc.c */
int sceGuContinue(void)
{
    return sceGeContinue();
}
#else
int sceGuContinue(void);
#endif

#ifdef NON_MATCHING /* GCC: libgu globals through %hi/%lo */
void sceGuCallMode(int mode)
{
    g_Libgu.call_mode = mode;
}

/* BASE + JUMP to addr; returns the position after them */
unsigned int *sceGuJumpList(unsigned int addr)
{
    unsigned int *p = g_Libgu.list->cur;

    *p++ = ((addr >> 24) & 0xF) << 16 | 0x10000000;
    g_Libgu.list->cur = p + 1;
    *p = (addr & 0xFFFFFF) | 0x08000000;
    return p + 1;
}

/* 0: draw sync; 3: GE list sync; 4: send list sync */
int sceGuSync(int mode, int what)
{
    switch (mode) {
    case 0:
        return sceGeDrawSync(what);
    case 3:
        return sceGeListSync(g_Libgu.ge_list, what);
    case 4:
        return sceGeListSync(g_Libgu.send_list, what);
    default:
    case 1:
    case 2:
        return 0;
    }
}
#endif

/* stall-address update of the GE list */
#ifndef __MWERKS__ /* PSP: libgu_gcc.c */
void sceGuFlush(void)
{
    _sceGuUpdateStallAddr();
}
#else
void sceGuFlush(void);
#endif

#ifdef NON_MATCHING /* GCC: libgu globals through %hi/%lo */
/* display on/off; returns the previous state */
int sceGuDisplay(int on)
{
    int old;

    if (!on) {
        sceDisplaySetFrameBuf(0, 0, 0, 1);
    } else {
        sceDisplaySetFrameBuf((void *)(g_Libgu.edram + g_Libgu.disp_fbp), g_Libgu.fbw, g_Libgu.psm, 1);
    }
    old = g_Libgu.display_on;
    g_Libgu.display_on = on;
    return old;
}

void sceGuDispBuffer(int width, int height, unsigned int dispbp, int fbw)
{
    int i;

    gu_set_display_mode(g_Libgu.psm, width, height, dispbp, fbw);
    for (i = 0; i < 5; i++) {
        GuList *l = &g_Libgu.lists[i];
        int psm = g_Libgu.psm;
        int w = g_Libgu.width;
        int h = g_Libgu.height;

        l->fbp_psm = psm;
        l->disp_w = w;
        l->disp_h = h;
    }
}

/* sceGuDrawBuffer for the current context only */
void gu_draw_buffer_cur(int psm, unsigned int fbp, int fbw)
{
    GuList *l;
    int w, h;
    unsigned int w0, w1, w2;

    if (gu_hooks.draw != 0) {
        gu_hooks.draw(psm, fbp, fbw);
    }
    l = g_Libgu.list;
    w = g_Libgu.width;
    h = g_Libgu.height;
    l->fbp_psm = psm;
    l->disp_w = w;
    l->disp_h = h;
    w1 = (fbp & 0xFFFFFF) | 0x9C000000;
    w0 = psm | 0xD2000000;
    w2 = ((fbp >> 24) & 0xF) << 16 | fbw | 0x9D000000;
    gu_push(w0);
    gu_push(w1);
    gu_push(w2);
}

void sceGuDrawBufferList(int psm, unsigned int fbp, int fbw)
{
    gu_push(psm | 0xD2000000);
    gu_push((fbp & 0xFFFFFF) | 0x9C000000);
    gu_push((((fbp & 0xFFFFFFF) >> 24) << 16) | fbw | 0x9D000000);
}

/* sceGuDepthBuffer */
void sceGuDepthBuffer(unsigned int zbp, int zbw)
{
    gu_push((zbp & 0xFFFFFF) | 0x9E000000);
    gu_push((((zbp & 0xFFFFFFF) >> 24) << 16) | zbw | 0x9F000000);
    g_Libgu.depth_fbp = zbp;
    g_Libgu.depth_w = zbw;
}

/* sceGuEnable */
void sceGuEnable(int state)
{
    GuList *l = g_Libgu.list;

    sceGupSetStatus(l, state, 1);
    g_Libgu.states |= 1 << state;
}

/* sceGuDisable */
void sceGuDisable(int state)
{
    GuList *l = g_Libgu.list;

    sceGupSetStatus(l, state, 0);
    g_Libgu.states &= ~(1 << state);
}

void sceGuSetStatus(int state, int on)
{
    if (on) {
        sceGuEnable(state);
    } else {
        sceGuDisable(state);
    }
}

int sceGuGetStatus(int state)
{
    if (state < 22) {
        return (g_Libgu.states >> state) & 1;
    }
    return 0;
}

unsigned int sceGuGetAllStatus(void)
{
    return g_Libgu.states;
}

void sceGuSetMatrix(int type, const float *m)
{
    sceGupSetMatrix(g_Libgu.list, type, m);
}
#endif
