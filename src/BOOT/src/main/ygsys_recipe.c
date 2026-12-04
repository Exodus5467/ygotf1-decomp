// @range 0x0884C8D0-0x0884D0FC
// @data 0x088EEBA0-0x088EEE88
/* original file: src\main\ygsys_recipe.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the start of card_db.c: recipe (structure) decks */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"
#include "card_db.h"
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
void EhFolder_CreateFromMemory(int slot, void *pack);
int EhFile_GetFileSize(int dir, const char *name);
void EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *, int), void *arg);
unsigned short *YgSys_GetStrFromResource(void *table, int i);
int YgSys_GetLang(void);
int YgSys_IsAutoDuel(void);
int YgSys_GetLimitation(unsigned short id);         /* u16 results used unmasked here: declared int */
int YgSys_GetLimitation_Default(unsigned short id);
int YgSys_IsExtra(unsigned int bit);
void *tgModel_Create(void *data, int flags);
void tgModel_SetUniqueMotion(void *model, void *anim);
void tgModel_SetCurrentMotion(void *model, int idx, int flags);
void tgModel_SetCurrentMaterialAnimation(void *model, void *anim);
void tgModel_Animate(void *model, void *dt);
void tgModel_Draw(void *model, void *params);
int YgSys_Recipe_CompareOfQsort(const void *a, const void *b);
static int lDuelCard_CallBack(void *arg, int size);

unsigned short recipe_ids[0x160] = {
    1, 5, 6, 7, 8, 5, 9, 3, 4, 5, 6, 5, 9, 3, 4, 5,
    7, 6, 9, 4, 5, 6, 7, 5, 9, 5, 6, 7, 8, 5, 9, 4,
    5, 6, 7, 5, 9, 6, 7, 8, 9, 5, 10, 4, 5, 6, 7, 5,
    9, 3, 9, 0, 0, 0, 0, 8, 6, 7, 8, 5, 9, 8, 0, 0,
    0, 0, 0, 7, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 6,
    0, 0, 0, 0, 0, 4, 6, 8, 0, 0, 0, 8, 9, 0, 0, 0,
    0, 8, 9, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 4, 0, 0,
    0, 0, 0, 3, 7, 0, 0, 0, 0, 3, 7, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0,
    0, 5, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 6, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0,
    0, 0, 0, 7, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 8, 8, 8, 8, 8, 0, 0, 0, 1, 1, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 5, 5, 5, 5, 5, 5, 5, 5, 0, 5, 5, 5,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8,
    8, 8, 8, 0, 4, 4, 4, 4, 4, 8, 8, 0, 8, 8, 8, 8,
    8, 0, 4, 0, 8, 8, 8, 0, 8, 0, 8, 0, 0, 0, 0, 8,
    8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

/* Recipe difficulty / tier id of recipe i (0 beyond the table). */
unsigned short YgSys_Recipe_GetLevel(int i)
{
    if (i < 0x160)
        return recipe_ids[i];
    return 0;
}

/* Name of recipe n from recipe_name_<l>.bin, or 0 when RCP<n>.ydc does not exist. */
unsigned short *YgSys_Recipe_GetNameFromID(int n)
{
    char name[32];
    char suffix[8] = "jegfis";

    sprintf(name, "RCP%03d.ydc", n);
    if (EhFolder_SearchFile(_binary_interface_bin_end, name, 0) == 0)
        return 0;
    strcpy(name, "recipe_name_x.bin");
    name[12] = suffix[YgSys_GetLang()];
    return YgSys_GetStrFromResource(EhFolder_SearchFile(_binary_interface_bin_end, name, 0), n);
}

/* Reads RCP<n>.ydc (u16 count + ids for main, fusion, side) into *out; zeroes it when invalid. */
void YgSys_Recipe_Id2Deck(int n, RecipeData *out)
{
    char name[16];
    unsigned char *p;
    unsigned short *ids;
    unsigned int i;

    memset(out, 0, sizeof(RecipeData));
    sprintf(name, "RCP%03d.ydc", n);
    YgSys_Recipe_GetLevel(n);
    p = EhFolder_SearchFile(_binary_interface_bin_end, name, 0);
    if (p == 0)
        return;
    ids = (unsigned short *)(p + 10);
    out->n_main = *(unsigned short *)(p + 8);
    if (out->n_main < 0x51) {
        for (i = 0; i < out->n_main; i++)
            out->main_ids[i] = *ids++;
        out->n_fusion = *ids++;
        if (out->n_fusion < 0x1F) {
            for (i = 0; i < out->n_fusion; i++)
                out->fusion_ids[i] = *ids++;
            out->n_side = *ids++;
            if (out->n_side < 0x10) {
                for (i = 0; i < out->n_side; i++)
                    out->side_ids[i] = *ids++;
                return;
            }
        }
    }
    memset(out, 0, sizeof(RecipeData));
}

int YgSys_Recipe_CompareOfQsort(const void *a, const void *b)
{
    return *(const unsigned short *)a - *(const unsigned short *)b;
}

/* Checks deck sizes and that the player owns enough copies of every card (partners' cards
   count once the flag is set). Returns 0 invalid, 1 valid, 2 valid using partner cards. */
/* Checks a deck against the inventory: 40..80 main cards, <=30 fusion, <=15 side (when with_side),
   every card in game, copies owned (partner cards count once each) and per-card limit. 0 invalid,
   1 ok, 2 ok using partner cards. */
int YgSys_Recipe_DoUseDuel(RecipeData *deck, int with_side)
{
    unsigned short cur;
    unsigned short run;
    unsigned short ids[126];
    int used_partner = 0;
    int n = 0;
    unsigned int i;
    int k;
    unsigned short owned;
    unsigned short limit;
    unsigned short id;
    int spare;

    if (deck->n_main < 0x28 || deck->n_main > 0x50)
        return 0;
    if (deck->n_fusion > 0x1E)
        return 0;
    if (with_side != 0 && deck->n_side > 0xF)
        return 0;
    for (k = 0; k < deck->n_main; k++) {
        if (CARD_GetCardExistFlag(deck->main_ids[k]) != 0)
            ids[n++] = deck->main_ids[k];
    }
    for (k = 0; k < deck->n_fusion; k++) {
        if (CARD_GetCardExistFlag(deck->fusion_ids[k]) != 0)
            ids[n++] = deck->fusion_ids[k];
    }
    if (with_side != 0) {
        for (k = 0; k < deck->n_side; k++) {
            if (CARD_GetCardExistFlag(deck->side_ids[k]) != 0)
                ids[n++] = deck->side_ids[k];
        }
    }
    qsort(ids, n, 2, YgSys_Recipe_CompareOfQsort);
    cur = 0;
    run = 0;
    spare = YgSys_IsExtra(0) != 0; /* one extra copy of a forbidden card allowed */
    for (k = 0; k < n; k++) {
        id = ids[k];
        if (cur == id) {
            run++;
            continue;
        }
        if (run > 0) {
            owned = YgSys_GetTrunk(cur);
            limit = YgSys_GetLimitation(cur);
            if (owned < run) {
                for (i = 0; (int)i < YgSys_GetRentalCount(); i++) {
                    if (cur == YgSys_GetRentalCard(i)) {
                        used_partner = 1;
                        owned++;
                    }
                }
                if (owned < run)
                    return 0;
            }
            if (limit == 0) {
                spare -= run;
                if (spare < 0)
                    return 0;
            } else if (limit < run) {
                return 0;
            }
            run = 0;
        }
        cur = id;
        run++;
    }
    if (run > 0) {
        owned = YgSys_GetTrunk(cur);
        limit = YgSys_GetLimitation(cur);
        if (owned < run) {
            for (i = 0; (int)i < YgSys_GetRentalCount(); i++) {
                if (cur == YgSys_GetRentalCard(i)) {
                    used_partner = 1;
                    owned++;
                }
            }
            if (owned < run)
                return 0;
        }
        if (limit == 0) {
            if (spare - run < 0)
                return 0;
        } else if (limit < run) {
            return 0;
        }
    }
    return used_partner ? 2 : 1;
}

/* For each partner card: 4 unused, 1 in main, 3 in fusion, 2 in side (GameState +0x108). */
/* Marks each partner card: 1 missing from main, 3 missing from fusion, 2 missing from side, 4 unused.
   The three deck loops reuse the partner loop's counter k. */
void YgSys_Recipe_SetRentalCardInDuel(RecipeData *deck, int with_side)
{
    unsigned short *where = (unsigned short *)((char *)YgSys_GetDuelSettingPtr() + 0x108);
    int i, k;
    unsigned short id;
    unsigned short owned, used;

    memset(where, 4, 6);
    for (i = 0; i < YgSys_GetRentalCount(); i++) {
        id = YgSys_GetRentalCard(i);
        owned = YgSys_GetTrunk(id);
        used = 0;
        for (k = 0; k < i; k++) {
            if (id == YgSys_GetRentalCard(k) && where[k] != 4)
                owned++;
        }
        for (k = 0; k < deck->n_main; k++) {
            if (deck->main_ids[k] == id)
                used++;
        }
        if (owned < used) {
            where[i] = 1;
            continue;
        }
        for (k = 0; k < deck->n_fusion; k++) {
            if (deck->fusion_ids[k] == id)
                used++;
        }
        if (owned < used) {
            where[i] = 3;
        } else if (with_side != 0) {
            for (k = 0; k < deck->n_side; k++) {
                if (deck->side_ids[k] == id)
                    used++;
            }
            if (owned < used)
                where[i] = 2;
        }
    }
}
