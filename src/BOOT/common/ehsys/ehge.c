// @range 0x0883451C-0x08835650
// @data 0x088ED9CC-0x088EDFC4
/* original file: common\ehsys\ehge.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was gfx.c */
/* Graphics frame: GE/libgu initialization, end of frame (vsync with a 30 fps cap, flip callback,
   swap), draw targets, screenshots to host0: as BMP or TGA, and the GE state tracker: every
   command pushed through EhGe_SetReg1 is recorded so that the default state list (one word per GE
   command, enqueued at the end of the frame) can restore it. */
#include "psp.h"
#include "libc.h"
#include "allegrex.h"

typedef struct GfxState {              /* 0x08905084 */
    unsigned int frame;                /* bit 0: displayed buffer */
    int fps;                           /* +0x04 30 or 60 */
} GfxState;

typedef struct GfxFlip {               /* 0x0890508C */
    int hcount;                        /* at the flip */
    int hcount_finish;                 /* +0x04 at the GE finish callback */
    void (*on_flip)(void);             /* +0x08 */
} GfxFlip;

typedef struct BmpInfo {               /* 0x08904908 */
    int size;
    int width;
    int height;
    unsigned short planes;
    unsigned short bits;
    int compression;
    int image_size;
    int xppm;
    int yppm;
    int used;
    int important;
} BmpInfo;

extern GfxState lEhGe_gi;             /* 0x08905084 */
extern GfxFlip lEhGe_egl;               /* 0x0890508C */
extern int gfx_last_vcount;            /* 0x089048F0 */
extern int gfx_bmp_count;              /* 0x089048F4 */
extern unsigned short gfx_bmp_file[8]; /* 0x089048F8 */
extern BmpInfo gfx_bmp_info;           /* 0x08904908 */
extern unsigned int gfx_bmp_list[0x40]; /* 0x08904940 */
extern int gfx_tga_count;              /* 0x08904A40 */
extern unsigned int gfx_tga_list[0x40]; /* 0x08904A80 */
extern int lEhGe_RecoverIndex;                 /* 0x08904B80 */
extern unsigned int lEhGe_RecoverTable[0x100];   /* 0x08904B84 */
extern unsigned char lEhGe_ChangeFlag[0x100];  /* 0x08904F84 0xFF never restored, 1 changed this frame */
extern unsigned int lEhGe_InitParam[];    /* 0x08874FE8 */
extern unsigned int lEhGe_RecoverFBP[2];    /* 0x0887535C */
extern unsigned int lEhGe_RecoverFBW[2];    /* 0x08875364 */

void sceGuInit(void);
void sceGuStart(int cid, void *list, int size);
int sceGuFinish(void);
int sceGuSync(int mode, int what);
void *sceGuSwapBuffers(void);
int sceGuDisplay(int state);
void *sceGuSetCallback(int signal, void (*cb)(int));
void gu_DrawBuffer(int psm, void *fbp, int fbw);
void sceGuDispBuffer(int w, int h, void *fbp, int fbw);
void sceGuDrawBufferList(int psm, void *fbp, int fbw);
void sceGuDepthBuffer(void *zbp, int zbw);
void sceGuDisable(int state);
void sceGuEnable(int state);
void sceGuOffset(int x, int y);
void sceGuViewport(int cx, int cy, int w, int h);
void sceGuDepthRange(int near, int far);
void sceGuScissor(int x, int y, int w, int h);
void sceGuDepthFunc(int f);
void sceGuFrontFace(int f);
void sceGuClearColor(int m);
void sceGuClearDepth(int v);
void sceGuClearStencil(int v);
void sceGuClear(int v);
void sceGuCopyImage(int psm, int sx, int sy, int w, int h, int srcw, void *src, int dx, int dy, int destw, void *dest);
void sceGuDebugFlush(void);
int sceGeEdramSetAddrTranslation(int width);
int sceGeListEnQueue(const void *list, void *stall, int cbid, void *arg);
int sceGeListSync(int qid, int mode);
int sceDisplayGetAccumulatedHcount(void);
int sceDisplayGetVcount(void);
int sceDisplayWaitVblankStartCB(void);
int snprintf(char *buf, int size, const char *fmt, ...);
void *EhPckt_GetCurType(void);
void EhPckt_Close(void *p);
void *EhPckt_Open(void *layer, unsigned int *size);
void EhPckt_SetPtr(void *p);
void *EhPckt_GetPtr(void);

void EhGe_InitRegs(void);
void lEhGe_AllRecoverAndClear(void);
#ifdef __MWERKS__
void lEhGe_ChangeDrawDepthBuffer(unsigned int *list, int psm, void *fbp, unsigned int zbp, unsigned int fbw);
#else /* port: these three are void for mwcc, but their callers use the list that EhPckt_Open leaves in $v0 */
unsigned int *lEhGe_ChangeDrawDepthBuffer(unsigned int *list, int psm, void *fbp, unsigned int zbp, unsigned int fbw);
#endif
void EhGe_FinishCallback(int arg);

char gfx_host_dir[] = "host0:./";
char gfx_bmp_fmt[] = "cg%06d.bmp";
unsigned char gfx_tga_header[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xE0, 0x01, 0x10, 0x01, 0x18, 0x28 };
char gfx_tga_footer[28] = "\0\0\0\0\0\0\0\0TRUEVISION-XFILE.";
char gfx_tga_fmt[] = "cg%06d.tga";

/* Default GE state: one command per opcode (index = opcode), then the framebuffer setup. */
unsigned int lEhGe_RecoverParam[359] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x13000000, 0x00000000, 0x15000000, 0x16043DDF, 0x17000000,
    0x18000000, 0x19000000, 0x1A000000, 0x1B000000, 0x1C000000, 0x1D000001,
    0x1E000000, 0x1F000000, 0x20000000, 0x21000001, 0x22000000, 0x23000001,
    0x24000000, 0x25000000, 0x26000000, 0x27000000, 0x28000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x42437000, 0x43C30800, 0x44C69C40, 0x45450000, 0x46450000, 0x4746EA60,
    0x483F8000, 0x493F8000, 0x4A000000, 0x4B000000, 0x4C007100, 0x4D007780,
    0x00000000, 0x00000000, 0x50000000, 0x51000000, 0x00000000, 0x53000007,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x9B000000,
    0x9C000000, 0x9D000000, 0x9E110000, 0x9F000200, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0xC0000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0xC6000000, 0xC7000101, 0xC8000001, 0xC9000100, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0xD2000003, 0x00000000, 0xD4000000, 0xD5043DDF, 0xD6002710, 0xD700C350,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0xDE000007, 0xDF000032, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0xE7000000, 0xE8000000, 0xE9000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x55000000, 0x58000000,
    0x14000000, 0x10000000, 0x01000010, 0x08000178, 0x00000000, 0x00100000,
    0x00000110, 0x00000010, 0x00200000, 0x00000110, 0x00000020, 0x00300000,
    0x00000110, 0x00000030, 0x00400000, 0x00000110, 0x00000040, 0x00500000,
    0x00000110, 0x00000050, 0x00600000, 0x00000110, 0x00000060, 0x00700000,
    0x00000110, 0x00000070, 0x00800000, 0x00000110, 0x00000080, 0x00900000,
    0x00000110, 0x00000090, 0x00A00000, 0x00000110, 0x000000A0, 0x00B00000,
    0x00000110, 0x000000B0, 0x00C00000, 0x00000110, 0x000000C0, 0x00D00000,
    0x00000110, 0x000000D0, 0x00E00000, 0x00000110, 0x000000E0, 0x00F00000,
    0x00000110, 0x000000F0, 0x01000000, 0x00000110, 0x00000100, 0x01100000,
    0x00000110, 0x00000110, 0x01200000, 0x00000110, 0x00000120, 0x01300000,
    0x00000110, 0x00000130, 0x01400000, 0x00000110, 0x00000140, 0x01500000,
    0x00000110, 0x00000150, 0x01600000, 0x00000110, 0x00000160, 0x01700000,
    0x00000110, 0x00000170, 0x01800000, 0x00000110, 0x00000180, 0x01900000,
    0x00000110, 0x00000190, 0x01A00000, 0x00000110, 0x000001A0, 0x01B00000,
    0x00000110, 0x000001B0, 0x01C00000, 0x00000110, 0x000001C0, 0x01D00000,
    0x00000110, 0x000001D0, 0x01E00000, 0x00000110, 0xD3000701, 0x12800100,
    0x0406003C, 0xD3000000, 0x13000000, 0x0F000000, 0x0C000000,
};
int gfx_fb_offset[2] = { 0x88000, 0 };

int EhGe_Init(void *arg, int fps)
{
    unsigned int list[0x100];

    lEhGe_gi.frame = 0;
    lEhGe_gi.fps = fps;
    sceGuInit();
    sceGeEdramSetAddrTranslation(0x800);
    EhGe_InitRegs();
    sceGuStart(0, list, sizeof(list));
    gu_DrawBuffer(3, 0, 0x200);
    sceGuDispBuffer(480, 272, (void *)0x88000, 0x200);
    sceGuDepthBuffer((void *)0x110000, 0x200);
    sceGuDisable(6);
    sceGuOffset(0x710, 0x778);
    sceGuViewport(0x800, 0x800, 480, 272);
    sceGuDepthRange(50000, 10000);
    sceGuDisable(4);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(2);
    sceGuDepthFunc(7);
    sceGuEnable(1);
    sceGuFrontFace(1);
    sceGuClearColor(0);
    sceGuClearDepth(0);
    sceGuClearStencil(0);
    sceGuClear(7);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuDisplay(1);
    sceGuSetCallback(4, EhGe_FinishCallback);
    return 1;
}

/* Waits for the GE and the vblank (twice at 30 fps when the last flip was less than 2 vblanks
   ago), then flips. */
int EhGe_Flip(void)
{
    GfxFlip *fl = &lEhGe_egl;
    int h;

    sceDisplayGetAccumulatedHcount();
    sceGuSync(0, 0);
    sceGuDebugFlush();
    if (lEhGe_gi.fps == 30) {
        if (sceDisplayGetVcount() - gfx_last_vcount < 2) {
            sceDisplayWaitVblankStartCB();
        }
        gfx_last_vcount = sceDisplayGetVcount();
    }
    sceDisplayWaitVblankStartCB();
    h = sceDisplayGetAccumulatedHcount();
    if (fl->on_flip != 0) {
        fl->on_flip();
    }
    fl->hcount = h;
    sceGuSwapBuffers();
    sceGuSync(0, 0);
    lEhGe_gi.frame++;
    lEhGe_AllRecoverAndClear();
    return 1;
}

void EhGe_FinishCallback(int arg)
{
    lEhGe_egl.hcount_finish = sceDisplayGetAccumulatedHcount();
}

GfxState *EhGe_GetInfo(void)
{
    return &lEhGe_gi;
}

void EhGe_SetFrameRate(int fps)
{
    lEhGe_gi.fps = fps;
}

/* fbp -1: the depth buffer area; -2: right after the w x h buffer at `base`. */
#ifdef __MWERKS__
void EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm)
#else
unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm)
#endif
{
    if (fbp == 0xFFFFFFFF) {
        fbp = 0x110000;
    } else if (fbp == 0xFFFFFFFE) {
        if (psm == 3) {
            fbp = base + h * (w << 2);
        } else {
            fbp = base + h * (w << 1);
        }
        fbp = fbp + 0x7FFF & 0xFFFF8000;
    }
#ifdef __MWERKS__
    lEhGe_ChangeDrawDepthBuffer(list, psm, (void *)base, fbp, w);
#else
    return lEhGe_ChangeDrawDepthBuffer(list, psm, (void *)base, fbp, w);
#endif
}

#ifdef __MWERKS__
void EhGe_FinishRenderBuffer(unsigned int *list)
#else
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list)
#endif
{
#ifndef __MWERKS__
    return
#endif
    lEhGe_ChangeDrawDepthBuffer(list, 3, (EhGe_GetInfo()->frame & 1) ? (void *)0 : (void *)0x88000, 0x110000, 0x200);
}

/* Next free index of host0:./<fmt>: doubling search, then bisection. */
#define NEXT_FILE(path, name, fmt, count) \
    do { \
        int lo; \
        int n; \
        int fd; \
        int mid; \
        for (n = 1; ; n <<= 1) { \
            snprintf(name, 0x40, fmt, count + n); \
            fd = sceIoOpen(path, 1, 0); \
            if (fd >= 0) { \
                sceIoClose(fd); \
            } else { \
                if (n < 2) { \
                    count += n; \
                    goto done; \
                } \
                break; \
            } \
        } \
        lo = n >> 1; \
        mid = (lo + n) / 2; \
        while (lo < mid) { \
            snprintf(name, 0x40, fmt, count + mid); \
            fd = sceIoOpen(path, 1, 0); \
            if (fd >= 0) { \
                sceIoClose(fd); \
                lo = mid; \
            } else { \
                n = mid; \
            } \
            mid = (lo + n) / 2; \
        } \
        snprintf(name, 0x40, fmt, count + n); \
        count += n; \
    done:; \
    } while (0)

/* Converts the 480x272 RGBA frame copied to `p` into BGR in place. */
#define RGBA_TO_BGR(p)                                                       \
    do {                                                                     \
        unsigned char *s;                                                    \
        unsigned char *d;                                                    \
        int i;                                                               \
        p[0] = p[2];                                                         \
        p[2] = p[0];                                                         \
        s = p + 4;                                                           \
        d = p + 3;                                                           \
        for (i = 1; i < 480 * 272; i++) {                                    \
            d[0] = s[2];                                                     \
            d[1] = s[1];                                                     \
            d[2] = s[0];                                                     \
            s += 4;                                                          \
            d += 3;                                                          \
        }                                                                    \
    } while (0)

/* Screenshot of the displayed buffer as host0:./cgNNNNNN.bmp (`buf`: 0x5FA00 bytes of work). */
void EhGe_WriteScreenshotBmp(unsigned int buf)
{
    char *name;
    unsigned char *p;
    int fd;
    int fb;
    char path[0x40];

    strcpy(path, gfx_host_dir);
    name = path + strlen(path);
    NEXT_FILE(path, name, gfx_bmp_fmt, gfx_bmp_count);
    if ((fd = sceIoOpen(path, 0x202, 0x2666)) < 0) {
        return;
    }
    p = (unsigned char *)(buf & ~0xF);
    gfx_bmp_file[0] = 0x4D42;
    gfx_bmp_file[1] = 0x36;
    gfx_bmp_file[2] = 0x40;
    gfx_bmp_file[3] = 0;
    gfx_bmp_file[4] = 0;
    gfx_bmp_file[5] = 0x36;
    gfx_bmp_file[6] = 0;
    gfx_bmp_info.size = 0x28;
    gfx_bmp_info.width = 480;
    gfx_bmp_info.height = -272;
    gfx_bmp_info.planes = 1;
    gfx_bmp_info.bits = 24;
    gfx_bmp_info.compression = 0;
    gfx_bmp_info.image_size = 0x5FA00;
    gfx_bmp_info.xppm = 1;
    gfx_bmp_info.yppm = 1;
    gfx_bmp_info.used = 0;
    gfx_bmp_info.important = 0;
    sceIoWrite(fd, gfx_bmp_file, 0xE);
    sceIoWrite(fd, &gfx_bmp_info, 0x28);
    fb = (EhGe_GetInfo()->frame & 1) ? 0x88000 : 0;
    sceKernelDcacheWritebackInvalidateAll();
    sceGuStart(0, gfx_bmp_list, 0x100);
    sceGuCopyImage(3, 0, 0, 480, 272, 0x200, (void *)((int)sceGeEdramGetAddr() + fb), 0, 0, 480, p);
    sceGuFinish();
    sceGuSync(0, 0);
    RGBA_TO_BGR(p);
    sceIoWrite(fd, p, 0x5FA00);
    sceIoClose(fd);
}

/* Same as a TGA (uncompressed true color, top-down, with the TRUEVISION footer). */
void EhGe_WriteScreenshotTga(unsigned int buf)
{
    char *name;
    unsigned char *p;
    int fd;
    int fb;
    char path[0x40];

    strcpy(path, gfx_host_dir);
    name = path + strlen(path);
    NEXT_FILE(path, name, gfx_tga_fmt, gfx_tga_count);
    if ((fd = sceIoOpen(path, 0x202, 0x2666)) < 0) {
        return;
    }
    p = (unsigned char *)(buf & ~0xF);
    sceIoWrite(fd, gfx_tga_header, 0x12);
    fb = (EhGe_GetInfo()->frame & 1) ? 0x88000 : 0;
    sceKernelDcacheWritebackInvalidateAll();
    sceGuStart(0, gfx_tga_list, 0x100);
    sceGuCopyImage(3, 0, 0, 480, 272, 0x200, (void *)((int)sceGeEdramGetAddr() + fb), 0, 0, 480, p);
    sceGuFinish();
    sceGuSync(0, 0);
    RGBA_TO_BGR(p);
    sceIoWrite(fd, p, 0x5FA00);
    sceIoWrite(fd, gfx_tga_footer, 0x1C);
    sceIoClose(fd);
}

/* Emits FBP/FBW for the depth buffer, then a sub-list with the draw buffer. */
#ifdef __MWERKS__
void lEhGe_ChangeDrawDepthBuffer(unsigned int *list, int psm, void *fbp, unsigned int zbp, unsigned int fbw)
#else
unsigned int *lEhGe_ChangeDrawDepthBuffer(unsigned int *list, int psm, void *fbp, unsigned int zbp, unsigned int fbw)
#endif
{
    void *layer;
    unsigned int size;
    int n;

    list[0] = (zbp & 0xFFFFFF) | 0x9E000000;
    list[1] = ((int)zbp >> 24 & 0xFF) << 16 | 0x9F000000 | fbw;
    layer = EhPckt_GetCurType();
    EhPckt_Close(list + 2);
    EhPckt_SetPtr(layer = EhPckt_Open(layer, &size));
    sceGuStart(2, layer, size);
    sceGuDrawBufferList(psm, fbp, fbw);
    layer = EhPckt_GetCurType();
    list = EhPckt_GetPtr();
    n = sceGuFinish();
    EhPckt_Close((char *)list + n - 8);
#ifdef __MWERKS__
    EhPckt_Open(layer, 0);
#else
    return EhPckt_Open(layer, 0);
#endif
}

void EhGe_InitRegs(void)
{
    int i;

    sceGeListSync(sceGeListEnQueue(lEhGe_InitParam, 0, -1, 0), 0);
    for (i = 0; i < 0x100; i++) {
        if (lEhGe_RecoverParam[i] != 0) {
            lEhGe_ChangeFlag[i] = 0;
        } else {
            lEhGe_ChangeFlag[i] = 0xFF;
        }
    }
    lEhGe_RecoverIndex = 0;
}

/* Pushes a GE command, remembering the default of its opcode the first time in the frame. */
unsigned int *EhGe_SetReg1(unsigned int *list, unsigned int cmd)
{
    if (lEhGe_ChangeFlag[cmd >> 24] == 0) {
        lEhGe_ChangeFlag[cmd >> 24] = 1;
        lEhGe_RecoverTable[lEhGe_RecoverIndex] = lEhGe_RecoverParam[cmd >> 24];
        lEhGe_RecoverIndex++;
        *list = cmd;
    } else {
        *list = cmd;
    }
    return list + 1;
}

unsigned int *EhGe_SetRegs(unsigned int *list, unsigned int *words, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        list = EhGe_SetReg1(list, words[i]);
    }
    return list;
}

/* Appends the saved defaults (restoring the state changed since the last flush). */
char *EhGe_Recover(char *list)
{
    int n = lEhGe_RecoverIndex;
    int i;

    lEhGe_RecoverIndex = 0;
    for (i = 0; i < n; i++) {
        lEhGe_ChangeFlag[lEhGe_RecoverTable[i] >> 24] = 0;
    }
    memcpy(list, lEhGe_RecoverTable, n * 4);
    return list + n * 4;
}

void lEhGe_AllRecoverAndClear(void)
{
    unsigned int fr = lEhGe_gi.frame;
    unsigned int *u = (unsigned int *)ALLEGREX_UNCACHED((unsigned int)lEhGe_RecoverParam);
    int b = (fr & 1) * 4;
    int i = 0;
    unsigned char *f;

    u[0x9C] = *(unsigned int *)((char *)lEhGe_RecoverFBP + b);
    u[0x9D] = *(unsigned int *)((char *)lEhGe_RecoverFBW + b);
    lEhGe_RecoverIndex = 0;
    f = lEhGe_ChangeFlag;
    for (; i < 0x100; i++) {
        if (*f != 0xFF) {
            *f = 0;
        }
        f++;
    }
    sceGeListSync(sceGeListEnQueue(lEhGe_RecoverParam, 0, -1, 0), 0);
}

/* Copies the displayed frame (or `src`) to `dst` (default: the displayed frame). */
void EhGe_GetAndPutScreenShot(void *dst, void *src)
{
    unsigned int b = lEhGe_gi.frame & 1;
    void *fb = (void *)(gfx_fb_offset[b] + (int)sceGeEdramGetAddr());

    if (src == 0) {
        src = fb;
    } else if (dst == 0) {
        dst = fb;
    }
    sceKernelDcacheWritebackInvalidateAll();
    sceGuCopyImage(3, 0, 0, 480, 272, 0x200, src, 0, 0, 0x200, dst);
}

void *EhGe_SetEORFunc(void (*cb)(void))
{
    void *old = lEhGe_egl.on_flip;

    lEhGe_egl.on_flip = cb;
    return old;
}
