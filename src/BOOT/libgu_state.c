// @range 0x08805EC4-0x08807070
// @gcc 0x08805EC4-0x08806F6C
// @asm 0x08806F6C-0x08807034
// @gcc 0x08807034-0x08807070
/* libgu of the Sony SDK (GCC; names from the export NIDs): primitives, lighting, texture,
   blending and the other state commands. Every function reaches the current context through the
   libgu globals (%hi/%lo), so all of them stay in the split asm; the C below (NON_MATCHING) writes
   the same GE words, through the context builders of libgu_ctx.c where the original does. */

#ifdef NON_MATCHING /* GCC: the current context is loaded through %hi/%lo */
#include "libgu.h"

void sceGupDrawSprite(GuList *l, int x, int y, int z, int u, int v, int flip, int rot);
void sceGupClear(GuList *l, int flags);
void sceGupDepthRange(GuList *l, int near, int far);
void sceGupDepthOffset(GuList *l, int offset);
void sceGupPatchPrim(GuList *l, int prim);
void sceGupMaterial(GuList *l, int mode, unsigned int color);
void sceGupModelColor(GuList *l, unsigned int emissive, unsigned int ambient, unsigned int diffuse,
                        unsigned int specular);
void sceGupFrontFace(GuList *l, int order);
void sceGupShadeModel(GuList *l, int mode);
void gu_ctx_light(GuList *l, int light, int type, int components, const float *pos);
void sceGupLightColor(GuList *l, int light, int component, unsigned int color);
void sceGupTexMode(GuList *l, int tpsm, int maxmips, int a2, int swizzle);
void sceGupScissor(GuList *l, int x0, int y0, int x1, int y1);

/* relative BASE + address command pair (VADDR 0x01 / IADDR 0x02) */
static void gu_addr(GuList *l, unsigned int cmd, const void *p)
{
    unsigned int a = (unsigned int)p;

    LPUSH((((a & 0xFFFFFFF) >> 24) << 16) | 0x10000000);
    LPUSH((a & 0xFFFFFF) | cmd);
}

static void gu_vertex_setup(GuList *l, int vtype, const void *indices, const void *vertices)
{
    if (vtype != 0) {
        LPUSH((vtype & 0xFFFFFF) | 0x12000000);
    }
    if (indices != 0) {
        gu_addr(l, 0x02000000, indices);
    }
    if (vertices != 0) {
        gu_addr(l, 0x01000000, vertices);
    }
}

/* BBOX test of count vertices; the BJUMP target is patched by sceGuEndObject */
void sceGuBeginObject(int vtype, int count, const void *indices, const void *vertices)
{
    GuList *l = g_Libgu.list;
    unsigned int *p;

    gu_vertex_setup(l, vtype, indices, vertices);
    p = l->cur;
    *p++ = count | 0x07000000;
    l->obj_stack[l->obj_depth++] = p;
    p[0] = 0x10000000;
    p[1] = 0x09000000;
    l->cur = p + 2;
}

void sceGuDrawArray(int prim, int vtype, int count, const void *indices, const void *vertices)
{
    GuList *l = g_Libgu.list;

    gu_vertex_setup(l, vtype, indices, vertices);
    LPUSH((prim & 7) << 16 | count | 0x04000000);
    _sceGuUpdateStallAddr();
}

/* n PRIM commands of the same vertices */
void sceGuDrawArrayN(int prim, int vtype, int count, int n, const void *indices, const void *vertices)
{
    GuList *l = g_Libgu.list;

    gu_vertex_setup(l, vtype, indices, vertices);
    if (n > 0) {
        unsigned int *p = l->cur;

        do {
            *p++ = (prim & 7) << 16 | count | 0x04000000;
        } while (--n);
        l->cur = p;
    }
    _sceGuUpdateStallAddr();
}

void sceGuDrawBezier(int vtype, int ucount, int vcount, const void *indices, const void *vertices)
{
    GuList *l = g_Libgu.list;

    gu_vertex_setup(l, vtype, indices, vertices);
    LPUSH(vcount << 8 | ucount | 0x05000000);
    _sceGuUpdateStallAddr();
}

void sceGuDrawSpline(int vtype, int ucount, int vcount, int uedge, int vedge, const void *indices,
                     const void *vertices)
{
    GuList *l = g_Libgu.list;

    gu_vertex_setup(l, vtype, indices, vertices);
    LPUSH(vedge << 18 | uedge << 16 | vcount << 8 | ucount | 0x06000000);
    _sceGuUpdateStallAddr();
}

/* size of the sprites of sceGuDrawSprite: texture width/height and screen width/height */
void sceGuSpriteMode(int uw, int vh, int xw, int yh)
{
    GuList *l = g_Libgu.list;

    l->pad38[0] = uw;
    l->pad38[1] = vh;
    l->pad38[2] = xw;
    l->pad38[3] = yh;
}

/* one textured sprite at (x, y, z) from (u, v); flip bit 0 mirrors u, bit 1 v; rot 1-3 */
void sceGuDrawSprite(int x, int y, int z, int u, int v, int flip, int rot)
{
    sceGupDrawSprite(g_Libgu.list, x, y, z, u, v, flip, rot);
    _sceGuUpdateStallAddr();
}

/* TRXSBP/TRXSBW/TRXPOS, TRXDBP/TRXDBW/TRXDPOS, TRXSIZE, TRXKICK (32-bit when psm == 3); nothing
   when a coordinate pair passes 1023 */
void sceGuCopyImage(int psm, int sx, int sy, int width, int height, int srcw, void *src, int dx,
                    int dy, int destw, void *dest)
{
    GuList *l = g_Libgu.list;
    int fmt;

    if (((sx + width) | (dx + width)) & 0xFFFFFC00) {
        return;
    }
    fmt = psm == 3;
    LPUSH(((unsigned int)src & 0xFFFFFF) | 0xB2000000);
    LPUSH((((unsigned int)src >> 24) & 0xF) << 16 | srcw | 0xB3000000);
    LPUSH(sy << 10 | sx | 0xEB000000);
    LPUSH(((unsigned int)dest & 0xFFFFFF) | 0xB4000000);
    LPUSH((((unsigned int)dest >> 24) & 0xF) << 16 | destw | 0xB5000000);
    LPUSH(dy << 10 | dx | 0xEC000000);
    LPUSH((height - 1) << 10 | (width - 1) | 0xEE000000);
    LPUSH(fmt | 0xEA000000);
}

/* sceGuClearColor/Stencil/Depth only record the value for sceGuClear */
void sceGuClearColor(unsigned int color)
{
    g_Libgu.list->pad38[4] = color & 0xFFFFFF;
}

void sceGuClearStencil(unsigned int stencil)
{
    g_Libgu.list->pad38[5] = stencil;
}

void sceGuClearDepth(unsigned int depth)
{
    g_Libgu.list->pad38[6] = depth;
}

void sceGuClear(int flags)
{
    sceGupClear(g_Libgu.list, flags);
}

/* sceGuViewport: OFFSETX/Y scale and center (float24) */
void sceGuViewport(int cx, int cy, int width, int height)
{
    unsigned int a = GU_F24((float)(width / 2)) | 0x42000000;
    unsigned int b = GU_F24((float)(-height / 2)) | 0x43000000;
    unsigned int c = GU_F24((float)cx) | 0x45000000;
    unsigned int d = GU_F24((float)cy) | 0x46000000;

    GU_PUSH(a);
    GU_PUSH(b);
    GU_PUSH(c);
    GU_PUSH(d);
}

void sceGuDepthRange(int near, int far)
{
    sceGupDepthRange(g_Libgu.list, near, far);
}

void sceGuDepthOffset(int offset)
{
    sceGupDepthOffset(g_Libgu.list, offset);
}

/* sceGuOffset: OFFSETX/OFFSETY in 1/16 pixel */
void sceGuOffset(int x, int y)
{
    GU_PUSH(x << 4 | 0x4C000000);
    GU_PUSH(y << 4 | 0x4D000000);
}

void sceGuPatchPrim(int prim)
{
    sceGupPatchPrim(g_Libgu.list, prim);
}

/* AMBIENTCOLOR + AMBIENTALPHA */
void sceGuAmbient(unsigned int color)
{
    GU_PUSH((color & 0xFFFFFF) | 0x5C000000);
    GU_PUSH(color >> 24 | 0x5D000000);
}

void sceGuMaterial(int mode, unsigned int color)
{
    sceGupMaterial(g_Libgu.list, mode, color);
}

void sceGuColor(unsigned int color)
{
    GuList *l = g_Libgu.list;

    sceGupMaterial(l, 7, color);
}

/* MATERIALAMBIENT + MATERIALALPHA */
void sceGuAmbientColor(unsigned int color)
{
    GU_PUSH((color & 0xFFFFFF) | 0x55000000);
    GU_PUSH(color >> 24 | 0x58000000);
}

void sceGuModelColor(unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular)
{
    sceGupModelColor(g_Libgu.list, emissive, ambient, diffuse, specular);
}

void sceGuFrontFace(int order)
{
    sceGupFrontFace(g_Libgu.list, order);
}

void sceGuShadeModel(int mode)
{
    sceGupShadeModel(g_Libgu.list, mode);
}

void sceGuLight(int light, int type, int components, const float *pos)
{
    gu_ctx_light(g_Libgu.list, light, type, components, pos);
}

void sceGuLightMode(int mode)
{
    GU_PUSH((mode & 1) | 0x5E000000);
}

/* LCA/LLA/LQA of light n */
void sceGuLightAtt(float atten0, float atten1, float atten2, int light)
{
    unsigned int a, b, c;

    light *= 3;
    a = (unsigned int)(light + 0x7B) << 24 | GU_F24(atten0);
    b = (unsigned int)(light + 0x7C) << 24 | GU_F24(atten1);
    c = (unsigned int)(light + 0x7D) << 24 | GU_F24(atten2);
    GU_PUSH(a);
    GU_PUSH(b);
    GU_PUSH(c);
}

/* SPOTEXP, SPOTCUT and the three LDX/LDY/LDZ direction words of light n */
/* the sceGupPutLightSpot: inline helpers taking the list and the vector by
   pointer, one command built and pushed at a time */
typedef struct {
    float x, y, z;
} GuFVector3;

static inline __attribute__((always_inline)) void gu_command(GuList *l, unsigned int cmd)
{
    *l->cur++ = cmd;
}

static inline __attribute__((always_inline)) void gu_put_light_spot(GuList *l, int n, float s, float c, const GuFVector3 *vec)
{
    gu_command(l, ((0x87U + n) << 24) | GU_F24(s));
    gu_command(l, ((0x8BU + n) << 24) | GU_F24(c));
    gu_command(l, ((0x6FU + n * 3) << 24) | GU_F24(vec->x));
    gu_command(l, ((0x70U + n * 3) << 24) | GU_F24(vec->y));
    gu_command(l, ((0x71U + n * 3) << 24) | GU_F24(vec->z));
}

void sceGuLightSpot(float exponent, float cutoff, int light, const float *direction)
{
    gu_put_light_spot(g_Libgu.list, light, exponent, cutoff, (const GuFVector3 *)direction);
}

void sceGuLightColor(int light, int component, unsigned int color)
{
    sceGupLightColor(g_Libgu.list, light, component, color);
}

void sceGuTexMode(int tpsm, int maxmips, int a2, int swizzle)
{
    sceGupTexMode(g_Libgu.list, tpsm, maxmips, a2, swizzle);
}

void sceGuTexFilter(int min, int mag)
{
    GU_PUSH(mag << 8 | min | 0xC6000000);
}

/* TFUNC with the color-doubling bit kept in the context (+0x60) */
void sceGuTexFunc(int tfx, int tcc)
{
    GuList *l = g_Libgu.list;

    l->pad38[12] = tcc;
    l->pad38[11] = tfx;
    GU_PUSH(l->pad38[10] << 16 | tcc << 8 | tfx | 0xC9000000);
}

void sceGuTexEnvColor(unsigned int color)
{
    GU_PUSH((color & 0xFFFFFF) | 0xCA000000);
}

void sceGuTexWrap(int u, int v)
{
    GU_PUSH(v << 8 | u | 0xC7000000);
}

/* TEXLEVEL: bias * 16 clamped to a signed byte */
void sceGuTexLevelMode(float bias, int mode)
{
    extern const float gu_texlevel_scale; /* 0x088EB114 16.0 */
    int b = (int)(bias * gu_texlevel_scale);

    if (b > 127) {
        b = 127;
    } else if (b < -128) {
        b = -128;
    }
    GU_PUSH((b & 0xFF) << 16 | mode | 0xC8000000);
}

/* TEXMAPMODE: mode and the projection mode kept in the context */
void sceGuTexMapMode(int mode, int a1, int a2)
{
    GuList *l = g_Libgu.list;

    l->pad38[14] = mode & 3;
    GU_PUSH(l->pad38[13] << 8 | (mode & 3) | 0xC0000000);
    GU_PUSH(a2 << 8 | a1 | 0xC1000000);
}

void sceGuTexProjMapMode(int mode)
{
    GuList *l = g_Libgu.list;

    l->pad38[13] = mode & 3;
    GU_PUSH((mode & 3) << 8 | l->pad38[14] | 0xC0000000);
}

void sceGuTexSync(void)
{
    GU_PUSH(0xCC000000);
}

/* floor(log2(v)) as the GE wants it: 31 - clz(v), so 0 gives -1 (the library uses clz) */
static int gu_log2(unsigned int v)
{
#if defined(__mips__) && !defined(__MWERKS__)
    return 31 - __builtin_allegrex_clz(v);
#else
    int n = -1;

    while (v != 0) {
        v >>= 1;
        n++;
    }
    return n;
#endif
}

/* TBP/TBW/TSIZE of mip level n, then TFLUSH */
void sceGuTexImage(int mipmap, int width, int height, int tbw, const void *tbp)
{
    GuList *l = g_Libgu.list;
    unsigned int p = (unsigned int)tbp;
    unsigned int w0 = (unsigned int)(mipmap + 0xA0) << 24 | (p & 0xFFFFFF);
    unsigned int w1 = (unsigned int)(mipmap + 0xA8) << 24 | ((p >> 24) & 0xF) << 16 | tbw;
    int lw = gu_log2(width);
    int lh = gu_log2(height);
    unsigned int w2 = (unsigned int)(mipmap + 0xB8) << 24 | lh << 8 | lw;

    LPUSH(w0);
    LPUSH(w1);
    LPUSH(w2);
    LPUSH(0xCB000000);
}

void sceGuTexOffset(float u, float v)
{
    unsigned int a = GU_F24(u) | 0x4A000000;
    unsigned int b = GU_F24(v) | 0x4B000000;

    GU_PUSH(a);
    GU_PUSH(b);
}

void sceGuTexFlush(void)
{
    GU_PUSH(0xCB000000);
}

void sceGuTexSlope(float slope)
{
    unsigned int w = GU_F24(slope) | 0xD0000000;

    GU_PUSH(w);
}

void sceGuClutMode(int cpsm, int shift, int mask, int a3)
{
    GU_PUSH(a3 << 16 | mask << 8 | shift << 2 | cpsm | 0xC5000000);
}

void sceGuClutLoad(int num_blocks, const void *cbp)
{
    unsigned int p = (unsigned int)cbp;

    GU_PUSH((p & 0xFFFFFF) | 0xB0000000);
    GU_PUSH((((p & 0xFFFFFFF) >> 24) << 16) | 0xB1000000);
    GU_PUSH(num_blocks | 0xC4000000);
}

/* FOGCOLOR, FOG1 = far, FOG2 = 1 / (far - near) (0 when near == far) */
void sceGuFog(float near, float far, unsigned int color)
{
    extern const float gu_one;         /* 0x088EB118 1.0 */
    GuList *l = g_Libgu.list;
    float d = far - near;
    float k;
    unsigned int w0, w1, w2;

    if (d > 0.0f || d < 0.0f) {
        k = gu_one / d;
    } else {
        k = 0.0f;
    }
    w0 = (color & 0xFFFFFF) | 0xCF000000;
    w1 = GU_F24(far) | 0xCD000000;
    w2 = GU_F24(k) | 0xCE000000;
    LPUSH(w0);
    LPUSH(w1);
    LPUSH(w2);
}

void sceGuColorFunc(int func, unsigned int color, unsigned int mask)
{
    GU_PUSH(func | 0xD8000000);
    GU_PUSH((color & 0xFFFFFF) | 0xD9000000);
    GU_PUSH((mask & 0xFFFFFF) | 0xDA000000);
}

void sceGuAlphaFunc(int func, int value, int mask)
{
    GU_PUSH((mask & 0xFF) << 16 | (value & 0xFF) << 8 | func | 0xDB000000);
}

/* sceGuDepthFunc */
void sceGuDepthFunc(int function)
{
    GU_PUSH(function | 0xDE000000);
}

void sceGuDepthMask(int mask)
{
    GU_PUSH(mask | 0xE7000000);
}

void sceGuPixelMask(unsigned int mask)
{
    GU_PUSH((mask & 0xFFFFFF) | 0xE8000000);
    GU_PUSH(mask >> 24 | 0xE9000000);
}

/* sceGuScissor */
void sceGuScissor(int x0, int y0, int x1, int y1)
{
    sceGupScissor(g_Libgu.list, x0, y0, x1, y1);
}

void sceGuStencilFunc(int func, int ref, int mask)
{
    GU_PUSH(mask << 16 | ref << 8 | func | 0xDC000000);
}

void sceGuLogicalOp(int op)
{
    GU_PUSH((op & 0xF) | 0xE6000000);
}

void sceGuStencilOp(int fail, int zfail, int zpass)
{
    GU_PUSH(zpass << 16 | zfail << 8 | fail | 0xDD000000);
}

void sceGuBlendFunc(int op, int src, int dest, unsigned int srcfix, unsigned int destfix)
{
    GU_PUSH(op << 8 | dest << 4 | src | 0xDF000000);
    GU_PUSH((srcfix & 0xFFFFFF) | 0xE0000000);
    GU_PUSH((destfix & 0xFFFFFF) | 0xE1000000);
}

/* a 0xFF000000 word, BOFS = index * 12, then the 4x3 part of the matrix (float24) */
#if defined(__mips__) && !defined(__MWERKS__)
/* PSP (C under NON_MATCHING; 2 words off: the original schedules `sll` before `lui g_Libgu` and `lui 0xFF00` before
   the load of l->cur, round 42). The SDK writes the words as inline asm, like sceGupSetMatrix: per element
   `lui t,0x2B00; lwr t,1(m)` puts the three high bytes of the float under the command byte (float24). */
void sceGuBoneMatrix(int index, const float *m)
{
    GuList *l = g_Libgu.list;
    unsigned int *p = l->cur;

    __asm__ volatile(".set push\n.set noreorder\n"
                     "sw %2,0(%0)\nsw %1,4(%0)\n"
                     "lui $8,0x2b00\nlui $9,0x2b00\nlui $10,0x2b00\nlwr $8,1(%3)\nlwr $9,5(%3)\nlwr $10,9(%3)\nsw $8,8(%0)\nsw $9,12(%0)\nsw $10,16(%0)\n"
                     "lui $8,0x2b00\nlui $9,0x2b00\nlui $10,0x2b00\nlwr $8,17(%3)\nlwr $9,21(%3)\nlwr $10,25(%3)\nsw $8,20(%0)\nsw $9,24(%0)\nsw $10,28(%0)\n"
                     "lui $8,0x2b00\nlui $9,0x2b00\nlui $10,0x2b00\nlwr $8,33(%3)\nlwr $9,37(%3)\nlwr $10,41(%3)\nsw $8,32(%0)\nsw $9,36(%0)\nsw $10,40(%0)\n"
                     "lui $8,0x2b00\nlui $9,0x2b00\nlui $10,0x2b00\nlwr $8,49(%3)\nlwr $9,53(%3)\nlwr $10,57(%3)\nsw $8,44(%0)\nsw $9,48(%0)\nsw $10,52(%0)\n"
                     "addiu %0,%0,56\n.set pop"
                     : "+r"(p) : "r"(index * 12 | 0x2A000000), "r"(0xFF000000), "r"(m) : "$8", "$9", "$10", "memory");
    l->cur = p;
}
#else
void sceGuBoneMatrix(int index, const float *m)
{
    int i;

    GU_PUSH(0xFF000000);
    GU_PUSH(index * 12 | 0x2A000000);
    for (i = 0; i < 4; i++) {
        GU_PUSH(GU_F24(m[i * 4 + 0]) | 0x2B000000);
        GU_PUSH(GU_F24(m[i * 4 + 1]) | 0x2B000000);
        GU_PUSH(GU_F24(m[i * 4 + 2]) | 0x2B000000);
    }
}
#endif

void sceGuMorphWeight(int index, float weight)
{
    GU_PUSH(0xFF000000);
    GU_PUSH((unsigned int)(index + 0x2C) << 24 | GU_F24(weight));
}
#endif
