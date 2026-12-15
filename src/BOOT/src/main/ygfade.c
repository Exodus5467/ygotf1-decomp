// @range 0x08859824-0x08859DF0
/* original file: src\main\ygfade.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was fade.c */
/* Screen fades: a 16-byte state (type, colour, frame counter, duration, in/out flag) started by a
   scene and applied once per frame to the display list: alpha fade (1), quadratic alpha fade (2)
   or a diagonal wipe drawn as 2-pixel lines (3). */
#include "psp.h"
#include "libc.h"
#include "allegrex.h"

typedef struct FadeState {             /* 0x08BEA43C */
    unsigned char type : 6;            /* 0 none, 1 linear, 2 quadratic, 3 wipe */
    unsigned char hi : 2;
    unsigned char pad1[3];
    unsigned int color;                /* +4 ABGR; alpha scaled by the progress */
    unsigned short counter;            /* +8 frames elapsed */
    unsigned short duration;           /* +A frames (16 when 0 is passed) */
    unsigned char in : 2;              /* +C 1 fade in (progress counts down), 0 fade out */
    unsigned char pad2 : 6;
    unsigned char pad3[3];
} FadeState;

extern FadeState yfl;
extern int gEhMath_nRandIndex;
extern unsigned int rand3_seeds[][3];

void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuTexFunc(void *list, int func, int rgba);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);

void *lYgFade_SetUp(void *list, unsigned int color);
void *lYgFade_ReturnSet(void *list);
void *lYgFade_FadeAllScreen(void *list, unsigned int color);
void *lYgFade_DrawHorizontalLine(void *list, int x0, int y, int x1);

void YgFade_FadeIn(unsigned char type, unsigned int color, unsigned short frames)
{
    memset(&yfl, 0, sizeof(FadeState));
    yfl.type = type;
    yfl.color = color;
    if (frames == 0)
        yfl.duration = 16;
    else
        yfl.duration = frames;
    yfl.in = 0;
}

void YgFade_FadeOut(unsigned char type, unsigned int color, unsigned short frames)
{
    memset(&yfl, 0, sizeof(FadeState));
    yfl.type = type;
    yfl.color = color;
    if (frames == 0)
        yfl.duration = 16;
    else
        yfl.duration = frames;
    yfl.in = 1;
}

/* Nonzero once the counter has passed the duration. */
int YgFade_IsFadeFinish(void)
{
    return yfl.counter > yfl.duration;
}

void YgFade_DoFadeFinish(void)
{
    if (yfl.counter < yfl.duration)
        yfl.counter = yfl.duration + 1;
}

/* Draws the current fade step into *list and advances the counter; returns 1 when the fade is over. */
int YgFade_Draw(void **list)
{
    int t = ALLEGREX_MIN(yfl.counter, yfl.duration);
    int a, w, i, y, x, j;
    unsigned int rgb, alpha;

    switch (yfl.type) {
    case 1:
        a = (yfl.color >> 24) & 0xFF;
        rgb = yfl.color & 0xFFFFFF;
        if (yfl.in == 0)
            t = yfl.duration - t;
        alpha = (unsigned char)(a * t / yfl.duration);
        *list = lYgFade_FadeAllScreen(*list, (alpha << 24) | rgb);
        break;
    case 2:
        a = (yfl.color >> 24) & 0xFF;
        rgb = yfl.color & 0xFFFFFF;
        if (yfl.in == 0)
            t = yfl.duration - t;
        alpha = (unsigned char)(a * (t * t) / (yfl.duration * yfl.duration));
        *list = lYgFade_FadeAllScreen(*list, (alpha << 24) | rgb);
        break;
    case 3:
        *list = lYgFade_SetUp(*list, yfl.color);
        if (yfl.in == 0)
            t = yfl.duration - t;
        w = t * 480 / yfl.duration;
        rand3_seeds[gEhMath_nRandIndex][0] = 0;
#if VERSION >= VERSION_EU
        for (i = 0; i < 136; i++)
            *list = lYgFade_DrawHorizontalLine(*list, 480 - w, i * 2, 480);
        for (j = 0; j < 136; j++)
            *list = lYgFade_DrawHorizontalLine(*list, 0, 271 - j * 2, w);
#else
        for (i = 0, y = 0; i < 136; i++, y += 2)
            *list = lYgFade_DrawHorizontalLine(*list, 480 - w, y, 480);
        for (j = 0, x = 0; j < 136; j++, x += 2)   /* separate variables: the register pair swaps (s0/s1) */
            *list = lYgFade_DrawHorizontalLine(*list, 0, 271 - x, w);
#endif
        *list = lYgFade_ReturnSet(*list);
        break;
    }
    if (yfl.counter > yfl.duration)
        return 1;
    yfl.counter++;
    return 0;
}

void *lYgFade_SetUp(void *list, unsigned int color)
{
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuTexFunc(list, 4, 0);
    return EhPckt_GuAmbientColor(list, color);
}

void *lYgFade_ReturnSet(void *list)
{
    list = EhPckt_GuEnable(list, 9);
    list = EhPckt_GuTexFunc(list, 0, 1);
    return EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
}

/* Full-screen quad in `color` (skipped when the alpha is 0). */
void *lYgFade_FadeAllScreen(void *list, unsigned int color)
{
    if (((color >> 24) & 0xFF) == 0)
        return list;
    list = lYgFade_SetUp(list, color);
    list = EhPckt_GuSpriteMode(list, 0, 0, 480, 272);
    list = EhPckt_GuDrawSprite(list, 0, 0, 0, 0, 0, 0, 0);
    return lYgFade_ReturnSet(list);
}

/* One-pixel-high line from x0 to x1 (clipped to the screen) at row y. */
void *lYgFade_DrawHorizontalLine(void *list, int x0, int y, int x1)
{
    if (x1 <= x0)
        return list;
    if (x0 >= 480)
        return list;
    if (x0 < 0)
        x0 = 0;
    if (480 < x1)
        x1 = 480;
    x1 -= x0;
    list = EhPckt_GuSpriteMode(list, 0, 0, x1, 1);
    return EhPckt_GuDrawSprite(list, x0, y, 0, 0, 0, 0, 0);
}
