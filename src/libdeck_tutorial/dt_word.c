// @range 0x08818E94-0x0881A20C
/* (The code of libdeck dk_word.c; the lesson sets the word instead of the system keyboard.) The word
   search (scene state 5): a window with the word, the last words used and an OK button;
   the word is typed with the name input (system keyboard); the search runs incrementally with a
   progress bar and the matches become the pane's list. */
#include "region.h"
#include "libdeck_tutorial.h"

typedef struct DtWordWin {             /* dt_word 0x095D2730, 0x54 bytes */
    unsigned short step;               /* 0 edit, 1 history, 2 accept, 3 closing, 4 searching */
    unsigned short sstep;              /* +0x02 search step */
    unsigned char focus : 2;           /* +0x04 0 word, 2 OK */
    unsigned char pad04 : 6;
    unsigned char pad05;
    unsigned short word[WORD_LEN];         /* +0x06 */
    unsigned short progress;           /* +0x46 0..1000 */
    MenuWidget *menu;                  /* +0x48 */
    MenuWidget *hist;                  /* +0x4C */
    MenuWidget *bar;                   /* +0x50 */
} DtWordWin;

/* the search word history: 8 words of 32 characters */
typedef struct DtWordsView {           /* the same words seen from the dt_deck block (+0x116) */
    unsigned char pad[0x116 - (32 - DT_NAMELEN) * 2];
    unsigned short words[8][DT_NAMELEN];
} DtWordsView;
#define DK_WORDS (((DtWordsView *)&dts)->words)

extern DtWordWin *dt_word;

unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
void *dt_draw_shade(void *list, unsigned short side, unsigned short tab, int show_tab);
void dt_layout_scroll(int keep, unsigned short count, unsigned short view, unsigned short total, unsigned short *top, unsigned short *cx, unsigned short *cy);
void dt_search_start(DtList *l, unsigned short *word);
unsigned short dt_search_step(DtList *l);
void dt_search_finish(DtList *l);
void dt_popup_open(int id, int arg);
void dt_word_search(void);
void dt_word_free(void);
int dt_word_hist_open(void);
void dt_word_bar_open(void);
void *dt_draw_word_win(void *list, int x, int y);
void *dt_draw_hist_item(void *list, unsigned short i, int x, int y);
void *dt_draw_word_bar(void *list, int x, int y);

/* opens the word search window */
void dt_word_open(void)
{
    MenuItemDef *def;
    MenuWidget *m;

    dt_word = EhHeap_Alloc(dts.heap, sizeof(DtWordWin));
    if (dt_word == 0)
        return;
    memset(dt_word, 0, sizeof(DtWordWin));
    dt_word->menu = EhHeap_Alloc(dts.heap, 0x120);
    m = dt_word->menu;
    if (m == 0)
        return;
    def = &m->def;
    memset(m, 0, 0x120);
    def->visible = 1;
    def->style = 0;
    def->x = 0x5E;
    def->y = 0x48;
    def->w = 0x124;
    def->h = 0x34;
    def->color = 0xFFFFFFFF;
    def->pad_l = 2;
    def->pad_t = 2;
    def->pad_r = 2;
    def->pad_b = 2;
    def->show_title = 1;
    def->auto_title = 1;
    def->font_flag4 = 1;
    def->style2 = 2;
    def->title = YgSys_GetStrFromResource(dt_eres_get(0x8033), 0x12);
    def->title_font_size = 0xC;
    def->title_color = 0xFFFFFFFF;
    def->text = YgSys_GetStrFromResource(dt_eres_get(0x8033), 0x42);
    def->font_flag4 = 1;
    def->font_size = 0xC;
    def->text_color = 0xFF000000;
    def->open_anim = 1;
    def->close_anim = 1;
    m->heap = dts.heap;
    m->no_input = 1;
    m->draw_all = (MenuDrawRectFn)dt_draw_word_win;
    YgSelWnd_Init(m);
#if VERSION >= VERSION_EU
    def->h = ygBasicWindow_GetWndStringBottom(&m->menu, def) - def->y + 34;
#endif
    dt_word_hist_open();
    dts.state = 5;
}

/* scene state 5 */
void dt_word_update(PadState *pad)
{
    MenuWidget *m = dt_word->menu;
    MenuWidget *hist = dt_word->hist;
    int c;
    int r;

    switch (dt_word->step) {
    case 0:
        if (pad->b.trig & YgSys_GetAssignButton(0)) {
            switch (dt_word->focus) {
            case 0:
                break;
            case 2:
                YgSelWnd_DecideSelect(m, 0);
                YgSys_SndPlaySE(0x6213);
                dt_word->step = 2;
                break;
            }
        } else if (pad->b.trig & YgSys_GetAssignButton(1)) {
            m->cancelled = 1;
            YgSelWnd_ReqestCloseAnim(m);
            YgSys_SndPlaySE(0x6214);
            if (hist != 0)
                YgSelWnd_ReqestCloseAnim(hist);
            dt_word->step = 3;
        } else {
            if ((pad->b.rep & 0x80) && dt_word->focus != 0) {
                dt_word->focus = 0;
                YgSys_SndPlaySE(0x6212);
            }
            if ((pad->b.rep & 0x20) && dt_word->focus != 2) {
                dt_word->focus = 2;
                YgSys_SndPlaySE(0x6212);
            }
            if (dt_word->focus == 0 && (pad->b.rep & 0x40) && hist != 0) {
                dt_word->step = 1;
                hist->cursor = 0;
                hist->no_cancel = 1;
                YgSys_SndPlaySE(0x6212);
            }
        }
        break;
    case 1:
        c = hist->cursor;
        r = YgSelWnd_Cont(hist);
        if (r >= 0) {
            YgSys_wcscpy(dt_word->word, DK_WORDS[r]);
            dt_word->step = 0;
            dt_word->focus = 2;
        } else if (r == -2) {
            dt_word->step = 0;
        } else {
            if (c != 0)
                return;
            if (!(pad->b.rep & 0x10))
                return;
            dt_word->step = 0;
            YgSys_SndPlaySE(0x6212);
        }
        hist->cancelled = hist->accepted = 0;
        hist->no_cancel = 0;
        hist->cursor = hist->count;
        break;
    case 2:
        YgSelWnd_Cont(m);
        if (m->state != 4) {
            YgSelWnd_ReqestCloseAnim(m);
            if (hist != 0)
                YgSelWnd_ReqestCloseAnim(hist);
            dt_word->step = 3;
        }
        break;
    case 3:
        YgSelWnd_Cont(m);
        if (hist != 0)
            YgSelWnd_Cont(hist);
        if (m->state == 6) {
            if (m->cancelled) {
                dt_word_free();
                dts.state = 0;
            } else {
                YgSelWnd_Term(m);
                if (hist != 0)
                    YgSelWnd_Term(hist);
                dt_word->menu = 0;
                dt_word->hist = 0;
                dt_word->step = 4;
                dt_word->sstep = 0;
            }
        }
        break;
    case 4:
        dt_word_search();
        break;
    }
}

/* the search itself, 16 entries a frame */
void dt_word_search(void)
{
    DtPane *p = &dtv.pane[dtv.side];
    DtList *l = p->list;
    unsigned short view;
    unsigned short grid;

    switch (dt_word->sstep) {
    case 0:
        if (dt_word->word[0] == 0) {
            l->filter = 8;
            dt_word->sstep = 10;
        } else if (l->count <= 0) {
            dt_search_start(l, dt_word->word);
            dt_search_finish(l);
            dt_word->sstep = 10;
        } else {
            dt_word->progress = 0;
            dt_search_start(l, dt_word->word);
            dt_word_bar_open();
            dt_word->sstep++;
        }
        break;
    case 1:
        YgSelWnd_Cont(dt_word->bar);
        if (dt_word->bar->state == 3)
            dt_word->sstep++;
        break;
    case 2:
        dt_word->progress = dt_search_step(l);
        if (dt_word->progress >= 1000)
            dt_word->sstep++;
        break;
    case 3:
        dt_search_finish(l);
        view = p->list_mode == 0 ? p->lay.grid_rows : p->lay.rows;
        grid = p->list_mode == 0 ? p->lay.cols : 1;
        dt_layout_scroll(0, 0, (grid & 0xFF) | (view & 0xFF) << 8, p->list->count, &p->top, &p->cx, &p->cy);
        YgSelWnd_ReqestCloseAnim(dt_word->bar);
        dt_word->sstep++;
        break;
    case 4:
        YgSelWnd_Cont(dt_word->bar);
        if (dt_word->bar->state != 6)
            break;
    case 10:
        dt_word_free();
        dt_popup_open(6, l->count);
        YgSys_SndPlaySE(0x621A);
        dts.state = 0;
        break;
    }
}

void dt_word_free(void)
{
    if (dt_word->bar != 0) {
        YgSelWnd_Term(dt_word->bar);
        EhHeap_Free(dts.heap, dt_word->bar);
    }
    if (dt_word->hist != 0) {
        YgSelWnd_Term(dt_word->hist);
        EhHeap_Free(dts.heap, dt_word->hist);
    }
    if (dt_word->menu != 0) {
        YgSelWnd_Term(dt_word->menu);
        EhHeap_Free(dts.heap, dt_word->menu);
    }
    EhHeap_Free(dts.heap, dt_word);
    dt_word = 0;
}

/* the history list under the word (when there are words) */
int dt_word_hist_open(void)
{
    int n = 0;
    int i;
    MenuItemDef *def;
    MenuWidget *m;
    int y;

    for (i = 0; i < 8; i++) {
        if (((DtWordsView *)&dts)->words[i][0] == 0)
            break;
        n++;
    }
    if (n == 0)
        return 0;
    m = dt_word->hist;
    if (m == 0) {
        dt_word->hist = EhHeap_Alloc(dts.heap, 0x120);
        m = dt_word->hist;
        if (m == 0)
            return 0;
    }
    def = &m->def;
    memset(m, 0, 0x120);
    def->visible = 1;
    def->style = 0;
    y = ygBasicWindow_GetWndStringBottom(&dt_word->menu->menu, &dt_word->menu->def);
    def->x = dt_word->menu->def.x + 6;
    def->y = y + 0x11;
    def->auto_size = 1;
    def->color = 0xFFFFFFFF;
    def->pad_l = 1;
    def->pad_t = 3;
    def->pad_r = 1;
    def->pad_b = 1;
    def->open_anim = 1;
    def->close_anim = 1;
    m->heap = dts.heap;
    m->no_cancel = 0;
    m->no_wrap = 1;
    m->keep_open = 1;
    m->style = 2;
    m->item_w = 0xB0;
    m->item_h = 0xE;
    m->count = n;
    m->cursor = n;
    m->draw_item = (MenuDrawItemFn)dt_draw_hist_item;
    YgSelWnd_Init(m);
    return 1;
}

/* the progress bar window */
void dt_word_bar_open(void)
{
    MenuItemDef *def;
    MenuWidget *m = dt_word->bar;

    if (m == 0) {
        dt_word->bar = EhHeap_Alloc(dts.heap, 0x120);
        m = dt_word->bar;
        if (m == 0)
            return;
    }
    def = &m->def;
    memset(m, 0, 0x120);
    def->visible = 1;
    def->style = 2;
    def->x = 0x8A;
    def->y = 0x70;
    def->w = 0xCC;
    def->h = 0x30;
    def->color = 0xFFFFFFFF;
    def->pad_l = 0xF;
    def->pad_t = 4;
    def->font_size = 0xC;
    def->text_color = 0xFFFFFFFF;
    def->text = YgSys_GetStrFromResource(dt_eres_get(0x8033), 0x45);
    def->open_anim = 2;
    def->close_anim = 2;
    m->heap = dts.heap;
    m->no_input = 1;
    m->no_cancel = 1;
    m->count = 0;
    m->draw_all = (MenuDrawRectFn)dt_draw_word_bar;
    YgSelWnd_Init(m);
}

void *dt_draw_word(void *list)
{
    unsigned int side;

    if (dtv.mode > 1) {
        side = (dtv.side + 1) & 1;
        list = dt_draw_shade(list, side, dtv.pane[side].list->tab, 1);
    }
    if (dt_word->menu != 0)
        menu_draw(&list, dt_word->menu);
    if (dt_word->bar != 0)
        menu_draw(&list, dt_word->bar);
    return list;
}

/* the word window contents: history, word field (blinking when focused), OK button */
void *dt_draw_word_win(void *list, int x, int y)
{
    MenuWidget *m = dt_word->menu;
    int v = 0;
    void *gim;
    unsigned short *label;
    int tx;

    if (dt_word->hist != 0) {
        menu_draw(&list, dt_word->hist);
        if (dt_word->focus != 2 && (EhGe_GetInfo()[0] >> 3 & 1))
            v += 0x11;
    }
    gim = dt_eres_get(0x8006);
    if (gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuSpriteMode(list, 4, 0x11, 4, 0x11);
    list = EhPckt_GuDrawSprite(list, x, y + 5, 0, 0xE0, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0xF, 0x11, 0xF, 0x11);
    list = EhPckt_GuDrawSprite(list, x + 0xB9, y + 5, 0, 0xF1, v, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 0x11, 0xB5, 0x11);
    list = EhPckt_GuDrawSprite(list, x + 4, y + 5, 0, 0xE4, v, 0, 0);
    if (dt_word->step == 0 && dt_word->focus == 0)
#if VERSION == VERSION_JP /* JP cursor is one pixel taller */
        list = YgSelWnd_DrawSelectCsr(list, dt_word->menu, x + 2, y + 7, 0xB7, 0xE);
#else
        list = YgSelWnd_DrawSelectCsr(list, dt_word->menu, x + 2, y + 7, 0xB7, 0xD);
#endif
    if (dt_word->word[0] != 0) {
        YgFont_SetEhPckt(list);
        YgFont_SetSize(12, 12);
        YgFont_SetDefaultColor(0xFFFFFFFF);
        YgFont_PrintLine64((x + 4) << 6, (y + 7) << 6, 0x2D40, dt_word->word);
        list = YgFont_GetEhPckt();
    }
    label = YgSys_GetStrFromResource(dt_eres_get(0x8033), 0x17);
    tx = x + 0xD6;
    list = YgSelWnd_DrawButton(list, m, tx, y, 0, dt_word->focus == 2);
#if VERSION >= VERSION_EU
    YgFont_SetSize(10, 12);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0xF00, label), 12);
    {
        int tw = YgFont_GetStrWidth(label) >> 6;

        YgFont_SetEhPckt(list);
        tx += (0x3C - tw) / 2;
    }
#else
    YgFont_SetSize(12, 12);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFF000000);
    tx += (0x3C - (YgFont_GetStrWidth(label) >> 6)) / 2;
#endif
    YgFont_PrintLine64(tx << 6, (y + (0x18 - (YgFont_GetStrHeight() >> 6)) / 2) << 6, (480 - tx) << 6, label);
    list = YgFont_GetEhPckt();
    return list;
}

void *dt_draw_hist_item(void *list, unsigned short i, int x, int y)
{
    unsigned int w = dt_word->hist->item_w;
    unsigned int h = dt_word->hist->item_h;

    YgFont_SetSize(12, 12);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_PrintLine64(x << 6, (y + (int)(h - (YgFont_GetStrHeight() >> 6)) / 2) << 6, w << 6, ((DtWordsView *)&dts)->words[i]);
    return YgFont_GetEhPckt();
}

/* the progress bar */
void *dt_draw_word_bar(void *list, int x, int y)
{
    void *gim = dt_eres_get(0x8006);
    unsigned short e;

    if (gim == 0)
        return list;
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuSpriteMode(list, 4, 7, 4, 7);
    list = EhPckt_GuDrawSprite(list, x, y + 8, 0, 0, 0xF8, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 0xA0, y + 8, 0, 0x1C, 0xF8, 0, 0);
    list = EhPckt_GuSpriteMode(list, 4, 7, 0x9C, 7);
    list = EhPckt_GuDrawSprite(list, x + 4, y + 8, 0, 4, 0xF8, 0, 0);
#if VERSION == VERSION_JP /* JP: the fill starts at 0 and is clamped to 4 */
    e = dt_word->progress * 0xA2 / 1000;
    if (e < 4)
        e = 4;
#else
    e = dt_word->progress * 0x9A / 1000 + 8;
#endif
    list = EhPckt_GuSpriteMode(list, 4, 7, 4, 7);
    list = EhPckt_GuDrawSprite(list, x + e - 4, y + 8, 0, 0x3A, 0xF8, 0, 0);
    list = EhPckt_GuDrawSprite(list, x + 1, y + 8, 0, 0x20, 0xF8, 0, 0);
    if (e > 8) {
        list = EhPckt_GuSpriteMode(list, 4, 7, e - 8, 7);
        list = EhPckt_GuDrawSprite(list, x + 4, y + 8, 0, 0x24, 0xF8, 0, 0);
    }
    return list;
}

/* the name input closed: a non-empty word moves the focus to OK */
/* the lesson types the word itself */
void dt_word_set(unsigned short *text)
{
    if (dt_word != 0)
        YgSys_wcscpy(dt_word->word, text);
}
