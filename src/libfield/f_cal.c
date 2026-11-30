// @range 0x0881EDC8-0x0881FFEC
// @rodata 0x088392E0-0x08839344
/* The calendar of the field (field_pda, on the heap): opening, the slide in and out of the page,
   the per-state input and the frame, title bar and month tabs of the page. The pages themselves
   are drawn by the code that follows (0x0881FFEC on). */
#include "libfield.h"

void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuTexFunc(void *list, int func, int comp);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void YgFont_SetJpnTabooFlg(int on);
void YgFont_SetChColorFlg(int on);
void YgFont_SetWordSeparateFlg(int on);
void YgFont_SetRubyCharFlg(int on);
int YgFont_PrintBox64(int x, int y, int w, int h, unsigned short *text, int max_glyphs);
PadState *EhPad_Get(void);
FieldStory *fld_story_get(void);

/* the story hooks (f_scene.c copies them from the story module) */
extern struct {
    int (*mark)(int month, int n);
    FieldCalEvent *(*events)(int *n);
} field_story_ext;

/* tabs of the page: color row, label, title (data of the next file) */
extern unsigned char fcal_tab_v[6];        /* 0x0883D420 */
extern unsigned short fcal_tab_text[6];    /* 0x0883D430 */
extern unsigned short fcal_tab_titles[6];  /* 0x0883D440 */

/* the pages (0x0881FFEC on) */
void *fpda_pack_gim(int pack);
void fpda_cover_model(int pack);
void fpda_event_names(int pack);
void fpda_option_msgs(int pack);
unsigned char pda_opt_value_width(void);
int pda_mail_label_width(void);
int fpda_cal_day(unsigned char month, unsigned char week, unsigned char day);
void fpda_cover_close(void);
void pda_input_menu(void);
void fpda_calendar_update(void);
void fpda_events_update(void);
void fpda_reader_update(void);
int fpda_choice_update(void);
void fpda_options_update(void);
void fpda_cover_free(void);
void fpda_cover_begin(void);
void fpda_cover_draw(void);
void *pda_draw_status(void *list, int x, int y);
void *pda_draw_tabs(void *list, int x, int y, int step);
void *pda_draw_options(void *list, int x, int y);
void *pda_draw_mail(void *list, int x, int y);
void *pda_draw_mail_list(void *list, int x, int y);
void *pda_draw_calendar(void *list, int x, int y);

void fcal_free(void);
int fcal_event_cmp(const void *a, const void *b);
void *fcal_draw_frame(void *list, int x, int y);
void *fcal_draw_page(void *list, int x, int y);
void *fcal_draw_lines(void *list, int x, int y);
void *fcal_draw_title(void *list, int x, int y, unsigned short *text);
void *func_0881FBCC(void *list, int x, int y, unsigned short *text);
void *fcal_draw_tabs(void *list, int x, int y, int step);

/* mode 1: open on the event list, else slide the page in */
void fcal_open(void *heap, int pack, int mode)
{
    int month;
    int i;
    int n;
    FieldCalEvent *src;

    if (field_pda == 0)
        field_pda = EhHeap_Alloc(heap, sizeof(FieldPda));
    memset(field_pda, 0, sizeof(FieldPda));
    field_pda->heap = heap;
    field_pda->gim = fpda_pack_gim(pack);
    fpda_cover_model(pack);
    fpda_event_names(pack);
    fpda_option_msgs(pack);
    field_pda->today_month = *(int *)fld_story_get()->w[0] - 5;
    field_pda->today = *(int *)fld_story_get()->w[1];
    field_pda->opt_w = pda_opt_value_width();
    field_pda->label_w = pda_mail_label_width();
    if (field_story_ext.mark != 0) {
        for (month = 0; month < 4; month++) {
            for (i = 0; i < 42; i++) {
                int k = fpda_cal_day(month, i / 7, i % 7);

                if (k > 0)
                    field_pda->marks[month][i] = field_story_ext.mark(month + 5, k);
            }
        }
    }
    if (field_story_ext.events != 0) {
        src = field_story_ext.events(&n);
        if (n > 0) {
            field_pda->cal_events = EhHeap_Alloc(heap, n * sizeof(FieldCalEvent));
            if (field_pda->cal_events == 0) {
                n = 0;
            } else {
                memcpy(field_pda->cal_events, src, n * sizeof(FieldCalEvent));
                qsort(field_pda->cal_events, n, sizeof(FieldCalEvent), fcal_event_cmp);
            }
        }
        field_pda->count = n;
    }
    switch (mode) {
    case 1:
        field_pda->state = 9;
        field_pda->t = 10;
        field_pda->x = field_pda->x_home;
        field_pda->timer = 0;
        fpda_cover_close();
        break;
    default:
        field_pda->x = -0x120;
        field_pda->state = 1;
        YgSys_SndPlaySE(0x6263);
        break;
    }
}

/* 0 while open, 1 once closed, 5 when the menu returned 2 */
int fcal_update(void)
{
    int r;
    int k;

    if (field_pda == 0)
        return 1;
    if (field_pda->dlg) {
        r = YgSelWnd_Cont(&field_pda->menu);
        if (r == -1)
            return 0;
        if (r == 2)
            return 5;
        field_pda->dlg = 0;
    }
    switch (field_pda->state) {
    case 0:
        break;
    case 1:
        k = 10 - field_pda->t; /* ease: (steps left)^2 */
        k *= k;
        field_pda->x = (field_pda->x_home - 0x120) * k / 100;
        field_pda->t++;
        if (field_pda->t >= 10) {
            field_pda->state = 2;
            field_pda->x = field_pda->x_home;
            YgSys_SndPlaySE(0x6264);
        }
        break;
    case 2:
        if (field_pda->timer++ >= 12) {
            field_pda->state = 3;
            field_pda->timer = 0;
        }
        break;
    case 3:
        pda_input_menu();
        break;
    case 6:
        fpda_events_update();
        break;
    case 7:
        fpda_reader_update();
        break;
    case 4:
        if (EhPad_Get()->b.trig & 0x6000) {
            YgSys_SndPlaySE(0x6214);
            field_pda->state = 2;
        }
        break;
    case 5:
        fpda_calendar_update();
        break;
    case 8:
        if (field_pda->timer++ >= 4) {
            field_pda->state = 9;
            field_pda->timer = 0;
        }
        break;
    case 9:
        return fpda_choice_update();
    case 10:
        fpda_options_update();
        break;
    case 11:
        k = 10 - field_pda->t; /* ease: (steps left)^2 */
        k *= k;
        field_pda->x = (field_pda->x_home - 0x120) * k / 100;
        field_pda->t--;
        if (field_pda->t != 0)
            break;
        field_pda->state = 12;
        field_pda->x = -0x120;
    case 12:
        fcal_free();
        return 1;
    }
    return 0;
}

void fcal_draw(void)
{
    void *list;
    void *gim;

    if (field_pda == 0)
        return;
    YgFont_SetShadowFlg(1);
    YgFont_SetChColorFlg(1);
    if (YgSys_GetLang() == 0) {
        YgFont_SetJpnTabooFlg(1);
        YgFont_SetWordSeparateFlg(0);
    } else {
        YgFont_SetJpnTabooFlg(0);
        YgFont_SetWordSeparateFlg(1);
    }
    list = EhPckt_Open(3, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuTexFunc(list, 0, 1);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 1);
    list = fcal_draw_page(list, field_pda->x, field_pda->y);
    list = fcal_draw_frame(list, field_pda->x, field_pda->y);
    if (field_pda->dlg) {
        menu_draw(&list, &field_pda->menu);
    } else if (field_pda->state == 10) {
        gim = field_pda->gim;
        menu_draw(&list, &field_pda->menu);
        if (gim != 0) {
            list = EhGimPckt_SetTextureSimple(list, gim);
            list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
            list = EhPckt_GuTexFilter(list, 0, 0);
            list = EhPckt_GuSpriteMode(list, 0x10, 0x10, 0x10, 0x10);
            list = EhPckt_GuDrawSprite(list, field_pda->menu.def.x + 6, field_pda->menu.def.y - 0xE, 0, 0xC7, 0x2F, 0, 0);
        }
    }
    EhPckt_Close(list);
    fpda_cover_begin();
    fpda_cover_draw();
}

void fcal_free(void)
{
    void *heap = field_pda->heap;

    fpda_cover_free();
    if (field_pda->cal_events != 0) {
        EhHeap_Free(heap, field_pda->cal_events);
        field_pda->cal_events = 0;
    }
    EhHeap_Free(heap, field_pda);
    field_pda = 0;
}

/* qsort: latest month, then latest day first */
int fcal_event_cmp(const void *a, const void *b)
{
    const FieldCalEvent *ea = a;
    const FieldCalEvent *eb = b;

    if (ea->month == eb->month)
        return eb->day - ea->day;
    return eb->month - ea->month;
}

/* the binding and the top and bottom edges of the page */
void *fcal_draw_frame(void *list, int x, int y)
{
    int side;

    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    side = y + 8;
    list = EhPckt_GuSpriteMode(list, 0x29, 0x100, 0x29, 0x100);
    list = EhPckt_GuDrawSprite(list, x, side, 0, 0, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x1E, 0x100, 0x1E, 0x100);
    list = EhPckt_GuDrawSprite(list, x + 0x102, side, 0, 0x29, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x120, 8, 0x120, 8);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0x47, 0, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x120, 8, 0x120, 8);
    return EhPckt_GuDrawSprite(list, x, y + 0x108, 0, 0x47, 8, 0, 0);
}

/* the page of the current state and its title */
void *fcal_draw_page(void *list, int x, int y)
{
    unsigned short *title = 0;
    int px = x + 0x26;
    int py = y + 4;

    list = fcal_draw_lines(list, px, py);
    switch (field_pda->state) {
    case 0:
    case 1:
        break;
    case 2:
        list = fcal_draw_tabs(list, px, py, field_pda->timer);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x31);
        break;
    case 3:
    case 11:
        list = fcal_draw_tabs(list, px, py, 12);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x31);
        break;
    case 4:
        list = pda_draw_status(list, px, py);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x34);
        break;
    case 8:
        list = pda_draw_tabs(list, px, py, field_pda->timer);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x35);
        break;
    case 9:
        list = pda_draw_tabs(list, px, py, 4);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x35);
        break;
    case 10:
        list = pda_draw_options(list, px, py);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x36);
        break;
    case 7:
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x32);
        list = pda_draw_mail(list, px, py);
        break;
    case 6:
        list = pda_draw_mail_list(list, px, py);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x32);
        break;
    case 5:
        list = pda_draw_calendar(list, px, py);
        title = YgSys_GetStrFromResource(fld_gim_get(5), 0x33);
        break;
    }
    return fcal_draw_title(list, px, py, title);
}

/* the ruled lines of the page */
void *fcal_draw_lines(void *list, int x, int y)
{
    int i;

    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    i = 0;
    list = EhPckt_GuSpriteMode(list, 0x10, 0x10, 0xDD, 0x10);
    do {
        list = EhPckt_GuDrawSprite(list, x, y + 0x11 + i, 0, 0xF0, 0x2F, 0, 0);
        i += 0x10;
    } while (i < 0xF7);
    return list;
}

/* the title bar of the page */
void *fcal_draw_title(void *list, int x, int y, unsigned short *text)
{
    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0xDD, 0x11);
    list = EhPckt_GuDrawSprite(list, x, y, 0, 0xB4, 0x20, 0, 0);
    if (text == 0)
        return list;
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0xD, 0xD);
    YgFont_SetDefaultColor(0xFFEDEED4);
    YgFont_PrintLine64((x + 6) * 64, (y + 2) * 64, 0x3440, text);
    return YgFont_GetEhPckt();
}

/* the note box at the bottom of the page (kept under its address: the pages call it) */
void *func_0881FBCC(void *list, int x, int y, unsigned short *text)
{
    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = pda_draw_frame(list, x + 3, y + 0xD1, 0xD8, 0x36, 0x580047);
    if (text == 0)
        return list;
    YgFont_SetEhPckt(list);
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(1);
    YgFont_SetSize(0xE, 0xE);
    YgFont_SetDefaultColor(0xFF492B02);
    YgFont_PrintBox64((x + 0xB) * 64, (y + 0xD5) * 64, 0x3200, 0xC80, text, -1);
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(0);
    return YgFont_GetEhPckt();
}

#define FCAL_XY(x, y) ((unsigned short)(x) | (unsigned short)(y) << 16)

/* the highlight of the cursor's tab (as pda_tab_hl of f_pdapage.c: the value-returning inline helper gives the
   original's bne + b) */
static inline int fcal_tab_hl(FieldPda *p, int hl)
{
    if (p->leaving && (p->wait >> 1 & 1) == 1)
        return hl;
    return 1;
}

/* the month tabs; step < 12 while they unfold one after the other */
void *fcal_draw_tabs(void *list, int x, int y, int step)
{
    int unfolding = 0;
    unsigned short *text = 0;
    int last = 5;
    int lit;
    int i;
    int cur;
    int d;
    int ty;
    unsigned char alpha;

    if (step < 12) {
        unfolding = 1;
        last = (step - 1) / 2;
    } else {
        text = YgSys_GetStrFromResource(fld_gim_get(5), fcal_tab_titles[field_pda->tab]);
    }
    list = func_0881FBCC(list, x, y, text);
    for (i = last; i >= 0; i--) {
        ty = y + 0x11 + i * 32;
        alpha = 0xFF;
        lit = 0;
        cur = 0;
        if (!unfolding && field_pda->tab == i) {
            lit = fcal_tab_hl(field_pda, lit);
            cur = 1;
        }
        if (lit) {
            list = pda_draw_tab(list, FCAL_XY(x, y + 0x11 + i * 32), FCAL_XY(0x16E, fcal_tab_v[i] * 24), 0xFF,
                                 YgSys_GetStrFromResource(fld_gim_get(5), fcal_tab_text[i]), 1, 1);
        } else {
            text = YgSys_GetStrFromResource(fld_gim_get(5), fcal_tab_text[i]);
            if (unfolding && i == last && step <= (int)(i * 2 + 2u)) {
                d = i * 2 + 2u - step;
                if (d != 0) {
                    ty -= d * 32 / 2;
                    text = 0;
                }
                alpha -= (unsigned char)((d + 1) * 0x60);
            }
            list = pda_draw_tab(list, FCAL_XY(x, ty), FCAL_XY(0x16E, fcal_tab_v[i] * 24), alpha, text, 0, cur);
        }
    }
    return list;
}
