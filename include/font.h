/* Font layer (BOOT 0x08845AC0..0x0884A9B4): sceFont glyphs cached in a 4bpp atlas, drawn as
   textured quads on a display-list layer; UCS-2 and 8-bit text with layout tags. */
#ifndef FONT_H
#define FONT_H

typedef struct GlyphSlot {             /* FontCtx.slots[256], LRU doubly linked */
    unsigned short code;
    unsigned short prev;
    unsigned short next;
    short advance;                     /* 26.6 */
} GlyphSlot;

typedef struct GlyphIndex {            /* FontCtx.index[count], sorted by code */
    unsigned short code;
    unsigned short slot;
} GlyphIndex;

typedef struct FontCmd {               /* FontCtx.cmds[], one per glyph or state change */
    short kind;                        /* 1 glyph (x, y, slot), 2 size (sx, sy), 3 color (c, c2), 4/5 ruby begin/end */
    short pad;
    int a, b, c;
} FontCmd;

typedef struct FontCtx {               /* 0x51C54 bytes, in .bss; lYgFont_pefl points to it */
    unsigned char atlas[0x20000];      /* 0x00000 glyph texture, 16 x 16 cells of 32 x 32 4bpp */
    GlyphSlot slots[256];              /* 0x20000 */
    GlyphIndex index[256];             /* 0x20800 */
    int module_id;                     /* 0x20C00 libfont.prx */
    int lib;                           /* 0x20C04 */
    int font;                          /* 0x20C08 */
#if VERSION >= VERSION_US
    int font2;                         /* 0x20C0C alternate font (non US/JP regions) */
#endif
#if VERSION == VERSION_JP
    unsigned char scratch[0x28000];    /* JP: 0x20C0C (no font2) */
#else
    unsigned char scratch[0x30000];    /* 0x20C10 */
#endif
    unsigned char *scratch_ptr;        /* 0x50C10 */
    unsigned int color;                /* 0x50C14 */
    int line_h;                        /* 0x50C18 26.6 */
    int baseline;                      /* 0x50C1C 26.6 */
    void *dl;                          /* 0x50C20 current display list */
    unsigned short count;              /* 0x50C24 cached glyphs */
    unsigned short lru_head;           /* 0x50C26 least recently used slot */
    unsigned short lru_tail;           /* 0x50C28 most recently used slot */
    unsigned char size_x;              /* 0x50C2A 20 = 100% */
    unsigned char size_y;              /* 0x50C2B */
    char layer;                        /* 0x50C2C display-list layer, -1 = none */
    unsigned char pad50c2d[3];
    int max_glyph_w;                   /* 0x50C30 */
    int cursor_x;                      /* 0x50C34 26.6, after the last draw */
    int cursor_y;                      /* 0x50C38 */
    int unk50c3c;                      /* 0x50C3C */
    unsigned short flags;              /* 0x50C40 bit 2: shrink width, bit 14/15: ? */
    unsigned short pad50c42;
    void *saved_dl;                    /* 0x50C44 */
    unsigned int color2;               /* 0x50C48 shadow/outline color */
    FontCmd cmds[256];                 /* 0x50C4C deferred commands of the current line */
    int ncmds;                         /* 0x51C4C */
    void *rubi_gim;                    /* 0x51C50 rubi_font00.gim */
} FontCtx;

typedef struct GlyphCmds {             /* 12 GE words: vertex format, 2 vertices, draw */
    unsigned int cmd0, cmd1, cmd2;
    unsigned int v0[4];                /* uv (u16 pair), x, y float, z */
    unsigned int v1[4];
    unsigned int cmd_draw;
} GlyphCmds;

typedef struct FontLayout {            /* 0x48, text layout state passed to font_layout_*text */
    int x;                             /* +0x00 26.6 pen position */
    int y;                             /* +0x04 */
    int yoff;                          /* +0x08 baseline shift of small capitals */
    int xmax;                          /* +0x0C */
    int consumed;                      /* +0x10 characters consumed by the last call */
    unsigned short flags;              /* +0x14 2: inside $R ruby, 0x10: small caps, 0x20: literal '$' */
    unsigned short pad16;
    unsigned int color;                /* +0x18 */
    unsigned int color2;               /* +0x1C shadow color */
    unsigned short ruby_pad;           /* +0x20 extra advance per base char under a ruby */
    unsigned short ruby_w;             /* +0x22 */
    int ruby_x;                        /* +0x24 */
    int ruby_y;                        /* +0x28 */
    int ruby_xmax;                     /* +0x2C */
    int line_x0;                       /* +0x30 */
    int line_h;                        /* +0x34 */
    unsigned char size_x, size_y;      /* +0x38 */
    unsigned char cur_size_x, cur_size_y; /* +0x3A */
    int nglyphs;                       /* +0x3C */
    int max_glyphs;                    /* +0x40 -1 = unlimited */
    char force_upper;                  /* +0x44 $F / $f */
    unsigned char pad45[3];
} FontLayout;


#if VERSION == VERSION_JP
#define FONT_ALT_CHAR 0x3299
#define WC_IS_BREAK(c) ((c) > 0)
#else
#define FONT_ALT_CHAR 0x25A1
#define WC_IS_BREAK(c) ((c) == 1)
#endif
extern FontCtx *lYgFont_pefl;
extern unsigned int s_dwCharColorList[15];

/* sceFont (libfont.prx) */
typedef struct FontNewLibParams {
    void *user_data;
    unsigned int num_fonts;
    void *cache_data;
    void *(*alloc)(void *data, unsigned int size);
    void (*free)(void *data, void *p);
    void *open, *close, *read, *seek, *error, *io_finish;
} FontNewLibParams;

typedef struct SceFontStyle {          /* 0xA8 */
    float h, v, h_res, v_res, weight;
    unsigned short family, style, style_sub, language, region, country;
    char name[64];
    char file_name[64];
    unsigned int attributes, expire;
} SceFontStyle;

typedef struct SceFontInfo {           /* 0x108 */
    int max_glyph_w_i, max_glyph_h_i, max_ascender_i, max_descender_i, max_left_x_i, max_base_y_i,
        min_center_x_i, max_top_y_i, max_advance_x_i, max_advance_y_i;
    float max_glyph_w, max_glyph_h, max_ascender, max_descender, max_left_x, max_base_y,
        min_center_x, max_top_y, max_advance_x, max_advance_y;
    short max_glyph_w_s, max_glyph_h_s;
    SceFontStyle style;
    unsigned char bpp, pad[3];
    unsigned int reserved[2];
} SceFontInfo;

typedef struct SceFontCharInfo {       /* 0x3C */
    unsigned int bitmap_w, bitmap_h;
    int bitmap_left, bitmap_top;
    int w, h, ascender, descender, bearing_hx, bearing_hy, bearing_vx, bearing_vy;
    int advance_h;                     /* +0x30, 26.6 */
    int advance_v;
    unsigned short shadow_flags, shadow_id;
} SceFontCharInfo;

typedef struct SceFontGlyphImage {     /* 0x18 */
    int pixel_format;
    int x64, y64;
    unsigned short buf_w, buf_h, bytes_per_line, pad;
    void *buffer;
} SceFontGlyphImage;

int sceFontNewLib(FontNewLibParams *p, unsigned int *err);
int sceFontFindOptimumFont(int lib, SceFontStyle *style, unsigned int *err);
int sceFontOpen(int lib, int index, int mode, unsigned int *err);
int sceFontGetFontInfo(int font, SceFontInfo *info);
int sceFontSetAltCharacterCode(int lib, unsigned short code);
#ifdef __MWERKS__
/* the game's header passed the u16 `code` through without andi 0xFFFF (lYgFont_GetAndSetCharCodeInChache) */
int sceFontGetCharInfo(int font, unsigned short code, SceFontCharInfo *info);
int sceFontGetCharGlyphImage(int font, unsigned short code, SceFontGlyphImage *img);
#else
int sceFontGetCharInfo(int font, unsigned int code, SceFontCharInfo *info);
int sceFontGetCharGlyphImage(int font, unsigned int code, SceFontGlyphImage *img);
#endif

/* font.c */
int YgFont_Init(void *fs);
void YgFont_InitConvert(void);
int YgFont_ConvertSJIStoUTF16(unsigned short *dst, unsigned int n, const char *src);
int YgFont_SetPckt(char layer);
unsigned int YgFont_RectPrintRaw64(int x, int y, int x0, int xmax, unsigned short *text);
int lYgFont_SearchCharCode(unsigned short code);
void lYgFont_PreDraw(int layer);
void lYgFont_PostDraw(void);
void lYgFont_DrawOneChara(int x, int y, int slot);
void YgFont_SetSize(int w, int h);
void YgFont_GetSize(unsigned char *w, unsigned char *h);
unsigned int YgFont_SetDefaultColor(unsigned int c);
unsigned int YgFont_GetDefaultColor(void);
int YgFont_GetStrWidth(unsigned short *text);
int YgFont_GetStrHeight(void);
unsigned int lYgFont_GetAndSetCharCodeInChache(SceFontGlyphImage *img, unsigned short code);
int lYgFont_ThisCodeSeparate(unsigned short c);
int lYgFont_IsThisRequireToBeTop(unsigned short c);
int lYgFont_IsThisRequireToBeBottom(unsigned short c);
int lYgFont_BinarySearch(unsigned short c, const unsigned short *table, int n);
/* font_flags.c */
void YgFont_SetDrawOption(unsigned short flags);
unsigned short YgFont_GetDrawOption(void);
void YgFont_SetJpnTabooFlg(int on);
int YgFont_GetJpnTabooFlg(void);
void YgFont_SetChColorFlg(int on);
int YgFont_GetChColorFlg(void);
void YgFont_SetShadowFlg(int on);
int YgFont_GetShadowFlg(void);
void YgFont_SetWordSeparateFlg(int on);
int YgFont_GetWordSeparateFlg(void);
void YgFont_SetMatrixFontFlg(int on);
int YgFont_GetMatrixFontFlg(void);
void YgFont_SetRubyCharFlg(int on);
int YgFont_GetRubyCharFlg(void);
void YgFont_SetLinePitch(int v);
int YgFont_GetLinePitch(void);
void YgFont_SetEhPckt(void *list);
void *YgFont_GetEhPckt(void);
void YgFont_CloseEhPckt(void);
/* font_text.c */
int YgFont_PrintLine64(int x, int y, int w, unsigned short *text);
int YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, int max_glyphs);
int lYgFont_PrintLine64Local(FontCtx *f, FontLayout *st, unsigned short *text, int wrap);
int YgFont_PrintLineFit64(int x, int y, int w, unsigned short *text);
int YgFont_GetFontSizeFit64(int w, unsigned short *text);
unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
int YgFont_GetStrBoxHeight(int w, unsigned short *text);
int lYgFont_GetStrSizeLocal(FontCtx *f, FontLayout *st, unsigned short *text, int wrap);
/* font_tags.c */
unsigned short lYgFont_GetNextChar(FontCtx *f, unsigned short *p, int in_ruby);
int lYgFont_GetNextStringNoTaboo(FontCtx *f, FontLayout *st, SceFontGlyphImage *img, unsigned short *p, int wrap);
int lYgFont_GetWordWidth(FontCtx *f, FontLayout *st, SceFontGlyphImage *img, unsigned short *p);
unsigned short *lYgFont_GetCommand(FontCtx *f, FontLayout *st, FontCmd *cmd, unsigned short *p);
unsigned short *lYgFont_SetRubyStrOffset(FontCtx *f, unsigned short *p, unsigned short *pad, unsigned short *w, unsigned short *total, unsigned short *last);
void *lYgFont_DrawSetting(void *dl, unsigned int color);
unsigned int lYgFont_CalcShadowColor(unsigned int c);
unsigned short *lYgFont_PrintRuby(FontCtx *f, FontLayout *st, unsigned short *p);
unsigned short *lYgFont_GetRubyStrWidth(FontCtx *f, FontLayout *st, unsigned short *p);
void lYgFont_OpBufFlash(FontCtx *f, FontLayout *st);
void *lYgFont_DrawAndGetCharArray(void **dl, void *verts, int n);
int YgFont_GetNextDrawXPos(void);
int YgFont_GetNextDrawYPos(void);
void lYgFont_DrawOneRubyChara(int x, int y, int code);
void YgFont_DelRubyFromText(unsigned short *dst, unsigned short *src);
void YgFont_GetRubyFromText(unsigned short *dst, unsigned short *src);
int YgFont_GetCharNumOnDrawScreen(unsigned short *src);
unsigned int YgFont_GetRepresentFontSize(void);
void lYgFont_InitIMMS(void);
void *lYgFont_Alloc(void *data, unsigned int size);
void lYgFont_Free(void *data, void *p);

#endif
