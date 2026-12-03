// @range 0x0880D454-0x0880EB20
// @data 0x0882E44C-0x0882E7F0
/* Drawing of the options screen (tcfg): the framed groups of rows, each row's label and its control
   (volume meter, left/right value with arrows, on/off check), and the option_msg_X.bin texts. */
#include "libtitle.h"
#include "region.h"

typedef struct TCfgSpr {               /* u, v, w, h of a panel piece */
    short u, v, w, h;
} TCfgSpr;

typedef struct TCfgSpr2 {              /* a pair of pieces, copied whole from a template */
    TCfgSpr s[2];
} TCfgSpr2;

typedef struct TCfgSprA {              /* TCfgSpr copied as two words (lwc1/swc1) */
    short u, v, w, h;
} __attribute__((aligned(4))) TCfgSprA;

void *tcfg_row(void *list, TCfg *c, int group, int row, unsigned char sel, int x, int y, int w, int h);
void *tcfg_meter(void *list, TCfg *c, unsigned char level, int x, int y);
void *tcfg_arrows(void *list, TCfg *c, int x, int y, unsigned char pos, unsigned char max);
void *tcfg_check(void *list, TCfg *c, unsigned char kind, unsigned char on, int x, int y);
void *tcfg_gfx(void *list, void *gim);
#if VERSION == VERSION_JP
void *tcfg_text(void *list, int x, int y, int w, int id);
#else
void *tcfg_text(void *list, int x, int y, int w, int id, int center);
#endif
#if VERSION == VERSION_JP
#define tcfg_label tcfg_text
#else
void *tcfg_label(void *list, int x, int y, int w, int id);
#endif

void *tcfg_draw(void *list)
{
    int piece;
    TCfg *c = tcfg;
    int first = 0;
    char gims[2][64] = { "m_menu_panel01.gim", "menu_opt01.gim" };
    char gims_alt[2][64] = { "m_menu_panel02.gim", "menu_opt02.gim" };
    TCfgSpr spr[27] = {
        { 0, 0, 6, 24 }, { 6, 0, 1, 24 }, { 17, 0, 3, 24 },
        { 0, 0, 6, 24 }, { 6, 0, 1, 24 }, { 17, 0, 3, 24 },
        { 0, 10, 6, 1 }, { 6, 10, 1, 1 }, { 17, 10, 3, 1 },
        { 0, 0, 4, 14 }, { 4, 0, 1, 14 }, { 31, 0, 1, 14 },
        { 10, 12, 1, 1 }, { 48, 0, 8, 12 }, { 56, 0, 8, 12 },
        { 32, 16, 6, 12 }, { 38, 16, 6, 12 }, { 32, 0, 4, 4 },
        { 38, 0, 1, 4 }, { 40, 0, 5, 4 }, { 32, 6, 4, 1 },
        { 38, 6, 1, 1 }, { 40, 6, 5, 1 }, { 32, 8, 4, 5 },
        { 38, 8, 1, 5 }, { 40, 8, 5, 5 }, { 48, 12, 16, 14 },
    };
    int style[4] = { 8, 9, 10, 11 };
    /* piece being drawn (the switches below leave them as they were for an index none of their cases covers) */
    short x = 131;
    short y = 34;
    short rw = 218;
    short rh = 17;
    short sel_group = 0;
    unsigned char tab[4] = { 0, 0, 0, 1 };
    short n = 0;
    short top[4];
    short rows[4] = { 1, 1, 4, 5 };
    unsigned char found = 0;
    unsigned char cur = c->step;
    short gx[4];
    short gy[4];
    int g, i, k;
    short sel_row;
    unsigned char sel;
    short pieces;
    short u, v;
    short base_x, base_y, mw, mh;

#if VERSION >= VERSION_US
    YgSys_GetLang();
#endif
    if (c->mode == 1)
        first = 2;
    if (YgSys_GetLang() != 0) {
        rows[2] = 3;
        if (c->step > 2)
            cur = c->step - 1;
    }
    if (c->mode == 1) {
        c->gim = EhFolder_SearchFile(c->pack, gims_alt[0], 0);
        c->gim2 = EhFolder_SearchFile(c->pack, gims_alt[1], 0);
    } else {
        c->gim = EhFolder_SearchFile(c->pack, gims[0], 0);
        c->gim2 = EhFolder_SearchFile(c->pack, gims[1], 0);
    }
    /* group and row of the cursor */
    for (g = 0; g < 4; g++, sel_group++) {
        if (rows[g] < 2) {
            sel_row = 0;
            if (cur == n)
                break;
            sel_row++;
            n++;
        } else {
            sel_row = 1;
            for (k = 0; k < rows[g] - 1; k++) {
                if (cur != n) {
                    sel_row++;
                    n++;
                    continue;
                }
                found = 1;
                break;
            }
        }
        if (found)
            break;
    }
    /* group positions */
    for (g = first; g < 4; g++) {
        if (g == first)
            top[g] = 0;
        else
            top[g] = top[g - 1] + rows[g - 1];
        gx[g] = 131;
        gy[g] = top[g] * 17 + 34 + g * 6;
#if VERSION >= VERSION_US
        if (YgSys_GetLang() != 0)
            gy[g] = top[g] * 17 + 42 + g * 6;
#endif
    }
    for (; first < 4; first++) {
        pieces = rows[first] == 1 ? 3 : 9;

        /* frame */
        for (piece = 0; piece < pieces; piece++) {
            u = spr[piece].u + style[first] % 6 * 20;
            v = spr[piece].v + style[first] / 6 * 24;
            list = tcfg_gfx(list, c->gim);
            switch (piece % 3) {
            case 0:
                rw = spr[piece].w;
                x = spr[piece].u + 131;
                break;
            case 1:
                x = spr[piece].u + 131;
                rw = 218 - (spr[0].w + spr[2].w);
                break;
            case 2:
                rw = spr[piece].w;
                x = 349 - rw;
                break;
            }
            switch (piece / 3) {
            case 0:
                y = gy[first];
                rh = spr[piece].h;
                break;
            case 2:
                y = gy[first] + 10;
                rh = rows[first] * 17 - 10;
                break;
            case 1:
                rh = spr[piece].h;
                y = gy[first] + (rows[first] - 1) * 17;
                break;
            }
            list = EhPckt_GuSpriteMode(list, spr[piece].w, spr[piece].h, rw, rh);
            list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
        }
        /* tab of the group title */
        if (rows[first] > 1) {
            y = gy[first] + 4;
            for (i = 0; i < 3; i++) {
                int tu = spr[(unsigned int)(9 + i)].u;
                int bx;

                v = tab[first] * 16 + spr[(unsigned int)(9 + i)].v;
                list = tcfg_gfx(list, c->gim2);
                switch (i % 3) {
                case 0:
                    rw = spr[(unsigned int)(9 + i)].w;
                    bx = gx[first] + 4;
                    x = bx + tu;
                    break;
                case 1:
                    bx = gx[first] + 4;
                    x = bx + tu;
                    rw = 209 - (spr[9].w + spr[11].w);
                    break;
                case 2:
                    rw = spr[(unsigned int)(9 + i)].w;
                    x = gx[first] + 213 - rw;
                    break;
                }
                rh = spr[(unsigned int)(9 + i)].h;
                list = EhPckt_GuSpriteMode(list, spr[(unsigned int)(9 + i)].w, spr[(unsigned int)(9 + i)].h, rw, rh);
                list = EhPckt_GuDrawSprite(list, x, y, 0, (short)tu, v, 0, 0);
            }
        }
        /* cursor bar */
        if (c->active && first == sel_group) {
            u = spr[12].u;
            v = spr[12].v;
            x = gx[first] + 4;
            y = gy[first] + 4 + sel_row * 17;
            rw = 209;
            rh = 14;
            list = tcfg_gfx(list, c->gim);
            list = EhPckt_GuSpriteMode(list, spr[12].w, spr[12].h, rw, rh);
            list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
        }
        for (i = 0; i < rows[first]; i++) {
            if (first == sel_group && i == sel_row)
                sel = 1;
            else
                sel = 0;
            list = tcfg_row(list, c, first, i, sel, gx[first], gy[first], 218, rows[first] * 17);
        }
    }
    /* help box at the bottom: 3x3 pieces; the stretched middle uses the pieces beside it in the template
       (s[-1], s[1]) for both axes, as the original does */
    base_x = spr[17].w + 8;
    base_y = spr[17].h + 246;
    mw = 0;
    mh = 0;
    for (i = 0; i < 9; i++) {
        u = spr[(unsigned int)(17 + i)].u;
        v = spr[(unsigned int)(17 + i)].v;
        switch (i) {
        case 0: case 3: case 6:
            rw = spr[(unsigned int)(17 + i)].w;
            x = 8;
            break;
        }
        switch (i) {
        case 1: case 4: case 7:
            x = base_x;
            mw = 462 - spr[(unsigned int)(17 + i) - 1].w - spr[(unsigned int)(17 + i) + 1].w;
            if (mw < 0)
                mw = 0;
            rw = mw;
            break;
        }
        switch (i) {
        case 2: case 5: case 8:
            rw = spr[(unsigned int)(17 + i)].w;
            x = base_x + mw;
            break;
        }
        switch (i) {
        case 0: case 1: case 2:
            rh = spr[(unsigned int)(17 + i)].h;
            y = 246;
            break;
        }
        switch (i) {
        case 3: case 4: case 5:
            y = base_y;
            mh = 20 - spr[(unsigned int)(17 + i) - 1].h - spr[(unsigned int)(17 + i) + 1].h;
            if (mh < 0)
                mh = 0;
            rh = mh;
            break;
        }
        switch (i) {
        case 6: case 7: case 8:
            rh = spr[(unsigned int)(17 + i)].h;
            y = base_y + mh;
            break;
        }
        list = tcfg_gfx(list, c->gim2);
        list = EhPckt_GuSpriteMode(list, spr[(unsigned int)(17 + i)].w, spr[(unsigned int)(17 + i)].h, rw, rh);
        list = EhPckt_GuDrawSprite(list, x, y, 0, u, v, 0, 0);
    }
    u = spr[26].u;
    v = spr[26].v;
    rw = spr[26].w;
    rh = spr[26].h;
    list = tcfg_gfx(list, c->gim2);
    /* the two pairs written as different conversions: mwcc does not merge them, extends each of the first pair
       and copies the result into the second (seh a1; seh a2; move a3,a1; move t0,a2) */
    list = EhPckt_GuSpriteMode(list, (short)(long)rw, (short)(long)rh, (short)(rw << 16 >> 16), (short)(rh << 16 >> 16));
    list = EhPckt_GuDrawSprite(list, 12, 250, 0, u, v, 0, 0);
    k = c->step + 19;
    switch (c->step) {
    case 3:
        k = 23;
        break;
    case 4:
        k = 22;
        break;
    }
    YgFont_SetSize(13, 13);
    YgFont_SetDefaultColor(0xFF000000);
    YgFont_SetShadowFlg(1);
    list = tcfg_label(list, 29, 251, 436, k);
    c->active = 0;
    return list;
}

/* templates of the row controls */
TCfgSpr tcfg_meter_spr[2] = { { 32, 16, 6, 12 }, { 38, 16, 6, 12 } };
TCfgSpr tcfg_arrow_spr[2] = { { 48, 0, 8, 12 }, { 56, 0, 8, 12 } };
TCfgSpr tcfg_check_spr[2] = { { 0, 32, 32, 13 }, { 0, 48, 32, 13 } };

#if VERSION == VERSION_JP
#define CENTER
#else
#define CENTER , 1
#endif
/* row `row` of group `group`: the label and its control */
void *tcfg_row(void *list, TCfg *c, int group, int row, unsigned char sel, int x, int y, int w, int h)
{
    TCfgVals *v;
    int kind;
    unsigned int color;
    int ty;
    int id;
    int tx;
    unsigned char level;
    unsigned char sel2;
    unsigned char on;
    unsigned char max;
    unsigned char val;
    int cx;

    v = &c->cur;
    level = 0;
    kind = 0;
    if (row == 0) {
        tx = x + 8;
        ty = y + 5;
    } else {
        tx = x + EUV(16, 10);
        ty = y + 5 + row * 17;
    }
    switch (group) {
    case 0:
        id = row + 1;
#if VERSION >= VERSION_US
        w = 120;
#endif
        break;
    case 1:
        id = row + 2;
#if VERSION >= VERSION_US
        w = EUV(120, 123);
#endif
        break;
    case 2:
        id = row + 3;
#if VERSION >= VERSION_US
        w = 202;
#endif
#if VERSION == VERSION_JP
        if (YgSys_GetLang() != 0)
            id++;
#else
        if (YgSys_GetLang() != 0 && id > 3)
            id++;
        if (id > 3)
            w = EUV(75, 92);
#endif
        break;
    case 3:
#if VERSION >= VERSION_US
        w = EUV(112, 122);
#endif
        switch (row) {
        default:
            id = 7;
#if VERSION >= VERSION_US
            w = 202;
#endif
            break;
        case 1:
            id = 8;
            break;
        case 2:
            id = 9;
            break;
        case 3:
            id = 11;
            break;
        case 4:
            id = 18;
            break;
        }
        break;
    }
    if (sel && c->active)
        color = c->color2;
    else
        color = c->color;
    YgFont_SetSize(13, 13);
    YgFont_SetDefaultColor(color);
    YgFont_SetShadowFlg(1);
    list = tcfg_label(list, tx, ty, w, id);
    switch (group) {
    case 0:
        kind = 1;
        break;
    case 1:
        kind = 2;
        break;
    case 2:
        if (row != 0)
            kind = 3;
        break;
    case 3:
        if (row == 1)
            kind = 2;
        else if (row > 1)
            kind = 1;
        break;
    }
    YgFont_SetShadowFlg(1);
    switch (kind) {
    case 0:
        break;
    case 1:
        cx = x + 137;
        if (group == 0) {
            sel2 = 1;
            on = v->mode1;
        } else {
            sel2 = 0;
            switch (row) {
            case 2:
                on = v->flag0;
                break;
            case 3:
                on = v->flag2;
                break;
            case 4:
                on = v->flag3;
                break;
            }
        }
        list = tcfg_check(list, c, sel2, on, cx, ty);
        cx = x + VER(140, 136);
        list = tcfg_text(list, cx, ty, VER(w, 30), 12 CENTER);
        list = tcfg_text(list, cx + VER(32, 35), ty, VER(w, 30), 13 CENTER);
        break;
    case 2:
        max = 3;
#if VERSION == VERSION_JP
        cx = x + 160;
#endif
        if (group == 1) {
            max = 2;
            val = v->speed;
            id = val + 15;
        } else {
            val = v->b134;
            id = val + 14;
        }
#if VERSION >= VERSION_US
        cx = x + 144;
#endif
        list = tcfg_text(list, cx, ty, VER(w, 54), id CENTER);
        if (sel)
            list = tcfg_arrows(list, c, cx - VER(16, 12), ty, val, max);
        break;
    case 3:
        cx = x + EUV(94, 106);
        if (YgSys_GetLang() != 0) {
            switch (row) {
            case 1:
                level = v->vol[1];
                break;
            case 2:
                level = v->vol[2];
                break;
            }
        } else {
            switch (row) {
            case 1:
                level = v->vol[0];
                break;
            case 2:
                level = v->vol[1];
                break;
            case 3:
                level = v->vol[2];
                break;
            }
        }
        list = tcfg_meter(list, c, level, cx, ty);
        break;
    }
    return list;
}

/* volume meter: 15 segments, `level` lit */
void *tcfg_meter(void *list, TCfg *c, unsigned char level, int x, int y)
{
    TCfgSpr s[2];
    TCfgSprA cur;
    TCfgSpr off;
    short w;
    short h;
    short sx;
    short sy;
    short i;

    *(TCfgSpr2 *)s = *(TCfgSpr2 *)tcfg_meter_spr;
    sy = y;
    w = s[0].w;
    h = s[0].h;
    off = ((TCfgSpr2 *)s)->s[1];
    for (i = 0; i < 15; i++) {
        sx = x + i * 7;
        if (i < (unsigned char)level)
            cur = *(TCfgSprA *)&s[0];
        else
            cur = *(TCfgSprA *)&off;
        list = tcfg_gfx(list, c->gim2);
        list = EhPckt_GuSpriteMode(list, cur.w, cur.h, w, h);
        list = EhPckt_GuDrawSprite(list, sx, sy, 0, cur.u, cur.v, 0, 0);
    }
    return list;
}

/* the blinking left/right arrows of a value */
void *tcfg_arrows(void *list, TCfg *c, int x, int y, unsigned char pos, unsigned char max)
{
    TCfgSpr s[2];
    TCfgSprA cur;
    TCfgSpr off;
    unsigned char a;
    short w, h;
    short sx, sy;
    int show;
    short i;

    *(TCfgSpr2 *)s = *(TCfgSpr2 *)tcfg_arrow_spr;
    sy = y;
    w = s[0].w;
    h = s[0].h;
    off = ((TCfgSpr2 *)s)->s[1];
    for (i = 0; i < 2; i++) {
        show = 1;
        sx = x + i * VER(48, 68);
        if (!i) {
            cur = *(TCfgSprA *)&s[0];
            if ((unsigned char)pos == 0)
                show = 0;
        } else {
            cur = *(TCfgSprA *)&off;
            if ((unsigned char)pos == (unsigned char)max)
                show = 0;
        }
        if (show) {
            a = c->blink % 16 / 8 ? 0xFF : 0;
            list = tcfg_gfx(list, c->gim2);
            list = EhPckt_GuColor(list, a << 24 | 0xFFFFFF);
            list = EhPckt_GuSpriteMode(list, cur.w, cur.h, w, h);
            list = EhPckt_GuDrawSprite(list, sx, sy, 0, cur.u, cur.v, 0, 0);
        }
    }
    return list;
}

/* the check mark under ON (kind 1) or OFF */
void *tcfg_check(void *list, TCfg *c, unsigned char kind, unsigned char on, int x, int y)
{
    TCfgSpr s[2];
    TCfgSprA cur;
    short w, h;
    short sx;
    short sy;

    *(TCfgSpr2 *)s = *(TCfgSpr2 *)tcfg_check_spr;
    sy = y;
    w = s[0].w;
    h = s[0].h;
    sx = x - 2;
    if (kind)
        cur = *(TCfgSprA *)&s[0];
    else
        *(TCfgSpr *)&cur = s[1];
    if ((unsigned char)on == 0)
        sx = x + 33;
    list = tcfg_gfx(list, c->gim2);
    list = EhPckt_GuSpriteMode(list, cur.w, cur.h, w, h);
    return EhPckt_GuDrawSprite(list, sx, sy, 0, cur.u, cur.v, 0, 0);
}

void *tcfg_gfx(void *list, void *gim)
{
    list = EhPckt_GuClearColor(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuTexFilter(list, 0, 0);
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDisable(list, 10);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuColor(list, 0xFFFFFFFF);
    return EhGimPckt_SetTextureSimple(list, gim);
}

/* text `id` of option_msg_X.bin, centered in w when `center` */
#if VERSION == VERSION_JP
void *tcfg_text(void *list, int x, int y, int w, int id)
#else
void *tcfg_text(void *list, int x, int y, int w, int id, int center)
#endif
{
    TCfg *c = tcfg;
    char names[6][64] = {
        "option_msg_j.bin", "option_msg_e.bin", "option_msg_g.bin",
        "option_msg_f.bin", "option_msg_i.bin", "option_msg_s.bin",
    };
    unsigned short *text;
#if VERSION >= VERSION_US
    int n;
#endif

    text = YgSys_GetStrFromResource(EhFolder_SearchFile(c->pack, names[YgSys_GetLang()], 0), id);
#if VERSION >= VERSION_US
    if (center) {
        n = YgFont_GetStrWidth(text) >> 6;
        if (n < w) {
            int d = w - n;

            w = n;
            x += d / 2;
        }
    }
#endif
    YgFont_SetEhPckt(list);
    YgFont_PrintLineFit64(x << 6, y << 6, (w + 2) << 6, text);
    return YgFont_GetEhPckt();
}

#if VERSION >= VERSION_US
void *tcfg_label(void *list, int x, int y, int w, int id)
{
    return tcfg_text(list, x, y, w, id, 0);
}
#endif
