// @range 0x088433F0-0x08845AC0
// @rodata 0x08875600-0x08875734
// @asm 0x08843600-0x08843918
/* original file: src\main\ygbasicwindow.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was menu.c + menu_draw.c */
/* Menu/window layer: item registry (16 slots on the caller's heap), draw-order layout, item state
   and geometry; the rendering follows below. The paddings live in .rodata (asm). */
#include "psp.h"
#include "allegrex.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "menu.h"

unsigned char *YgSys_GetResourceHandle(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_Close(void *list);
void YgFont_SetSize(int w, int h);
int YgFont_GetShadowFlg(void);
int YgFont_GetRubyCharFlg(void);
void YgFont_SetShadowFlg(int v);
void YgFont_SetRubyCharFlg(int v);
int YgFont_GetStrBoxSize(int maxw, int maxh, unsigned short *text);

const char window01_gim[] = "window01.gim";
const WPiece c_spriteUvInfoNormal[10] = {
    { 0, 0, 3, 3 }, { 28, 0, 4, 3 }, { 0, 13, 3, 4 }, { 28, 13, 4, 4 }, { 3, 0, 1, 3 },
    { 0, 3, 3, 1 }, { 28, 3, 4, 1 }, { 3, 13, 1, 4 }, { 3, 3, 1, 8 }, { 9, 13, 7, 10 },
};
const WPiece c_spriteUvInfoCaption[4] = { { 36, 0, 1, 4 }, { 32, 0, 4, 24 }, { 52, 0, 12, 24 }, { 36, 4, 1, 1 } };
const int c_ivec2UvOffsetNormal[2] = { 0, 24 };
const WPiece c_spriteUvInfoEmphasis[9] = {
    { 0, 96, 2, 2 }, { 13, 96, 3, 2 }, { 0, 109, 2, 3 }, { 13, 109, 3, 3 }, { 2, 96, 1, 2 },
    { 0, 98, 2, 1 }, { 13, 99, 3, 1 }, { 3, 109, 1, 3 }, { 2, 98, 1, 11 },
};
const int c_ivec2UvOffsetEmphasis[2] = { 16, 0 };

void ygBasicWindow_Init(Menu *m, void *heap)
{
    memset(m, 0, sizeof(Menu));
    m->window_gim = EhFolder_SearchFile(YgSys_GetResourceHandle(), window01_gim, 0);
    m->heap = heap;
}

int ygBasicWindow_Create(Menu *m, MenuItemDef *def)
{
    MenuItem *it;
    int slot;
    void *dl;

    if (def == 0)
        return 0;
    if (m->count >= 16)
        return 0;
    it = EhHeap_Alloc(m->heap, sizeof(MenuItem));
    if (it == 0) {
        if (it != 0)
            EhHeap_Free(m->heap, it);
        return 0;
    }
    memset(it, 0, sizeof(MenuItem));
    it->verts = 0;
    it->nverts = 0;
    it->nverts2 = 0;
    it->def = def;
    it->state = 0;
    it->counter = 0;
    dl = EhPckt_Open(4, 0);
    ygBasicWindow_Update1Window(&dl, it, m);
    EhPckt_Close(dl);
    it->cur = *it->def;
    slot = ygBasicWindow_SearchEmptyWindow(m);
    if (slot == -1) {
        if (it != 0)
            EhHeap_Free(m->heap, it);
        return 0;
    }
    m->items[slot] = it;
    m->count++;
    return 1;
}

void ygBasicWindow_Term(Menu *m)
{
    int i;

    for (i = 0; i < 16; i++)
        ygBasicWindow_Destroy1Window(&m->items[i], m->heap);
    memset(m, 0, sizeof(Menu));
}

/* Builds every item in ascending def->z (insertion sort into a local index list). */
#ifdef NON_MATCHING /* forma igual (198 instruções); os temporários dos laços saem um registrador acima do original (o item em a1 em vez de t0, as constantes 0x80000000 em a3/t0 em vez de a2/a3). Com as 720 ordens de declaração, `it` no primeiro laço ou if no lugar do continue, fica em 67 palavras. Rodada 30: a cópia não é a causa (o laço de deslocamento e a cópia de struct já batem na forma); só a coloração dos temporários difere (o mwcc dá a1 ao item e o original às constantes 1/0x80000000/0x80000001 do desenrolamento). Sem efeito: z/def/item em local (função ou bloco, int/short), helpers inline para a busca e o deslocamento, while/do-while, j + 1 / j - 1, ponteiro `items`, pragmas opt_* */
void ygBasicWindow_Draw(void **dl, Menu *m)
{
    int order[16];
    int count = 0;
    int j;
    int i;
    int k;
    MenuItem *it;

    memset(order, -1, sizeof order);
    for (i = 0; i < 16; i++) {
        if (m->items[i] == 0)
            continue;
        for (k = 0; k < count; k++) {
            if (m->items[i]->def->z < m->items[k]->def->z)
                break;
        }
        for (j = count - 1; j >= k; j--)
            order[j + 1] = order[j];
        order[k] = i;
        count++;
    }
    for (i = 0; i < count; i++) {
        it = m->items[order[i]];
        ygBasicWindow_Update1Window(dl, it, m);
        if (it->def->visible != 0)
            ygBasicWindow_Draw1Window(dl, it, m);
        it->cur = *it->def;
    }
}
#endif

int ygBasicWindow_DeleteWindow(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1) {
        ygBasicWindow_Destroy1Window(&m->items[i], m->heap);
        m->count--;
        return 1;
    }
    return 0;
}

int ygBasicWindow_ReqestOpenAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItem *it;

    if (i != -1) {
        it = m->items[i];
        it->state = 1;
        it->counter = 0;
        return 1;
    }
    return 0;
}

int ygBasicWindow_ReqestCloseAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItem *it;

    if (i != -1) {
        it = m->items[i];
        it->state = 3;
        it->counter = 0;
        return 1;
    }
    return 0;
}

int ygBasicWindow_IsFinishAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1) {
        switch (m->items[i]->state) {
        case 2:
        case 4:
            return 1;
        default:
            return 0;
        }
    }
    return 0;
}

/* Baseline y of the text cursor after the item's text, in pixels. */
int ygBasicWindow_GetWndStringBottom(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItemDef *d;
    int f4, f8;
    int w;
    int ww, hh, py;

    if (i != -1) {
        d = m->items[i]->def;
        if (d->text == 0)
            return d->pad_t + (d->y + (MENU_PAD_Y + 1));
        YgFont_SetSize(d->font_size, d->font_size);
        f4 = YgFont_GetShadowFlg();
        f8 = YgFont_GetRubyCharFlg();
        YgFont_SetShadowFlg(d->font_flag4);
        YgFont_SetRubyCharFlg(d->font_flag8000);
        py = MENU_PAD_Y;
        ww = -2 - MENU_PAD_W - MENU_PAD_X - d->pad_r - d->pad_l;
        hh = -2 - MENU_PAD_H - py - d->pad_b - d->pad_t;
        w = YgFont_GetStrBoxSize((ww + d->w) * 64, (hh + d->h) * 64, d->text); /* 26.6 fixed */
        YgFont_SetShadowFlg(f4);
        YgFont_SetRubyCharFlg(f8);
        return (int)((float)(int)(unsigned short)w / 64.0f + (float)(d->pad_t + (d->y + (py + 1))));
    }
    return -1;
}

/* Inner (content) rectangle of the item's window. */
void ygBasicWindow_GetWndStringRect(Menu *m, MenuItemDef *def, int *x, int *y, int *w, int *h)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItemDef *d;
    int t;

    if (i != -1) {
        d = m->items[i]->def;
        *x = (MENU_PAD_X + 1) + (d->x + d->pad_l);
        *y = (MENU_PAD_Y + 1) + (d->y + d->pad_t);
        t = -2 - MENU_PAD_W - MENU_PAD_X - d->pad_r - d->pad_l;
        *w = t + d->w;
        t = -2 - MENU_PAD_H - MENU_PAD_Y - d->pad_b - d->pad_t;
        *h = t + d->h;
    }
}

int ygBasicWindow_GetWndState(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1)
        return m->items[i]->state;
    return -1;
}

void ygBasicWindow_Destroy1Window(MenuItem **slot, void *heap)
{
    MenuItem *it = *slot;

    if (it != 0 && it != 0) {
        EhHeap_Free(heap, it);
        *slot = 0;
    }
}

/* ---- window rendering (was menu_draw.c) */
/* Window rendering for the menu layer: open/close animation state machine, 9-slice frame built
   from window01.gim pieces into the layer-4 display list, title bar and text. */

void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
void *EhPckt_GuGetMemory(void *list, int bytes);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void *EhPckt_GuClearDepth(void *list, int s);
void *EhPckt_GuClear(void *list, int flags);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuAlphaFunc(void *list, int func, int ref, int mask);
void *EhPckt_GuDepthFunc(void *list, int func);
void *EhPckt_GuDepthMask(void *list, int mask);
void *EhPckt_GuTexMode(void *list, int pixfmt, int maxmips, int a2, int swizzle);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuTexWrap(void *list, int u, int v);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void YgFont_SetSize(int w, int h);
int YgFont_GetShadowFlg(void);
int YgFont_GetRubyCharFlg(void);
void YgFont_SetShadowFlg(int v);
void YgFont_SetRubyCharFlg(int v);
void YgFont_SetDefaultColor(unsigned int c);
int YgFont_GetStrBoxSize(int maxw, int maxh, unsigned short *text);
int YgFont_GetStrWidth(unsigned short *text);
int YgFont_GetStrHeight(void);
void YgFont_SetEhPckt(void *list);
void *YgFont_GetEhPckt(void);
void YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, unsigned int color);
int YgFont_PrintLine64(int x, int y, int w, unsigned short *text);
float sceVfpuScalarCeil(float f);
void sceVfpuColorFromRGBA8888(float *out, unsigned int rgba);
unsigned int sceVfpuColorToRGBA8888(float *v);
#ifdef __MWERKS__
void vec4_lerp2(float t, float *out, float *a, float *b);
#else
void vec4_lerp2(float *out, float *a, float *b, float t);
#define vec4_lerp2(t, out, a, b) vec4_lerp2(out, a, b, t) /* port: argument order of the definition */
#endif

/* 8-bit tab/edge texel coordinates of the variable-height side piece (.data) */
extern unsigned short wside_u;         /* 0x088EE8BC */
extern short wside_v;                  /* 0x088EE8BE */
extern short wside_w;                  /* 0x088EE8C0 */
extern short wside_h;                  /* 0x088EE8C2 */

/* State machine of one item; (re)builds its frame when the definition changed. */
void ygBasicWindow_Update1Window(void **dl, MenuItem *it, Menu *m)
{
    MenuItemDef *d = it->def;
    int st = it->state;
    int f4, f8;
    int cw, ch, mw, mh;
    unsigned int sz;
    int tw, th;
    float fw, fh;
    unsigned int c;

    switch (st) {
    case 0:
        d->scale_x = d->scale_x == 0.0f ? 1.0f : d->scale_x;
        d->scale_y = d->scale_y == 0.0f ? 1.0f : d->scale_y;
        if (d->open_anim == 0)
            d->visible = 1;
        else
            d->visible = 0;
        it->state = 2;
        /* fall through */
    case 2:
    case 4:
        if (ygBasicWindow_IsDifference(it->def, &it->cur, sizeof(MenuItemDef))) {
            if (d->auto_size != 0) {
                if (d->text != 0) {
                    mw = d->pad_r + 2 + d->pad_l;
                    mw += MENU_PAD_X;
                    mw += MENU_PAD_W;
                    mh = d->pad_b + 2 + d->pad_t;
                    mh += MENU_PAD_Y;
                    mh += MENU_PAD_H;
                    f4 = YgFont_GetShadowFlg();
                    f8 = YgFont_GetRubyCharFlg();
                    YgFont_SetSize(d->font_size, d->font_size);
                    YgFont_SetShadowFlg(d->font_flag4);
                    YgFont_SetRubyCharFlg(d->font_flag8000);
                    cw = d->max_w != 0 ? d->max_w - mw : 480 - mw;
                    ch = d->max_h != 0 ? d->max_h - mh : 272 - mh;
                    sz = YgFont_GetStrBoxSize(cw << 6, ch << 6, d->text);
                    fw = (float)(int)((sz >> 16) & 0xFFFF) / 64.0f;
                    fh = (float)(int)(sz & 0xFFFF) / 64.0f;
                    d->w = (short)(int)((float)mw + sceVfpuScalarCeil(fw));
                    d->h = (short)(int)((float)mh + sceVfpuScalarCeil(fh));
                    YgFont_SetShadowFlg(f4);
                    YgFont_SetRubyCharFlg(f8);
                }
                d->w = ALLEGREX_MAX(d->w, d->min_w);
                d->h = ALLEGREX_MAX(d->h, d->min_h);
            }
            if (d->auto_title != 0 && d->title != 0) {
                f4 = YgFont_GetShadowFlg();
                f8 = YgFont_GetRubyCharFlg();
                YgFont_SetSize(d->title_font_size, d->title_font_size);
                YgFont_SetShadowFlg(d->font_flag4);
                YgFont_SetRubyCharFlg(0);
                tw = YgFont_GetStrWidth(d->title);
                fw = 1.0f + (float)tw / 64.0f;
                th = YgFont_GetStrHeight();
                fh = 1.0f + (float)th / 64.0f;
                d->title_w = (short)(int)((float)c_spriteUvInfoCaption[2].w + ((float)c_spriteUvInfoCaption[1].w + (4.0f + sceVfpuScalarCeil(fw))));
                d->title_h = (short)(int)(-1.0f + ((float)c_spriteUvInfoCaption[0].h + sceVfpuScalarCeil(fh)));
                YgFont_SetShadowFlg(f4);
                YgFont_SetRubyCharFlg(f8);
            }
        }
        break;
    case 1:
        switch (d->open_anim) {
        case 1:
            switch (it->counter) {
            case 0:
                d->visible = 1;
                d->anchor = 0;
                d->scale_y = 0.5f;
                it->saved_show_title = d->show_title;
                d->show_title = 0;
                it->ghost = 1;
                it->scale_x2 = 1.0f;
                it->x2 = d->x;
                it->y2 = d->y;
                it->scale_y2 = 0.75f;
                it->color2 = ygBasicWindow_ColorLerp(0.5f, d->color & 0xFFFFFF, d->color);
                it->saved_text = d->text;
                it->saved_title = d->title;
                d->text = 0;
                d->title = 0;
                break;
            case 1:
                d->scale_y = 1.0f;
                d->show_title = it->saved_show_title;
                it->ghost = 0;
                break;
            case 2:
                d->text = it->saved_text;
                d->title = it->saved_title;
                c = d->text_color;
                it->saved_text_color = c;
                d->text_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                c = d->title_color;
                it->saved_title_color = c;
                d->title_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                break;
            case 3:
                d->text_color = it->saved_text_color;
                d->title_color = it->saved_title_color;
                break;
            case 4:
                it->state = 2;
                break;
            }
            break;
        case 2:
            switch (it->counter) {
            case 0:
                d->visible = 1;
                it->saved_y = d->y;
                d->y = (short)(int)((float)d->y + (float)d->h * 0.25f);
                d->anchor = 0;
                d->scale_y = 0.5f;
                it->saved_show_title = d->show_title;
                d->show_title = 0;
                it->ghost = 1;
                it->x2 = d->x;
                it->y2 = (short)(int)((float)it->saved_y + (float)d->h * 0.125f);
                it->scale_x2 = 1.0f;
                it->scale_y2 = 0.75f;
                it->color2 = ygBasicWindow_ColorLerp(0.5f, d->color & 0xFFFFFF, d->color);
                it->saved_text = d->text;
                it->saved_title = d->title;
                d->text = 0;
                d->title = 0;
                break;
            case 1:
                d->y = it->saved_y;
                d->scale_y = 1.0f;
                d->show_title = it->saved_show_title;
                it->ghost = 0;
                break;
            case 2:
                d->text = it->saved_text;
                d->title = it->saved_title;
                c = d->text_color;
                it->saved_text_color = c;
                d->text_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                c = d->title_color;
                it->saved_title_color = c;
                d->title_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                break;
            case 3:
                d->text_color = it->saved_text_color;
                d->title_color = it->saved_title_color;
                break;
            case 4:
                it->state = 2;
                break;
            }
            break;
        }
        it->counter++;
        break;
    case 3:
        switch (d->close_anim) {
        case 1:
            switch (it->counter) {
            case 0:
                c = d->text_color;
                it->saved_text_color = c;
                d->text_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                c = d->title_color;
                it->saved_title_color = c;
                d->title_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                break;
            case 1:
                it->saved_text = d->text;
                it->saved_title = d->title;
                d->text = 0;
                d->title = 0;
                d->text_color = it->saved_text_color;
                d->title_color = it->saved_title_color;
                break;
            case 2:
                d->anchor = 0;
                d->scale_y = 0.5f;
                it->saved_show_title = d->show_title;
                d->show_title = 0;
                it->ghost = 1;
                it->x2 = d->x;
                it->y2 = d->y;
                it->scale_x2 = 1.0f;
                it->scale_y2 = 0.75f;
                it->color2 = ygBasicWindow_ColorLerp(0.5f, d->color & 0xFFFFFF, d->color);
                break;
            case 3:
                d->visible = 0;
                d->show_title = it->saved_show_title;
                d->text = it->saved_text;
                d->title = it->saved_title;
                break;
            case 4:
                it->state = 4;
                break;
            }
            break;
        case 2:
            switch (it->counter) {
            case 0:
                c = d->text_color;
                it->saved_text_color = c;
                d->text_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                c = d->title_color;
                it->saved_title_color = c;
                d->title_color = ygBasicWindow_ColorLerp(0.5f, c & 0xFFFFFF, c);
                break;
            case 1:
                it->saved_text = d->text;
                it->saved_title = d->title;
                d->text = 0;
                d->title = 0;
                d->text_color = it->saved_text_color;
                d->title_color = it->saved_title_color;
                break;
            case 2:
                it->saved_y = d->y;
                d->y = (short)(int)((float)d->y + (float)d->h * 0.25f);
                d->anchor = 0;
                d->scale_y = 0.5f;
                it->saved_show_title = d->show_title;
                d->show_title = 0;
                it->ghost = 1;
                it->x2 = d->x;
                it->y2 = (short)(int)((float)it->saved_y + (float)d->h * 0.125f);
                it->scale_x2 = 1.0f;
                it->scale_y2 = 0.75f;
                it->color2 = ygBasicWindow_ColorLerp(0.5f, d->color & 0xFFFFFF, d->color);
                break;
            case 3:
                d->visible = 0;
                d->y = it->saved_y;
                d->show_title = it->saved_show_title;
                d->text = it->saved_text;
                d->title = it->saved_title;
                break;
            case 4:
                it->state = 4;
                break;
            }
            break;
        }
        it->counter++;
        break;
    }
    ygBasicWindow_UpdateVtxBuffer(dl, it, m, 0);
    if (it->ghost != 0)
        ygBasicWindow_UpdateVtxBuffer(dl, it, m, 1);
}

/* Emits the GE state, the frame sprites and the texts of one item into the display list. */
void ygBasicWindow_Draw1Window(void **dl, MenuItem *it, Menu *m)
{
    MenuItemDef *d = it->def;
    float tl[2], br[2];
    int f4, f8;
    int ww, hh;
    float fx, fy;

    ygBasicWindow_GetLTAndRB(tl, br, d->x, d->y, (int)((float)d->w * d->scale_x), (int)((float)d->h * d->scale_y), d->anchor);
    *dl = EhPckt_GuClearDepth(*dl, 0);
    *dl = EhPckt_GuClear(*dl, 0x14);
    *dl = EhPckt_GuBlendFunc(*dl, 0, 2, 3, 0, 0);
    *dl = EhPckt_GuEnable(*dl, 4);
    *dl = EhPckt_GuAlphaFunc(*dl, 6, 0, 0xFF);
    *dl = EhPckt_GuEnable(*dl, 0);
    *dl = EhPckt_GuDepthFunc(*dl, 7);
    *dl = EhPckt_GuEnable(*dl, 1);
    *dl = EhPckt_GuDepthMask(*dl, 0);
    *dl = EhPckt_GuEnable(*dl, 9);
    *dl = EhPckt_GuTexMode(*dl, 3, 0, 0, 0);
    *dl = EhPckt_GuTexFunc(*dl, 0, 1);
    *dl = EhPckt_GuTexWrap(*dl, 0, 0);
    *dl = EhPckt_GuAmbientColor(*dl, 0xFFFFFFFF);
    *dl = EhPckt_GuTexFilter(*dl, 0, 0);
    if (d->gim != 0)
        *dl = EhGimPckt_SetTextureSimple(*dl, d->gim);
    else
        *dl = EhGimPckt_SetTextureSimple(*dl, m->window_gim);
    if (it->ghost != 0)
        *dl = EhPckt_GuDrawArray(*dl, 6, 0x80011E, it->nverts2, 0, it->verts2);
    *dl = EhPckt_GuDrawArray(*dl, 6, 0x80011E, it->nverts, 0, it->verts);
    *dl = EhPckt_GuDisable(*dl, 1);
    YgFont_SetEhPckt(*dl);
    if (d->text != 0) {
        f4 = YgFont_GetShadowFlg();
        f8 = YgFont_GetRubyCharFlg();
        YgFont_SetSize(d->font_size, d->font_size);
        YgFont_SetShadowFlg(d->font_flag4);
        YgFont_SetRubyCharFlg(d->font_flag8000);
        YgFont_SetDefaultColor(d->text_color);
        fx = (float)(MENU_PAD_X + 1) + (tl[0] + (float)d->pad_l);
        fy = (float)(MENU_PAD_Y + 1) + (tl[1] + (float)d->pad_t);
        ww = -2 - MENU_PAD_W - MENU_PAD_X - d->pad_r - d->pad_l;
        hh = -2 - MENU_PAD_H - MENU_PAD_Y - d->pad_b - d->pad_t;
        YgFont_PrintBox64((int)fx << 6, (int)fy << 6, (ww + d->w) * 64, (hh + d->h) * 64, d->text, 0xFFFFFFFF);
        YgFont_SetShadowFlg(f4);
        YgFont_SetRubyCharFlg(f8);
    }
    if (d->title != 0 && d->show_title != 0) {
        f4 = YgFont_GetShadowFlg();
        f8 = YgFont_GetRubyCharFlg();
        YgFont_SetSize(d->title_font_size, d->title_font_size);
        YgFont_SetShadowFlg(d->font_flag4);
        YgFont_SetRubyCharFlg(0);
        YgFont_SetDefaultColor(d->title_color);
        YgFont_PrintLine64((int)(tl[0] + 2.0f + (float)c_spriteUvInfoCaption[1].w) << 6,
                       (int)((float)c_spriteUvInfoCaption[0].h + (tl[1] - (float)d->title_h)) << 6,
                       (d->title_w - 4 - c_spriteUvInfoCaption[1].w - c_spriteUvInfoCaption[2].w) * 64, d->title);
        YgFont_SetShadowFlg(f4);
        YgFont_SetRubyCharFlg(f8);
    }
    *dl = YgFont_GetEhPckt();
}

/* Builds the frame sprites (and the ghost copy when `ghost`) into inline display-list memory. */
void ygBasicWindow_UpdateVtxBuffer(void *dl, MenuItem *it, Menu *m, int ghost)
{
    const WPiece *fr;
    int n;
    unsigned int color;
    int h;
    MenuItemDef *d;
    int w;
    WVertex *v;
    short x, y;
    float sx, sy;
    int cw, k, rows, rest;
    float tl[2], br[2];
    int uv[2], uvt[2];
    WPiece side;
    int tabflip, taby;
    int ttw, tth, tty;
    float tx, tyf;

    d = it->def;
    k = ygBasicWindow_GetVtxCount(it, ghost);
    if (ghost == 0) {
        v = it->verts = EhPckt_GuGetMemory(dl, k << 4);
        x = d->x;
        y = d->y;
        sx = d->scale_x;
        sy = d->scale_y;
        color = d->color;
    } else {
        v = it->verts2 = EhPckt_GuGetMemory(dl, k << 4);
        x = it->x2;
        y = it->y2;
        sx = it->scale_x2;
        sy = it->scale_y2;
        color = it->color2;
    }
    w = (int)((float)d->w * sx);
    h = (int)((float)d->h * sy);
    ygBasicWindow_GetLTAndRB(tl, br, x, y, w, h, d->anchor);
    switch (d->style) {
    case 0:
    case 1:
    case 2:
    case 3:
        fr = c_spriteUvInfoNormal;
        uv[0] = c_ivec2UvOffsetNormal[0] * d->style;
        uv[1] = c_ivec2UvOffsetNormal[1] * d->style;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        fr = c_spriteUvInfoEmphasis;
        uv[0] = c_ivec2UvOffsetEmphasis[0] * d->style;
        uv[1] = c_ivec2UvOffsetEmphasis[1] * d->style;
        break;
    }
    uvt[0] = c_ivec2UvOffsetNormal[0] * d->style2;
    uvt[1] = c_ivec2UvOffsetNormal[1] * d->style2;
    n = 0;
    /* corners */
    ygBasicWindow_SetVtxs(v, m->heap, &fr[0], (int)tl[0], (int)tl[1], d->z + 1, -1, -1, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 2, m->heap, &fr[1], (int)(br[0] - (float)fr[1].w), (int)tl[1], d->z + 1, -1, -1, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 4, m->heap, &fr[2], (int)tl[0], (int)(br[1] - (float)fr[2].h), d->z + 1, -1, -1, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 6, m->heap, &fr[3], (int)(br[0] - (float)fr[3].w), (int)(br[1] - (float)fr[3].h), d->z + 1, -1, -1, color, uv, 0);
    /* top, left, right, bottom edges */
    ygBasicWindow_SetVtxs(v + 8, m->heap, &fr[4], (int)(tl[0] + (float)fr[0].w), (int)tl[1], d->z + 1, w - fr[0].w - fr[1].w, -1, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 10, m->heap, &fr[5], (int)tl[0], (int)(tl[1] + (float)fr[0].h), d->z + 1, -1, h - fr[0].h - fr[2].h, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 12, m->heap, &fr[6], (int)(br[0] - (float)fr[6].w), (int)(tl[1] + (float)fr[1].h), d->z + 1, -1, h - fr[1].h - fr[3].h, color, uv, 0);
    ygBasicWindow_SetVtxs(v + 14, m->heap, &fr[7], (int)(tl[0] + (float)fr[2].w), (int)(br[1] - (float)fr[7].h), d->z + 1, w - fr[2].w - fr[3].w, -1, color, uv, 0);
    n += 16;
    /* center, in rows of 8 texels */
    cw = w - fr[0].w - fr[1].w;
    h = h - fr[0].h - fr[2].h;
    rows = 0;
    if (h > 0) {
        k = 0;
        do {
            rest = 8;
            if (h < (rows + 1) * 8)
                rest = h - k;
            side.y = wside_v;
            side.w = wside_w;
            side.h = wside_h;
            side.x = wside_u;
            side.x = fr[8].x;
            side.y = fr[8].y;
            side.h = rest;
            ygBasicWindow_SetVtxs(&v[n], m->heap, &side, (int)(tl[0] + (float)fr[0].w), (int)((float)k + (tl[1] + (float)fr[0].h)), d->z + 1, cw, rest, color, uv, 0);
            k += 8;
            n += 2;
            rows++;
        } while (k < h);
    }
    /* tab */
    if (d->tab != 0 && d->style < 4) {
        switch (d->tab) {
        case 1:
            tabflip = 0;
            taby = (int)(br[1] - (float)fr[2].h);
            break;
        case 2:
            tabflip = 1;
            taby = (int)(br[1] - (float)fr[2].h);
            break;
        case 3:
            tabflip = 2;
            taby = (int)((float)fr[4].h + (tl[1] - (float)fr[9].h));
            break;
        case 4:
            tabflip = 3;
            taby = (int)((float)fr[4].h + (tl[1] - (float)fr[9].h));
            break;
        }
        ygBasicWindow_SetVtxs(&v[n], m->heap, &fr[9], (int)(tl[0] + (float)d->tab_x), taby, d->z + 1, -1, -1, color, uv, tabflip);
        n += 2;
    }
    /* title bar */
    if (d->title != 0 && d->show_title != 0) {
        ttw = c_spriteUvInfoCaption[1].w;
        tx = tl[0];
        tyf = tl[1] - (float)d->title_h;
        tth = c_spriteUvInfoCaption[2].w;
        tty = (int)tyf;
        ygBasicWindow_SetVtxs(&v[n], m->heap, &c_spriteUvInfoCaption[0], (int)(tx + (float)ttw), tty, d->z, d->title_w - ttw - tth, -1, color, uvt, 0);
        ygBasicWindow_SetVtxs(&v[n + 2], m->heap, &c_spriteUvInfoCaption[1], (int)tx, tty, d->z, -1, -1, color, uvt, 0);
        ygBasicWindow_SetVtxs(&v[n + 4], m->heap, &c_spriteUvInfoCaption[2], (int)((tx + (float)d->title_w) - (float)tth), tty, d->z, -1, -1, color, uvt, 0);
        ygBasicWindow_SetVtxs(&v[n + 6], m->heap, &c_spriteUvInfoCaption[3], (int)(tx + (float)ttw), (int)(tyf + (float)c_spriteUvInfoCaption[0].h), d->z, d->title_w - ttw - tth, c_spriteUvInfoCaption[1].h - c_spriteUvInfoCaption[0].h, color, uvt, 0);
        n += 8;
    }
    if (ghost == 0)
        it->nverts = n;
    else
        it->nverts2 = n;
}

/* Number of sprites (2 vertices each) the frame needs. */
int ygBasicWindow_GetVtxCount(MenuItem *it, int ghost)
{
    MenuItemDef *d = it->def;
    float sy;
    const WPiece *fr;
    int n, h, k;

    if (ghost != 0)
        sy = it->scale_y2;
    else
        sy = d->scale_y;
    h = (int)((float)d->h * sy);
    switch (d->style) {
    case 0:
    case 1:
    case 2:
    case 3:
        fr = c_spriteUvInfoNormal;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        fr = c_spriteUvInfoEmphasis;
        break;
    }
    n = 0;
    if (d->title != 0 && d->show_title != 0)
        n += 8;
    h = h - fr[0].h - fr[2].h;
    n += 16;
    if (h > 0) {
        k = 0;
        do {
            n += 2;
        } while ((k += 8) < h);
    }
    if (d->tab != 0 && d->style < 4)
        n += 2;
    return n;
}

/* Top-left and bottom-right of a w x h box placed at (x, y) according to the anchor mode. */
void ygBasicWindow_GetLTAndRB(float *tl, float *br, int x, int y, int w, int h, int anchor)
{
    switch (anchor) {
    case 0:
        tl[0] = (float)x;
        tl[1] = (float)y;
        break;
    case 1:
        tl[0] = (float)(x - w);
        tl[1] = (float)y;
        break;
    case 2:
        tl[0] = (float)x;
        tl[1] = (float)(y - h);
        break;
    case 3:
        tl[0] = (float)(x - w);
        tl[1] = (float)(y - h);
        break;
    case 4:
        tl[0] = (float)x - (float)w * 0.5f;
        tl[1] = (float)y;
        break;
    case 5:
        tl[0] = (float)x;
        tl[1] = (float)y - (float)h * 0.5f;
        break;
    case 6:
        tl[0] = (float)x - (float)w * 0.5f;
        tl[1] = (float)y - (float)h * 0.5f;
        break;
    }
    br[0] = tl[0] + (float)w;
    br[1] = tl[1] + (float)h;
}

/* One textured sprite (2 vertices) of piece `p` at (x, y); w/h < 0 use the piece size; flip 1/2/3 mirrors u/v/both. */
void ygBasicWindow_SetVtxs(WVertex *v, void *heap, const WPiece *p, int x, int y, int z, int w, int h, unsigned int color, const int *uvoff, int flip)
{
    if (w < 0)
        w = p->w;
    if (h < 0)
        h = p->h;
    v[0].u = p->x + uvoff[0];
    v[0].v = p->y + uvoff[1];
    v[0].color = color;
    v[0].x = x;
    v[0].y = y;
    v[0].z = z;
    v[1].u = uvoff[0] + (p->x + p->w);
    v[1].v = uvoff[1] + (p->y + p->h);
    v[1].color = color;
    v[1].x = x + w;
    v[1].y = y + h;
    v[1].z = z;
    switch (flip) {
    case 0:
        break;
    case 1:
        ygBasicWindow_Swap(heap, &v[0].u, &v[1].u, 2);
        break;
    case 2:
        ygBasicWindow_Swap(heap, &v[0].v, &v[1].v, 2);
        break;
    case 3:
        ygBasicWindow_Swap(heap, &v[0].u, &v[1].u, 2);
        ygBasicWindow_Swap(heap, &v[0].v, &v[1].v, 2);
        break;
    }
}

int ygBasicWindow_SearchEmptyWindow(Menu *m)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (m->items[i] == 0)
            return i;
    }
    return -1;
}

int ygBasicWindow_SearchWindow(Menu *m, MenuItemDef *def)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (m->items[i] != 0 && def == m->items[i]->def)
            return i;
    }
    return -1;
}

/* OR of the byte differences between a and b (0 when equal). */
int ygBasicWindow_IsDifference(const void *a, const void *b, unsigned int n)
{
    const unsigned char *pa = a;
    const unsigned char *pb = b;
    unsigned int r = 0;
    unsigned int i;

    for (i = 0; i < n; i++)
        r |= pa[i] ^ pb[i];
    return r;
}

void ygBasicWindow_Swap(void *heap, void *a, void *b, int n)
{
    void *t = EhHeap_Alloc(heap, n);

    memcpy(t, a, n);
    memcpy(a, b, n);
    memcpy(b, t, n);
    if (t != 0)
        EhHeap_Free(heap, t);
}

unsigned int ygBasicWindow_ColorLerp(float t, unsigned int a, unsigned int b)
{
    float va[4], vb[4], vo[4];

    sceVfpuColorFromRGBA8888(va, a);
    sceVfpuColorFromRGBA8888(vb, b);
    vec4_lerp2(t, vo, va, vb);
    return sceVfpuColorToRGBA8888(vo);
}
