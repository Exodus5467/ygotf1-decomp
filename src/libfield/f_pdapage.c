// @range 0x0881FFEC-0x08822898
// @rodata 0x08839344-0x08839368
// @data 0x0883D44C-0x0883D504
/* The pages of the PDA: the player's status (days, duels won/lost/drawn, win rate, cards), the
   options, the page titles, the calendar of the month, the mail list and an open mail; plus the
   frame, cursor, gauge and number pieces they share. */
#include "libfield.h"

unsigned char fpda_opt_max(int row);
void *fpda_option_msgs(int i);
void *fpda_event_names(int i);
int fpda_cal_day(unsigned char month, unsigned char row, unsigned char col);
unsigned char fpda_cal_mark(unsigned char month, unsigned char day);
void *func_0881FBCC(void *list, int x, int y, unsigned short *title);
void *fface_draw(void *list, void *face, int x, int y);

extern unsigned char pda_event_marks[16];      /* 0x0883D410 */

typedef struct PdaText2 {
    unsigned short c[2];
} PdaText2;

unsigned short pda_times_text[2] = { 'x', 0 };                                    /* "x" before the card count */
unsigned char pda_opt_rows[16] = { 0x12, 0x29, 0x52, 0x65, 0x78, 0xA3, 0xB6, 0xC9, 0xDC };      /* y of each option */
#if VERSION >= VERSION_US
unsigned char pda_opt_rows_en[16] = { 0x12, 0x29, 0x52, 0x58, 0x71, 0xA3, 0xB6, 0xC9, 0xDC };
#endif
unsigned short pda_opt_names[16] = { 1, 2, 4, 5, 6, 8, 9, 0x0B, 0x12 };
unsigned short pda_speed_names[8] = { 0x0F, 0x10, 0x11 };
unsigned short pda_volume_names[8] = { 0x0E, 0x0F, 0x10, 0x11 };
unsigned short pda_tab_names[8] = { 0x4A, 0x4B };
unsigned short pda_page_titles[8] = { 0x48, 0x49 };
unsigned short pda_month_names[8] = { 0x4C, 0x4D, 0x4E, 0x4F };
unsigned short pda_wday_names[8] = { 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D };
#if VERSION < VERSION_EU /* EU: the strings of each language share one table */
unsigned short pda_wday_names_en[8] = { 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56 };
#endif

#define FONT_BROWN 0xFF492B02
#define PDA_XY(x, y) ((x) & 0xFFFF | ((y) & 0xFFFF) << 16)   /* packed position or uv */

/* a label at (x, y), 1/64 px: EU squeezes it into fit_w, the other versions have the width w */
#if VERSION >= VERSION_EU
#define PDA_LABEL(x, y, w, fit_w, t) YgFont_PrintLineFit64(x, y, fit_w, t)
#else
#define PDA_LABEL(x, y, w, fit_w, t) YgFont_PrintLine64(x, y, w, t)
#endif

/* status page: days played, duel record and win rate, and the card count when the PDA has one */
void *pda_draw_status(void *list, int x, int y)
{
    unsigned short dot[2];
    unsigned short unit[2];
    int r1;
    unsigned int rec[3];
    int cards = -1;
    int total;
    int w;
    int cx;
#if VERSION < VERSION_EU
    int lw;
#endif
    int lx;
    int rw;
    int rx;
    int ty;
    int pct;
    int fy;
    int r0;
    int r2;
    void *gim = field_pda->gim;
    int sy;

    if (gim == 0)
        return list;
    if (field_pda_count != 0) {
        cards = field_pda_count();
        if (cards > 999)
            cards = 999;
    }
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    fy = y + 0x13;
    list = pda_draw_frame(list, x + 3, fy, 0x25, 0x25, 0x580047);
    list = pda_draw_frame(list, x + 0x29, fy, 0xB1, 0x25, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x26, 0xD7, 0x42, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x69, 0xD7, 0x25, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x8F, 0xD7, 0x25, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0xB5, 0xD7, 0x16, 0x580047);
    if (cards >= 0)
        list = pda_draw_frame(list, x + 3, fy + 0xCC, 0xD7, 0x28, 0x580047);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x1E, 0x1E, 0x1E, 0x1E);
    list = EhPckt_GuDrawSprite(list, x + 6, y + 0x16, 0, 0x47, 0xB0, 0, 0);
    if (YgSys_GetLang()) {
        list = EhPckt_GuSpriteMode(list, 0x0E, 0x0D, 0x0E, 0x0D);
        list = EhPckt_GuDrawSprite(list, x + 0x0D, y + 0xB4, 0, 0xAD, 0x44, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + 0x51, y + 0xB4, 0, 0xBB, 0x44, 0, 0);
        list = EhPckt_GuDrawSprite(list, x + 0x93, y + 0xB4, 0, 0xC9, 0x44, 0, 0);
    }
    if (cards >= 0) {
        cx = x + 0xAD;
        if (cards >= 10)
            cx -= 10;
        if (cards >= 100)
            cx -= 10;
        list = EhPckt_GuSpriteMode(list, 0x11, 0x1E, 0x11, 0x1E);
        list = EhPckt_GuDrawSprite(list, cx, y + 0xE4, 0, 0x100, 0x10, 0, 0);
    }
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0x0D, 0x0D);
    YgFont_SetDefaultColor(FONT_BROWN);
    ty = y + 0x17;
    /* name */
    {
        unsigned short *t = YgSys_GetStrFromResource(fld_gim_get(5), 0x3E);

        YgFont_PrintLine64((x + 0x2E) << 6, ty << 6, (480 - (x + 0x2E)) << 6, t);
    }
    w = YgFont_GetStrWidth(YgSys_GetStrFromResource(fld_gim_get(5), 0x3E));
    {
        unsigned short *name = YgSys_GetUserName();

        cx = x + 0x2E + ((w >> 6) + 2);
        YgFont_PrintLine64(cx << 6, ty << 6, (480 - cx) << 6, name);
    }
    /* day */
    PDA_LABEL((x + 0x2E) << 6, (ty + 0xF) << 6, (480 - (x + 0x2E)) << 6, 0x2100, YgSys_GetStrFromResource(fld_gim_get(5), 0x3F));
    pda_draw_number(0, x + 0xCF, ty + 0xF, YgSys_GetLevel(), 9, 3);
    /* days */
    {
        unsigned short *t = YgSys_GetStrFromResource(fld_gim_get(5), 0x40);

#if VERSION < VERSION_EU
        lw = (480 - (x + 9)) << 6;
#endif
        lx = (x + 9) << 6;
        PDA_LABEL(lx, (ty + 0x26) << 6, lw, 0x2880, t);
    }
    pda_draw_number(0, x + 0xB5, ty + 0x35, YgSys_GetExp(0), 10, 9);
    {
        unsigned short *t = YgSys_GetStrFromResource(fld_gim_get(5), 0x41);

        rw = (480 - (x + 0xB9)) << 6;
        rx = (x + 0xB9) << 6;
        YgFont_PrintLine64(rx, (ty + 0x35) << 6, rw, t);
    }
    PDA_LABEL(lx, (ty + 0x44) << 6, lw, 0x2880, YgSys_GetStrFromResource(fld_gim_get(5), 0x42));
    pda_draw_number(0, x + 0xB5, ty + 0x53, YgSys_GetExp(2), 10, 9);
    YgFont_PrintLine64(rx, (ty + 0x53) << 6, rw, YgSys_GetStrFromResource(fld_gim_get(5), 0x41));
    PDA_LABEL(lx, (ty + 0x69) << 6, lw, 0x2880, YgSys_GetStrFromResource(fld_gim_get(5), 0x43));
    pda_draw_number(0, x + 0xB5, ty + 0x78, YgSys_GetDuelPoint(0), 10, 9);
    PDA_LABEL(rx, (ty + 0x78) << 6, rw, 0x2880, YgSys_GetStrFromResource(fld_gim_get(5), 0x30));
    /* duel record */
    PDA_LABEL(lx, (ty + 0x8F) << 6, lw, 0x2880, YgSys_GetStrFromResource(fld_gim_get(5), 0x44));
    YgSys_GetVsRecord2(0, rec);
    r0 = rec[0];
    r1 = rec[1];
    r2 = rec[2];
    total = r2 + (r0 + r1);
    if (YgSys_GetLang() == 0) {
        unsigned short c[2] = { 0 };

        pda_draw_number(0, x + 0x3E, ty + 0x9E, r0, 10, 5);
        c[0] = 0x52DD;
        sy = (ty + 0x9E) << 6;
        YgFont_PrintLine64((x + 0x40) << 6, sy, (480 - (x + 0x40)) << 6, c);
        pda_draw_number(0, x + 0x82, ty + 0x9E, r1, 10, 5);
        c[0] = 0x6557;
        YgFont_PrintLine64((x + 0x84) << 6, sy, (480 - (x + 0x84)) << 6, c);
        pda_draw_number(0, x + 0xC4, ty + 0x9E, r2, 10, 5);
        c[0] = 0x5206;
        YgFont_PrintLine64((x + 0xC6) << 6, sy, (480 - (x + 0xC6)) << 6, c);
    } else {
        pda_draw_number(0, x + 0x4E, ty + 0x9E, r0, 10, 5);
        pda_draw_number(0, x + 0x92, ty + 0x9E, r1, 10, 5);
        pda_draw_number(0, x + 0xD4, ty + 0x9E, r2, 10, 5);
    }
    /* win rate */
    PDA_LABEL(lx, sy = (ty + 0xB5) << 6, lw, 0x2300, YgSys_GetStrFromResource(fld_gim_get(5), 0x45));
    if (r0 == 0) {
        pda_draw_number(0, x + 0xC0, ty + 0xB5, 0, 10, 1);
    } else if (r0 == total) {
        pda_draw_number(0, x + 0xC0, ty + 0xB5, 100, 10, 3);
    } else {
        unsigned short d[2] = { 0 };

        pct = r0 * 1000 / total;
        if (pct == 0)
            pct = 1;
        pda_draw_number(0, x + 0xAC, ty + 0xB5, pct / 10, 10, 2);
        d[0] = '.';
        YgFont_PrintLine64((x + 0xAE) << 6, sy, 0x200, d);
        pda_draw_number(0, x + 0xC0, ty + 0xB5, pct % 10, 10, 1);
    }
    YgFont_PrintLine64((x + 0xC2) << 6, sy, (480 - (x + 0xC2)) << 6, YgSys_GetStrFromResource(fld_gim_get(5), 0x46));
    if (cards >= 0) {
        PdaText2 t = *(PdaText2 *)pda_times_text;

        PDA_LABEL(lx, (ty + 0xCC) << 6, lw, 0x2500, YgSys_GetStrFromResource(fld_gim_get(5), 0x47));
        pda_draw_number(0, x + 0xD2, ty + 0xDD, cards, 10, 3);
        cx = x + 0xBF;
        if (cards >= 10)
            cx -= 10;
        if (cards >= 100)
            cx -= 10;
        YgFont_PrintLine64(cx << 6, (ty + 0xDD) << 6, (480 - cx) << 6, t.c);
    }
    return YgFont_GetEhPckt();
}

/* widest value text of the text speed and volume options (pixels) */
unsigned char pda_opt_value_width(void)
{
    int n = fpda_opt_max(1);
    unsigned int max = 0;
    unsigned int w;
    int i;

    YgFont_SetSize(0x0D, 0x0D);
    for (i = 0; i < n; i++) {
        w = YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), pda_speed_names[i])) + 0x40;
        if (max < w)
            max = w;
    }
    n = fpda_opt_max(5);
    for (i = 0; i < n; i++) {
        w = YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), pda_volume_names[i])) + 0x40;
        if (max < w)
            max = w;
    }
#if VERSION >= VERSION_EU
    max >>= 6;
    if (max > 60)
        max = 60;
    return max;
#else
    return max >> 6;
#endif
}

/* widest of the "From/Subject/Date" labels of a mail (1/64 px, at most 48 px) */
unsigned int pda_mail_label_width(void)
{
    unsigned short *labels[3];
    unsigned int max = 0;
    unsigned int w;
    int i;

    YgFont_SetSize(0x0C, 0x0C);
    labels[0] = YgSys_GetStrFromResource(fld_gim_get(5), 0x5E);
    labels[1] = YgSys_GetStrFromResource(fld_gim_get(5), 0x5F);
    labels[2] = YgSys_GetStrFromResource(fld_gim_get(5), 0x60);
    for (i = 0; i < 3; i++) {
        w = YgFont_GetStrWidth(labels[i]) + 0x40;
        if (max < w)
            max = w;
    }
    if (max > 0xC00)
        max = 0xC00;
    return max;
}

/* JP has no English layout (its own row positions, the values 3 px left) */
#if VERSION >= VERSION_US
#define OPT_SHIFT + shift
#define OPT_LOOP_INIT , names = pda_opt_names, vx = x + 0xB2 + shift
#define OPT_LOOP_STEP , names++
#define OPT_NAME *names
#else
#define OPT_SHIFT
#define OPT_LOOP_INIT
#define OPT_LOOP_STEP
#define OPT_NAME pda_opt_names[i]
#define rows pda_opt_rows
#endif

/* options page: nine rows, on/off switches, the speed and volume values and the three gauges */
void *pda_draw_options(void *list, int x, int y)
{
    void *gim = field_pda->gim;
#if VERSION >= VERSION_US
    int shift = 0;
#endif
#if VERSION >= VERSION_US
    unsigned char *rows = pda_opt_rows;
#endif
#if VERSION >= VERSION_US
    unsigned short *names;
#endif
    unsigned short *v;
    int i;
    int tx;
#if VERSION >= VERSION_US
    int vx;
#endif
    int w;
    int cur;
    int fy;

    if (gim == 0)
        return list;
#if VERSION >= VERSION_US
    if (YgSys_GetLang()) {
        shift = -3;
        rows = pda_opt_rows_en;
    }
#endif
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    fy = y + 0x12;
    list = pda_draw_frame(list, x + 3, fy, 0xD8, 0x16, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x17, 0xD8, 0x16, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x2E, 0xD8, 0x50, 0x580047);
    list = pda_draw_frame(list, x + 3, fy + 0x7F, 0xD8, 0x63, 0x580047);
    list = EhGimPckt_SetTextureSimple(list, gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 1, 0xD2, 0x11);
    list = EhPckt_GuDrawSprite(list, x + 5, y + rows[field_pda->cursor] + 2, 0, 0xB4, 0x20, 0, 0);
    list = pda_draw_cursor(list, x + 3, y + rows[field_pda->cursor], 0xD7, 0x16);
#if VERSION >= VERSION_US
    if (YgSys_GetLang() == 0)
#endif
        list = pda_draw_gauge(list, x + 100, y + rows[2] + 5, field_pda->opt[2]);
    list = pda_draw_gauge(list, x + 100, y + rows[3] + 5, field_pda->opt[3]);
    list = pda_draw_gauge(list, x + 100, y + rows[4] + 5, field_pda->opt[4]);
    for (i = 0; i < 9; i++) {
        switch (i) {
        case 0:
        case 6:
        case 7:
        case 8: {
            int on = field_pda->opt[i] != 0;

            list = EhPckt_GuSpriteMode(list, 0x20, 0x0F, 0x20, 0x0F);
            list = EhPckt_GuDrawSprite(list, x + 0x90 + on * 0x24, y + rows[i] + 3, 0, 0x47, 0xA0, 0, 0);
            break;
        }
        }
    }
    if ((*EhGe_GetInfo() >> 3) % 3 != 0) {
        switch (field_pda->cursor) {
        case 1:
        case 5:
        cur = field_pda->opt[field_pda->cursor];
        list = EhPckt_GuSpriteMode(list, 8, 0x0C, 8, 0x0C);
        if (cur > 0)
            list = EhPckt_GuDrawSprite(list, x + 0xA3 OPT_SHIFT - (int)((unsigned int)field_pda->opt_w >> 1), y + rows[field_pda->cursor] + 5, 0, 0xB7, 0x30, 0, 0);
        if (cur < fpda_opt_max(field_pda->cursor))
            list = EhPckt_GuDrawSprite(list, x + 0xBA OPT_SHIFT + ((unsigned int)field_pda->opt_w >> 1), y + rows[field_pda->cursor] + 5, 0, 0xBF, 0x30, 0, 0);
        }
    }
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0x0D, 0x0D);
    YgFont_SetDefaultColor(FONT_BROWN);
    {
        unsigned short *t = YgSys_GetStrFromResource(fpda_option_msgs(0), 3);

        tx = (x + 9) << 6;
        PDA_LABEL(tx, (y + 0x44) << 6, 0x32C0, 0x32C0, t);
    }
    PDA_LABEL(tx, (y + 0x95) << 6, 0x32C0, 0x32C0, YgSys_GetStrFromResource(fpda_option_msgs(0), 7));
    for (i = 0 OPT_LOOP_INIT; i < 9; i++ OPT_LOOP_STEP) {
#if VERSION >= VERSION_EU
        int name_w = 0x80;

#endif
        tx = x + 9;
#if VERSION >= VERSION_US
        if (YgSys_GetLang() != 0 && i == 2)
            continue;
#endif
        if (i == field_pda->cursor)
            YgFont_SetDefaultColor(0xFFFFFFFF);
        else
            YgFont_SetDefaultColor(FONT_BROWN);
        if (i >= 2)
            tx += 7;
#if VERSION >= VERSION_EU
        if (i >= 2 && i < 5)
            name_w = 84;
#endif
        {
            unsigned short *t = YgSys_GetStrFromResource(fpda_option_msgs(0), OPT_NAME);

            PDA_LABEL(tx << 6, (y + rows[i] + 4) << 6, 0x2000, name_w << 6, t);
        }
        switch (i) {
        case 0:
        case 6:
        case 7:
        case 8:
#if VERSION >= VERSION_EU
            YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0x800, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0C)), 0x0D);
            w = x + 0xA0 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0C)) >> 7);
            YgFont_PrintLineFit64(w << 6, (y + rows[i] + 4) << 6, 0x800, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0C));
            YgFont_SetSize(0x0D, 0x0D);
            YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0x800, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0D)), 0x0D);
            w = x + 0xC4 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0D)) >> 7);
            YgFont_PrintLineFit64(w << 6, (y + rows[i] + 4) << 6, 0x800, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0D));
            YgFont_SetSize(0x0D, 0x0D);
#else
            w = x + 0xA0 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0C)) >> 7);
            YgFont_PrintLine64(w << 6, (y + rows[i] + 4) << 6, 0xA00, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0C));
            w = x + 0xC4 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0D)) >> 7);
            YgFont_PrintLine64(w << 6, (y + rows[i] + 4) << 6, 0xA00, YgSys_GetStrFromResource(fpda_option_msgs(0), 0x0D));
#endif
            break;
        case 1:
            v = &pda_speed_names[field_pda->opt[i]];
#if VERSION == VERSION_JP
            w = x + 0xB2 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), *v)) >> 7);
            YgFont_PrintLine64(w << 6, (y + rows[i] + 4) << 6, 0x1000, YgSys_GetStrFromResource(fpda_option_msgs(0), *v));
#else
            YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0xF00, YgSys_GetStrFromResource(fpda_option_msgs(0), *v)), 0x0D);
            w = vx - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), *v)) >> 7);
            YgFont_PrintLineFit64(w << 6, (y + rows[i] + 4) << 6, 0xF00, YgSys_GetStrFromResource(fpda_option_msgs(0), *v));
            YgFont_SetSize(0x0D, 0x0D);
#endif
            break;
        case 5:
            v = &pda_volume_names[field_pda->opt[i]];
#if VERSION == VERSION_JP
            w = x + 0xB2 - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), *v)) >> 7);
            YgFont_PrintLine64(w << 6, (y + rows[i] + 4) << 6, 0x1000, YgSys_GetStrFromResource(fpda_option_msgs(0), *v));
#else
            YgFont_SetSize((unsigned char)YgFont_GetFontSizeFit64(0xF00, YgSys_GetStrFromResource(fpda_option_msgs(0), *v)), 0x0D);
            w = vx - (YgFont_GetStrWidth(YgSys_GetStrFromResource(fpda_option_msgs(0), *v)) >> 7);
            YgFont_PrintLineFit64(w << 6, (y + rows[i] + 4) << 6, 0xF00, YgSys_GetStrFromResource(fpda_option_msgs(0), *v));
            YgFont_SetSize(0x0D, 0x0D);
#endif
            break;
        }
    }
    return YgFont_GetEhPckt();
}
#if VERSION == VERSION_JP
#undef rows
#endif

/* the highlight of the cursor's tab: blinks (bit 1 of wait) while the page is leaving. A helper that
   returns hl on the "keep" path gives the original's bne + b (the value-returning inline helper of round 27) */
static inline int pda_tab_hl(FieldPda *p, int hl)
{
    if (p->leaving && (p->wait >> 1 & 1) == 1)
        return hl;
    return 1;
}

/* the page buttons; n < 4: the buttons slide in (n = frame), else the cursor is on the page */
void *pda_draw_tabs(void *list, int x, int y, int n)
{
    int sliding = 0;
    unsigned short *title = 0;
    int last = 1;
    int hl;
    int i;
    int sel;
    int d;
    int py;
    unsigned char alpha;

    if (n < 4) {
        sliding = 1;
        last = (n - 1) / 2;
    } else {
        title = YgSys_GetStrFromResource(fld_gim_get(5), pda_page_titles[field_pda->cursor]);
    }
    list = func_0881FBCC(list, x, y, title);
    for (i = last; i >= 0; i--) {
        py = y + 0x11 + i * 0x20;
        hl = 0;
        sel = 0;
        alpha = 0xFF;
        if (!sliding && field_pda->cursor == i) {
            hl = pda_tab_hl(field_pda, hl);
            sel = 1;
        }
        if (hl) {
            list = pda_draw_tab(list, PDA_XY(x, y + 0x11 + i * 0x20), PDA_XY(0x16E, i * 0x18 + 0x90), 0xFF,
                                YgSys_GetStrFromResource(fld_gim_get(5), pda_tab_names[i]), 1, 1);
        } else {
            title = YgSys_GetStrFromResource(fld_gim_get(5), pda_tab_names[i]);
            if (sliding && i == last && n <= (int)(i * 2 + 2u)) {
                d = i * 2 + 2u - n;
                if (d != 0) {
                    py -= d * 0x20 / 2;
                    title = 0;
                }
                alpha -= (unsigned char)((d + 1) * 0x60);
            }
            list = pda_draw_tab(list, PDA_XY(x, py), PDA_XY(0x16E, i * 0x18 + 0x90), alpha, title, 0, sel);
        }
    }
    return list;
}

/* calendar of the month shown: weekday header, the days with their marks, and the date of the cursor */
void *pda_draw_calendar(void *list, int x, int y)
{
    unsigned short date[512];
    int month;
    int day;
    int kind;
    unsigned char m;
    int col;
    int row;
    int u;
    int v;
    int w;
    int tx;
    int ty;

    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = pda_draw_frame(list, x + 3, y + 0x21, 0xD8, 0xE6, 0x580047);
    list = pda_draw_frame(list, x + 9, y + 0xD5, 0xCC, 0x2D, 0x580047);
    list = EhPckt_GuSpriteMode(list, 0x38, 0x14, 0x38, 0x14);
    for (row = 0; row < 4; row++) {
        u = 0x67;
        v = (row + 1) / 2 * 0x14 + 0x7F;
        if (row != field_pda->month)
            u += 0x38;
        list = EhPckt_GuDrawSprite(list, x + 3 + row * 0x36, y + 0x12, 0, u, v, 0, 0);
    }
    list = EhPckt_GuSpriteMode(list, 0x1C, 0x0E, 0x1C, 0x0E);
    list = EhPckt_GuDrawSprite(list, x + 0x0A, y + 0x25, 0, 0x67, 0x3D, 0, 0);
    for (row = 1; row < 7; row++)
        list = EhPckt_GuDrawSprite(list, x + 0x0A + row * 0x1D, y + 0x25, 0, 0x83, 0x3D, 0, 0);
    for (row = 0; row < 6; row++) {
        for (col = 0; col < 7; col++) {
            day = fpda_cal_day(field_pda->month, row, col);
            list = pda_draw_day(list, PDA_XY(x + 0x0A + col * 0x1D, y + 0x33 + row * 0x1B), col,
                                field_pda->month == field_pda->today_month && day == field_pda->today, day);
        }
    }
    list = pda_draw_cursor(list, x + 7 + field_pda->day % 7 * 0x1D, y + 0x30 + field_pda->day / 7 * 0x1B, 0x21, 0x1F);
    for (row = 0; row < 6; row++) {
        for (col = 0; col < 7; col++) {
            day = fpda_cal_day(field_pda->month, row, col);
            kind = 0;
            if (day > 0) {
                m = fpda_cal_mark(field_pda->month, day);
                if (m > 0 && m < 12)
                    kind = pda_event_marks[m];
            }
            list = pda_draw_mark(list, PDA_XY(x + 0x14 + col * 0x1D, y + 0x3B + row * 0x1B), kind);
        }
    }
    list = EhPckt_GuScissor(list, x + 6, y + 0x17, 0xD1, 10);
    list = EhPckt_GuEnable(list, 2);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0x0C, 0x0C);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    for (col = 0; col < 4; col++) {
        unsigned short *t = YgSys_GetStrFromResource(fld_gim_get(5), pda_month_names[col]);

        tx = x + col * 0x36 + 6;
        ty = y + 0x17;
        if (field_pda->month == col)
            ty--;
        w = (YgFont_GetStrWidth(t) >> 6) + 1;
        if (w <= 0x30)
            tx += (0x30 - w) / 2;
        YgFont_PrintLineFit64(tx << 6, ty << 6, 0xC00, t);
    }
    list = YgFont_GetEhPckt();
    list = EhPckt_GuDisable(list, 2);
    YgFont_SetEhPckt(list);
    YgFont_SetSize(0x0C, 0x0C);
    YgFont_SetDefaultColor(0xFFFFFFFF);
    for (row = 0, ty = (y + 0x26) << 6; row < 7; row++) {
        unsigned short *t = YgSys_GetStrFromResource(fld_gim_get(5), pda_wday_names[row]);
        int tx2;

        tx2 = x + row * 0x1D + 0x0B;
        w = (YgFont_GetStrWidth(t) >> 6) + 1;
        if (w <= 0x19)
            tx2 += (0x19 - w) / 2;
        YgFont_PrintLineFit64(tx2 << 6, ty, 0x640, t);
    }
    YgFont_SetDefaultColor(FONT_BROWN);
    YgFont_SetSize(0x0E, 0x0E);
    month = field_pda->month;
    row = field_pda->day % 7;
    day = fpda_cal_day(month, field_pda->day / 7, row);
    pda_date_text(date, month, day, row);
    tx = (x + 0x0D) << 6;
    YgFont_PrintLineFit64(tx, (y + 0xD9) << 6, 0x3100, date);
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(1);
    m = fpda_cal_mark(month, day);
    if (m > 0 && m < 12)
        YgFont_PrintLineFit64(tx, (y + 0xE8) << 6, 0x3100, YgSys_GetStrFromResource(fpda_event_names(0), m));
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(0);
    return YgFont_GetEhPckt();
}

/* mail list: five mails from the top one, the scroll bar and the cursor */
void *pda_draw_mail_list(void *list, int x, int y)
{
    int i;
    int ty;
    int n;
    int sel;
    FieldPdaMail *m;

    for (i = 0, ty = y + 0x12; i < 5; i++, ty += 0x31) {
        n = field_pda->top + i;
        sel = 0;
        if (n >= field_pda->count) {
            m = 0;
        } else {
            if (i == field_pda->sel)
                sel = 1;
            m = &field_pda->mails[n];
        }
        list = pda_draw_mail_item(list, x + 3, ty, m, sel);
    }
    list = pda_draw_scrollbar(list, x + 0xCF, y + 0x1D, 0xDF, field_pda->top, 5, field_pda->count);
    if (field_pda->count > 0)
        list = pda_draw_cursor(list, x + 3, y + 0x12 + field_pda->sel * 0x31, 0xCA, 0x30);
    return list;
}

/* an open mail: sender face, header, gauge and the text scrolled inside its window */
void *pda_draw_mail(void *list, int x0, int y0)
{
    int x = x0 + 0x0E;
    int y = y0 + 0x17;
    int i;
    int ty;

    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = pda_draw_frame(list, x, y, 0xB5, 0xEB, 0x2F00D7);
    list = pda_draw_frame(list, x + 0x29, y + 8, 99, 0x47, 0x2F00D7);
    list = pda_draw_frame(list, x + 6, y + 0x86, 0xA9, 0x5F, 0x580047);
    list = fface_draw(list, field_pda->voice, x + 0x2C, y + 0x0B);
    list = pda_draw_bar(list, x + 0x21, y + 0x52, field_pda->frame, field_pda->frames);
    list = pda_draw_mail_head(list, x + 7, y + 0x5D, 0xA6, &field_pda->mails[field_pda->top + field_pda->sel], 1);
    list = EhPckt_GuScissor(list, x + 0x0B, y + 0x8B, 0x9E, 0x54);
    list = EhPckt_GuEnable(list, 2);
    YgFont_SetSize(0x0E, 0x0E);
    YgFont_SetDefaultColor(FONT_BROWN);
    YgFont_SetLinePitch(0x80);
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(1);
    YgFont_SetEhPckt(list);
    ty = ((y + 0x8B) << 6) - field_pda->pos;
    for (i = 0; i < field_pda->n_lines; i++) {
        YgFont_PrintBox64((x + 0x0B) << 6, ty, 0x2780, field_pda->max + 0x1500, field_pda->lines[i].text, -1);
        ty = YgFont_GetNextDrawYPos();
    }
    if (YgSys_GetLang() == 0)
        YgFont_SetRubyCharFlg(0);
    YgFont_SetLinePitch(0);
    list = YgFont_GetEhPckt();
    list = pda_draw_mail_mask(list, x + 0x0B, y + 0x8B);
    return EhPckt_GuDisable(list, 2);
}

/* a page button: pos and uv pack x | y << 16, alpha 0..255, title 0 = none */
void *pda_draw_tab(void *list, int pos, int uv, unsigned char alpha, unsigned short *title, int sel, int blink)
{
    int x = pos & 0xFFFF;
    int iu = uv & 0xFFFF;
    int y = pos >> 16 & 0xFFFF;
    void *gim = field_pda->gim;
    int frame = 0;
    int iv = uv >> 16 & 0xFFFF;
    int u;
    unsigned int color;
    int h;

    if (gim == 0)
        return list;
    if (blink)
        frame = *EhGe_GetInfo() / 5 % 3;
    list = EhGimPckt_SetTextureSimple(list, gim);
    color = alpha << 24 | 0xFFFFFF;
    list = EhPckt_GuAmbientColor(list, color);
    list = EhPckt_GuTexFilter(list, 0, 0);
    u = 0x47;
    if (sel)
        u += 0x40;
    list = EhPckt_GuSpriteMode(list, 0x28, 0x20, 0x28, 0x20);
    list = EhPckt_GuDrawSprite(list, x + 3, y, 0, u, 0x10, 0, 0);
    list = EhPckt_GuSpriteMode(list, 1, 0x20, 0x98, 0x20);
    list = EhPckt_GuDrawSprite(list, x + 0x2B, y, 0, u + 0x28, 0x10, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x18, 0x20, 0x18, 0x20);
    list = EhPckt_GuDrawSprite(list, x + 0xC3, y, 0, u + 0x28, 0x10, 0, 0);
    list = EhPckt_GuSpriteMode(list, 0x1E, 0x18, 0x1E, 0x18);
    list = EhPckt_GuDrawSprite(list, x + 6, y + 3, 0, iu + frame * 0x1E, iv, 0, 0);
    if (title) {
        YgFont_SetEhPckt(list);
        YgFont_SetSize(0x0E, 0x0E);
        if (sel)
            YgFont_SetDefaultColor(color);
        else
            YgFont_SetDefaultColor((alpha & 0xFF) << 24 | 0x492B02);
        h = (0x1E - (YgFont_GetStrHeight() >> 6)) / 2;
        PDA_LABEL((x + 0x2D) << 6, (y + h) << 6, (480 - (x + 0x2D)) << 6, 0x2A00, title);
        list = YgFont_GetEhPckt();
    }
    if (sel)
        list = pda_draw_cursor(list, x + 3, y, 0xD8, 0x1F);
    return list;
}

/* yellow cursor frame */
void *pda_draw_cursor(void *list, int x, int y, int w, int h)
{
    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    return pda_draw_frame(list, x, y, w, h, 0x1000C7);
}

/* nine-slice frame from the 8x8 corners at uv (u | v << 16) */
void *pda_draw_frame(void *list, int x, int y, int w, int h, int uv)
{
    int u = uv & 0xFFFF;
    int v = uv >> 16 & 0xFFFF;
    int by;
    int rx;
    int t;

    list = EhPckt_GuSpriteMode(list, 8, 8, 8, 8);
    list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
    rx = x + w - 8;
    list = EhPckt_GuDrawSprite(list, rx, y, 0, u + 8, v, 0, 0);
    by = y + h - 8;
    list = EhPckt_GuDrawSprite(list, x, by, 0, u, v + 8, 0, 0);
    list = EhPckt_GuDrawSprite(list, rx, by, 0, u + 8, v + 8, 0, 0);
    if (w > 0x10) {
        int u8;

        list = EhPckt_GuSpriteMode(list, 1, 8, w - 0x10, 8);
        u8 = u + 8;
        list = EhPckt_GuDrawSprite(list, x + 8, y, 0, u8, v, 0, 0);
        t = v + 8;
        list = EhPckt_GuDrawSprite(list, x + 8, by, 0, u8, t, 0, 0);
    }
    if (h > 0x10) {
        int v8;

        list = EhPckt_GuSpriteMode(list, 8, 1, 8, h - 0x10);
        v8 = v + 8;
        list = EhPckt_GuDrawSprite(list, x, y + 8, 0, u, v8, 0, 0);
        t = u + 8;
        list = EhPckt_GuDrawSprite(list, rx, y + 8, 0, t, v8, 0, 0);
    }
    list = EhPckt_GuSpriteMode(list, 1, 1, w - 0x10, h - 0x10);
    rx = u + 8;
    by = v + 8;
    return EhPckt_GuDrawSprite(list, x + 8, y + 8, 0, rx, by, 0, 0);
}

/* 15-step gauge, level steps lit */
void *pda_draw_gauge(void *list, int x, int y, int level)
{
    int i;
    int u;

    if (field_pda->gim == 0)
        return list;
    list = EhGimPckt_SetTextureSimple(list, field_pda->gim);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuSpriteMode(list, 7, 0x0C, 7, 0x0C);
    for (i = 0; i < 15; i++, x += 7) {
        u = 0xD6;
        if (i >= level)
            u += 7;
        list = EhPckt_GuDrawSprite(list, x, y, 0, u, 0x44, 0, 0);
    }
    return list;
}

/* right-aligned number ending at x, step pixels per digit; the first digit is always drawn */
void *pda_draw_number(void *list, short x0, short y, unsigned int value, unsigned short step, unsigned short digits)
{
    short s[2] = { '0', 0 };
    unsigned short x;
    int last;
    int i;

    x = x0;
    if (list)
        YgFont_SetEhPckt(list);
    for (i = last = digits - 1; i >= 0; i--) {
        int d = value % 10;
        x -= step;
        if (i == last || value != 0) {
            s[0] = d + '0';
            YgFont_PrintLine64(x << 6, y << 6, (480 - x) << 6, (unsigned short *)s);
        }
        value /= 10;
        if (value == 0)
            break;
    }
    if (list)
        list = YgFont_GetEhPckt();
    return list;
}
