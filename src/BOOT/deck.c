// @range 0x08840DC4-0x08841BD0
// @data 0x088EE2F4-0x088EE3B8
// @rodata 0x08875598-0x08875600
/* Stage progress, per-character deck slots, deck/recipe comparison, request flags, region and
   language, and the language-dependent name/message packs. Continues the game.c unit. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"

unsigned short *YgSys_GetStrFromResource(void *table, int i);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);
void *EhHeap_Alloc(void *heap, int size);
void EhHeap_Free(void *heap, void *p);
int YgSys_IsExtra(unsigned int bit);
void YgSys_SetExtra(unsigned int bit);
int YgSys_GetBoxStatus(int id);
void YgSys_SetBoxStatus(int id, int value);
int YgSys_GetNpcPairStatus(int i);
static void lYgSys_wbSort(unsigned short *a, int n);
static int lYgSys_LoadingProc(void);
static int lYgSys_LoadingTerm(void);
void YgSys_SetLang(int v);

/* Enters a stage: records (which, v) in deck_cur, resets the flag records and tracks the max stage. */
void YgSys_InitChapter(unsigned int which, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    DeckCur *cur = YgSys_GetChapterPtr();

    cur->bit0 = 0;
    cur->which = which;
    cur->val = v;
    lYgSys_ResetAllPackStock();
    if (which == 1) {
        if (YgSys_GetBoxStatus(2) == 2)
            YgSys_SetBoxStatus(2, 1);
        if (YgSys_GetBoxStatus(5) == 2)
            YgSys_SetBoxStatus(5, 1);
    }
    if (s->unk97e8 < (int)which)
        s->unk97e8 = which;
}

void YgSys_GetChapter(short *out)
{
    *out = *(short *)YgSys_GetChapterPtr();
}

void YgSys_SetContinueChapter(void)
{
    DeckCur *c = YgSys_GetChapterPtr();
    c->bit0 = 1;
}

unsigned short *YgSys_GetChrNameFromID(int i, int j)
{
    char name[32];

    switch (YgSys_GetLang()) {
    case 0:
        strcpy(name, "chr_name_j.bin");
        break;
    case 1:
        strcpy(name, "chr_name_e.bin");
        break;
    case 2:
        strcpy(name, "chr_name_g.bin");
        break;
    case 3:
        strcpy(name, "chr_name_f.bin");
        break;
    case 4:
        strcpy(name, "chr_name_i.bin");
        break;
    case 5:
        strcpy(name, "chr_name_s.bin");
        break;
    default:
        return 0;
    }
    return YgSys_GetStrFromResource(EhFolder_SearchFile(_binary_cname_bin, name, 0), i + j * 2);
}

int YgSys_GetNpcType(int v)
{
    if (v >= 2) {
        if (v < 9)
            return 1;
        if (v < 0x29)
            return 2;
        if (v >= 0x29 && v < 0x98)
            return 3;
    }
    return 0;
}

/* Raises character `i`'s deck level to `n` and awards the related flags. */
void YgSys_SetNpcPairStatus(int i, int n)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];
    int c;
    int k;

    if (n < 4) {
        if (d->level < n)
            d->level = n;
        if (YgSys_GetBoxStatus(0x19) == 0) {
            n = 0;
            for (i = 2; i < 0x98; i++) {
                if (YgSys_GetNpcPairStatus(i) == 3)
                    n++;
            }
            if (n >= 5)
                YgSys_SetBoxStatus(0x19, 2);
        }
        c = 0;
        for (k = 2; k < 9; k++) {
            if (YgSys_GetNpcPairStatus(k) == 3)
                c++;
        }
        if (YgSys_IsExtra(7) == 0 && c >= 1)
            YgSys_SetExtra(7);
        if (YgSys_IsExtra(8) == 0 && c >= 2)
            YgSys_SetExtra(8);
        if (YgSys_IsExtra(0) == 0 && c >= 7)
            YgSys_SetExtra(0);
    }
}

int YgSys_GetNpcPairStatus(int i)
{
    return YgSys_GetUnlockNpcPtr()[i].level;
}

void YgSys_AddNpcRecipe(int i, unsigned int id)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];
    int n = d->count;
    int k;

    if (n < 6) {
        for (k = 0; k < n; k++) {
            if (d->cards[k] == id)
                return;
        }
        d->cards[n] = id;
        d->count++;
    }
}

DeckSlot *YgSys_GetUnlockNpcInfo(int i)
{
    return &YgSys_GetUnlockNpcPtr()[i];
}

unsigned short YgSys_GetTrust(int i)
{
    return YgSys_GetUnlockNpcPtr()[i].value;
}

void YgSys_SetTrust(int i, int v)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];

    if (v < 0)
        d->value = 0;
    else if (v > 8000)
        d->value = 8000;
    else
        d->value = v;
}

void YgSys_UpdateTrust(int i, int delta)
{
    DeckSlot *d = &YgSys_GetUnlockNpcPtr()[i];

    int v = d->value + delta;

    if (v < 0) {
        d->value = 0;
    } else {
        d->value = v;
        if (d->value > 8000)
            d->value = 8000;
    }
}

int YgSys_GetTrustMaxNPC(void)
{
    DeckSlot *d = YgSys_GetUnlockNpcPtr();
    int i, best = 2, bestv = 0;

    for (i = 2; i < 0x98; i++) {
        if (bestv < d[i].value) {
            bestv = d[i].value;
            best = i;
        }
    }
    return best;
}

void YgSys_ReciveRecipeFromNpc(int i, unsigned short c)
{
    DeckName *r = &YgSys_GetFixRecipePtr()[i];

    if (r->set == 0) {
        r->set = 1;
        r->val = c & 0xFF;
    }
}

DeckName *YgSys_GetFixRecipeInfo(int i)
{
    return &YgSys_GetFixRecipePtr()[i];
}

static void lYgSys_wbSort(unsigned short *a, int n)
{
    int i, j;
    unsigned short t;

    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (a[i] < a[j]) {
                t = a[i];
                a[i] = a[j];
                a[j] = t;
            }
        }
    }
}

/* Nonzero when the current deck has the same main and side cards as recipe `n`. */
int YgSys_IsFollowsRecipe(int n)
{
    int equal = 0;
    RecipeData *a;
    RecipeData *b = 0;
    unsigned int i;

    a = EhHeap_Alloc(gYgSys.heap, sizeof(RecipeData));
    if (a != 0) {
        memset(a, 0, sizeof(RecipeData));
        b = EhHeap_Alloc(gYgSys.heap, sizeof(RecipeData));
        if (b != 0) {
            memset(b, 0, sizeof(RecipeData));
            YgSys_Recipe_Id2Deck(n, a);
            if (a->n_main == YgSys_GetDeckCount(1) && a->n_side == YgSys_GetDeckCount(3)) {
                for (i = 0; i < a->n_main; i++)
                    b->main_ids[i] = YgSys_GetCardInDeck(1, i);
                for (i = 0; i < a->n_side; i++)
                    b->side_ids[i] = YgSys_GetCardInDeck(3, i);
                lYgSys_wbSort(a->main_ids, a->n_main);
                lYgSys_wbSort(b->main_ids, a->n_main);
                for (i = 0; i < a->n_main; i++) {
                    if (a->main_ids[i] != b->main_ids[i])
                        goto done;
                }
                lYgSys_wbSort(a->side_ids, a->n_side);
                lYgSys_wbSort(b->side_ids, a->n_side);
                for (i = 0; i < a->n_side; i++) {
                    if (a->side_ids[i] != b->side_ids[i])
                        goto done;
                }
                equal = 1;
            }
        }
    }
done:
    if (a != 0)
        EhHeap_Free(gYgSys.heap, a);
    if (b != 0)
        EhHeap_Free(gYgSys.heap, b);
    return equal;
}

SaveRec *YgSys_GetUserRecipePtr(int i)
{
    return &YgSys_GetPersonalInfoPtr()->recs[i];
}

void YgSys_xDuel_ResetBusyALL(void)
{
    memset(gYgSys.req_flags, 0, sizeof gYgSys.req_flags);
}

void YgSys_xDuel_SetBusy(int i)
{
    gYgSys.req_flags[i] = 1;
}

int YgSys_xDuel_IsBusy(int i)
{
    return gYgSys.req_flags[i];
}

int YgSys_xDuel_IsBusyALL(void)
{
    int i = 0;

    do {
        if (YgSys_xDuel_IsBusy(i++))
            return 1;
    } while (i <= 0x4A);
    return 0;
}

unsigned char YgSys_GetTutorialStatus(int i)
{
    unsigned char *p = (unsigned char *)YgSys_GetPersonalInfoPtr();
    return p[i + (int)&((SysSave *)0)->byte_97d0];
}

void YgSys_SetTutorialStatus(int i, unsigned char v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0x18) {
        if (s->byte_97d0[i] < v)
            s->byte_97d0[i] = v;
    }
}

void YgSys_LoadingStart(void)
{
    EhSys_ChangeMode(0, lYgSys_LoadingProc, lYgSys_LoadingTerm);
}

static int lYgSys_LoadingProc(void)
{
}

static int lYgSys_LoadingTerm(void)
{
}

int YgSys_GetSaleZone(void)
{
#if VERSION == VERSION_JP
    return 0; /* JP build */
#else
    return 1; /* US build */
#endif
}

unsigned short YgSys_GetAssignButton(int flag)
{
    unsigned short v[2] = { 0x2000, 0x4000 };
    unsigned int idx = 0;

    if (YgSys_GetSaleZone())
        idx ^= 1;
    if (flag == 1)
        idx ^= 1;
    return v[idx];
}

int YgSys_GetLang(void)
{
    return YgSys_GetOption()->lang;
}

void YgSys_SetDefaultLang(void)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        YgSys_SetLang(0);
        break;
    case 1:
    case 6:
        YgSys_SetLang(1);
        break;
    case 2:
        YgSys_SetLang(2);
        break;
    case 3:
        YgSys_SetLang(3);
        break;
    case 4:
        YgSys_SetLang(4);
        break;
    case 5:
        YgSys_SetLang(5);
        break;
    }
}

void YgSys_SetLang(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->lang = v & 7;
}

int YgSys_GetParentalLevel(void)
{
    switch (YgSys_GetSaleZone()) {
    case 0:
        return 1;
    case 1:
        return 3;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return 2;
    default:
        return 0;
    }
}

unsigned short *YgSys_GetSysMessage(int i)
{
    char name[32];

    switch (YgSys_GetLang()) {
    case 0:
        strcpy(name, "sysmsg_j.bin");
        break;
    case 1:
        strcpy(name, "sysmsg_e.bin");
        break;
    case 2:
        strcpy(name, "sysmsg_g.bin");
        break;
    case 3:
        strcpy(name, "sysmsg_f.bin");
        break;
    case 4:
        strcpy(name, "sysmsg_i.bin");
        break;
    case 5:
        strcpy(name, "sysmsg_s.bin");
        break;
    default:
        return 0;
    }
    return YgSys_GetStrFromResource(EhFolder_SearchFile(_binary_sysmsg_bin, name, 0), i);
}
