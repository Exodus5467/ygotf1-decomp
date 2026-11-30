// @range 0x08810BF4-0x088119C8
// @data 0x0881B424-0x0881B454
/* Sorting a pane's visible order by one of the nine keys (stable, "no value" last), the key value
   of a card, the "new"-mark filter, the incremental text search and its word history, and the
   filters by kind, type and race. */
#include "libselect_card.h"

typedef struct ScKey {                 /* qsort record */
    unsigned short idx;                /* entry index */
    unsigned short pos;                /* position before sorting */
    int value;                         /* +0x04 sc_sort_key_value, -2 = none */
} ScKey;

typedef struct ScSearch {              /* sc_search 0x0881B98C */
    unsigned short pos;                /* entries scanned */
    unsigned short total;              /* +0x02 */
    unsigned short n;                  /* +0x04 matches */
    unsigned short pad06;
    unsigned short *out;               /* +0x08 */
    unsigned short *word;              /* +0x0C */
} ScSearch;

typedef int (*ScFilterFn)(unsigned short id, unsigned int arg);

extern ScSearch sc_search;

int YgSys_GetDeckViewMode(void);
int YgSys_wcslen(const unsigned short *s);
int YgSys_wcscmp(const unsigned short *a, const unsigned short *b);
unsigned short *YgSys_wcscpy(unsigned short *d, const unsigned short *s);
int sc_text_match(unsigned short id, unsigned short *word);
int sc_filter_attr(ScEnt *e, unsigned int *arg);
int sc_filter_kind(unsigned short id, unsigned int mask);
int sc_filter_type(unsigned short id, unsigned int mask);
int sc_filter_race(unsigned short id, unsigned int mask);
int sc_filter_level(unsigned short id, unsigned int mask);
int sc_filter_atk(unsigned short id, unsigned int mask);
int sc_filter_def(unsigned short id, unsigned int mask);
int sc_sort_key_value(ScEnt *e, int key);
int sc_cmp_up(const void *pa, const void *pb);
int sc_cmp_down(const void *pa, const void *pb);

/* sorts the visible order of l by key sort, dir 0 up, 1 down */
void sc_list_sort(ScList *l, int sort, unsigned short dir)
{
    unsigned short n;
    ScKey *k;
    int i;
    unsigned short id;

    n = l->count;
    k = EhHeap_Alloc(sc.heap, n << 3);
    for (i = 0; i < n; i++) {
        id = l->order[i];
        k[i].idx = id;
        k[i].pos = i;
        k[i].value = sc_sort_key_value(&l->ents[id], sort);
    }
    if (dir == 0)
        qsort(k, (int)n, sizeof(ScKey), sc_cmp_up);
    else if (dir == 1)
        qsort(k, (int)n, sizeof(ScKey), sc_cmp_down);
    for (i = 0; i < n; i++)
        l->order[i] = k[i].idx;
    if (k != 0)
        EhHeap_Free(sc.heap, k);
    l->sort = sort;
    l->dir = dir;
}


int sc_cmp_up(const void *pa, const void *pb)
{
    const ScKey *a = pa;
    const ScKey *b = pb;

    if (a->value == b->value) {
        if (a->pos < b->pos)
            return -1;
        if (b->pos < a->pos)
            return 1;
    } else {
        if (a->value == -2)
            return 1;
        if (b->value == -2)
            return -1;
        if (a->value < b->value)
            return -1;
        if (b->value < a->value)
            return 1;
    }
    return 0;
}

int sc_cmp_down(const void *pa, const void *pb)
{
    const ScKey *a = pa;
    const ScKey *b = pb;

    if (a->value == b->value) {
        if (a->pos > b->pos)
            return -1;
        if (a->pos < b->pos)
            return 1;
    } else {
        if (a->value == -2)
            return 1;
        if (b->value == -2)
            return -1;
        if (a->value < b->value)
            return 1;
        if (b->value < a->value)
            return -1;
    }
    return 0;
}

unsigned char sc_spell_order[8] = { 9, 9, 2, 1, 4, 0, 3, 0 };
unsigned char sc_trap_order[8] = { 0x13, 0x0A, 0x13, 0x13, 0x0B, 0x13, 0x13, 0 };

/* value of key sort for a card (smaller sorts first), -2 none */
int sc_sort_key_value(ScEnt *e, int key)
{
    unsigned short sort = key;
    int v;

    switch (sort) {
    case 1:
        return CARD_GetNameSort(e->id);
    case 2:
        v = CARD_GetFrame(e->id);
        break;
    case 9:
        v = CARD_GetLimitation(e->id);
        break;
    default:
        switch (CARD_GetFrame(e->id)) {
        case 7:
            if (sort == 8)
                return sc_spell_order[CARD_GetIcon(e->id)];
            break;
        case 8:
            if (sort != 8)
                break;
            return sc_trap_order[CARD_GetIcon(e->id)];
        default:
            switch (sort) {
            case 3:
                return 0xFFFF - CARD_GetLevel(e->id);
            case 4:
                v = CARD_GetAtk2(e->id);
                if (v == 0xFFFF)
                    return 0x10000;
                return 0xFFFF - v;
            case 5:
                v = CARD_GetDef2(e->id);
                if (v == 0xFFFF)
                    return 0x10000;
                return 0xFFFF - v;
            case 6:
                return CARD_GetType(e->id);
            case 7:
                return CARD_GetAttr(e->id);
            }
            break;
        }
        v = -2;
        break;
    }
    return v;
}


/* the value shown for key sort (-1 = "?", -2 none) */
int sc_sort_value(ScEnt *e, unsigned short sort)
{
    int v;

    switch (sort) {
    case 1:
        return CARD_WhereThisCardInTopCharKind(e->id);
    case 2:
        v = CARD_GetFrame(e->id);
        break;
    case 9:
        v = CARD_GetLimitation(e->id);
        break;
    default:
        switch (CARD_GetFrame(e->id)) {
        case 7:
        case 8:
            switch (sort) {
            case 8:
                v = CARD_GetIcon(e->id);
                v = v == 0 ? 7 : v;
                break;
            default:
                goto none;
            }
            break;
        default:
            switch (sort) {
            case 3:
                v = CARD_GetLevel(e->id);
                break;
            case 4:
                v = CARD_GetAtk2(e->id);
                v = v == 0xFFFF ? -1 : v;
                break;
            case 5:
                v = CARD_GetDef2(e->id);
                v = v == 0xFFFF ? -1 : v;
                break;
            case 6:
                v = CARD_GetType(e->id);
                break;
            case 7:
                v = CARD_GetAttr(e->id);
                break;
            default:
            none:
                v = -2;
                break;
            }
            break;
        }
        break;
    }
    return v;
}

/* clears the filter of l (keeping only the marked cards of the owned list when the mark mode
   asks for it), re-sorted by key 1 */
unsigned short sc_list_filter_reset(ScList *l)
{
    int only = 0;
    int want = 0;
    int none = -1;
    int m;
    int i;
    int n;

    switch (sc.kind) {
    case 1:
    case 2:
        none = 0;
        break;
    }
    if (l->tab == none) {
        m = YgSys_GetDeckViewMode();
        if (m == 1)
            only = 1;
        if (m == 2) {
            only = 1;
            want = only;
        }
    }
    n = 0;
    for (i = 0; i < l->n; i++) {
        if (!only || want == YgSys_IsVisible(l->ents[i].id))
            l->order[n++] = i;
    }
    l->count = n;
    l->filter = 0;
    sc_list_sort(l, 1, 0);
    return l->count;
}

/* the incremental search over the visible order (16 entries a frame) */
void sc_search_start(ScList *l, unsigned short *word)
{
    memset(&sc_search, 0, 0x10);
    sc_search.total = l->count;
    sc_search.word = word;
    if (sc_search.total > 0)
        sc_search.out = EhHeap_Alloc(sc.heap, sc_search.total << 1);
}

/* progress 0..1000 */
unsigned short sc_search_step(ScList *l)
{
    int i;
    unsigned short k;

    if (sc_search.out == 0)
        return 1000;
    if (sc_search.pos >= sc_search.total)
        return 1000;
    for (i = 0; i < 16 && sc_search.pos + i < sc_search.total; i++) {
        k = l->order[sc_search.pos + i];
        if (sc_text_match(l->ents[k].id, sc_search.word))
            sc_search.out[sc_search.n++] = k;
    }
    sc_search.pos += i;
    return sc_search.pos * 1000 / sc_search.total;
}

/* the matches become the visible order; the word goes on top of the history */
/* the search word history seen from the start of sc (words at +0x4C), as the loop walks it */
typedef struct ScWordsView {
    unsigned char pad[0x4C];
    unsigned short words[8][SC_WORDLEN];
} ScWordsView;

void sc_search_finish(ScList *l)
{
    int i;
    unsigned int n;
    int k;
    int len;
    ScWordsView *v;

    if (sc_search.out != 0) {
        memcpy(l->order, sc_search.out, sc_search.n << 1);
        l->count = sc_search.n;
        EhHeap_Free(sc.heap, sc_search.out);
        sc_search.out = 0;
    }
    l->filter = 8;
    n = YgSys_wcslen(sc_search.word);
    len = n;
    k = 7;
    for (i = 0, v = (ScWordsView *)&sc; i < 8; i++, v = (ScWordsView *)((char *)v + SC_WORDLEN * 2)) {
        if (v->words[0][0] == 0) {
            k = i;
            break;
        }
        if (len == YgSys_wcslen(v->words[0]) && YgSys_wcscmp(v->words[0], sc_search.word) == 0) {
            k = i;
            break;
        }
    }
    for (; k > 0; k--)
        YgSys_wcscpy(sc.words[k], sc.words[k - 1]);
    YgSys_wcscpy(sc.words[0], sc_search.word);
}

ScFilterFn sc_filters[8] = {
    0, (ScFilterFn)sc_filter_kind, (ScFilterFn)sc_filter_type, (ScFilterFn)sc_filter_race,
    (ScFilterFn)sc_filter_level, (ScFilterFn)sc_filter_atk, (ScFilterFn)sc_filter_def, 0,
};

/* keeps the entries passing filter f (arg its parameter); returns the count */
int sc_list_filter(ScList *l, unsigned short f, unsigned int *arg)
{
    unsigned short *tmp = EhHeap_Alloc(sc.heap, l->count << 1);
    int n;
    int i;
    unsigned short k;
    ScEnt *e;
    int ok;
    unsigned short id;

    if (tmp == 0)
        return l->count;
    n = 0;
    for (i = 0; i < l->count; i++) {
        k = l->order[i];
        e = &l->ents[k];
        id = e->id;
        ok = 1;
        if (sc_filters[f] != 0)
            ok = sc_filters[f](id, *arg);
        else if (f == 7)
            ok = sc_filter_attr(e, arg);
        if (ok) {
            tmp[n++] = k;
        }
    }
    memcpy(l->order, tmp, n << 1);
    l->count = n;
    l->filter = f;
    if (tmp != 0)
        EhHeap_Free(sc.heap, tmp);
    return n;
}

int sc_filter_kind(unsigned short id, unsigned int mask)
{
    return (mask & 1 << sc_kind_icon(CARD_GetFrame(id))) != 0;
}

int sc_filter_type(unsigned short id, unsigned int mask)
{
    if (CARD_IsMonster(id)) {
        if (mask & 1 << CARD_GetType(id))
            return 1;
    }
    return 0;
}

int sc_filter_race(unsigned short id, unsigned int mask)
{
    if (CARD_IsMonster(id)) {
        if (mask & 1 << CARD_GetAttr(id))
            return 1;
    }
    return 0;
}
