// @range 0x0886A3F4-0x0886AE68
// @data 0x0887CF74-0x0887CFF8
/* Field cursor guide: two d-pad pictures (texture 0x40026) with the caption of each direction
   around them, in a frame with a title; sized from the captions. */
#include "dd_duelui.h"
#include "allegrex.h"

typedef struct GuideCaption {          /* caption around a d-pad picture */
    int msg;                           /* 0x0881DBC8 text */
    int align;                         /* 0 above, 1 below, 2 left, 3 right */
    int dx, dy;
} GuideCaption;

GuideCaption guide_captions[2][4] = {
    { { 56, 0, 0, -19 }, { 57, 1, 0, 19 }, { 58, 2, -23, 0 }, { 59, 3, 23, 0 } },
    { { 62, 0, 0, -19 }, { 61, 1, 0, 19 }, { 63, 2, -23, 0 }, { 60, 3, 23, 0 } },
};

void *dd_text(int id);
void *EhPckt_Open(int layer, unsigned int *size);
int EhPckt_Close(void *list);
void *dd_gim_get(int id);
unsigned int YgFont_GetStrBoxSize(int w, int h, unsigned short *text);
int int_abs(int x);
int YgSys_GetLang(void);

#if VERSION >= VERSION_EU
void guide_text_size(int *w, int *h, GuideCaption *c);
#endif
void guide_size(int *w, int *h, GuideCaption *c);
void *guide_pad(void *dl, int x, int y, int which, GuideCaption *c);
void *guide_frame(void *dl, int x, int y, int w, int h, void *gim);

void guide_draw(void)
{
    int w[2];
    int h[2];
#if VERSION == VERSION_JP
    int mw, th, tw;
    int i, cx, cy;
#else
    int i, tw, th, cx, cy;
#endif
    void *dl;
    void *gim;
    int x, y;

    YgFont_SetSize(12, 12);
    for (i = 0; i < 2; i++)
        guide_size(&w[i], &h[i], guide_captions[i]);
#if VERSION == VERSION_JP
    mw = ALLEGREX_MAX(w[0], w[1]);
    th = ALLEGREX_MAX(h[0], h[1]);
    tw = mw * 2;
#else
    if (YgSys_GetLang() == 0) {
        w[0] = w[1] = ALLEGREX_MAX(w[0], w[1]);
        h[0] = ALLEGREX_MAX(h[0], h[1]);
    } else {
        w[0] += 8;
        h[0] += 4;
    }
#endif
#if VERSION >= VERSION_US
    tw = w[0] + w[1];
    th = ALLEGREX_MAX(h[0], h[1]);
#endif
#if VERSION == VERSION_JP
    cx = 314;
    cy = 132;
#else
    if (YgSys_GetLang() == 0) {
        cx = 314;
        cy = 132;
    } else {
        cx = 240;
        cy = 136;
    }
#endif
    dl = EhPckt_Open(8, 0);
    dl = EhPckt_GuDisable(dl, 1);
    gim = dd_gim_get(0x40026);
    if (gim != 0) {
        unsigned short title[2] = { 0xFF0B, 0 };

        x = cx - tw / 2 - 5;
        y = cy - th / 2 - 4;
        dl = guide_frame(dl, x, y, tw + 9, th + 9, gim);
        dl = EhGimPckt_SetTextureSimple(dl, gim);
        dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
        dl = EhPckt_GuTexFilter(dl, 0, 0);
        dl = EhPckt_GuSpriteMode(dl, 4, 16, 4, 16);
        dl = EhPckt_GuDrawSprite(dl, x, y - 14, 0, 0, 38, 0, 0);
        dl = EhPckt_GuSpriteMode(dl, 1, 16, 36, 16);
        dl = EhPckt_GuDrawSprite(dl, x + 4, y - 14, 0, 4, 38, 0, 0);
        dl = EhPckt_GuSpriteMode(dl, 9, 16, 9, 16);
        dl = EhPckt_GuDrawSprite(dl, x + 40, y - 14, 0, 5, 38, 0, 0);
        dl = EhPckt_GuSpriteMode(dl, 23, 11, 23, 11);
        dl = EhPckt_GuDrawSprite(dl, x + 5, y - 11, 0, 94, 22, 0, 0);
        YgFont_SetEhPckt(dl);
        YgFont_SetSize(12, 12);
        YgFont_PrintLine64((x + 29) << 6, (y - 11) << 6, (480 - (x + 29)) << 6, title);
        dl = YgFont_GetEhPckt();
    }
#if VERSION >= VERSION_EU
    YgFont_SetSize(12, 12);
#endif
    for (i = 0; i < 2; i++)
#if VERSION >= VERSION_EU
    {
        /* EU places each pad from the width of its left caption */
        GuideCaption *c = guide_captions[i];
        int lw, lh;
        int px;

        guide_text_size(&lw, &lh, &c[2]);
        px = cx - tw / 2 + (i == 0 ? 0 : w[0]);
        px += lw - c[2].dx;
        dl = guide_pad(dl, px, cy, i, c);
    }
#elif VERSION == VERSION_JP
        dl = guide_pad(dl, cx + mw * (i * 2 - 1) / 2, cy, i, guide_captions[i]);
#else
        dl = guide_pad(dl, cx - tw / 2 + w[i] / 2 + (i == 0 ? 0 : w[0]), cy, i, guide_captions[i]);
#endif
    dl = EhPckt_GuEnable(dl, 1);
    EhPckt_Close(dl);
}

void guide_text_size(int *w, int *h, GuideCaption *c)
{
    int s = YgFont_GetStrBoxSize(0x7800, 0x4400, dd_text(c->msg));

    *w = (((s >> 16) & 0xFFFF) + 63) >> 6;
    *h = ((s & 0xFFFF) + 63) >> 6;
}

/* width: left and right captions with their offsets; height: top and bottom ones */
void guide_size(int *w, int *h, GuideCaption *c)
{
    int tw, th;
    GuideCaption *p;

    *w = 0;
    p = &c[2];
    guide_text_size(&tw, &th, p);
    *w += tw + int_abs(p->dx);
    p = &c[3];
    guide_text_size(&tw, &th, p);
    *w += tw + int_abs(p->dx);
    *h = 0;
    p = c;
    guide_text_size(&tw, &th, p);
    *h += th + int_abs(p->dy);
    p = &c[1];
    guide_text_size(&tw, &th, p);
    *h += th + int_abs(p->dy);
}

void *guide_pad_picture(void *dl, int x, int y, int which)
{
    void *gim = dd_gim_get(0x40026);

    if (gim != 0) {
        dl = EhGimPckt_SetTextureSimple(dl, gim);
        dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
        dl = EhPckt_GuTexFilter(dl, 0, 0);
        dl = EhPckt_GuSpriteMode(dl, 47, 38, 47, 38);
        dl = EhPckt_GuDrawSprite(dl, x - 23, y - 19, 0, (1 - which) * 47, 0, 0, 0);
    }
    return dl;
}

void *guide_caption(void *dl, int x, int y, GuideCaption *c)
{
    int px, py;
    unsigned short *text = dd_text(c->msg);
    int w, h;

    px = x + c->dx;
    py = y + c->dy;
    guide_text_size(&w, &h, c);
    switch (c->align) {
    case 0:
        px -= w / 2;
        py -= h;
        break;
    case 1:
        px -= w / 2;
        break;
    case 2:
        px -= w;
        py -= h / 2;
        break;
    case 3:
        py -= h / 2;
        break;
    }
    YgFont_SetEhPckt(dl);
#if VERSION == VERSION_JP
    YgFont_PrintLine64(px << 6, py << 6, (480 - px) << 6, text);
#else
    YgFont_PrintBox64(px << 6, py << 6, w << 6, h << 6, text, -1);
#endif
    return YgFont_GetEhPckt();
}

void *guide_pad(void *dl, int x, int y, int which, GuideCaption *c)
{
    dl = guide_pad_picture(dl, x, y, which);
    dl = guide_caption(dl, x, y, &c[0]);
    dl = guide_caption(dl, x, y, &c[1]);
    dl = guide_caption(dl, x, y, &c[2]);
    return guide_caption(dl, x, y, &c[3]);
}

/* frame of w x h from the 9 pieces of the texture */
void *guide_frame(void *dl, int x, int y, int w, int h, void *gim)
{
    int y2;
    int x2;

    if (gim == 0)
        return dl;
    dl = EhGimPckt_SetTextureSimple(dl, gim);
    dl = EhPckt_GuAmbientColor(dl, 0xFFFFFFFF);
    dl = EhPckt_GuTexFilter(dl, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 4, 4, 4, 4);
    dl = EhPckt_GuDrawSprite(dl, x, y, 0, 0, 54, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 1, 4, w - 9, 4);
    dl = EhPckt_GuDrawSprite(dl, x + 4, y, 0, 4, 54, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 5, 4, 5, 4);
    x2 = x + w - 5;
    dl = EhPckt_GuDrawSprite(dl, x2, y, 0, 5, 54, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 4, 5, 4, 5);
    y2 = y + h - 5;
    dl = EhPckt_GuDrawSprite(dl, x, y2, 0, 0, 59, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 1, 5, w - 9, 5);
    dl = EhPckt_GuDrawSprite(dl, x + 4, y2, 0, 4, 59, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 5, 5, 5, 5);
    dl = EhPckt_GuDrawSprite(dl, x2, y2, 0, 5, 59, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 4, 1, 4, h - 9);
    dl = EhPckt_GuDrawSprite(dl, x, y + 4, 0, 0, 58, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 5, 1, 5, h - 9);
    dl = EhPckt_GuDrawSprite(dl, x2, y + 4, 0, 5, 58, 0, 0);
    dl = EhPckt_GuSpriteMode(dl, 1, 1, w - 9, h - 9);
    return EhPckt_GuDrawSprite(dl, x + 4, y + 4, 0, 4, 58, 0, 0);
}
