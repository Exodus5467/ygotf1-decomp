// @range 0x08806654-0x08806F0C
// @rodata 0x08819C08-0x08819C2C
/* Frame drawing: the export called once per frame (clear, background, info strip, panes, popups,
   fade), the popup layer over the panes (focus frame, help window, the popup of each state) and the
   card info strip (same source as libselect_card sc_draw.c and sc_info.c). */
#include "region.h"
#include "libdeck_swap.h"

void *ds_draw_bg(void *list);
void *ds_draw_info(void *list, DsCursor *c);
void *ds_draw_panes(void *list);
void *ds_draw_overlay(void *list);
int ds_osk_update(int id);
void *ds_draw_sort_menu(void *list);
void *ds_draw_action_menu(void *list);
void *ds_sort_menu_draw(void *list);
void *ds_draw_confirm(void *list);
void *ds_draw_result(void *list);
void *ds_draw_detail(void *list);
void *ds_popup_draw(void *list);
void *YgSys_CardDetail_DrawSimple(void *list, DsScroll *s);
unsigned short *YgSys_CardDetail_Raw_GetCardTypeText_Simple(int id);
unsigned short *CARD_GetCardDesc(int id);
int YgFont_GetNextDrawXPos(void);
void *ds_draw_type_icon(void *list, unsigned short x, unsigned short y, unsigned short type);
void *ds_draw_attr_icon(void *list, unsigned short x, unsigned short y, unsigned short attr);
void *ds_draw_kind_icon(void *list, unsigned short x, unsigned short y, unsigned short kind);

/* export: once per frame */
void libdeck_swap_08806654(void)
{
    void *list;

    switch (ds.state) {
    case 0:
    case 10:
        list = EhPckt_Open(0, 0);
        list = EhPckt_GuClearColor(list, 0xFF000000);
        list = EhPckt_GuClearStencil(list, 0);
        list = EhPckt_GuClearDepth(list, 0);
        list = EhPckt_GuClear(list, 0x17);
        EhPckt_Close(list);
        break;
    default:
        if (dsv.info) {
            YgSys_PerfectDetail_Draw();
            break;
        }
        list = EhPckt_Open(0, 0);
        list = EhPckt_GuClearColor(list, 0xFF000000);
        list = EhPckt_GuClearStencil(list, 0);
        list = EhPckt_GuClearDepth(list, 0);
        list = EhPckt_GuClear(list, 0x17);
        EhPckt_Close(list);
        list = EhPckt_Open(4, 0);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuTexFunc(list, 0, 1);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuDisable(list, 1);
        list = ds_draw_bg(list);
        list = ds_draw_info(list, &dsv.cursor);
        list = ds_draw_panes(list);
        list = ds_draw_overlay(list);
        YgFade_Draw(&list);
        EhPckt_Close(list);
        if (dsv.busy && ds_osk_update(4))
            dsv.busy = 0;
        break;
    }
}

/* focus frame and help window (help position away from the cursor), then the state's popup */
void *ds_draw_overlay(void *list)
{
    DsRect *f = &ds.focus;
    int hx;
    int hy;

    switch (ds.state) {
    case 7:
    case 8:
        if (dsv.mode > 1) {
            if (dsv.mode < 4) {
                hx = dsv.pane[0].lay.x + 2;
                if (f->y + f->h / 2 > 0x88)
                    hy = 0x36;
                else
                    hy = 0xA2;
            } else {
                if (dsv.side == 0)
                    hx = HINT_X1;
                else
                    hx = HINT_X0;
                hy = 0x70;
            }
        } else {
            /* the view shifted by side panes: pane[0] is the cursor's pane */
            DsView *v = (DsView *)((char *)&dsv + dsv.side * sizeof(DsPane));

            if (v->pane[0].list_mode == 1)
                hx = HINT_X2;
            else if (f->x + f->w > v->pane[0].lay.x + v->pane[0].lay.w / 2)
                hx = v->pane[0].lay.x + 2;
            else
                hx = HINT_X2;
            if (f->y + f->h / 2 > 0x88)
                hy = 0x36;
            else
                hy = 0xA2;
        }
    case 1:
        list = ds_draw_frame(list, f->x, f->y, f->w, f->h, res_get(0x8006), *(int *)EhGe_GetInfo());
    }
    switch (ds.state) {
    case 0:
        break;
    case 1:
        break;
    case 2:
        list = ds_draw_sort_menu(list);
        break;
    case 3:
        list = ds_draw_action_menu(list);
        break;
    case 4:
        list = ds_sort_menu_draw(list);
        break;
    case 5:
        list = ds_draw_confirm(list);
        break;
    case 6:
        list = ds_draw_result(list);
        break;
    case 7:
        list = ds_draw_help(list, hx, hy, 0, 0xF001, res_get(0x8013), res_get(0x8033));
        list = ds_draw_detail(list);
        break;
    case 8:
        list = ds_draw_help(list, hx, hy, 1, 0xF001, res_get(0x8013), res_get(0x8033));
        break;
    }
    if (dsv.popup != 0)
        list = ds_popup_draw(list);
    return list;
}

/* the strip under the panes: the card list's own strip in one-pane modes, else name, icons, level,
   ATK/DEF and the description scrolling sideways */
void *ds_draw_info(void *list, DsCursor *c)
{
    void *r;
    int x;
    int w;
    int x2;
    unsigned short level;

    if (dsv.mode < 4) {
        r = YgSys_CardDetail_DrawSimple(list, &dsv.cursor.scroll);
        if (c->id == 0)
            return r;
        if (YgSys_IsVisible(c->id))
            r = ds_draw_flag_icon(r, PT(0x7B, 0x87), 2, res_get(0x800A));
    } else {
    if (c->id == 0)
        return list;
    list = ds_draw_kind_icon(list, 0x146, 0x100, CARD_GetAttr(c->id));
    if (CARD_IsMonster(c->id)) {
        list = ds_draw_type_icon(list, 0x158, 0x100, CARD_GetType(c->id));
        level = CARD_GetLevel(c->id);
        list = ds_draw_level(list, PT(0x16B, 0x103), level, 0xFFFFFFFF, res_get(0x8009));
        list = ds_draw_stat(list, (unsigned short)CARD_GetAtk2(c->id) << 16 | 2, PT(0x187, 0x102), 0xC0A, 0xFFFFFFFF, res_get(0x8009));
        list = ds_draw_stat(list, (unsigned short)CARD_GetDef2(c->id) << 16 | 3, PT(0x1B3, 0x102), 0xC0A, 0xFFFFFFFF, res_get(0x8009));
    } else if (CARD_GetIcon(c->id) != 0) {
        list = ds_draw_attr_icon(list, 0x158, 0x100, CARD_GetIcon(c->id));
    }
    YgFont_SetEhPckt(list);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFF00FFFF);
#if VERSION == VERSION_JP /* JP: no matrix font for the name, the type follows it directly (no fit) */
    YgFont_PrintLine64(0x180, 0x3CC0, 0x6C80, CARD_GetCardName(c->id));
    YgFont_SetDefaultColor(0xFF00FF00);
    x2 = YgFont_GetNextDrawXPos();
    YgFont_PrintLine64(x2, 0x3CC0, 0x6B00 - x2, YgSys_CardDetail_Raw_GetCardTypeText_Simple(c->id));
#else
    if (YgSys_GetLang() != 0)
        YgFont_SetMatrixFontFlg(1);
    YgFont_PrintLine64(0x180, 0x3CC0, 0x6C80, CARD_GetCardName(c->id));
    if (YgSys_GetLang() != 0)
        YgFont_SetMatrixFontFlg(0);
    YgFont_SetDefaultColor(0xFF00FF00);
    x2 = YgFont_GetNextDrawXPos() + 0x40;
    YgFont_PrintLineFit64(x2, 0x3CC0, 0x6B00 - x2, YgSys_CardDetail_Raw_GetCardTypeText_Simple(c->id));
#endif
    list = YgFont_GetEhPckt();
    list = EhPckt_GuScissor(list, 6, 0x100, 0x13D, 0x110);
    list = EhPckt_GuEnable(list, 2);
    YgFont_SetEhPckt(list);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    if (YgSys_GetLang() != 0)
        YgFont_SetWordSeparateFlg(0);
    x = 0x180 - dsv.scroll_pos;
    w = dsv.scroll_pos + 0x5500;
    YgFont_PrintLine64(x, 0x4080, w, CARD_GetCardDesc(c->id));
    if (dsv.scroll_max > 0) {
        x2 = YgFont_GetNextDrawXPos() + 0x2780;
        if (x2 < w + x)
            YgFont_PrintLine64(x2, 0x4080, w - (x2 - x), CARD_GetCardDesc(c->id));
    }
    if (YgSys_GetLang() != 0)
        YgFont_SetWordSeparateFlg(1);
    list = YgFont_GetEhPckt();
    r = EhPckt_GuDisable(list, 2);
    }
    return r;
}
