// @range 0x08807A44-0x08809274
/* Logic of the lists and of the shown recipe: loading the extra data lists, input of the list
   state (tabs, cursor with fast scrolling, open/menu), of the recipe grid, the card info state,
   the blink before a menu, and building the recipe grid (copies owned, partners, new cards). */
#include "librecipe_viewer.h"
#if VERSION >= VERSION_EU
#include "ocg_eu.h"
#endif
#include "card_db.h"

int YgSysDLFile_CheckFile(int kind, int *count);
int YgSysDLFile_GetFileList(void *out, int *count);
void EhPad_SetRepCountDefault(void);
void EhPad_SetRepCount(int delay, int rate);
unsigned int EhPad_GetRepCount(void);
unsigned short YgSys_GetAssignButton(int flag);
int EhfDraw_SetLoopRange(void *e, int target, int limit);
int YgSys_PerfectDetail_Init(unsigned short card_id, void *window_gim, void *bg_gim);
void YgSys_PerfectDetail_SetViewOCGPackList(void *list_gim, void *text_pack, void *index);
int YgSys_PerfectDetail_Main(void);
int YgSys_PerfectDetail_SetPictChange(void);
int YgSys_GetTrunk(unsigned short id);
unsigned short rv_file_index(unsigned short id, unsigned short *tab);
int rv_kind_icon(unsigned short kind);
int rv_partner_count(int id);
void rv_scroll_pad(RvScroll *s);
void rv_menu_open(unsigned short kind);
int rv_grid_row_cols(int row);
RvEntry *rv_grid_entry(void);
void rv_grid_select(void);

void rv_set_title_anim(void);
void rv_set_tab_anim(void);
int rv_grid_cols(int rows, int n, int max);
void rv_select(void);
int rv_card_cmp(const void *a, const void *b);
void rv_build_list(RecipeData *d, RvRecipe *r);
void rv_fill_grid(RvCards *c, RecipeData *d);

/* state 0: lists found in the extra data */
void rv_load_lists(void)
{
    int i;

    switch (rv.step) {
    case 0:
        if (YgSysDLFile_CheckFile(1, &rv.n_ext))
            rv.step++;
        break;
    case 1:
        if (rv.n_ext == 0) {
            rv.step = 4;
        } else {
            if (rv.ext == 0)
                rv.ext = EhHeap_Alloc(rv.heap, 0x20800);
            memset(rv.ext, 0, 0x20800);
            rv.step++;
        }
        break;
    case 2:
        if (YgSysDLFile_GetFileList(rv.ext, &rv.n_ext))
            rv.step++;
        break;
    case 3:
        for (i = 0; i < rv.n_ext; i++) {
            rv.ext_info[i].index = i;
            rv_build_list(&rv.ext[i].recipe, &rv.ext_info[i]);
        }
        rv.step++;
    case 4:
        rv.state = 1;
        rv.step = 0;
        break;
    }
}

/* list state: cancel, accept, tabs, cursor */
void rv_input_list(void)
{
    PadState *pad = EhPad_Get();
    RvPos *p = &rv.pos[rv.tab];
    int changed = 0;
    unsigned int trig;

    rv_scroll_pad(&rv.scroll);
    if (rv.held & pad->b.down) {
        int rate = 4;

        rv.held = pad->b.down & 0x50;
        if (rv.hold_time < 120)
            rv.hold_time++;
        {
            rate -= rv.hold_time / 30;
            if (rate > 0)
                EhPad_SetRepCount((unsigned short)(EhPad_GetRepCount() >> 16), rate);
        }
    } else {
        if (rv.held) {
            rv.held = 0;
            rv.hold_time = 0;
            EhPad_SetRepCountDefault();
        }
        rv.held = pad->b.down & 0x50;
    }
    trig = pad->b.trig;
    if (trig & YgSys_GetAssignButton(1)) {
        rv.cancelled = 1;
        rv.state = 6;
        YgFade_FadeOut(1, 0xFF000000, 16);
        YgSys_SndPlaySE(0x6214);
        if (rv.mode == 0)
            YgSys_SndStopBGMAll_FadeOut(600);
    } else if (trig & YgSys_GetAssignButton(0)) {
        switch (rv.mode) {
        case 0:
            if (rv.tab == 0 && ((SaveRec *)YgSys_GetUserRecipePtr(p->top + p->cursor))->used) {
                rv_menu_open(5);
                YgSys_SndPlaySE(0x6216);
            }
            break;
        case 2:
            switch (rv.tab) {
            case 0:
                if (((SaveRec *)YgSys_GetUserRecipePtr(p->top + p->cursor))->used) {
                    rv_menu_open(1);
                    YgSys_SndPlaySE(0x621A);
                }
                break;
            case 1:
                if (p->top + p->cursor < rv.n_recipes) {
                    rv_menu_open(1);
                    YgSys_SndPlaySE(0x621A);
                }
                break;
            case 2:
                if (p->top + p->cursor < rv.n_ext) {
                    rv_menu_open(1);
                    YgSys_SndPlaySE(0x621A);
                }
                break;
            }
            break;
        case 1:
            if (((SaveRec *)YgSys_GetUserRecipePtr(p->top + p->cursor))->used) {
                rv_menu_open(2);
                YgSys_SndPlaySE(0x621A);
            } else {
                rv.state = 5;
                YgSys_SndPlaySE(0x6213);
            }
            break;
        }
    } else if (trig & 0x8200) {
        if (rv.mode != 1) {
            unsigned int t = (rv.tab + 1) % 3;
            if (t == 2 && rv.n_ext < 1)
                t = 0;
            rv.tab = t;
            changed = 1;
            rv_set_tab_anim();
            YgSys_SndPlaySE(0x621B);
        }
    } else if (trig & 0x100) {
        if (rv.mode != 1) {
            unsigned int t = (rv.tab + 2) % 3;
            if (t == 2 && rv.n_ext < 1)
                t = 1;
            rv.tab = t;
            changed = 1;
            rv_set_tab_anim();
            YgSys_SndPlaySE(0x621B);
        }
    } else if (pad->b.rep & 0x20) {
        rv.state = 4;
        YgSys_SndPlaySE(0x6212);
    } else if (pad->b.rep & 0x10) {
        if ((int)p->cursor > 0) {
            p->cursor--;
            changed = 1;
        } else if ((int)p->top > 0) {
            p->top--;
            changed = 1;
        } else if (trig & 0x10) {
            int total = 0;
            switch (rv.tab) {
            case 0:
                total = 50;
                break;
            case 1:
                total = rv.n_recipes;
                break;
            case 2:
                total = rv.n_ext;
                break;
            }
            if (total < 8) {
                p->top = 0;
                p->cursor = 7;
            } else {
                p->cursor = 7;
                p->top = total - p->cursor - 1;
            }
            changed = 1;
        }
    } else if (pad->b.rep & 0x40) {
        int total = 0;
        switch (rv.tab) {
        case 0:
            total = 50;
            break;
        case 1:
            total = rv.n_recipes;
            break;
        case 2:
            total = rv.n_ext;
            break;
        }
        if (p->cursor < 7) {
            p->cursor++;
            changed = 1;
        } else if (p->top < total - 8) {
            p->top++;
            changed = 1;
        } else if (trig & 0x40) {
            p->cursor = 0;
            p->top = 0;
            changed = 1;
        }
    }
    if (changed) {
        RvGrid *g = &rv.grid;

        rv_select();
        rv.shown = 0;
        g->row = 0;
        g->col = 0;
        YgSys_SndPlaySE(0x6212);
    }
    rv_grid_select();
}

/* recipe state: cursor in the grid, card info, back */
void rv_input_recipe(void)
{
    PadState *pad = EhPad_Get();
    RvGrid *g = &rv.grid;
    unsigned int rep;
    int n;

    rv_scroll_pad(&rv.scroll);
    if (pad->b.trig & YgSys_GetAssignButton(1)) {
        rv.state = 3;
        YgSys_SndPlaySE(0x6214);
    } else if (pad->b.trig & YgSys_GetAssignButton(0)) {
        if (rv_grid_entry()) {
            rv.info = 1;
            YgSys_SndPlaySE(0x6213);
        }
    } else {
        rep = pad->b.rep;
        if (rep & 0x80) {
            if (g->col == 0)
                rv.state = 3;
            else
                g->col--;
            YgSys_SndPlaySE(0x6212);
        } else if (rep & 0x20) {
            if (g->col < rv_grid_row_cols(g->row) - 1) {
                g->col++;
                YgSys_SndPlaySE(0x6212);
            }
        } else if (rep & 0x10) {
            if (g->row > 0) {
                n = rv_grid_row_cols(g->row - 1);
                if (g->col >= n)
                    g->col = n - 1;
                g->row--;
                YgSys_SndPlaySE(0x6212);
            }
        } else if ((rep & 0x40) && g->row < 6) {
            n = rv_grid_row_cols(g->row + 1);
            if (g->col >= n)
                g->col = n - 1;
            g->row++;
            YgSys_SndPlaySE(0x6212);
        }
    }
    rv_grid_select();
}

/* card info of the card under the grid cursor */
void rv_info_update(void)
{
    switch (rv.step) {
    case 0:
        YgFade_FadeOut(1, 0xFF000000, 16);
        rv.step++;
    case 1:
        if (!YgFade_IsFadeFinish())
            break;
        YgSys_PerfectDetail_Init(rv_grid_entry()->id, rvres_get(0x800C), rvres_get(0x8012));
#if VERSION >= VERSION_EU
        if (YgSys_GetSaleZone() == 6)
            OCG_SET_ALL_ZONES(rvres_get, rvres_get(0x8015), 0x8038)
        else
#endif
        YgSys_PerfectDetail_SetViewOCGPackList(rvres_get(0x8015), rvres_get(0x8036), rvres_get(0x8037));
        YgSys_PerfectDetail_SetPictChange();
        rv.info_open = 1;
        rv.step++;
        break;
    case 2:
        if (!YgSys_PerfectDetail_Main())
            break;
        rv.info_open = 0;
        YgFade_FadeIn(1, 0xFF000000, 16);
        rv.step++;
    case 3:
        if (YgFade_IsFadeFinish()) {
            rv.step = 0;
            rv.info = 0;
        }
        break;
    }
}

/* menu state: the frame blinks, then the deck is reloaded and the confirmation opens */
void rv_input_menu(void)
{
    RvGrid *g;

    switch (rv.step) {
    case 0:
        if (rv.blink++ > 16) {
            rv.blink = 0;
            rv.step++;
            rv.no_frame = 0;
        } else {
            if (rv.blink >> 1 & 1)
                rv.no_frame = 0;
            else
                rv.no_frame = 1;
        }
        break;
    case 1:
        if (rv.on_delete) {
            RvPos *p = &rv.pos[rv.tab];
            int i = p->top + p->cursor;
            SaveRec *s;
            RvRecipe *r;

            rv.on_delete(i);
            s = YgSys_GetUserRecipePtr(i);
            r = &rv.decks[i];
            memset(r, 0, sizeof(*r));
            if (s->used) {
                r->index = i;
                rv_build_list(&s->recipe, r);
            }
        }
        g = &rv.grid;
        rv_select();
        rv.shown = 0;
        g->row = 0;
        g->col = 0;
        rv.step++;
        break;
    case 2:
        rv_menu_open(3);
        YgSys_SndPlaySE(0x621A);
        rv.state = 3;
        rv.step = 0;
        break;
    }
}

/* title animation of the mode */
void rv_set_title_anim(void)
{
    void *e = rvres_get(0x1011);
    unsigned short from;
    unsigned short to;

    if (e) {
        switch (rv.mode) {
        case 0:
            from = 160;
            to = 229;
            break;
        case 1:
            from = 0;
            to = 69;
            break;
        case 2:
            from = 80;
            to = 149;
            break;
        default:
            from = 0;
            to = 0;
            break;
        }
        EhfDraw_SetLoopRange(e, from, to);
    }
}

/* tab animation: the selected tab, 2 later when there are extra data lists, 5 when saving */
void rv_set_tab_anim(void)
{
    void *e = rvres_get(0x1010);
    int t = rv.tab;

    if (rv.mode == 1)
        t = 5;
    else if (rv.n_ext > 0)
        t += 2;
    if (e)
        EhfDraw_SetLoopRange(e, t, t + 1);
}

/* cards per row to show n cards in `rows` rows of at least `min` */
int rv_grid_cols(int rows, int n, int min)
{
    if (n < min)
        return n;
    if (n < min * rows)
        return min;
    return (n + rows - 1) / rows;
}

/* loads the recipe under the list cursor into the grid and counts the types */
void rv_select(void)
{
    RvPos *p = &rv.pos[rv.tab];
    unsigned short i = p->top + p->cursor;
    RvGrid *g = &rv.grid;
    int ok = 0;
    RecipeData rd;

    memset(rv.n_type, 0, sizeof(rv.n_type));
    switch (rv.tab) {
    case 0:
        if (i < 50) {
            SaveRec *s = YgSys_GetUserRecipePtr(i);
            if (s->used) {
                rv_fill_grid(&g->c, &s->recipe);
                ok = 1;
            }
        }
        break;
    case 1:
        if (i < rv.n_recipes) {
            YgSys_Recipe_Id2Deck(rv.recipes[i].index, &rd);
            rv_fill_grid(&g->c, &rd);
            ok = 1;
        }
        break;
    case 2:
        if (i < rv.n_ext) {
            rv_fill_grid(&g->c, &rv.ext[i].recipe);
            ok = 1;
        }
        break;
    }
    if (!ok) {
        memset(&g->c, 0, sizeof(rv.grid.c));
    } else {
        RvCards *c = &g->c;
        int k;
        int t;
        for (k = 0; k < c->n_main; k++) {
            t = (unsigned short)rv_kind_icon(CARD_GetFrame(c->main[k].id));
            if (t >= 0)
                rv.n_type[t]++;
        }
        rv.n_type[3] = c->n_fusion;
    }
    g->main_cols = rv_grid_cols(4, g->c.n_main, 7);
    g->fusion_cols = rv_grid_cols(2, g->c.n_fusion, 7);
}

/* by attribute icon, then by the database sort key */
int rv_card_cmp(const void *a, const void *b)
{
    unsigned short ida = *(const unsigned short *)a;
    unsigned short idb = *(const unsigned short *)b;
    unsigned short x = CARD_GetFrame(ida);
    unsigned short y = CARD_GetFrame(idb);

    if (x == y)
        return CARD_GetNameSort(ida) - CARD_GetNameSort(idb);
    return x - y;
}

/* how many cards of a recipe are owned: r->need cards, r->have owned */
void rv_build_list(RecipeData *d, RvRecipe *r)
{
    unsigned short ids[126];
    unsigned short n = 0;
    int i;
    unsigned short prev;
    unsigned short copies;
    unsigned short have;

    for (i = 0; i < d->n_main; i++)
        ids[n++] = d->main_ids[i];
    for (i = 0; i < d->n_side; i++)
        ids[n++] = d->side_ids[i];
    for (i = 0; i < d->n_fusion; i++)
        ids[n++] = d->fusion_ids[i];
    qsort(ids, n, 2, rv_card_cmp);
    prev = 0;
    copies = 0;
    have = 0;
    for (i = 0; i < n; i++) {
        unsigned short id = ids[i];
        int owned = (unsigned short)YgSys_GetTrunk(id);
        if (prev == id) {
            unsigned short left;
            copies++;
            left = owned - copies;
            if (left > 0)
                have++;
        } else {
            if ((unsigned short)owned > 0)
                have++;
            prev = id;
            copies = 0;
        }
    }
    r->need = d->n_main + d->n_side + d->n_fusion;
    r->have = have;
}

/* fills the grid with the sorted cards of recipe d; a card counts as owned while copies are
   left, or (marked) while partners hold it */
void rv_fill_grid(RvCards *c, RecipeData *src)
{
    RecipeData d;
    unsigned char used[0x994];
    unsigned int i;

    memcpy(&d, src, sizeof(d));
    qsort(d.main_ids, d.n_main, 2, rv_card_cmp);
    qsort(d.side_ids, d.n_side, 2, rv_card_cmp);
    qsort(d.fusion_ids, d.n_fusion, 2, rv_card_cmp);
    memset(c, 0, sizeof(*c));
    memset(used, 0, sizeof(used));
    c->n_main = d.n_main;
    for (i = 0; i < d.n_main; i++) {
        RvEntry *e = &c->main[i];
        unsigned short id = d.main_ids[i];
        int have = YgSys_GetTrunk(id);
        unsigned char u;

        e->id = id;
        e->file = rv_file_index(id, rvres_get(0x8031));
        u = used[e->file];
        if (have - u > 0) {
            e->owned = 1;
            used[e->file]++;
        } else if (have - u + rv_partner_count(id) > 0) {
            e->owned = 1;
            e->flag7 = 1;
            used[e->file]++;
        } else {
            e->owned = 0;
        }
    }
    c->n_side = d.n_side;
    for (i = 0; i < d.n_side; i++) {
        RvEntry *e = &c->side[i];
        unsigned short id = d.side_ids[i];
        int have = YgSys_GetTrunk(id);
        unsigned char u;

        e->id = id;
        e->file = rv_file_index(id, rvres_get(0x8031));
        u = used[e->file];
        if (have - u > 0) {
            e->owned = 1;
            used[e->file]++;
        } else if (have - u + rv_partner_count(id) > 0) {
            e->owned = 1;
            e->flag7 = 1;
            used[e->file]++;
        } else {
            e->owned = 0;
        }
    }
    c->n_fusion = d.n_fusion;
    for (i = 0; i < d.n_fusion; i++) {
        RvEntry *e = &c->fusion[i];
        unsigned short id = d.fusion_ids[i];
        int have = YgSys_GetTrunk(id);
        unsigned char u;

        e->id = id;
        e->file = rv_file_index(id, rvres_get(0x8031));
        u = used[e->file];
        if (have - u > 0) {
            e->owned = 1;
            used[e->file]++;
        } else if (have - u + rv_partner_count(id) > 0) {
            e->owned = 1;
            e->flag7 = 1;
            used[e->file]++;
        } else {
            e->owned = 0;
        }
    }
}
