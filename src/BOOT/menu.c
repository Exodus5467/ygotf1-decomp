// @range 0x088433F0-0x08843D78
// @rodata 0x08875600-0x088756D8
// @asm 0x08843600-0x08843918
/* Menu/window layer: item registry (16 slots on the caller's heap), draw-order layout, item state
   and geometry. Rendering itself is in menu_draw.c. The paddings live in .rodata (asm). */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "menu.h"

unsigned char *YgSys_GetResourceHandle(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
void *EhPckt_Open(int layer, unsigned int *size_out);
void EhPckt_Close(void *list);
void YgFont_SetSize(int w, int h);
int YgFont_GetShadowFlg(void);
int YgFont_GetRubyCharFlg(void);
void YgFont_SetShadowFlg(int v);
void YgFont_SetRubyCharFlg(int v);
int YgFont_GetStrBoxSize(int maxw, int maxh, unsigned short *text);

const char window01_gim[] = "window01.gim";
const WPiece c_spriteUvInfoNormal[10] = {
    { 0, 0, 3, 3 }, { 28, 0, 4, 3 }, { 0, 13, 3, 4 }, { 28, 13, 4, 4 }, { 3, 0, 1, 3 },
    { 0, 3, 3, 1 }, { 28, 3, 4, 1 }, { 3, 13, 1, 4 }, { 3, 3, 1, 8 }, { 9, 13, 7, 10 },
};
const WPiece c_spriteUvInfoCaption[4] = { { 36, 0, 1, 4 }, { 32, 0, 4, 24 }, { 52, 0, 12, 24 }, { 36, 4, 1, 1 } };
const int c_ivec2UvOffsetNormal[2] = { 0, 24 };
const WPiece c_spriteUvInfoEmphasis[9] = {
    { 0, 96, 2, 2 }, { 13, 96, 3, 2 }, { 0, 109, 2, 3 }, { 13, 109, 3, 3 }, { 2, 96, 1, 2 },
    { 0, 98, 2, 1 }, { 13, 99, 3, 1 }, { 3, 109, 1, 3 }, { 2, 98, 1, 11 },
};
const int c_ivec2UvOffsetEmphasis[2] = { 16, 0 };

void ygBasicWindow_Init(Menu *m, void *heap)
{
    memset(m, 0, sizeof(Menu));
    m->window_gim = EhFolder_SearchFile(YgSys_GetResourceHandle(), window01_gim, 0);
    m->heap = heap;
}

int ygBasicWindow_Create(Menu *m, MenuItemDef *def)
{
    MenuItem *it;
    int slot;
    void *dl;

    if (def == 0)
        return 0;
    if (m->count >= 16)
        return 0;
    it = EhHeap_Alloc(m->heap, sizeof(MenuItem));
    if (it == 0) {
        if (it != 0)
            EhHeap_Free(m->heap, it);
        return 0;
    }
    memset(it, 0, sizeof(MenuItem));
    it->verts = 0;
    it->nverts = 0;
    it->nverts2 = 0;
    it->def = def;
    it->state = 0;
    it->counter = 0;
    dl = EhPckt_Open(4, 0);
    ygBasicWindow_Update1Window(&dl, it, m);
    EhPckt_Close(dl);
    it->cur = *it->def;
    slot = ygBasicWindow_SearchEmptyWindow(m);
    if (slot == -1) {
        if (it != 0)
            EhHeap_Free(m->heap, it);
        return 0;
    }
    m->items[slot] = it;
    m->count++;
    return 1;
}

void ygBasicWindow_Term(Menu *m)
{
    int i;

    for (i = 0; i < 16; i++)
        ygBasicWindow_Destroy1Window(&m->items[i], m->heap);
    memset(m, 0, sizeof(Menu));
}

/* Builds every item in ascending def->z (insertion sort into a local index list). */
#ifdef NON_MATCHING /* forma igual (198 instruções); os temporários dos laços saem um registrador acima do original (o item em a1 em vez de t0, as constantes 0x80000000 em a3/t0 em vez de a2/a3). Com as 720 ordens de declaração, `it` no primeiro laço ou if no lugar do continue, fica em 67 palavras. Rodada 30: a cópia não é a causa (o laço de deslocamento e a cópia de struct já batem na forma); só a coloração dos temporários difere (o mwcc dá a1 ao item e o original às constantes 1/0x80000000/0x80000001 do desenrolamento). Sem efeito: z/def/item em local (função ou bloco, int/short), helpers inline para a busca e o deslocamento, while/do-while, j + 1 / j - 1, ponteiro `items`, pragmas opt_* */
void ygBasicWindow_Draw(void **dl, Menu *m)
{
    int order[16];
    int count = 0;
    int j;
    int i;
    int k;
    MenuItem *it;

    memset(order, -1, sizeof order);
    for (i = 0; i < 16; i++) {
        if (m->items[i] == 0)
            continue;
        for (k = 0; k < count; k++) {
            if (m->items[i]->def->z < m->items[k]->def->z)
                break;
        }
        for (j = count - 1; j >= k; j--)
            order[j + 1] = order[j];
        order[k] = i;
        count++;
    }
    for (i = 0; i < count; i++) {
        it = m->items[order[i]];
        ygBasicWindow_Update1Window(dl, it, m);
        if (it->def->visible != 0)
            ygBasicWindow_Draw1Window(dl, it, m);
        it->cur = *it->def;
    }
}
#endif

int ygBasicWindow_DeleteWindow(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1) {
        ygBasicWindow_Destroy1Window(&m->items[i], m->heap);
        m->count--;
        return 1;
    }
    return 0;
}

int ygBasicWindow_ReqestOpenAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItem *it;

    if (i != -1) {
        it = m->items[i];
        it->state = 1;
        it->counter = 0;
        return 1;
    }
    return 0;
}

int ygBasicWindow_ReqestCloseAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItem *it;

    if (i != -1) {
        it = m->items[i];
        it->state = 3;
        it->counter = 0;
        return 1;
    }
    return 0;
}

int ygBasicWindow_IsFinishAnim(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1) {
        switch (m->items[i]->state) {
        case 2:
        case 4:
            return 1;
        default:
            return 0;
        }
    }
    return 0;
}

/* Baseline y of the text cursor after the item's text, in pixels. */
int ygBasicWindow_GetWndStringBottom(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItemDef *d;
    int f4, f8;
    int w;
    int ww, hh, py;

    if (i != -1) {
        d = m->items[i]->def;
        if (d->text == 0)
            return d->pad_t + (d->y + (MENU_PAD_Y + 1));
        YgFont_SetSize(d->font_size, d->font_size);
        f4 = YgFont_GetShadowFlg();
        f8 = YgFont_GetRubyCharFlg();
        YgFont_SetShadowFlg(d->font_flag4);
        YgFont_SetRubyCharFlg(d->font_flag8000);
        py = MENU_PAD_Y;
        ww = -2 - MENU_PAD_W - MENU_PAD_X - d->pad_r - d->pad_l;
        hh = -2 - MENU_PAD_H - py - d->pad_b - d->pad_t;
        w = YgFont_GetStrBoxSize((ww + d->w) * 64, (hh + d->h) * 64, d->text); /* 26.6 fixed */
        YgFont_SetShadowFlg(f4);
        YgFont_SetRubyCharFlg(f8);
        return (int)((float)(int)(unsigned short)w / 64.0f + (float)(d->pad_t + (d->y + (py + 1))));
    }
    return -1;
}

/* Inner (content) rectangle of the item's window. */
void ygBasicWindow_GetWndStringRect(Menu *m, MenuItemDef *def, int *x, int *y, int *w, int *h)
{
    int i = ygBasicWindow_SearchWindow(m, def);
    MenuItemDef *d;
    int t;

    if (i != -1) {
        d = m->items[i]->def;
        *x = (MENU_PAD_X + 1) + (d->x + d->pad_l);
        *y = (MENU_PAD_Y + 1) + (d->y + d->pad_t);
        t = -2 - MENU_PAD_W - MENU_PAD_X - d->pad_r - d->pad_l;
        *w = t + d->w;
        t = -2 - MENU_PAD_H - MENU_PAD_Y - d->pad_b - d->pad_t;
        *h = t + d->h;
    }
}

int ygBasicWindow_GetWndState(Menu *m, MenuItemDef *def)
{
    int i = ygBasicWindow_SearchWindow(m, def);

    if (i != -1)
        return m->items[i]->state;
    return -1;
}

void ygBasicWindow_Destroy1Window(MenuItem **slot, void *heap)
{
    MenuItem *it = *slot;

    if (it != 0 && it != 0) {
        EhHeap_Free(heap, it);
        *slot = 0;
    }
}
