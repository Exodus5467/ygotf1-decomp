// @range 0x08845AC0-0x0884A9B4
// @data 0x088EE8C4-0x088EEA58
// @asm 0x088469E8-0x08846EA0
/* original file: src\main\ygfont.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was font.c */
/* One translation unit: font.c, font_text.c, font_flags.c and font_tags.c were merged here (round 34) because
   lYgFont_OpBufFlash only matches with lYgFont_SetOneCharaArray as a static function defined earlier in the same file. */
/* Font layer: libfont.prx setup, the 256-slot glyph atlas with LRU replacement, glyph quads,
   size/color state and the UCS-2 line-breaking character classes. Text layout is in font_draw.c. */
#include "psp.h"
#include "region.h"
#include "libc.h"
#include "ehsys.h"
#include "stdarg.h"
#include "font.h"

int EhFile_ReadModule(void *fs, const char *name);
int YgSys_GetSaleZone(void);
void sceCccSetTable(void *a, void *b);
int sceCccSJIStoUTF16(unsigned short *dst, unsigned int n, const char *src);
int vsprintf(char *buf, const char *fmt, va_list ap);
void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_Close(void *list);
void *EhGe_SetRegs(void *list, void *words, int n);
void *EhGe_SetReg1(void *list, unsigned int word);
void *lYgFont_Alloc(void *data, unsigned int size);
void lYgFont_Free(void *data, void *p);
void lYgFont_InitIMMS(void);
int lYgFont_GetStrSizeLocal(FontCtx *f, FontLayout *st, unsigned short *text, int wrap);
void mem_move(void *dst, void *src, unsigned int n);
#if VERSION >= VERSION_US
extern const unsigned char font_half_width[0x2300];
#endif
//   /* .rodata 0x08875760: use font2 for these codes */
extern FontCtx font_ctx_storage;

unsigned int s_dwCharColorList[15] = {
    0x000000, 0x002945, 0x7F9900, 0x6400C4, 0x00EAFF, 0x6600FF, 0xFF8400, 0x0084FF,
    0xA40055, 0x004D0B, 0x0000BB, 0xB00C00, 0x00D957, 0x808080, 0xFFFFFF,
};
FontCtx *lYgFont_pefl = &font_ctx_storage;

/* o modelo de FontNewLibParams (0x088EE904) e "libfont.prx" saem do @data deste arquivo */
int YgFont_Init(void *fs)
{
    int status;
    unsigned int err;
#if VERSION >= VERSION_US
    SceFontStyle style;
#endif
    SceFontInfo info;
    FontNewLibParams params;
    FontCtx *f;
#if VERSION >= VERSION_US
    int best;
#endif

    params = (FontNewLibParams){ 0, 2, 0, lYgFont_Alloc, lYgFont_Free, 0, 0, 0, 0, 0, 0 };
    f = lYgFont_pefl;

    while ((f->module_id = EhFile_ReadModule(fs, "libfont.prx")) <= 0)
        ;
    sceKernelStartModule(f->module_id, 0, 0, &status, 0);
    memset(f, 0, sizeof(FontCtx));
    lYgFont_InitIMMS();
    f->lib = sceFontNewLib(&params, &err);
#if VERSION == VERSION_JP
    f->font = sceFontOpen(f->lib, 0, 0, &err);
#else
    memset(&style, 0, sizeof style);
    style.language = 2;
    style.v = 20.0f;
    style.h = 20.0f;
    style.family = 0;
    style.style = 0;
    best = sceFontFindOptimumFont(f->lib, &style, &err);
    f->font = sceFontOpen(f->lib, 0, 0, &err);
    switch (YgSys_GetSaleZone()) {
    case 0:
    case 1:
        f->font2 = f->font;
        break;
    default:
        f->font2 = sceFontOpen(f->lib, best, 0, &err);
        break;
    }
#endif
    err = sceFontGetFontInfo(f->font, &info);
    f->max_glyph_w = info.max_glyph_w_i;
    f->line_h = info.max_glyph_h_i;
    f->baseline = info.max_ascender_i + 0x40;
    YgFont_InitConvert();
    err = sceFontSetAltCharacterCode(f->lib, FONT_ALT_CHAR);
    f->layer = -1;
    f->count = 0;
    f->lru_tail = 0xFFFF;
    f->lru_head = 0xFFFF;
    f->color = 0xFFFFFFFF;
    f->size_x = 20;
    f->size_y = 20;
    return 1;
}

void YgFont_InitConvert(void)
{
    sceCccSetTable(0, 0);
}

int YgFont_ConvertSJIStoUTF16(unsigned short *dst, unsigned int n, const char *src)
{
    return sceCccSJIStoUTF16(dst, n, src);
}

int YgFont_SetPckt(char layer)
{
    char old = lYgFont_pefl->layer;

    lYgFont_pefl->layer = layer;
    return old;
}

/* Draws tag-free UCS-2 text at (x, y) in 26.6, wrapping at xmax back to x0; returns x << 16 | y. */
unsigned int YgFont_RectPrintRaw64(int x, int y, int x0, int xmax, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    SceFontGlyphImage img;
    unsigned short c;
    int began = 0;
    unsigned int slot;
    int adv;

    img.pixel_format = 0;
    img.buf_w = 32;
    img.buf_h = 32;
    img.bytes_per_line = 16;
    img.pad = 0;
    while ((c = *text++) != 0) {
        if (c >= 0x20) {
            slot = lYgFont_GetAndSetCharCodeInChache(&img, c);
            if (!began) {
                began = 1;
                lYgFont_PreDraw(f->layer);
            }
            adv = f->slots[slot].advance * f->size_x / 20;
            if (x + adv > xmax) {
                y += f->line_h * f->size_y / 20;
                x = x0;
            }
            lYgFont_DrawOneChara(x, y, slot);
            x += adv;
        } else {
            switch (c) {
            case '\n':
                y += f->line_h * f->size_y / 20;
                x = x0;
                break;
            }
        }
    }
    if (began)
        lYgFont_PostDraw();
    return (x & 0xFFFF) << 16 | (y & 0xFFFF);
}

void YgFont_Printf(int x, int y, const char *fmt, ...)
{
    char buf[1024];
    unsigned short wbuf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    memset(wbuf, 0, sizeof wbuf);
    YgFont_ConvertSJIStoUTF16(wbuf, 0x800, buf);
    YgFont_RectPrintRaw64(x << 6, y << 6, 0, 480 << 6, wbuf);
}

void YgFont_RectPrintf(int x, int y, int x0, int xmax, const char *fmt, ...)
{
    char buf[1024];
    unsigned short wbuf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    memset(wbuf, 0, sizeof wbuf);
    YgFont_ConvertSJIStoUTF16(wbuf, 0x800, buf);
    YgFont_RectPrintRaw64(x << 6, y << 6, x0 << 6, xmax << 6, wbuf);
}

void YgFont_Printf64(int x, int y, const char *fmt, ...)
{
    char buf[1024];
    unsigned short wbuf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    memset(wbuf, 0, sizeof wbuf);
    YgFont_ConvertSJIStoUTF16(wbuf, 0x800, buf);
    YgFont_RectPrintRaw64(x, y, 0, 480, wbuf);
}

void YgFont_RectPrintf64(int x, int y, int x0, int xmax, const char *fmt, ...)
{
    char buf[1024];
    unsigned short wbuf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    memset(wbuf, 0, sizeof wbuf);
    YgFont_ConvertSJIStoUTF16(wbuf, 0x800, buf);
    YgFont_RectPrintRaw64(x, y, x0, xmax, wbuf);
}

/* Binary search in the sorted index: slot of `code`, or 0x100 + insertion position. */
int lYgFont_SearchCharCode(unsigned short code)
{
    FontCtx *f = lYgFont_pefl;
    int lo = 0;
    int hi = f->count + 1;
    int mid = hi / 2;
    int c = code;

    while (lo < mid) {
        int i = mid - 1;
        if (f->index[i].code < c)
            lo = mid;
        else if (c < f->index[i].code)
            hi = mid;
        else
            break;
        mid = (lo + hi) / 2;
    }
    if (lo >= mid)
        mid += 0x100;
    else
        mid--;
    return mid;
}

void lYgFont_PreDraw(int layer)
{
    FontCtx *f = lYgFont_pefl;

    f->dl = EhPckt_Open(layer, 0);
    f->dl = lYgFont_DrawSetting(f->dl, f->color);
}

void lYgFont_PostDraw(void)
{
    EhPckt_Close(EhGe_SetReg1(lYgFont_pefl->dl, 0x13000000));
}

/* GE commands of one glyph quad: 2 vertices (u16 uv, float xyz) drawn with the atlas texture */
/* lido por um ponteiro const: assim a cópia sai em lwc1/swc1 como no original (definido como const iria para a .rodata) */
GlyphCmds glyph_cmds_template = { 0x14000000, 0x0100000C, 0x0800002C, { 0x00010001, 0, 0, 0 }, { 0x00150015, 0, 0, 0 }, 0x04060002 };

/* Emits a 2-vertex textured quad for atlas cell `slot` at (x, y) in 26.6. */
void lYgFont_DrawOneChara(int x, int y, int slot)
{
    FontCtx *f = lYgFont_pefl;
    int u = (slot % 16) * 32 + 1;
    int v = (slot / 16) * 32 + 1;
    GlyphCmds cmds;
    unsigned int *q;
    float fx, fy;

    cmds = *(const GlyphCmds *)&glyph_cmds_template;
    q = (unsigned int *)((char *)f->dl + 12);
    f->dl = EhGe_SetRegs(f->dl, &cmds, 12);
    fx = (float)x * 0.015625f - (float)(f->size_x * 7) / 20.0f;
    fy = (float)y * 0.015625f - (float)(f->size_y * 7) / 20.0f;
    q[0] = (v & 0xFFFF) << 16 | (u & 0xFFFF);
    ((float *)q)[1] = fx;
    ((float *)q)[2] = fy;
    fx += (float)(unsigned int)f->size_x * 28.0f / 20.0f;
    fy += (float)(unsigned int)f->size_y * 28.0f / 20.0f;
    q[4] = ((v + 28) & 0xFFFF) << 16 | ((u + 28) & 0xFFFF);
    ((float *)q)[5] = fx;
    ((float *)q)[6] = fy;
}

/* Same quad written as two 16-byte vertices (u16 uv, float xyz) into v. `static`: lYgFont_OpBufFlash (same translation
   unit) keeps v0 across its calls, which mwcc only does for a static callee whose register use it has seen. */
static void lYgFont_SetOneCharaArray(short *v, int x, int y, int slot)
{
    FontCtx *f = lYgFont_pefl;
    unsigned short u = (slot % 16) * 32 + 1;
    unsigned short vv = (slot / 16) * 32 + 1;
    float fx, fy;

    v[0] = u;
    v[1] = vv;
    v[8] = u + 28;
    v[9] = vv + 28;
    fx = (float)x * 0.015625f - (float)(f->size_x * 7) / 20.0f;
    fy = (float)y * 0.015625f - (float)(f->size_y * 7) / 20.0f;
    *(float *)(v + 2) = fx;
    *(float *)(v + 4) = fy;
    *(int *)(v + 6) = 0;
    *(float *)(v + 10) = fx + (float)(unsigned int)f->size_x * 28.0f / 20.0f;
    *(float *)(v + 12) = fy + (float)(unsigned int)f->size_y * 28.0f / 20.0f;
    *(int *)(v + 14) = 0;
}

void YgFont_SetSize(int w, int h)
{
    FontCtx *f = lYgFont_pefl;

    f->size_x = w;
    f->size_y = h;
}

void YgFont_GetSize(unsigned char *w, unsigned char *h)
{
    FontCtx *f = lYgFont_pefl;

    *w = f->size_x;
    *h = f->size_y;
}

unsigned int YgFont_SetDefaultColor(unsigned int c)
{
    FontCtx *f = lYgFont_pefl;

    f->color = c;
    f->color2 = lYgFont_CalcShadowColor(c);
    return c;
}

unsigned int YgFont_GetDefaultColor(void)
{
    return lYgFont_pefl->color;
}

/* Width in 26.6 of a UCS-2 string laid out without limits. */
int YgFont_GetStrWidth(unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    FontLayout st;

    memset(&st, 0, sizeof st);
    st.xmax = 0x7FFFFFFF;
    st.cur_size_x = f->size_x;
    st.size_x = f->size_x;
    st.cur_size_y = f->size_y;
    st.size_y = f->size_y;
    return lYgFont_GetStrSizeLocal(f, &st, text, 0);
}

int YgFont_GetStrHeight(void)
{
    FontCtx *f = lYgFont_pefl;
    int h;

    if (f == 0)
        return 0;
    h = f->line_h * f->size_y / 20;
    if (f->flags & 0x8000)
        h += 0x1C0;
    return h;
}

#ifdef NON_MATCHING
/* Returns the atlas slot of `code`, rendering it with sceFont into the least recently used slot
   when absent; keeps the sorted index and the LRU list up to date. */
/* Fica em asm (55 palavras): forma igual, só f e font com s1/s5 trocados (e por isso os $s do laço de
   cópia deslocados). `code` é u16 que o original nunca mascara na entrada: os chamadores passam o
   registrador cru e lYgFont_SearchCharCode/sceFontGetChar* recebem u16 (com `unsigned int` neles o mwcc
   mascarava code uma vez na entrada: 302 palavras). Testados sem efeito na troca: ordem/tipos das
   declarações, font no bloco do if, f vinda de cópia, helpers inline (corpo inteiro, LRU), i = pos,
   pragmas opt_*. */
unsigned int lYgFont_GetAndSetCharCodeInChache(SceFontGlyphImage *img, unsigned short code)
{
    FontCtx *f = lYgFont_pefl;
    int i = lYgFont_SearchCharCode(code);
    int font = f->font;
    int slot;
    int pos;
    int evict;
    SceFontCharInfo ci;
    unsigned char bitmap[0x200] __attribute__((aligned(8)));
    unsigned char *src, *dst;
    int k;

    if (i >= 0x100) {
        pos = i - 0x100;
        slot = f->count;
        if (slot == 0x100) {
            evict = lYgFont_SearchCharCode(f->slots[f->lru_head].code);
            if (pos < evict) {
                mem_move(&f->index[pos + 1], &f->index[pos], (evict - pos) * 4);
            } else if (evict < pos) {
                pos--;
                if (pos != evict)
                    mem_move(&f->index[evict], &f->index[evict + 1], (pos - evict) * 4);
            }
            slot = f->lru_head;
            f->lru_head = f->slots[slot].next;
            f->slots[f->lru_head].prev = 0xFFFF;
            f->count--;
        } else if (slot != 0) {
            if (slot != pos)
                mem_move(&f->index[pos + 1], &f->index[pos], (slot - pos) * 4);
        } else {
            f->lru_head = 0;
        }
        f->slots[slot].code = code;
        f->index[pos].code = code;
        f->index[pos].slot = slot;
#if VERSION >= VERSION_US
        if (code < 0x2300 && font_half_width[code] != 0)
            font = f->font2;
#endif
        sceFontGetCharInfo(font, code, &ci);
        f->slots[slot].advance = ci.advance_h;
        memset(bitmap, 0, sizeof bitmap);
        img->x64 = 0x200;
        img->y64 = 0x200;
        img->x64 += ci.bitmap_left * 64;
        img->y64 += f->baseline - ci.bitmap_top * 64;
        img->buffer = bitmap;
        sceFontGetCharGlyphImage(font, code, img);
        src = bitmap;
        dst = f->atlas + slot / 16 * 0x2000 + slot % 16 * 0x80;
        for (k = 0; k < 4; k++) {
            memcpy(dst, src, 0x80);
            src += 0x80;
            dst += 0x800;
        }
        f->count++;
    } else {
        slot = f->index[i].slot;
        if (slot != f->lru_tail) {
            if (slot == f->lru_head)
                f->lru_head = f->slots[slot].next;
            else
                f->slots[f->slots[slot].prev].next = f->slots[slot].next;
            f->slots[f->slots[slot].next].prev = f->slots[slot].prev;
        }
    }
    if (f->lru_tail != slot) {
        if (f->lru_tail != 0xFFFF)
            f->slots[f->lru_tail].next = slot;
        f->slots[slot].prev = f->lru_tail;
        f->slots[slot].next = 0xFFFF;
        f->lru_tail = slot;
    }
    return slot;
}
#endif

/* 0: breakable/space, 1: punctuation that may end a line, 2: opening quote, -1: other. */
static int lYgFont_ThisCodeSeparate(unsigned short c)
{
    int r;

    if (c < 0x20) {
        r = 0;
    } else {
        switch (c) {
        case ' ':
            r = 0;
            break;
        case '!':
#if VERSION >= VERSION_US
        case ',':
#endif
        case '.':
        case '/':
        case ':':
        case ';':
        case '?':
            r = 1;
            break;
#if VERSION >= VERSION_US
        case '"':
        case 0x201C:
            r = 2;
            break;
#endif
        default:
            r = -1;
            break;
        }
    }
    return r;
}

/* sorted lists: characters that cannot start / end a line */
unsigned short wc_nostart[47] = {
    0x0029, 0x005D, 0x007D, 0x2026, 0x3001, 0x3002, 0x3009, 0x300B, 0x300D, 0x300F, 0x3011, 0x3015,
    0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087, 0x308E, 0x30A1, 0x30A3,
    0x30A5, 0x30A7, 0x30A9, 0x30C3, 0x30E3, 0x30E5, 0x30E7, 0x30EE, 0x30F5, 0x30F6, 0x30FB, 0x30FC,
    0xFF01, 0xFF05, 0xFF06, 0xFF09, 0xFF0C, 0xFF0D, 0xFF0E, 0xFF0F, 0xFF1A, 0xFF1F, 0xFF5E,
};
unsigned short s_wLineBottomTaboo[10] = {
    0x0028, 0x005B, 0x007B, 0x2018, 0x201C, 0x300C, 0x300E, 0x3010, 0x3014, 0xFF08,
};

int lYgFont_IsThisRequireToBeTop(unsigned short c)
{
    return !lYgFont_BinarySearch(c, wc_nostart, 47);
}

int lYgFont_IsThisRequireToBeBottom(unsigned short c)
{
    return !lYgFont_BinarySearch(c, s_wLineBottomTaboo, 10);
}

int lYgFont_BinarySearch(unsigned short c, const unsigned short *table, int n)
{
    int lo = 0;
    int hi = n - 1;
    int mid;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (c == table[mid])
            return 1;
        if (table[mid] < c)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return 0;
}

/* ---- text layout (was font_text.c) ---- */
/* UCS-2 text layout and drawing. A FontLayout carries the pen; lYgFont_PrintLine64Local consumes one
   line into FontCtx.cmds (glyphs, size and color changes, ruby) and lYgFont_OpBufFlash draws it. */

int YgSys_wcslen(const unsigned short *s);
int YgSys_wcsfind(const unsigned short *s, unsigned short c);
unsigned short YgSys_toupper(int c);
int YgSys_islower(int c);

/* Draws `text` at (x, y) in 26.6 inside width w (26.6), one line, breaking words that do not fit.
   Returns the number of characters consumed. */
int YgFont_PrintLine64(int x, int y, int w, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    unsigned short *p = text;
    int n = 0;
    FontLayout st, saved;
    void *dl;
    unsigned int color, color2;
    int r;

    if (w < 0)
        return 0;
    dl = f->dl;
    if (f->saved_dl == 0)
        lYgFont_PreDraw(f->layer);
    else
        f->dl = f->saved_dl;
    memset(&st, 0, sizeof st);
    st.xmax = x + w;
    st.y = y;
    st.x = x;
    st.size_x = st.cur_size_x = f->size_x;
    st.size_y = st.cur_size_y = f->size_y;
    st.color = f->color;
    st.color2 = f->color2;
    st.max_glyphs = -1;
    if (f->flags & 4)
        st.xmax = x + w - 0x40;
    if (f->flags & 0x8000) {
        st.y += 0x1C0;
        st.ruby_xmax = st.xmax;
    }
    color = st.color;
    color2 = st.color2;
    memcpy(&saved, &st, sizeof st);
    r = lYgFont_PrintLine64Local(f, &st, text, 0);
    while (r < 0) {
        lYgFont_OpBufFlash(f, &saved);
        p += st.consumed;
        n += st.consumed;
        st.consumed = 0;
        if (p == text)
            break;
        st.nglyphs = saved.nglyphs;
        memcpy(&saved, &st, sizeof st);
        r = lYgFont_PrintLine64Local(f, &st, p, 0);
    }
    lYgFont_OpBufFlash(f, &saved);
    n += st.consumed;
    if (f->saved_dl == 0) {
        lYgFont_PostDraw();
    } else {
        f->saved_dl = f->dl;
        f->dl = dl;
    }
    if (f->flags & 0x8000)
        st.y -= 0x1C0;
    f->cursor_x = st.x;
    f->cursor_y = f->unk50c3c + (st.y + f->line_h * st.size_y / 20);
    f->color = color;
    f->color2 = color2;
    f->size_x = st.size_x;
    f->size_y = st.size_y;
    return n;
}

/* Draws word-wrapped text in the w x h box (26.6); at most max_glyphs glyphs (-1 = all).
   Returns the number of characters consumed. */
int YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, int max_glyphs)
{
    FontCtx *f = lYgFont_pefl;
    int bottom = y + h;      /* lowest baseline allowed, 26.6 */
    unsigned short *p = text;
    int n = 0;
    FontLayout st, saved;
    void *dl;
    unsigned int color, color2;
    int line_h, step, lh;
    unsigned short flags;
    int more;                /* another line still fits below this one */
    int r;

    if (w < 0)
        return 0;
    dl = f->dl;
    if (f->saved_dl == 0)
        lYgFont_PreDraw(f->layer);
    else
        f->dl = f->saved_dl;
    memset(&st, 0, sizeof st);
    st.xmax = x + w;
    st.y = y;
    st.x = x;
    st.size_x = st.cur_size_x = f->size_x;
    st.cur_size_y = st.size_y = f->size_y;
    color = f->color;
    st.color = color;
    color2 = f->color2;
    st.max_glyphs = max_glyphs;
    st.flags |= 8;
    st.color2 = color2;
    lh = f->line_h * (int)st.size_y / 20;
    flags = f->flags;
    step = lh;
    if (flags & 4)
        step = lh + 0x40;
    line_h = f->unk50c3c + lh;
    if (flags & 4)
        st.xmax -= 0x40;
    if (f->flags & 0x8000) {
        st.line_x0 = x;
        st.y += 0x1C0;
        line_h += 0x1C0;
        st.ruby_xmax = st.xmax;
        st.line_h = line_h;
    }
    memcpy(&saved, &st, sizeof st);
    while (st.y + step <= bottom) {
        more = 1;
        if (step + (st.y + line_h) > bottom)
            more = 0;
        r = lYgFont_PrintLine64Local(f, &st, p, more);
        n += st.consumed;
        p += st.consumed;
        st.consumed = 0;
        if (p == text)
            break;
        if (r < 0) {
            lYgFont_OpBufFlash(f, &saved);
            memcpy(&saved, &st, sizeof st);
        } else {
            if (r != 1)
                break;
            if ((f->flags & 0x8000) && (st.flags & 2) && st.ruby_x + (int)(st.ruby_pad / 2u) >= st.x) {
                st.ruby_x = x + (int)(st.ruby_w / 2u);
                st.ruby_y = st.y + line_h - 0x1C0;
            }
            if (f->flags & 8) {
                while (*p == ' ')
                    p++;
            }
            st.x = x;
            st.y += line_h;
        }
    }
    lYgFont_OpBufFlash(f, &saved);
    if (f->saved_dl == 0) {
        lYgFont_PostDraw();
    } else {
        f->saved_dl = f->dl;
        f->dl = dl;
    }
    if (f->flags & 0x8000)
        st.y -= 0x1C0;
    f->cursor_x = st.x;
    f->cursor_y = st.y + line_h;
    f->color = color;
    f->color2 = color2;
    f->size_x = st.size_x;
    f->size_y = st.size_y;
    return n;
}

/* Lays out one line of UCS-2 text into f->cmds. Tags: $R...(ruby) $f $F (lower/upper small caps)
   $Cn (color) $$ (literal). Returns 0 at end of text, 1 at a line break (when `wrap`),
   2 when max_glyphs is reached, -1 when the command buffer is full. */
int lYgFont_PrintLine64Local(FontCtx *f, FontLayout *st, unsigned short *text, int wrap)
{
    SceFontGlyphImage img;
    FontCmd cmd;
    int r = 0;
    unsigned short *p, *end;
    unsigned short c;
    unsigned short pad;
#if VERSION >= VERSION_US
    int pending = 0;
#endif
    int slot, adv, extra, w, yoff;
    unsigned char sx, sy;
    unsigned short n;

    img.buf_w = 32;
    img.buf_h = 32;
    img.bytes_per_line = 16;
    img.pixel_format = 0;
    img.pad = 0;
    p = (unsigned short *)text; /* o cast redundante impede a propagação da cópia (move s3,a2 do original) */
    end = p;
    while ((c = *p++) != 0) {
        pad = 0;
        if (!(st->flags & 0x20) && c == '$') {
            {
                unsigned char *d = (unsigned char *)&cmd;
                int k = sizeof cmd;

                if (d)
                    do {
                        *d++ = 0;
                    } while (--k);
            }
            p = lYgFont_GetCommand(f, st, &cmd, p);
            end = p;
            if ((unsigned short)cmd.kind != 0) {
                memcpy(&f->cmds[f->ncmds++], &cmd, sizeof cmd);
                if (f->ncmds >= 0x100) {
                    r = -1;
                    goto out;
                }
            }
            continue;
        }
        if ((f->flags & 0x8000) && (st->flags & 2))
            pad = st->ruby_pad >> 1;
        if ((st->flags & 2) && c == '(') {
            if (f->flags & 0x8000) {
                if (f->ncmds >= 230) {
                    p = end;
                    r = -1;
                    goto out;
                }
                f->cmds[f->ncmds].kind = 4;
                f->ncmds++;
                p = lYgFont_PrintRuby(f, st, p);
                f->cmds[f->ncmds].kind = 5;
                f->ncmds++;
                if (st->ruby_y + 0x1C0 == st->y && st->x < st->ruby_x)
                    st->x = st->ruby_x;
            } else {
                w = YgSys_wcsfind(p, ')');
                if (w >= 0)
                    p += w + 1;
                else
                    p += 1;
            }
            st->flags &= ~2;
            end = p;
            continue;
        }
        if ((f->flags & 0x4000) || *(unsigned char *)&st->force_upper != 0) {
            if (YgSys_islower(c)) {
                n = YgSys_toupper(c);
                if (!(st->flags & 0x10)) {
                    sx = st->size_x * 10 / 12;
                    sy = st->size_y * 10 / 12;
                    f->cmds[f->ncmds].kind = 2;
                    f->cmds[f->ncmds].a = sx;
                    f->cmds[f->ncmds].b = sy;
                    f->ncmds++;
                    st->flags |= 0x10;
                    st->cur_size_x = sx;
                    st->cur_size_y = sy;
                    st->yoff = f->line_h * (f->size_y - sy) / 20 + VER(f->unk50c3c, -0x20);
                }
                c = n;
            } else if (st->flags & 0x10) {
                f->cmds[f->ncmds].kind = 2;
                f->cmds[f->ncmds].a = st->size_x;
                f->cmds[f->ncmds].b = st->size_y;
                f->ncmds++;
                st->flags &= ~0x10;
                st->cur_size_x = st->size_x;
                st->cur_size_y = st->size_y;
                st->yoff = 0;
            }
        }
        if (c >= 0x20) {
            slot = lYgFont_GetAndSetCharCodeInChache(&img, c);
            adv = f->slots[slot].advance * st->cur_size_x / 20;
            yoff = st->yoff;
            st->x += pad;
            extra = 0;
            if (f->flags & 1)
                extra = lYgFont_GetNextStringNoTaboo(f, st, &img, p - 1, wrap);
            if (f->flags & 8) {
#if VERSION == VERSION_JP
                if (lYgFont_ThisCodeSeparate(c) >= 0)
                    extra = lYgFont_GetWordWidth(f, st, &img, p);
#else
                w = lYgFont_ThisCodeSeparate(c);
                if (pending) {
                    extra = lYgFont_GetWordWidth(f, st, &img, p);
                    pending = 0;
                } else if (w == 1) {
                    n = lYgFont_GetNextChar(f, p, 0);
                    if (lYgFont_ThisCodeSeparate(n) > 0)
                        extra = lYgFont_GetWordWidth(f, st, &img, p);
                    else
                        pending = 1;
                } else if (w == 0 || w == 2) {
                    extra = lYgFont_GetWordWidth(f, st, &img, p);
                }
#endif
            }
            w = st->x + pad + adv + extra;
            if (st->xmax < w) {
                p = end;
                if (wrap != 0)
                    r = 1;
                goto out;
            }
            if (st->max_glyphs < 0 || st->nglyphs < st->max_glyphs) {
                f->cmds[f->ncmds].kind = 1;
                f->cmds[f->ncmds].a = st->x;
                f->cmds[f->ncmds].b = st->y + yoff;
                f->cmds[f->ncmds].c = slot;
                if (st->flags & 0x20)
                    st->flags &= ~0x20;
                st->nglyphs++;
            } else {
                r = 2;
                goto out;
            }
            st->x += adv + pad;
            f->ncmds++;
            if (f->ncmds >= 0x100) {
                r = -1;
                goto out;
            }
        } else if (c == '\n') {
            if (wrap != 0)
                r = 1;
            goto out;
        } else switch (c) {
        case '\r':
            break;
        case '\t':
            st->x += f->max_glyph_w * 4;
            break;
        }
        end = p;
    }
out:
    if ((st->flags & 2) && r >= 0)
        st->ruby_xmax = st->x;
    st->consumed = p - text;
    return r;
}


/* Single-line draw that shrinks the font until the text fits in w (26.6). */
int YgFont_PrintLineFit64(int x, int y, int w, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    int k = 1;          /* size step */
    int limit;          /* width to fit, 26.6 */
    int r;
    unsigned char sx, sy;
    int tw;
    unsigned short flags;
    unsigned int scaled;

    if (w < 0)
        return 0;
    if (text == 0 || *text == 0)
        return 0;
    YgFont_GetSize(&sx, &sy);
    tw = YgFont_GetStrWidth(text);
    if (tw <= 0)
        return 0;
    flags = f->flags;
    limit = w;
    if (flags & 4)
        limit = w - 0x40;
    if (flags & 0x8000 || flags & 0x4000) {
        for (; tw > limit; k++) {
            if ((int)sx < k + 6)
                break;
            YgFont_SetSize(sx - k, sy);
            tw = YgFont_GetStrWidth(text);
        }
    } else {
        if (limit < tw) {
            do {
                if ((int)sx < k + 6)
                    break;
                scaled = sx - k;
                k++;
            } while (tw * (int)scaled / (int)sx > limit);
        }
        YgFont_SetSize(sx - k + 1, sy);
    }
    r = YgFont_PrintLine64(x, y, w, text);
    YgFont_SetSize(sx, sy);
    return r;
}

/* Font width (percent / 5) that makes `text` fit in w (26.6): the current width when it already
   fits, 0 for no text. The font size is restored afterwards. */
int YgFont_GetFontSizeFit64(int w, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    unsigned char sx, sy, rx, ry;
    int tw, k;
    unsigned short gw, n;

    if (w < 0)
        return 0;
    if (text == 0 || *text == 0)
        return 0;
    YgFont_GetSize(&sx, &sy);
    tw = YgFont_GetStrWidth(text);
    if (tw <= 0)
        return sx;
    if (tw + 0x40 <= w)
        return sx;
    if (w < tw + 0x40) {
        gw = f->max_glyph_w / 20;
        n = YgSys_wcslen(text);
        k = (tw + 0x40 - w) / n / gw;
        k = k - 1;
        if ((int)sx < k + 6)
            k = sx - 6;
        for (; tw + 0x40 > w; k++) {
            if ((int)sx < k + 6)
                break;
            YgFont_SetSize(sx - k, sy);
            tw = YgFont_GetStrWidth(text);
        }
    }
    YgFont_GetSize(&rx, &ry);
    YgFont_SetSize(sx, sy);
    return rx;
}

/* Lays out `text` word-wrapped in a w x h box without drawing; returns width << 16 | height. */
unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    FontLayout st;
    int lw;
    unsigned short *p = text;
    int best = 0;       /* widest line */
    int line_h;
    int step;
    int more;           /* another line still fits below this one */
    unsigned short flags;
    int lh;             /* line height, 26.6 */

    if (w < 0)
        return 0;
    if (text == 0)
        return 0;
    memset(&st, 0, sizeof st);
    st.xmax = w;
    st.size_x = st.cur_size_x = f->size_x;
    st.size_y = st.cur_size_y = f->size_y;
    st.flags |= 8;
    lh = f->line_h * (int)f->size_y / 20;
    flags = f->flags;
    step = lh;
    if (flags & 4)
        step = lh + 0x40;
    line_h = f->unk50c3c + lh;
    if (flags & 4)
        st.xmax -= 0x40;
    if (f->flags & 0x8000) {
        st.line_x0 = 0;
        st.y += 0x1C0;
        line_h += 0x1C0;
        st.ruby_xmax = st.xmax;
        st.line_h = line_h;
    }
    while (st.y + step < h) {
        more = 1;
        if (step + (st.y + line_h) >= h)
            more = 0;
        lw = lYgFont_GetStrSizeLocal(f, &st, p, more);
        if (best < lw)
            best = lw;
        p += st.consumed;
        st.consumed = 0;
        if (p == text || p[-1] == 0 || !more)
            break;
        if (f->flags & 8) {
            while (*p == ' ')
                p++;
            if (*p == 0)
                break;
        }
        st.x = 0;
        st.y += line_h;
    }
    if (f->flags & 4)
        best += 0x40;
    return (best & 0xFFFF) << 16 | ((st.y + step) & 0xFFFF);
}

/* Height in 26.6 of `text` word-wrapped at width w. */
int YgFont_GetStrBoxHeight(int w, unsigned short *text)
{
    FontCtx *f = lYgFont_pefl;
    FontLayout st;
    int lw;
    unsigned short *p = text;
    int best = 0;       /* widest line; computed but not returned */
    int line_h;
    int step;
    unsigned short flags;
    int h;              /* line height, 26.6 */

    if (w < 0)
        return 0;
    if (text == 0)
        return 0;
    memset(&st, 0, sizeof st);
    st.xmax = w;
    st.size_x = st.cur_size_x = f->size_x;
    st.size_y = st.cur_size_y = f->size_y;
    st.flags |= 8;
    h = f->line_h * (int)f->size_y / 20;
    flags = f->flags;
    step = h;
    if (flags & 4)
        step = h + 0x40;
    line_h = f->unk50c3c + h;
    if (flags & 4)
        st.xmax -= 0x40;
    if (f->flags & 0x8000) {
        st.line_x0 = 0;
        st.y += 0x1C0;
        line_h += 0x1C0;
        st.ruby_xmax = st.xmax;
        st.line_h = line_h;
    }
    for (;;) {
        lw = lYgFont_GetStrSizeLocal(f, &st, p, 1);
        if (best < lw)
            best = lw;
        p += st.consumed;
        st.consumed = 0;
        if (p == text || p[-1] == 0)
            break;
        if (f->flags & 8) {
            while (*p == ' ')
                p++;
            if (*p == 0)
                break;
        }
        st.x = 0;
        st.y += line_h;
    }
    return st.y + step;
}

/* Measures one line of text with the same rules as lYgFont_PrintLine64Local but emits no commands.
   Returns the pen x after the text (26.6). */
int lYgFont_GetStrSizeLocal(FontCtx *f, FontLayout *st, unsigned short *text, int wrap)
{
    SceFontGlyphImage img;
    FontCmd cmd;
    unsigned short *p, *end;
    unsigned short c;
    unsigned short pad;
#if VERSION >= VERSION_US
    int pending = 0;
#endif
    int slot, adv, extra, w, sx, sy;
    unsigned short n;

    img.buf_w = 32;
    img.buf_h = 32;
    img.bytes_per_line = 16;
    img.pixel_format = 0;
    img.pad = 0;
    if (text == 0)
        return 0;
    p = (unsigned short *)text; /* o cast redundante impede a propagação da cópia (move s3,a2 do original) */
    end = p;
    while ((c = *p++) != 0) {
        pad = 0;
        if (!(st->flags & 0x20) && c == '$') {
            p = lYgFont_GetCommand(f, st, &cmd, p);
            end = p;
            continue;
        } else {
            if ((f->flags & 0x8000) && (st->flags & 2))
                pad = st->ruby_pad >> 1;
            if ((st->flags & 2) && c == '(') {
                if (f->flags & 0x8000) {
                    p = lYgFont_GetRubyStrWidth(f, st, p);
                    if (st->ruby_y + 0x1C0 == st->y && st->x < st->ruby_x)
                        st->x = st->ruby_x;
                } else {
                    w = YgSys_wcsfind(p, ')');
                    if (w >= 0)
                        p += w + 1;
                    else
                        p += 1;
                }
                st->flags &= ~2;
                end = p;
                continue;
            } else {
                if ((f->flags & 0x4000) || *(unsigned char *)&st->force_upper != 0) {
                    if (YgSys_islower(c)) {
                        n = YgSys_toupper(c);
                        if (!(st->flags & 0x10)) {
                            sx = st->size_x * 10 / 12;
                            sy = st->size_y * 10 / 12;
                            st->flags |= 0x10;
                            st->cur_size_x = sx;
                            st->cur_size_y = sy;
                            st->yoff = f->line_h * (f->size_y - (sy & 0xFF)) / 20 + VER(f->unk50c3c, -0x20);
                        }
                        c = n;
                    } else if (st->flags & 0x10) {
                        st->flags &= ~0x10;
                        st->cur_size_x = st->size_x;
                        st->cur_size_y = st->size_y;
                        st->yoff = 0;
                    }
                }
                if (c >= 0x20) {
                    slot = lYgFont_GetAndSetCharCodeInChache(&img, c);
                    adv = f->slots[slot].advance * st->cur_size_x / 20;
                    st->x += pad;
                    extra = 0;
                    if (f->flags & 1)
                        extra = lYgFont_GetNextStringNoTaboo(f, st, &img, p - 1, wrap);
                    if (f->flags & 8) {
#if VERSION == VERSION_JP
                        if (lYgFont_ThisCodeSeparate(c) >= 0)
                            extra = lYgFont_GetWordWidth(f, st, &img, p);
#else
                        w = lYgFont_ThisCodeSeparate(c);
                        if (pending) {
                            extra = lYgFont_GetWordWidth(f, st, &img, p);
                            pending = 0;
                        } else if (w == 1) {
                            n = lYgFont_GetNextChar(f, p, 0);
                            if (lYgFont_ThisCodeSeparate(n) > 0)
                                extra = lYgFont_GetWordWidth(f, st, &img, p);
                            else
                                pending = 1;
                        } else if (w == 0 || w == 2) {
                            extra = lYgFont_GetWordWidth(f, st, &img, p);
                        }
#endif
                    }
                    w = st->x + pad + adv + extra;
                    if (st->xmax < w) {
                        p = end;
                        break;
                    }
                    st->x += adv + pad;
                    if (st->flags & 0x20)
                        st->flags &= ~0x20;
                } else switch (c) {
                case '\r':
                    break;
                case '\t':
                    st->x += f->max_glyph_w * 4;
                    break;
                case '\n':
                    goto out;
                }
            }
        }
        end = p;
    }
out:
    if (st->flags & 2)
        st->ruby_xmax = st->x;
    st->consumed = p - text;
    return st->x;
}

/* ---- layer state accessors (was font_flags.c) ---- */
/* Font layer state accessors: layout flags, extra line spacing, and the display list used
   while a menu item's text is being built. */

void EhPckt_Close(void *list);
void *EhGe_SetReg1(void *list, unsigned int word);

void YgFont_SetDrawOption(unsigned short flags)
{
    lYgFont_pefl->flags = flags;
}

unsigned short YgFont_GetDrawOption(void)
{
    return lYgFont_pefl->flags;
}

void YgFont_SetJpnTabooFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~1;
    if (on)
        f->flags |= 1;
}

int YgFont_GetJpnTabooFlg(void)
{
    return (lYgFont_pefl->flags & 1) != 0;
}

void YgFont_SetChColorFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~2;
    if (on)
        f->flags |= 2;
}

int YgFont_GetChColorFlg(void)
{
    return (lYgFont_pefl->flags & 2) != 0;
}

void YgFont_SetShadowFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~4;
    if (on)
        f->flags |= 4;
}

int YgFont_GetShadowFlg(void)
{
    return (lYgFont_pefl->flags & 4) != 0;
}

void YgFont_SetWordSeparateFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~8;
    if (on)
        f->flags |= 8;
}

int YgFont_GetWordSeparateFlg(void)
{
    return (lYgFont_pefl->flags & 8) != 0;
}

void YgFont_SetMatrixFontFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~0x4000;
    if (on)
        f->flags |= 0x4000;
}

int YgFont_GetMatrixFontFlg(void)
{
    return (lYgFont_pefl->flags & 0x4000) != 0;
}

void YgFont_SetRubyCharFlg(int on)
{
    FontCtx *f = lYgFont_pefl;

    f->flags &= ~0x8000;
    if (on)
        f->flags |= 0x8000;
}

int YgFont_GetRubyCharFlg(void)
{
    return (lYgFont_pefl->flags & 0x8000) != 0;
}

void YgFont_SetLinePitch(int v)
{
    lYgFont_pefl->unk50c3c = v;
}

int YgFont_GetLinePitch(void)
{
    return lYgFont_pefl->unk50c3c;
}

/* Redirects glyph output into `list` (a menu item's display list) until YgFont_GetEhPckt. */
void YgFont_SetEhPckt(void *list)
{
    FontCtx *f = lYgFont_pefl;

    f->saved_dl = list;
    f->saved_dl = lYgFont_DrawSetting(list, f->color);
}

void *YgFont_GetEhPckt(void)
{
    FontCtx *f = lYgFont_pefl;
    void *list = f->saved_dl;

    f->saved_dl = 0;
    return EhGe_SetReg1(list, 0x13000000);
}

void YgFont_CloseEhPckt(void)
{
    FontCtx *f = lYgFont_pefl;

    EhPckt_Close(EhGe_SetReg1(f->saved_dl, 0x13000000));
    f->saved_dl = 0;
}

/* ---- tags and line emission (was font_tags.c) ---- */
/* Text tags and line emission: $R ruby (furigana over the base text), $C color, $f/$F small
   capitals, word-break measurement, and lYgFont_OpBufFlash which turns FontCtx.cmds into glyph
   quads. Also the sceFont allocator callbacks over FontCtx.scratch. */

extern char font_rubi_gim_name[16];

int YgSys_wcsfind(const unsigned short *s, unsigned short c);
unsigned short *YgSys_wcsncpy(unsigned short *d, const unsigned short *s, unsigned int n);
unsigned short YgSys_toupper(int c);
int YgSys_isupper(unsigned short c);
int YgSys_GetLang(void);
unsigned char *YgSys_GetResourceHandle(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void *EhPckt_GuGetMemory(void *list, int bytes);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGe_SetRegs(void *list, void *words, int n);
void *EhGe_SetReg1(void *list, unsigned int word);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
extern const unsigned char fontClut[32];           /* .rodata 0x08875740: 16-entry 16-bit palette of the 4bpp atlas */

/* Next printable character after the tags at p; `in_ruby` skips a "(...)" ruby body. */
unsigned short lYgFont_GetNextChar(FontCtx *f, unsigned short *p, int in_ruby)
{
    unsigned short c = 0;
    unsigned short *q;
    int k;

    while (*p) {
        c = *p;
        q = p + 1;
        if (c == '$') {
            switch (*q) {
            case 'C':
                p = q + 2;
                break;
            case 'F':
            case 'f':
                p = q + 1;
                break;
            case 'R':
                p = q + 1;
                in_ruby = 1;
                break;
            default:
                goto done;
            }
        } else {
            if (in_ruby == 0)
                break;
            if (c != '(')
                break;
            k = YgSys_wcsfind(q, ')');
            if (k < 0)
                break;
            p = q + (k + 1);
        }
    }
done:
    return c;
}

/* Forma que bate (rodada 33): o resultado de lYgFont_GetNextChar passa por `ch` (unsigned short) antes de `c`; com
   `c` definido direto do jal ele ficava sempre no $s mais baixo, qualquer que fosse a ordem das declarações. */
/* Width in 26.6 of the word starting at p (up to the next breakable character), including the
   ruby padding, so that a word is not split across lines. */
int lYgFont_GetNextStringNoTaboo(FontCtx *f, FontLayout *st, SceFontGlyphImage *img, unsigned short *p, int wrap)
{
    unsigned short pad = 0;
    unsigned short rtotal, rpad, rw;
    unsigned short *q;
    unsigned short c;
    int in_ruby;
    int in_word;
    int slot;
    unsigned short *next;
    int w;
    unsigned short ch;

    q = p;
    in_ruby = 0;
    in_word = 0;
    w = 0;
    if (st->flags & 2) {
        pad = st->ruby_pad;
        in_ruby = 1;
    }
    while ((c = *q++) != 0) {
        if (c >= 0x20) {
            if (c == '$') {
                switch (*q) {
                case 'C':
                    q += 2;
                    break;
                case 'F':
                case 'f':
                    q++;
                    break;
                case 'R':
                    q++;
                    if (f->flags & 0x8000) {
                        next = lYgFont_SetRubyStrOffset(f, q, &pad, &rpad, &rw, &rtotal);
                        if (wrap != 0) {
                            w += (unsigned int)pad >> 1;
                        } else {
                            q = next;
                            c = rtotal;
                            in_word = 0;
                            w += rw;
                            goto glyph;
                        }
                    }
                    in_ruby = 1;
                    break;
                default:
                    goto glyph;
                }
            } else {
            glyph:
                if (in_ruby && c == '(') {
                    slot = YgSys_wcsfind(q, ')');
                    if (slot >= 0)
                        q += slot + 1;
                    else
                        q++;
                    pad = 0;
                    in_ruby = 0;
                } else if (in_word) {
                    slot = lYgFont_GetAndSetCharCodeInChache(img, c);
                    w += f->slots[slot].advance * st->cur_size_x / 20;
                    w += pad;
                    if (lYgFont_IsThisRequireToBeBottom(c) != 0) {
                        in_word = 0;
                        goto tail;
                    }
                } else if (lYgFont_IsThisRequireToBeBottom(c) == 0) {
                    slot = lYgFont_GetAndSetCharCodeInChache(img, c);
                    if (p != q - 1)
                        w += f->slots[slot].advance * st->cur_size_x / 20;
                    in_word = 1;
                    w += pad;
                } else {
                tail:
                    ch = lYgFont_GetNextChar(f, q, in_ruby);
                    c = ch;
                    if (!(st->flags & 8))
                        break;
                    if (lYgFont_IsThisRequireToBeTop(c) != 0)
                        break;
                    slot = lYgFont_GetAndSetCharCodeInChache(img, c);
                    w += f->slots[slot].advance * st->cur_size_x / 20;
                    w += pad;
                }
            }
        } else {
            break;
        }
    }
    return w;
}

static inline void font_fold_case(FontLayout *st, unsigned short *c, unsigned short *flags, unsigned char *sx)
{
    unsigned int ch = *c;

    if (YgSys_isupper(ch) != 0) {
        if (*flags & 0x10) {
            *sx = st->size_x;
            *flags &= ~0x10;
        }
    } else {
        unsigned short r = YgSys_toupper(ch);
        if (!(*flags & 0x10)) {
            *flags |= 0x10;
            *sx = st->size_x * 10 / 12;
        }
        *c = r;
    }
}

/* Width in 26.6 of the run of non-breakable characters starting at p. */
int lYgFont_GetWordWidth(FontCtx *f, FontLayout *st, SceFontGlyphImage *img, unsigned short *p)
{
    unsigned short c;
    int upper = (unsigned char)st->force_upper;
    unsigned char sx = st->cur_size_x;
    unsigned short flags = st->flags;
    int w = 0;
    unsigned short t;
    int cls, slot;

    while ((c = *p++) != 0) {
        if (c >= 0x20) {
            if (c == '$') {
                switch (*p) {
                case 'C':
                    p += 2;
                    continue;
                case 'F':
                    upper = 1;
                    p++;
                    continue;
                case 'f':
                    upper = 0;
                    p++;
                    continue;
                case 'R':
                    p++;
                    continue;
                }
            }
            if ((f->flags & 0x4000) || upper != 0)
                font_fold_case(st, &c, &flags, &sx);
            cls = lYgFont_ThisCodeSeparate(c);
            if (cls == 0)
                break;
            if (WC_IS_BREAK(cls)) {
                t = lYgFont_GetNextChar(f, p, 0);
                if ((f->flags & 0x4000) || upper != 0)
                    font_fold_case(st, &t, &flags, &sx);
                if (lYgFont_ThisCodeSeparate(t) <= 0) {
                    slot = lYgFont_GetAndSetCharCodeInChache(img, c);
                    w += f->slots[slot].advance * sx / 20;
                    break;
                }
            }
            slot = lYgFont_GetAndSetCharCodeInChache(img, c);
            w += f->slots[slot].advance * sx / 20;
        } else {
            break;
        }
    }
    return w;
}

/* Handles the character after '$'; fills *cmd for size/color changes. Returns the next position. */
unsigned short *lYgFont_GetCommand(FontCtx *f, FontLayout *st, FontCmd *cmd, unsigned short *p)
{
    unsigned short *next = p + 1;
    unsigned short dummy2, dummy1;
    unsigned int color;
    unsigned short n;

    switch (*p) {
    case '$':
        st->flags |= 0x20;
        return p;
    case 'C':
        n = *next;
        next++;
        if (f->flags & 2) {
            if (n >= '0' && n <= '9')
                n -= '0';
            else
                n += (unsigned short)-0x37;   /* hex letter: n - (0x41 - 10) */
            if (n == 0) {
                st->color = f->color;
                st->color2 = f->color2;
                cmd->kind = 3;
                cmd->a = f->color;
                cmd->b = f->color2;
            } else {
                color = (f->color & 0xFF000000) | s_dwCharColorList[n % 15];
                st->color = color;
                st->color2 = lYgFont_CalcShadowColor(color);
                cmd->kind = 3;
                cmd->a = color;
                cmd->b = st->color2;
            }
        }
        break;
    case 'F':
        st->force_upper = 1;
        break;
    case 'f':
        st->force_upper = 0;
        if (st->flags & 0x10) {
            cmd->kind = 2;
            cmd->a = st->size_x;
            cmd->b = st->size_y;
            st->flags &= ~0x10;
            st->cur_size_x = st->size_x;
            st->cur_size_y = st->size_y;
            st->yoff = 0;
        }
        break;
    case 'R':
        if (f->flags & 0x8000) {
            lYgFont_SetRubyStrOffset(f, next, &st->ruby_pad, &st->ruby_w, &dummy1, &dummy2);
            st->ruby_x = st->x + st->ruby_w / 2u;
            st->ruby_y = st->y - 0x1C0;
        }
        st->flags |= 2;
        break;
    default:
        return p;
    }
    return next;
}

/* Measures a "$Rbase(ruby)" group at p: *pad = extra advance per base character, *w = extra
   width of the ruby beyond the base, *total = width of the wider of the two, *last = last base
   character. Returns the position after ')'. */
unsigned short *lYgFont_SetRubyStrOffset(FontCtx *f, unsigned short *p, unsigned short *pad, unsigned short *w, unsigned short *total, unsigned short *last)
{
    unsigned short base[24];
    int n, bw, k, rw;
    unsigned short *q;

    *last = 0;
    *total = 0;
    *w = 0;
    *pad = 0;
    n = YgSys_wcsfind(p, '(');
    if (n < 0) {
        return p;
    }
    YgSys_wcsncpy(base, p, n);
    if (n > 0)
        *last = base[n - 1];
    base[n] = 0;
    bw = YgFont_GetStrWidth(base);
    q = p + (n + 1);
    k = YgSys_wcsfind(q, ')');
    if (k <= 0) {
        return p;
    }
    rw = k * 0x1C0;
    p = q + (k + 1);
    if (bw < rw) {
        *pad = (rw - bw) / n;
        *w = 0;
        *total = rw;
    } else {
        *pad = 0;
        *w = (bw - rw) / k;
        *total = bw;
    }
    return p;
}

/* GE state for drawing glyph quads from the atlas: texture (ctx base, 512x256 4bpp), color. */
void *lYgFont_DrawSetting(void *dl, unsigned int color)
{
    unsigned int cmds[20] = {
        0x21000001, 0xDF000032, 0x1E000001, 0xC9000100, 0xC7000101, 0xC6000101, 0, 0,
        0xB8000909, 0xC2000001, 0xC3000004, 0xCB000000, 0xC500FF02, 0, 0, 0xC4000001,
        0, 0, 0x10000000, 0x12800182,
    };

    cmds[6] = ((unsigned int)lYgFont_pefl & 0xFFFFFF) | 0xA0000000;
    cmds[7] = (((unsigned int)lYgFont_pefl >> 24) & 0xFF) << 16 | 0xA8000200;
    cmds[13] = ((unsigned int)fontClut & 0xFFFFFF) | 0xB0000000;
    cmds[14] = (((unsigned int)fontClut >> 24) & 0xFF) << 16 | 0xB1000000;
    cmds[16] = (color & 0xFFFFFF) | 0x55000000;
    cmds[17] = (color >> 24) | 0x58000000;
    return EhGe_SetRegs(dl, cmds, 20);
}

/* Shadow color for text color c: alpha halved for light colors, quartered for dark ones. */
unsigned int lYgFont_CalcShadowColor(unsigned int c)
{
    unsigned int a = (c >> 24) & 0xFF;

    if (((c & 0xFF) * 299 + ((c & 0xFF00) >> 8) * 587 + ((c & 0xFF0000) >> 16) * 114) / 1000 < 0x80)
        return ((a << 6) / 255) << 24;
    return ((a << 7) / 255) << 24;
}
/* Emits the ruby characters of "(...)" at p as glyph commands above the base text. */
/* K&R local declaration: the original passes the raw c to lYgFont_IsThisRequireToBeTop (no unsigned short mask). */
unsigned short *lYgFont_PrintRuby(FontCtx *f, FontLayout *st, unsigned short *p)
{
    int c;
#ifdef __MWERKS__ /* declaração só para o matching; o port usa o protótipo do arquivo */
    int lYgFont_IsThisRequireToBeTop();
#endif

    while ((c = *p++) != ')') {
        if ((unsigned short)c < 0x20)
            break;
        if (st->ruby_x + 0x1C0 > st->ruby_xmax) {
            if (!(st->flags & 8) || lYgFont_IsThisRequireToBeTop(c) != 0) {
                st->ruby_y += st->line_h;
                st->ruby_x = st->line_x0 + st->ruby_w / 2u;
            }
        }
        f->cmds[f->ncmds].kind = 1;
        f->cmds[f->ncmds].a = st->ruby_x;
        f->cmds[f->ncmds].b = st->ruby_y;
        f->cmds[f->ncmds].c = c & 0xFFFF;
        st->ruby_x += st->ruby_w + 0x1C0;
        f->ncmds++;
        if (f->ncmds > 0xFF)
            break;
    }
    st->ruby_x -= (unsigned int)st->ruby_w >> 1;
    st->ruby_xmax = st->xmax;
    return p;
}

/* Same as lYgFont_PrintRuby without emitting commands (measurement). */
unsigned short *lYgFont_GetRubyStrWidth(FontCtx *f, FontLayout *st, unsigned short *p)
{
    unsigned short c;

    while ((c = *p++) != ')') {
        if (c < 0x20)
            break;
        if (st->ruby_x + 0x1C0 > st->ruby_xmax) {
            if (!(st->flags & 8) || lYgFont_IsThisRequireToBeTop(c) != 0) {
                st->ruby_y += st->line_h;
                st->ruby_x = st->line_x0 + st->ruby_w / 2u;
            }
        }
        st->ruby_x += st->ruby_w + 0x1C0;
    }
    st->ruby_x -= (unsigned int)st->ruby_w >> 1;
    st->ruby_xmax = st->xmax;
    return p;
}
/* Draws the commands of the current line: shadow pass (flag 4) then the main pass; ruby glyphs
   come from rubi_font00.gim. Resets the command count. The glyph slot is passed as unsigned (c->c is loaded
   before the other arguments). */
void lYgFont_OpBufFlash(FontCtx *f, FontLayout *st)
{
    unsigned char sx = f->size_x;
    unsigned char sy = f->size_y;
    short *verts;
    int n;
    int i;
    int in_ruby;
    unsigned int color;
    FontCmd *c;

    verts = lYgFont_DrawAndGetCharArray(&f->dl, 0, 0);
    n = 0;
    if (f->flags & 4) {
        in_ruby = 0;
        f->dl = EhPckt_GuAmbientColor(f->dl, st->color2);
        for (i = 0; i < f->ncmds; i++) {
            c = &f->cmds[i];
            switch ((unsigned short)c->kind) {
            case 1:
                if (!in_ruby) {
                    lYgFont_SetOneCharaArray(verts + n * 16, c->a, c->b + 0x40, (unsigned int)c->c);
                    lYgFont_SetOneCharaArray(verts + (n + 1) * 16, c->a + 0x40, c->b + 0x40, (unsigned int)c->c);
                    n += 2;
                }
                break;
            case 3:
                if (!in_ruby) {
                    if (n > 0) {
                        verts = lYgFont_DrawAndGetCharArray(&f->dl, verts, n);
                        n = 0;
                    }
                    f->dl = EhPckt_GuAmbientColor(f->dl, c->b);
                }
                break;
            case 4:
                in_ruby = 1;
                break;
            case 5:
                in_ruby = 0;
                break;
            case 2:
                f->size_x = c->a;
                f->size_y = c->b;
                break;
            }
        }
    }
    if (n > 0) {
        verts = lYgFont_DrawAndGetCharArray(&f->dl, verts, n);
        n = 0;
    }
    f->size_x = sx;
    f->size_y = sy;
    color = st->color;
    in_ruby = 0;
    f->dl = EhPckt_GuAmbientColor(f->dl, color);
    for (i = 0; i < f->ncmds; i++) {
        c = &f->cmds[i];
        switch ((unsigned short)c->kind) {
        case 1:
            if (in_ruby) {
                lYgFont_DrawOneRubyChara(c->a, c->b, (unsigned short)c->c);
            } else {
                lYgFont_SetOneCharaArray(&verts[n * 16], c->a, c->b, (unsigned int)c->c);
                n++;
            }
            break;
        case 3:
            if (n > 0) {
                verts = lYgFont_DrawAndGetCharArray(&f->dl, verts, n);
                n = 0;
            }
            f->dl = EhPckt_GuAmbientColor(f->dl, c->a);
            color = c->a;
            break;
        case 4:
            in_ruby = 1;
            if (n > 0) {
                verts = lYgFont_DrawAndGetCharArray(&f->dl, verts, n);
                n = 0;
            }
            if (f->rubi_gim == 0)
                f->rubi_gim = EhFolder_SearchFile(YgSys_GetResourceHandle(), font_rubi_gim_name, 0);
            f->dl = EhGe_SetReg1(f->dl, 0x13000000);
            f->dl = EhGimPckt_SetTextureSimple(f->dl, f->rubi_gim);
            f->dl = EhPckt_GuTexFilter(f->dl, 0, 0);
            break;
        case 5:
            in_ruby = 0;
            f->dl = lYgFont_DrawSetting(f->dl, color);
            verts = lYgFont_DrawAndGetCharArray(&f->dl, 0, 0);
            break;
        case 2:
            f->size_x = c->a;
            f->size_y = c->b;
            break;
        }
    }
    if (n > 0)
        lYgFont_DrawAndGetCharArray(&f->dl, verts, n);
    f->ncmds = 0;
}

/* With n == 0 returns where the next sprite vertices go (after the jump the real call emits);
   with n > 0 reserves the inline vertex memory and emits the draw. Returns *dl + 0x20. */
void *lYgFont_DrawAndGetCharArray(void **dl, void *verts, int n)
{
    if (n * 0x30 > 0) {
        EhPckt_GuGetMemory(dl, n * 0x30);
        *dl = EhPckt_GuDrawArray(*dl, 6, 0x800182, n * 2, 0, verts);
    }
    return (char *)*dl + 0x20;
}

int YgFont_GetNextDrawXPos(void)
{
    return lYgFont_pefl->cursor_x;
}

int YgFont_GetNextDrawYPos(void)
{
    return lYgFont_pefl->cursor_y;
}

/* One 8x8 ruby glyph (kana 0x3041..0x30FF from rubi_font00.gim) at (x, y) in 26.6. */
void lYgFont_DrawOneRubyChara(int x, int y, int code)
{
    FontCtx *f = lYgFont_pefl;
    short v[10];
    unsigned int cmds[11] = { 0 };
    unsigned int base;
    unsigned short k;
    int u, w;

    if ((unsigned short)code > 0x303F || (unsigned short)code < 0x3100) {
        k = (code & 0xFFFF) - 0x3040;
        u = (k & 0xF) * 8;
        w = (k >> 4) * 8;
        v[0] = u;
        v[1] = w;
        v[5] = u + 7;
        v[6] = w + 7;
        v[2] = (x + 0x20) >> 6;
        v[7] = v[2] + 7;
        v[3] = (y + 0x20) >> 6;
        v[8] = v[3] + 7;
        v[4] = 0;
        v[9] = 0;
        base = (unsigned int)f->dl + 0x1C;
        cmds[0] = (base >> 24 & 0xF) << 16 | 0x10000000;
        cmds[1] = (base & 0xFFFFFF) | 0x08000000;
        memcpy(&cmds[2], v, 0x14);
        cmds[7] = 0x12800102;
        base = (unsigned int)f->dl + 8;
        cmds[8] = (base >> 24 & 0xF) << 16 | 0x10000000;
        cmds[9] = (base & 0xFFFFFF) | 0x01000000;
        cmds[10] = 0x04060002;
        f->dl = EhGe_SetRegs(f->dl, cmds, 11);
    }
}

/* Copies src to dst dropping "$R" tags and the "(...)" ruby bodies (keeps the base text). */
void YgFont_DelRubyFromText(unsigned short *dst, unsigned short *src)
{
    unsigned short c;
    int in_ruby = 0;
    int k;

    while ((c = *src++) != 0) {
        if (c == '$') {
            c = *src++;
            if (c == 'R') {
                in_ruby = 1;
                continue;
            }
        }
        if (in_ruby && c == '(') {
            k = YgSys_wcsfind(src, ')');
            src += k + 1;
            in_ruby = 0;
        } else {
            *dst++ = c;
        }
    }
    *dst = 0;
}

/* Copies src to dst keeping only the ruby text of "$Rbase(ruby)" groups. */
void YgFont_GetRubyFromText(unsigned short *dst, unsigned short *src)
{
    unsigned short c;
    int in_ruby = 0;
    int k;

    while ((c = *src++) != 0) {
        if (c == '$') {
            c = *src++;
            if (c == 'R') {
                k = YgSys_wcsfind(src, '(');
                src += k + 1;
                in_ruby = 1;
                continue;
            }
        }
        if (in_ruby && c == ')') {
            in_ruby = 0;
        } else {
            *dst++ = c;
        }
    }
    *dst = 0;
}

/* Number of visible characters in src (tags and ruby bodies excluded). */
int YgFont_GetCharNumOnDrawScreen(unsigned short *text)
{
    unsigned short c;
    int n = 0;
    unsigned short *src = text;
    int in_ruby = 0;
    int k;

    while ((c = *src++) != 0) {
        if (c == '$') {
            c = *src++;
            switch (c) {
            case 'R':
                in_ruby = 1;
                continue;
            case 'C':
            case 'F':
            case 'f':
                src++;
                continue;
            }
        }
        if (in_ruby && c == '(') {
            k = YgSys_wcsfind(src, ')');
            src += k + 1;
            in_ruby = 0;
        } else {
            n++;
        }
    }
    return n;
}

/* Literal of lYgFont_OpBufFlash, defined here so that it sits between the template of
   lYgFont_DrawSetting and the one of YgFont_GetRepresentFontSize in .data. */
char font_rubi_gim_name[16] = "rubi_font00.gim";

/* Width and height (26.6) of the language's sample glyph: width << 16 | height. */
unsigned int YgFont_GetRepresentFontSize(void)
{
    unsigned short samples[6][2] = { { 0x3042, 0 }, { 'A', 0 }, { 'A', 0 }, { 'A', 0 }, { 'A', 0 }, { 'A', 0 } };
    unsigned int w;

    w = (unsigned short)YgFont_GetStrWidth(samples[YgSys_GetLang()]) << 16;
    return w | (unsigned short)YgFont_GetStrHeight();
}

void lYgFont_InitIMMS(void)
{
    FontCtx *f = lYgFont_pefl;

    f->scratch_ptr = f->scratch;
}

/* sceFont allocator: bump pointer in FontCtx.scratch, 4-byte granules. */
void *lYgFont_Alloc(void *data, unsigned int size)
{
    FontCtx *f = lYgFont_pefl;
    unsigned int words;
    unsigned char *p;

    if (size == 0)
        words = 1;
    else
        words = (size + 3) >> 2;
    p = f->scratch_ptr;
    f->scratch_ptr = p + words * 4;
    return p;
}

/* sceFont free: rewinds the bump pointer when the block is the last one. */
void lYgFont_Free(void *data, void *p)
{
    FontCtx *f = lYgFont_pefl;

    if ((unsigned char *)p > f->scratch_ptr)
        return;
    f->scratch_ptr = p;
}
