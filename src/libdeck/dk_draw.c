// @range 0x0880DBD0-0x0880E4D0
// @rodata 0x088225B8-0x088225D8
// @data 0x08822ED8-0x08822EE4
/* Frame drawing: the draw callback (clear, background, card info, panes, popups, fade or the system
   keyboard), the popup layer over the panes (focus frame, help window placed away from the cursor,
   the popup of each state), and the background: bg.ehf, d_window0.ehf, the deck name and owned
   card count, and the row lines of the list panes. */
#include "libdeck.h"

typedef struct DkLineVtx {             /* EhPckt_GuDrawArray vertex: colour + position, 12 bytes */
    unsigned int color;
    unsigned short x, y, z;
    unsigned short pad;
} DkLineVtx;

void *EhPckt_GuClearColor(void *list, unsigned int color);
void *EhPckt_GuClearStencil(void *list, unsigned int z);
void *EhPckt_GuClearDepth(void *list, unsigned int s);
void *EhPckt_GuClear(void *list, unsigned int flags);
void YgFont_SetEhPckt(void *list);
void *YgFont_GetEhPckt(void);

extern unsigned short dk_owned_kinds;   /* 0x095D2438 card kinds owned */
void *dk_draw_headers(void *list);
void *dk_draw_info(void *list, DkCursor *c);
void *dk_draw_panes(void *list);
void *dk_draw_overlay(void *list);
void *dk_draw_bg_ehf(void *list);
void *dk_draw_window(void *list);
void *dk_draw_title(void *list);
void *dk_draw_grid_lines(void *list, unsigned short mode);
void dk_line(DkLineVtx *v, unsigned short x, unsigned short y, unsigned short w);
void *dk_draw_bg(void *list);
void *dk_draw_attr_counts(void *list);
void *dk_draw_attr_bars(void *list);
void *dk_flight_draw(void *list);
void *dk_action_draw(void *list);
void *dk_sort_menu_draw(void *list);
void *dk_fmenu_draw(void *list);
void *dk_draw_word(void *list);
void *dk_draw_detail(void *list);
void *dk_popup_draw(void *list);
void *dk_draw_frame(void *list, int x, int y, int w, int h, void *gim, int style);
void *dk_draw_help(void *list, int x, int y, int alt, unsigned int flags, void *gim, void *strtbl);
void *dk_draw_num_text(void *list, short x, short y, unsigned int value, int w, int ndig, int pad);

/* EhSys_ChangeMode draw callback */
void dk_draw_scene(void)
{
    void *list;

    list = EhPckt_Open(0, 0);
    list = EhPckt_GuClearColor(list, 0xFF000000);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhPckt_Close(list);
    if (dkv.loading)
        return;
    list = EhPckt_Open(4, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    list = dk_draw_bg(list);
    list = dk_draw_info(list, &dkv.cursor);
    list = dk_draw_panes(list);
    list = dk_draw_overlay(list);
    EhPckt_Close(list);
    if (dkv.busy) {
        dk_name_input_update();
    } else {
        list = EhPckt_Open(5, 0);
        list = EhPckt_GuDisable(list, 1);
        YgFade_Draw(&list);
        EhPckt_Close(list);
    }
}

/* focus frame and help window (help position away from the cursor), then the state's popup */
void *dk_draw_overlay(void *list)
{
    DkRect *f = &dk_focus;
    int hx;
    int hy;

    switch (dk_state) {
    case 6:
    case 7:
        if (dkv.mode > 1) {
            if (dkv.mode < 4) {
                hx = dkv.pane[0].lay.x + 2;
                if (f->y + f->h / 2 > 136)
                    hy = 54;
                else
                    hy = 162;
            } else {
                if (dkv.side == 0)
                    hx = DK_HINT_X1;
                else
                    hx = DK_HINT_X0;
                hy = 112;
            }
        } else {
            /* the view shifted by side panes: pane[0] is the cursor's pane */
            DkView *v = (DkView *)((char *)&dkv + dkv.side * sizeof(DkPane));

            if (v->pane[0].list_mode == 1)
                hx = DK_HINT_X2;
            else if (f->x + f->w > v->pane[0].lay.x + v->pane[0].lay.w / 2)
                hx = v->pane[0].lay.x + 2;
            else
                hx = DK_HINT_X2;
            if (f->y + f->h / 2 > 136)
                hy = 54;
            else
                hy = 162;
        }
    case 0:
        list = dk_draw_frame(list, f->x, f->y, f->w, f->h, dk_res_get(0x8006), *(int *)EhGe_GetInfo());
    }
    switch (dk_state) {
    case 0:
        break;
    case 1:
        list = dk_flight_draw(list);
        break;
    case 2:
        list = dk_action_draw(list);
        break;
    case 3:
        list = dk_sort_menu_draw(list);
        break;
    case 4:
        list = dk_fmenu_draw(list);
        break;
    case 5:
        list = dk_draw_word(list);
        break;
    case 6:
        list = dk_draw_help(list, hx, hy, 0, 0xF001, dk_res_get(0x8013), dk_res_get(0x8033));
        list = dk_draw_detail(list);
        break;
    case 7:
        list = dk_draw_help(list, hx, hy, 1, 0xF001, dk_res_get(0x8013), dk_res_get(0x8033));
        break;
    }
    if (dkv.popup != 0)
        list = dk_popup_draw(list);
    return list;
}

void *dk_draw_bg(void *list)
{
    list = dk_draw_bg_ehf(list);
    list = dk_draw_window(list);
    list = dk_draw_grid_lines(list, dkv.mode);
    list = dk_draw_title(list);
    list = dk_draw_headers(list);
    list = dk_draw_attr_counts(list);
    return dk_draw_attr_bars(list);
}

/* animated background (bg.ehf) */
void *dk_draw_bg_ehf(void *list)
{
    void *e = dk_res_get(0x8021);
    unsigned int opts[24];

    if (e == 0)
        return list;
    memset(opts, 0, sizeof(opts));
    opts[0] = EhGe_GetInfo()[0];
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, e, opts);
    list = EhfDraw_SetupViewPost(list);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    return EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
}

/* the editor window (d_window0.ehf) */
void *dk_draw_window(void *list)
{
    void *e = dk_res_get(0x8022);
    unsigned int opts[24];

    if (e == 0)
        return list;
    memset(opts, 0, sizeof(opts));
    opts[0] = EhGe_GetInfo()[0];
    list = EhfDraw_SetupViewPre(list);
    list = EhfDraw_DrawParam(list, e, opts);
    return EhfDraw_SetupViewPost(list);
}

#if VERSION >= VERSION_US
short dk_title_x[6] = { 0x19D, 0x1AA, 0x1AA, 0x1AA, 0x1AA, 0x1AA };
#endif

/* deck name, the "owned" label (strTbl.bin 107) and the count of cards owned */
void *dk_draw_title(void *list)
{
    YgFont_SetEhPckt(list);
    YgFont_SetSize(12, 12);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    YgFont_PrintLineFit64(0x2980, 320, 0x1BC0, (unsigned short *)dk_deck_name);
    YgFont_SetSize(11, 11);
    YgFont_PrintLineFit64(0x7040, 0x300, 0x740, YgSys_GetStrFromResource(dk_res_get(0x8033), 107));
    list = YgFont_GetEhPckt();
    YgFont_SetSize(10, 12);
    YgFont_SetDefaultColor(0xFF000000);
    return dk_draw_num_text(list, DK_TITLE_X, 5, dk_owned_kinds, 8, 4, 0);
}

/* separator lines under the rows of the list panes */
void *dk_draw_grid_lines(void *list, unsigned short mode)
{
    DkLineVtx *v = EhPckt_GuGetMemory(&list, 0x240);
    DkLineVtx *p = v;
    unsigned short n = 0;
    unsigned short y;
    int i;

    if (mode == 0) {
        for (y = 41, i = 0; i < 7; i++, p += 4) {
            dk_line(p, 151, y, 317);
            y += 30;
            n += 4;
        }
    }
    if (mode == 4 || mode == 6) {
        for (y = 41, i = 0; i < 6; i++, p += 4) {
            dk_line(p, 3, y, 225);
            y += 30;
            n += 4;
        }
    }
    if (mode == 4 || mode == 7) {
        for (y = 41, i = 0; i < 6; i++, p += 4) {
            dk_line(p, 243, y, 225);
            y += 30;
            n += 4;
        }
    }
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuDrawArray(list, 1, 0x80011C, n, 0, v);
    list = EhPckt_GuEnable(list, 9);
    return list;
}

/* a dark line w wide at (x, y) with a lighter one under it */
void dk_line(DkLineVtx *v, unsigned short x, unsigned short y, unsigned short w)
{
    v[0].x = x;
    v[0].y = y;
    v[0].z = 0;
    v[0].color = 0x33000000;
    v[1].x = x + w;
    v[1].y = y;
    v[1].z = 0;
    v[1].color = 0x33000000;
    v[2].x = x;
    v[2].y = y + 1;
    v[2].z = 0;
    v[2].color = 0x19000000;
    v[3].x = x + w;
    v[3].y = y + 1;
    v[3].z = 0;
    v[3].color = 0x19000000;
}
