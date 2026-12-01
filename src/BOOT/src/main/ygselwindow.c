// @range 0x0884A9B4-0x0884C8D0
// @data 0x088EEA58-0x088EEBA0
/* original file: src\main\ygselwindow.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was menu_widget.c */
/* Menu widget: a window (menu.c) hosting a scrollable list with a blinking cursor and/or a row of
   OK / YES / NO / CANCEL buttons (buttom_icon1.gim), driven by the pad. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "font.h"
#include "menu.h"
#include "allegrex.h"

unsigned char *YgSys_GetResourceHandle(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
unsigned int *EhGe_GetInfo(void);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
unsigned short YgSys_GetAssignButton(int flag);
int YgSys_GetLang(void);
void YgSys_SndPlaySE(int id);

#if VERSION == VERSION_JP
static unsigned short s_ok[] = { 'O', 'K', 0 };
static unsigned short s_cancel[] = { 'C', 'A', 'N', 'C', 'E', 'L', 0 };
static unsigned short s_yes[] = { 'Y', 'E', 'S', 0 };
static unsigned short s_no[] = { 'N', 'O', 0 };
/* [button]: 1 OK, 2 YES, 3 NO, 4 CANCEL (one language in JP) */
unsigned short *menu_button_labels[5] = { 0, s_ok, s_yes, s_no, s_cancel };
#else
static unsigned short s_ok[] = { 'O', 'K', 0 };
static unsigned short s_aceptar[] = { 'A', 'C', 'E', 'P', 'T', 'A', 'R', 0 };
static unsigned short s_cancel[] = { 'C', 'A', 'N', 'C', 'E', 'L', 0 };
static unsigned short s_abbrechen[] = { 'A', 'B', 'B', 'R', 'E', 'C', 'H', 'E', 'N', 0 };
static unsigned short s_annuler[] = { 'A', 'N', 'N', 'U', 'L', 'E', 'R', 0 };
static unsigned short s_annulla[] = { 'A', 'N', 'N', 'U', 'L', 'L', 'A', 0 };
static unsigned short s_cancelar[] = { 'C', 'A', 'N', 'C', 'E', 'L', 'A', 'R', 0 };
static unsigned short s_yes[] = { 'Y', 'E', 'S', 0 };
static unsigned short s_ja[] = { 'J', 'A', 0 };
static unsigned short s_oui[] = { 'O', 'U', 'I', 0 };
static unsigned short s_si_it[] = { 'S', 0xCC, 0 };
static unsigned short s_si_es[] = { 'S', 0xCD, 0 };
static unsigned short s_no[] = { 'N', 'O', 0 };
static unsigned short s_nein[] = { 'N', 'E', 'I', 'N', 0 };
static unsigned short s_non[] = { 'N', 'O', 'N', 0 };
/* [language][button]: 1 OK, 2 YES, 3 NO, 4 CANCEL */
unsigned short *menu_button_labels[6][5] = {
    { 0, s_ok, s_yes, s_no, s_cancel },
    { 0, s_ok, s_yes, s_no, s_cancel },
    { 0, s_ok, s_ja, s_nein, s_abbrechen },
    { 0, s_ok, s_oui, s_non, s_annuler },
    { 0, s_ok, s_si_it, s_no, s_annulla },
    { 0, s_aceptar, s_si_es, s_no, s_cancelar },
};
#endif
/* buttons present per button set (bit n = button n) */
unsigned char menu_button_bits[5] = { 0x00, 0x02, 0x12, 0x0C, 0x1C };
char buttom_icon1_gim[] = "buttom_icon1.gim"; /* (sic) the icon sheet of the buttons and arrows */

/* Sizes the window to its list and buttons, loads the icons and opens it. */
void YgSelWnd_Init(MenuWidget *w)
{
    MenuItemDef *d = &w->def;
    int n, cw, ch, min_w;
    unsigned char *pack;
    unsigned int bits;
    int b;
    int i;
    int k;

    w->state = 1;
    ygBasicWindow_Init(&w->menu, w->heap);
    ygBasicWindow_Create(&w->menu, d);
    if (d->auto_size != 0) {
        n = w->rows;
        cw = 0;
        min_w = 0;
        if (n == 0)
            n = w->count;
        if (w->count < n)
            n = w->count;
        if (w->style != 0) {
            cw = d->pad_l + d->pad_r + 9;
            if (w->style & 1)
                cw += w->item_w * n;
            else
                cw += w->item_w;
        }
        if (w->buttons != 0) {
        switch (w->buttons) {
        case 1:
            min_w = 0x57;
            break;
        case 2:
        case 3:
            min_w = 0xA7;
            break;
        case 4:
            min_w = 0xE3;
            break;
        }
        }
        cw = ALLEGREX_MAX(cw, min_w);
        if (d->w < cw)
            d->w = cw;
        ch = ygBasicWindow_GetWndStringBottom(&w->menu, d) - d->y;
        ch += d->pad_b + 5;
        if (w->style != 0) {
            if (w->style & 1)
                ch += w->item_h;
            else
                ch += w->item_h * n;
        }
        if (w->buttons != 0)
            ch += 0x2A;
        if (d->h < ch)
            d->h = ch;
        d->auto_size = 0;
    }
    if (w->cursor_w == 0)
        w->cursor_w = w->item_w;
    if (w->cursor_h == 0)
        w->cursor_h = w->item_h;
    if (w->icon_gim == 0) {
        pack = YgSys_GetResourceHandle();
        if (pack != 0)
            w->icon_gim = EhFolder_SearchFile(pack, buttom_icon1_gim, 0);
    }
    if (w->buttons != 0) {
        bits = menu_button_bits[w->buttons];
        b = w->button;
        k = b;
        for (i = 0; i < 8; i++, k++) {
            if (bits & (1 << (k & 7))) {
                b = (b + i) & 7;
                break;
            }
        }
        w->button = b;
    }
    if (w->style != 0 && w->skip_disabled && (w->disabled >> (w->scroll + w->cursor)) & 1)
        YgSelWnd_SelCsrInc(w);
    if (d->open_anim < 1) {
        w->state = 3;
    } else {
        ygBasicWindow_ReqestOpenAnim(&w->menu, d);
        w->state = 2;
    }
}

/* Draws the window, its list (with cursor, highlights and arrows) and the buttons; the window
   alpha follows the open/close animation of the item. */
void menu_draw(void **dl, MenuWidget *w)
{
    MenuItemDef *d;
    unsigned int *start = *dl;
    unsigned char alpha = 0xFF;
    unsigned int c;
    int cw;
    int chh;
    int x0;
    int y0;
    int n;
    int k, span, rows, style, ix, iy, id;
    unsigned int bit;

    ygBasicWindow_Draw(dl, &w->menu);
    if (w->keep_dl)
        *dl = start;
    switch (w->state) {
    case 2:
        c = lYgSelWnd_GetWndAnimCount(w);
        if (c < 3)
            alpha = 0;
        else if (c == 3)
            alpha = 0x80;
        break;
    case 5:
        c = lYgSelWnd_GetWndAnimCount(w);
        if (c < 2)
            alpha = 0x80;
        else
            alpha = 0;
        break;
    case 3:
    case 4:
        break;
    default:
        return;
    }
    if (alpha == 0)
        return;
    if ((d = &w->def)->visible == 0)
        return;
    x0 = d->x + d->pad_l + 4;
    y0 = ygBasicWindow_GetWndStringBottom(&w->menu, d) + 1;
    if (w->center) {
        style = w->style;
        if (style != 0) {
            int m = w->count;

            rows = w->rows;
            if (rows != 0 && rows < m)
                m = rows;
            if (style & 1) {
                span = w->item_w * m;
                k = d->x + d->w - d->pad_r - 4 - x0;
                if (span < k)
                    x0 += (k - span) / 2;
            } else {
                span = w->item_h * m;
                k = d->y + d->h - d->pad_b - 4 - y0;
                if (span < k)
                    y0 += (k - span) / 2;
            }
        }
    }
    ix = x0;
    iy = y0;
    cw = d->x + d->w - ix - d->pad_r - 5;
    chh = d->y + d->h - iy - d->pad_b - 5;
    start = *dl;
    if (w->draw_all != 0) {
        *dl = w->draw_all(start, ix, iy, cw, chh);
    } else {
        n = w->count;
        if (w->draw_before != 0)
            *dl = w->draw_before(start, ix, iy, cw, chh);
        rows = w->rows;
        if (rows != 0 && rows < n)
            n = rows;
        if (w->style != 0) {
            int i;

            for (i = 0; i < n; i++) {
                id = i + w->scroll;
                bit = 1 << id;
                if (w->selected & bit) {
                    if (w->draw_selected != 0)
                        *dl = w->draw_selected(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                    else
                        *dl = YgSelWnd_DrawSelectItemBG(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                }
                if (w->cursor == i) {
                    if (w->no_cancel) {
                        *dl = w->draw_cursor != 0
                                  ? w->draw_cursor(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h)
                                  : YgSelWnd_DrawSelectCsr(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                    } else {
                        if (w->draw_selected != 0)
                            *dl = w->draw_selected(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                        else
                            *dl = YgSelWnd_DrawSelectItemBG(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                    }
                }
                if (w->draw_item != 0)
                    *dl = w->draw_item(*dl, (unsigned short)id, ix, iy);
                if (w->selected & bit) {
                    if (w->draw_selected_post != 0)
                        *dl = w->draw_selected_post(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                }
                if (w->cursor == i) {
                    if (w->no_cancel) {
                        if (w->draw_cursor_post != 0)
                            *dl = w->draw_cursor_post(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                    } else {
                        if (w->draw_selected_post != 0)
                            *dl = w->draw_selected_post(*dl, w, ix + w->item_x, iy + w->item_y, w->cursor_w, w->cursor_h);
                    }
                }
                if (w->style & 1)
                    ix += w->item_w;
                else
                    iy += w->item_h;
            }
        }
        if (w->scroll > 0) {
            *dl = EhGimPckt_SetTextureSimple(*dl, w->icon_gim);
            if (w->style & 1)
                *dl = YgSelWnd_DrawScrollTriangle(*dl, x0 - w->arrow_off, y0 + ((unsigned int)w->item_h >> 1), 2);
            else
                *dl = YgSelWnd_DrawScrollTriangle(*dl, x0 + ((unsigned int)w->item_w >> 1), y0 - w->arrow_off, 1);
        }
        if (w->rows > 0) {
            if (w->scroll + w->rows < w->count) {
                *dl = EhGimPckt_SetTextureSimple(*dl, w->icon_gim);
                if (w->style & 1)
                    *dl = YgSelWnd_DrawScrollTriangle(*dl, ix + w->arrow_off, y0 + ((unsigned int)w->item_h >> 1), 3);
                else
                    *dl = YgSelWnd_DrawScrollTriangle(*dl, x0 + ((unsigned int)w->item_w >> 1), iy + w->arrow_off, 0);
            }
        }
        switch (w->buttons) {
        case 1:
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + (d->w - 0x3C) / 2, iy + 10, 1, w->button == 1);
            break;
        case 2:
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 - 0x46, iy + 10, 1, w->button == 1);
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 + 10, iy + 10, 4, w->button == 4);
            break;
        case 3:
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 - 0x46, iy + 10, 2, w->button == 2);
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 + 10, iy + 10, 3, w->button == 3);
            break;
        case 4:
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 - 0x60, iy + 10, 2, w->button == 2);
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + (d->w - 0x3C) / 2, iy + 10, 3, w->button == 3);
            *dl = YgSelWnd_DrawButton(*dl, w, d->x + d->w / 2 + 0x24, iy + 10, 4, w->button == 4);
            break;
        case 0:
            break;
        }
        if (w->draw_after != 0)
            *dl = w->draw_after(*dl, x0, y0, cw, chh);
    }
    /* fade: scale every ambient alpha command (0x58) emitted above */
    if (alpha < 0xFF && start < (unsigned int *)*dl) {
        do {
            unsigned int op = (*start >> 24) & 0xFF;

            if (op == 0x58)
                *start = (op << 24) | ((int)((*start & 0xFF) * alpha) / 0xFF & 0xFF);
            start++;
        } while (start < (unsigned int *)*dl);
    }
}

/* Rodada 30: a entrada (depois do switch) e a leitura do pad são helpers inline com return em cada saída;
   o mwcc deixa os "b; nop" sem preencher no fim de cada corpo inlinado (docs/matching.md, rodada 30). */
/* Advances the widget one frame. Returns -3 when idle, -2 when cancelled, the selected list index
   or button when accepted, -1 otherwise. */
static inline int menu_bit_off(unsigned char bits, int k)
{
    return !((bits & (1 << k)) ? 1 : 0);
}

static inline int menu_opened(MenuWidget *w, int st)
{
    if (ygBasicWindow_IsFinishAnim(&w->menu, &w->def) == 0)
        return 0;
    w->state = st;
    return 1;
}

static inline int menu_input(MenuWidget *w, PadState *pad)
{
    unsigned int pressed;
    unsigned int accept;
    unsigned char bits, b, nb;
    int i, k, n, style;

    pressed = pad->b.trig;
    accept = YgSys_GetAssignButton(0);
    if (pressed & YgSys_GetAssignButton(1)) {
        if (!w->cancel_blocked) {
            YgSys_SndPlaySE(0x6214);
            w->cancelled = 1;
            if (w->cancel_resets) {
                if (w->style != 0) {
                    if (w->rows > 0 && w->initial >= w->scroll + w->rows) {
                        w->cursor = w->rows - 1;
                        w->scroll = w->initial - w->cursor;
                    } else {
                        w->cursor = w->initial;
                    }
                    w->state = 4;
                }
                if (w->buttons != 0) {
                    w->button = w->initial;
                    w->state = 4;
                }
            } else if (w->keep_open) {
                return -2;
            } else {
                YgSelWnd_ReqestCloseAnim(w);
            }
        } else {
            YgSys_SndPlaySE(0x6215);
        }
    } else if (pressed & accept) {
        if (w->accept_blocked)
            return -1;
        if (w->style != 0 && (w->disabled >> (w->scroll + w->cursor)) & 1) {
            YgSys_SndPlaySE(0x6215);
        } else {
            YgSys_SndPlaySE(0x6213);
            w->accepted = 1;
            w->state = 4;
        }
    } else if ((style = w->style) != 0) {
        if (style & 1) {
            if (pad->b.rep & 0x80) {
                YgSelWnd_SelCsrDec(w);
                YgSys_SndPlaySE(0x6212);
            }
            if (pad->b.rep & 0x20) {
                YgSelWnd_SelCsrInc(w);
                YgSys_SndPlaySE(0x6212);
            }
        } else {
            if (pad->b.rep & 0x10) {
                YgSelWnd_SelCsrDec(w);
                YgSys_SndPlaySE(0x6212);
            }
            if (pad->b.rep & 0x40) {
                YgSelWnd_SelCsrInc(w);
                YgSys_SndPlaySE(0x6212);
            }
        }
    } else if ((n = w->buttons) != 0) {
        bits = menu_button_bits[n];
        b = w->button;
        nb = b;
        if (pad->b.rep & 0x80) {
            for (i = 1; i < 8; i++) {
                if (menu_bit_off(bits, (b + 8 - i) & 7))
                    continue;
                nb = (b + 8 - i) & 7;
                break;
            }
            if (b != nb) {
                YgSys_SndPlaySE(0x6212);
                w->button = nb;
            }
        }
        if (pad->b.rep & 0x20) {
            for (i = 1, k = nb + 1; i < 8; i++, k++) {
                if (menu_bit_off(bits, k & 7))
                    continue;
                nb = (nb + i) & 7;
                break;
            }
            if (w->button != nb) {
                YgSys_SndPlaySE(0x6212);
                w->button = nb;
            }
        }
    }
    return -1;
}

static inline PadState *menu_pad(MenuWidget *w)
{
    if (w->pad == 0)
        return EhPad_Get();
    return w->pad;
}

int YgSelWnd_Cont(MenuWidget *w)
{
    PadState *pad = menu_pad(w);

    switch (w->state) {
    case 2:
        menu_opened(w, 3);
        return -1;
    case 5:
        if (ygBasicWindow_IsFinishAnim(&w->menu, &w->def) != 0) {
            w->state = 6;
        } else {
            return -1;
        }
        /* fall through */
    case 6:
        if (w->cancelled)
            return -2;
        if (w->style != 0)
            return w->scroll + w->cursor;
        if (w->buttons != 0)
            return w->button;
        /* fall through */
    case 3:
        if (w->cancelled)
            return -2;
        if (w->accepted) {
            if (w->style != 0)
                return w->scroll + w->cursor;
            if (w->buttons != 0)
                return w->button;
        } else if (w->no_input) {
            return -1;
        }
        break;
    case 4:
        if (w->blink++ > 8) {
            w->blink = 0;
            if (w->keep_open) {
                w->state = 3;
                if (w->cancelled)
                    return -2;
                if (w->style != 0)
                    return w->scroll + w->cursor;
                if (w->buttons != 0)
                    return w->button;
            } else {
                YgSelWnd_ReqestCloseAnim(w);
            }
        }
        return -1;
    default:
        return -3;
    }
    return menu_input(w, pad);
}

void YgSelWnd_DecideButton(MenuWidget *w, unsigned char b)
{
    w->button = b;
    w->accepted = 1;
    w->state = 4;
}

/* Moves the cursor (and scroll) to list entry `index` and accepts it. */
void YgSelWnd_DecideSelect(MenuWidget *w, int index)
{
    int rows = w->rows;

    if (rows > 0 && index >= rows) {
        w->cursor = rows - 1;
        w->scroll = index - w->cursor;
    } else {
        w->cursor = index;
    }
    w->accepted = 1;
    w->state = 4;
}

void YgSelWnd_ReqestCloseAnim(MenuWidget *w)
{
    ygBasicWindow_ReqestCloseAnim(&w->menu, &w->def);
    if (w->def.close_anim < 1)
        w->state = 6;
    else
        w->state = 5;
}

void YgSelWnd_Term(MenuWidget *w)
{
    ygBasicWindow_DeleteWindow(&w->menu, &w->def);
    ygBasicWindow_Term(&w->menu);
    w->state = 0;
}

/* One button (60 x 24 from buttom_icon1.gim) with its localized label; `lit` draws the
   highlighted frame and, while blinking, the flashing overlay. */
void *YgSelWnd_DrawButton(void *dl, MenuWidget *w, int x, int y, int which, int lit)
{
    int show = lit;
    unsigned short *label;
    unsigned int t;
    int u, v, tw, dy;

    if (w->state == 4 && !((w->blink >> 1) & 1) && lit == 1)
        show = 0;
    dl = EhGimPckt_SetTextureSimple(dl, w->icon_gim);
    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    dl = EhPckt_GuTexFilter(dl, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 60, 24, 60, 24);
    if (show != 0) {
        if (which >= 3) {
            u = 0;
            v = 24;
        } else if (which != 0) {
            u = 60;
            v = 0;
        } else {
            u = 60;
            v = 24;
        }
        dl = EhPckt_GuDrawSprite(dl, x, y, 0, u, v, 0, 0);
        dl = EhPckt_GuDrawSprite(dl, x, y, 0, 0, 48, 0, 0);
    } else {
        dl = EhPckt_GuDrawSprite(dl, x, y, 0, 0, 0, 0, 0);
    }
    if (lit != 0 && w->state != 4) {
        t = *EhGe_GetInfo() % 33;
        if (t > 16)
            t = 33 - t;
        t = (t << 7) >> 4 & 0xFF;
        dl = EhPckt_GuAmbientColor(dl, t | (t << 8 | (t << 24 | t << 16)));
        dl = EhPckt_GuBlendFunc(dl, 0, 2, 10, 0xFFFFFFFF, 0xFFFFFFFF);
        dl = EhPckt_GuSpriteMode(dl, 60, 24, 60, 24);
        dl = EhPckt_GuDrawSprite(dl, x, y, 0, 60, 48, 0, 0);
        dl = EhPckt_GuBlendFunc(dl, 0, 2, 3, 0, 0);
    }
#if VERSION == VERSION_JP
    label = menu_button_labels[which];
#else
    label = menu_button_labels[YgSys_GetLang()][which];
#endif
    if (label != 0) {
        YgFont_SetSize(10, 12);
        YgFont_SetDefaultColor(0xFF000000);
#if VERSION >= VERSION_US
        YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0xF00, label), 12);
#endif
        tw = YgFont_GetStrWidth(label) >> 6;
        YgFont_SetEhPckt(dl);
        dy = (24 - (YgFont_GetStrHeight() >> 6)) / 2;
        y = y + dy + 1;
        x += (60 - tw) / 2;
        YgFont_PrintLine64(x * 64, y * 64, (480 - x) * 64, label);
        dl = YgFont_GetEhPckt();
    }
    return dl;
}

/* The list cursor: a pulsing light-blue box (lYgSelWnd_DrawSelCsrBasic); hidden on the off phase of the
   accept blink. */
void *YgSelWnd_DrawSelectCsr(void *dl, MenuWidget *w, int x, int y, int cw, int ch)
{
    unsigned int color = 0xA00080FF;
    unsigned int t;

    if (w->state == 4) {
        if (!((w->blink >> 1) & 1))
            return dl;
    } else {
        t = *EhGe_GetInfo() % 33;
        if (t > 16)
            t = 33 - t;
        color = (unsigned char)(((t << 7) >> 4) + 0x7F) << 24 | 0x80FF;
    }
    dl = EhGimPckt_SetTextureSimple(dl, w->menu.window_gim);
    dl = EhPckt_GuAmbientColor(dl, color);
    return lYgSelWnd_DrawSelCsrBasic(dl, x, y, cw, ch);
}

/* Highlight box of a selected entry (steady color). */
void *YgSelWnd_DrawSelectItemBG(void *dl, MenuWidget *w, int x, int y, int cw, int ch)
{
    dl = EhGimPckt_SetTextureSimple(dl, w->menu.window_gim);
    dl = EhPckt_GuAmbientColor(dl, 0x803A768D);
    return lYgSelWnd_DrawSelCsrBasic(dl, x, y, cw, ch);
}

/* 9-slice box from the 12 x 12 corner pieces at (0..12, 112..124) of the window texture; returns
   the list (YgSelWnd_DrawSelectCsr passes it on). */
void *lYgSelWnd_DrawSelCsrBasic(void *dl, int x, int y, int w, int h)
{
    int y1, x1;

    dl = EhPckt_GuTexFilter(dl, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 4, 4, 4, 4);
    dl = EhPckt_GuDrawSprite(dl, x, y, 0, 0, 0x70, 0, 0);
    x1 = x + w - 4;
    dl = EhPckt_GuDrawSprite(dl, x1, y, 0, 8, 0x70, 0, 0);
    y1 = y + h - 4;
    dl = EhPckt_GuDrawSprite(dl, x, y1, 0, 0, 0x78, 0, 0);
    dl = EhPckt_GuDrawSprite(dl, x1, y1, 0, 8, 0x78, 0, 0);
    if (w > 8) {
        dl = EhPckt_GuSpriteMode(dl, 4, 4, w - 8, 4);
        dl = EhPckt_GuDrawSprite(dl, x + 4, y, 0, 4, 0x70, 0, 0);
        dl = EhPckt_GuDrawSprite(dl, x + 4, y1, 0, 4, 0x78, 0, 0);
    }
    if (h > 8) {
        dl = EhPckt_GuSpriteMode(dl, 4, 4, 4, h - 8);
        dl = EhPckt_GuDrawSprite(dl, x, y + 4, 0, 0, 0x74, 0, 0);
        dl = EhPckt_GuDrawSprite(dl, x1, y + 4, 0, 8, 0x74, 0, 0);
    }
    if (w > 8 && h > 8) {
        dl = EhPckt_GuSpriteMode(dl, 4, 4, w - 8, h - 8);
        dl = EhPckt_GuDrawSprite(dl, x + 4, y + 4, 0, 4, 0x74, 0, 0);
    }
    return dl;
}

/* Animation counter of the widget's window item (0 when not found). */
int lYgSelWnd_GetWndAnimCount(MenuWidget *w)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (w->menu.items[i]->def == &w->def)
            return w->menu.items[i]->counter;
    }
    return 0;
}

void YgSelWnd_SelCsrDec(MenuWidget *w)
{
    int i;

    if (w->skip_disabled) {
        for (i = 0; i < (int)w->count; i++) {
            lYgSelWnd_SelCsrDecLocal(w);
            if (!((w->disabled >> (w->scroll + w->cursor)) & 1))
                return;
        }
    } else {
        lYgSelWnd_SelCsrDecLocal(w);
    }
}

/* One entry up: cursor, then scroll, then (unless no_wrap) to the last entry. */
void lYgSelWnd_SelCsrDecLocal(MenuWidget *w)
{
    int rows = w->rows;
    int cur = w->cursor;
    int count = w->count;
    int scroll = w->scroll;
    int vis = rows;

    if (count < rows)
        vis = count;
    if (cur == 0) {
        if (scroll == 0) {
            if (!w->no_wrap) {
                if (rows == 0) {
                    cur = count - 1;
                } else {
                    scroll = count - vis;
                    cur = vis - 1;
                }
            }
        } else {
            scroll--;
        }
    } else {
        cur--;
    }
    w->cursor = cur;
    w->scroll = scroll;
}

void YgSelWnd_SelCsrInc(MenuWidget *w)
{
    int i;

    if (w->skip_disabled) {
        for (i = 0; i < (int)w->count; i++) {
            lYgSelWnd_SelCsrIncLocal(w);
            if (!((w->disabled >> (w->scroll + w->cursor)) & 1))
                return;
        }
    } else {
        lYgSelWnd_SelCsrIncLocal(w);
    }
}

/* One entry down: cursor, then scroll, then (unless no_wrap) back to the first entry. */
void lYgSelWnd_SelCsrIncLocal(MenuWidget *w)
{
    int cur = w->cursor;
    int rows = w->rows;
    int scroll = w->scroll;
    int count = w->count;
    int vis = rows;

    if (count < rows)
        vis = count;
    if (rows == 0) {
        if (w->no_wrap && cur >= count - 1) {
            cur = count - 1;
        } else if (count == 0) {
            cur = 0;
        } else {
            cur = (cur + 1) % count;
        }
    } else if (cur >= vis - 1) {
        if (scroll >= count - vis) {
            if (!w->no_wrap) {
                cur = 0;
                scroll = 0;
            }
        } else {
            scroll++;
        }
    } else {
        cur++;
    }
    w->cursor = cur;
    w->scroll = scroll;
}

/* Scroll arrow (12 x 12 from the icon texture row at v = 72), blinking with the frame counter. */
void *YgSelWnd_DrawScrollTriangle(void *dl, int x, int y, int dir)
{
    if (((*EhGe_GetInfo() >> 3) & 3) == 0)
        return dl;
    switch (dir) {
    case 2:
        x -= 12;
        y -= 6;
        break;
    case 3:
        y -= 6;
        break;
    case 1:
        x -= 6;
        y -= 12;
        break;
    case 0:
        x -= 6;
        break;
    }
    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    dl = EhPckt_GuTexFilter(dl, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 12, 12, 12, 12);
    return EhPckt_GuDrawSprite(dl, x, y, 0, dir * 12, 0x48, 0, 0);
}
