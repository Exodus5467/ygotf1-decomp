// @range 0x0882B7C8-0x0882BE80
// @rodata 0x08839A74-0x08839AD4
/* Yes/no dialog of the field (field_dlg) and the panel of the face buttons of the scene commands:
   which buttons are offered and which one was pressed. */
#include "libfield.h"
#include "region.h"

int YgFont_GetStrWidth(unsigned short *text);
unsigned short YgSys_GetAssignButton(int flag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *fld_draw_cell(void *list, int x, int y, int u, int v, int sw, int sh, int dw, int dh);
void *fld_draw_cell1(void *list, int x, int y, int u, int v, int w, int h);
void *fld_draw_frame(void *list, int x, int y, int u, int v, int cw, int ch, int w, int h, int l, int t,
                     int r, int b);

/* text offsets of the four buttons in the panel, by language */
const FdlgPos fdlg_pos[6][4] = {
    { { 109, 47 }, { 61, 20 }, { 7, 47 }, { 61, 75 } },
#if VERSION >= VERSION_EU
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
    { { 66, 75 }, { 66, 20 }, { 4, 47 }, { 103, 47 } },
    { { 63, 75 }, { 66, 20 }, { 9, 47 }, { 104, 47 } },
    { { 64, 75 }, { 61, 20 }, { 5, 47 }, { 108, 47 } },
    { { 58, 75 }, { 60, 20 }, { 9, 47 }, { 109, 47 } },
#else
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
    { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } },
#endif
};

void fld_dlg_open(unsigned short *text, int buttons, int button)
{
    MenuWidget *w = &field_dlg.w;
    MenuItemDef *d = &field_dlg.w.def;
    int init;
    int tw;
    int x;
    int y;
    int wd;
    int h;

    if (field_dlg.open != 0)
        return;
    memset(w, 0, sizeof(*w));
    switch (buttons) {
    case 2:
    default:
        init = 4;
        break;
    case 3:
        init = 3;
        break;
    }
    d->visible = 1;
    d->auto_size = 1;
    d->open_anim = 1;
    d->close_anim = 1;
    d->font_flag4 = 1;
    d->pad_t = 8;
    d->pad_l = 10;
    d->pad_r = 10;
    d->color = 0xFFFFFFFF;
    d->style = 0;
    d->x = 0;
    d->y = 0;
    d->pad_b = 0;
    d->text = text;
    d->font_flag8000 = RUBY_LANG() == 0;
    d->font_size = 0xD;
    d->text_color = 0xFF000000;
    w->no_cancel = 1;
    w->cancel_resets = 1;
    w->buttons = buttons;
    w->button = button;
    w->initial = init;
    w->heap = fld_heap_get();
    YgSelWnd_Init(w);
    d->x = 240.0f - d->w * 0.5f;
    d->y = 136.0f - d->h * 0.5f;
    YgFont_SetRubyCharFlg(d->font_flag8000);
    YgFont_SetSize(d->font_size, d->font_size);
    YgFont_SetShadowFlg(d->font_flag4);
    tw = (YgFont_GetStrWidth(text) >> 6) + 1;
    ygBasicWindow_GetWndStringRect(&w->menu, d, &x, &y, &wd, &h);
    if (tw < wd)
        d->pad_l += (short)(int)((wd - tw) * 0.5f);
    fld_story_flag(0x621A, 0);
    field_dlg.open = 1;
}

int fld_dlg_update(void)
{
    MenuWidget *w = &field_dlg.w;
    int r = YgSelWnd_Cont(w);

    if (r != -1) {
        YgSelWnd_Term(w);
        field_dlg.open = 0;
    }
    return r;
}

void *fld_dlg_draw(void *list)
{
    MenuWidget *w = &field_dlg.w;

    if (field_dlg.open == 0)
        return list;
    menu_draw(&list, w);
    return list;
}

/* index of the face button of mask pressed in pad (0 ok, 1 triangle, 2 square, 3 cancel), or -1 */
int fdlg_button(PadState *pad, unsigned int mask)
{
    int ret = -1;
    int ok;
    int tri;
    int sq;
    int cancel;

    switch (YgSys_GetSaleZone()) {
    case 1:
    default:
        ok = 0x4000;
        tri = 0x1000;
        sq = 0x8000;
        cancel = 0x2000;
        break;
    case 0:
        ok = 0x2000;
        tri = 0x1000;
        sq = 0x8000;
        cancel = 0x4000;
        break;
    }
    if ((mask & 1) && (pad->b.trig & ok))
        ret = 0;
    if ((mask & 2) && (pad->b.trig & tri))
        ret = 1;
    if ((mask & 4) && (pad->b.trig & sq))
        ret = 2;
    if ((mask & 8) && (pad->b.trig & cancel))
        ret = 3;
    return ret;
}

void *fdlg_draw_buttons(void *list, unsigned int mask)
{
    const FdlgPos *p = fdlg_pos[YgSys_GetLang()];
    unsigned short *text;

    list = EhGimPckt_SetTextureSimple(list, fld_gim_get(0));
    list = fld_draw_frame(list, 0xA0, 0x9F, 0x59, 0x3B, 10, 10, EUV(0xA1, 0xA5), 0x50, 4, 5, 4, 5);
    list = fld_draw_cell1(list, 0xA0, 0x91, 0x59, 0x2B, 3, 0x10);
    list = fld_draw_cell1(list, 0xCA, 0x91, 0x5F, 0x2B, 8, 0x10);
    list = fld_draw_cell(list, 0xA3, 0x91, 0x5C, 0x2B, 3, 0x10, 0x27, 0x10);
    list = fld_draw_cell1(list, 0xD9, 0xB4, 0x2A, 0x20, 0x2F, 0x26);
    list = fld_draw_cell1(list, 0xA5, 0x94, 0x59, 0x20, 0x17, 0xB);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0xD, 0xD);
    YgFont_SetShadowFlg(1);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    if (mask & 1) {
        text = YgSys_GetStrFromResource(fld_gim_get(5), 1);
#if VERSION >= VERSION_EU
        YgFont_PrintLineFit64((p[0].x + 0xA0) << 6, (p[0].y + 0x91) << 6, 152 << 6, text);
#else
        YgFont_PrintLine64((p[0].x + 0xA0) << 6, (p[0].y + 0x91) << 6, (0x1E0 - (p[0].x + 0xA0)) << 6, text);
#endif
    }
    if (mask & 2) {
        text = YgSys_GetStrFromResource(fld_gim_get(5), 3);
#if VERSION >= VERSION_EU
        YgFont_PrintLineFit64((p[1].x + 0xA0) << 6, (p[1].y + 0x91) << 6, 152 << 6, text);
#else
        YgFont_PrintLine64((p[1].x + 0xA0) << 6, (p[1].y + 0x91) << 6, (0x1E0 - (p[1].x + 0xA0)) << 6, text);
#endif
    }
    if (mask & 4) {
        text = YgSys_GetStrFromResource(fld_gim_get(5), 2);
#if VERSION >= VERSION_EU
        YgFont_PrintLineFit64((p[2].x + 0xA0) << 6, (p[2].y + 0x91) << 6, 60 << 6, text);
#else
        YgFont_PrintLine64((p[2].x + 0xA0) << 6, (p[2].y + 0x91) << 6, (0x1E0 - (p[2].x + 0xA0)) << 6, text);
#endif
    }
    if (mask & 8) {
        text = YgSys_GetStrFromResource(fld_gim_get(5), 6);
#if VERSION >= VERSION_EU
        YgFont_PrintLineFit64((p[3].x + 0xA0) << 6, (p[3].y + 0x91) << 6, 60 << 6, text);
#else
        YgFont_PrintLine64((p[3].x + 0xA0) << 6, (p[3].y + 0x91) << 6, (0x1E0 - (p[3].x + 0xA0)) << 6, text);
#endif
    }
    YgFont_PrintLine64(0xBD << 6, 0x93 << 6, (0x1E0 - 0xBD) << 6, YgSys_GetStrFromResource(fld_gim_get(5), 0x69));
    return YgFont_GetEhPckt();
}
