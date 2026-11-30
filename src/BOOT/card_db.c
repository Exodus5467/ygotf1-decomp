// @range 0x0884C8D0-0x0884EA38
// @data 0x088EEBA0-0x088EEF50
// @rodata 0x088AEAE0-0x088AEB84
/* Deck recipes (RCP%03d.ydc in the recipes pack) and the card database: cardinfo_<lang>.ehp
   holds the names/descriptions (CARD_Name/Indx/Desc), properties (CARD_Prop.bin), passwords,
   sort keys, genre bits, the alphabetical index (CARD_Top) and alternate-art groups. */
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

const char lang_name[6][8] = { "jpn", "eng", "ger", "fra", "ita", "spa" };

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

/* Reads RCP<n>.ydc (u16 count + ids for main, side, extra) into *out; zeroes it when invalid. */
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
        out->n_side = *ids++;
        if (out->n_side < 0x1F) {
            for (i = 0; i < out->n_side; i++)
                out->side_ids[i] = *ids++;
            out->n_extra = *ids++;
            if (out->n_extra < 0x10) {
                for (i = 0; i < out->n_extra; i++)
                    out->extra_ids[i] = *ids++;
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
/* Checks a deck against the inventory: 40..80 main cards, <=30 side, <=15 extra (when with_side),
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
    if (deck->n_side > 0x1E)
        return 0;
    if (with_side != 0 && deck->n_extra > 0xF)
        return 0;
    for (k = 0; k < deck->n_main; k++) {
        if (CARD_GetCardExistFlag(deck->main_ids[k]) != 0)
            ids[n++] = deck->main_ids[k];
    }
    for (k = 0; k < deck->n_side; k++) {
        if (CARD_GetCardExistFlag(deck->side_ids[k]) != 0)
            ids[n++] = deck->side_ids[k];
    }
    if (with_side != 0) {
        for (k = 0; k < deck->n_extra; k++) {
            if (CARD_GetCardExistFlag(deck->extra_ids[k]) != 0)
                ids[n++] = deck->extra_ids[k];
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

/* For each partner card: 4 unused, 1 in main, 3 in side, 2 in extra (GameState +0x108). */
/* Marks each partner card: 1 missing from main, 3 missing from side, 2 missing from extra, 4 unused.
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
        for (k = 0; k < deck->n_side; k++) {
            if (deck->side_ids[k] == id)
                used++;
        }
        if (owned < used) {
            where[i] = 3;
        } else if (with_side != 0) {
            for (k = 0; k < deck->n_extra; k++) {
                if (deck->extra_ids[k] == id)
                    used++;
            }
            if (owned < used)
                where[i] = 2;
        }
    }
}

/* Scene callback showing a card's 3D model (menu item kind 2); see the scene callback protocol. */
int Efs_ModelDrawSimple(void **obj, void *scene, unsigned char *item, int msg)
{
    unsigned int anim[4];
    unsigned char params[0x34];
    void **p = (void **)(item + 0x10); /* {pos, rot, model name, anim1 name, anim2 name} */
    void *anim1;
    void *anim2;
    void *pack;
    void *data;

    if (item[3] < 3)
        return 0;
    switch (msg) {
    case 1:
        return 0xC;
    case 2:
        anim1 = 0;
        anim2 = 0;
        pack = *(void **)(*(int *)((char *)scene + 0xC) + 8);
        obj[0] = p[0];
        obj[1] = p[1];
        data = EhFolder_SearchFile(pack, p[2], 0);
        if (data == 0)
            return 0xC;
        if (item[3] >= 4 && p[3] != 0)
            anim1 = EhFolder_SearchFile(pack, p[3], 0);
        if (item[3] >= 5 && p[4] != 0)
            anim2 = EhFolder_SearchFile(pack, p[4], 0);
        obj[2] = tgModel_Create(data, 0);
        if (anim1 != 0) {
            tgModel_SetUniqueMotion(obj[2], anim1);
            tgModel_SetCurrentMotion(obj[2], 0, 2);
            memset(anim, 0, sizeof anim);
            anim[0] = 0;
            tgModel_Animate(obj[2], anim);
        }
        if (anim2 != 0)
            tgModel_SetCurrentMaterialAnimation(obj[2], anim2);
        return 0xC;
    case 5:
        if (obj[2] == 0)
            return 0;
        return 0x80000000;
    case 6:
        memset(params, 0, sizeof params);
        *(void **)params = obj[0];
        *(void **)(params + 4) = obj[1];
        *(int *)(params + 0x24) = 1;
        tgModel_Draw(obj[2], params);
        tgModel_Animate(obj[2], 0);
        return 0;
    }
    return 0;
}

/* Scene item type 0x26: a flag set/cleared by messages 0x101/0x102; "done" (msg 5) when clear. */
int Efs_If_Flag_Event(void **obj, void *scene, unsigned char *item, int msg)
{
    switch (msg) {
    case 1:
        return 4;
    case 2:
        obj[0] = *(void **)(item + 0x10);
        return 4;
    case 5:
        return !obj[0];
    case 0x101:
        obj[0] = (void *)1;
        break;
    case 0x102:
        obj[0] = 0;
        break;
    }
    return 0;
}

/* Scene item type 0x27: like 0x26 but only reacts when the scene's current id matches item+0x10. */
int Efs_If_Flag_Event_Id(int *obj, int **scene, unsigned char *item, int msg)
{
    switch (msg) {
    case 1:
        return 8;
    case 2:
        obj[0] = *(int *)(item + 0x10);
        obj[1] = *(int *)(item + 0x14);
        return 8;
    case 5:
        return !obj[1];
    case 0x101:
        if (obj[0] == **scene)
            obj[1] = 1;
        break;
    case 0x102:
        if (obj[0] == **scene)
            obj[1] = 0;
        break;
    }
    return 0;
}

CardDb *s_pCardWork = &card_db; /* .data slot between the recipe and the cardinfo literals */

/* Starts loading cardinfo_<lang>.ehp from directory 5 into gDB_buf. */
void DuelCard_Init(void)
{
    char name[32];
    int size;

    strcpy(name, "cardinfo_");
    strcat(name, lang_name[YgSys_GetLang()]);
    strcat(name, ".ehp");
    size = EhFile_GetFileSize(5, name);
    card_db_pack = gDB_buf;
    gWK = 0;
    EhFile_NbRead(5, name, gDB_buf, size, lDuelCard_CallBack, gDB_buf);
}

/* Appends the language letter (J E G F I S) and ".bin" to a table name. */
void lDuelCard_Addname(char *name)
{
    char suffix[4];

    suffix[0] = lang_name[YgSys_GetLang()][0] - 0x20;
    suffix[1] = 0;
    strcat(name, suffix);
    strcat(name, ".bin");
}

/* Mounts the loaded ehp and resolves every table. Returns 0 while the load is pending. */
int DuelCard_IsReady(void)
{
    char name[32];
    void *pack;

    if (gWK == 0)
        return 0;
    EhFolder_CreateFromMemory(0, card_db_pack);
    pack = card_db_pack;
    strcpy(name, "CARD_Name_");
    lDuelCard_Addname(name);
    s_pCardWork->name = EhFolder_SearchFile(pack, name, 0);
    s_pCardWork->unk08 = 0;
    strcpy(name, "CARD_Indx_");
    lDuelCard_Addname(name);
    s_pCardWork->index = EhFolder_SearchFile(pack, name, 0);
    s_pCardWork->unk10 = 0;
    strcpy(name, "CARD_Desc_");
    lDuelCard_Addname(name);
    s_pCardWork->desc = EhFolder_SearchFile(pack, name, 0);
    strcpy(name, "CARD_Sort_");
    lDuelCard_Addname(name);
    s_pCardWork->sort = EhFolder_SearchFile(pack, name, 0);
    strcpy(name, "CARD_Top_");
    lDuelCard_Addname(name);
    s_pCardWork->top = EhFolder_SearchFile(pack, name, 0);
    strcpy(name, "CARD_SamePict_");
    lDuelCard_Addname(name);
    s_pCardWork->samepict = EhFolder_SearchFile(pack, name, 0);
    strcpy(name, "DLG_Indx_");
    lDuelCard_Addname(name);
    s_pCardWork->dlg_index = EhFolder_SearchFile(pack, name, 0);
    strcpy(name, "DLG_Text_");
    lDuelCard_Addname(name);
    s_pCardWork->dlg_text = EhFolder_SearchFile(pack, name, 0);
    s_pCardWork->prop = EhFolder_SearchFile(pack, "CARD_Prop.bin", 0);
    s_pCardWork->password = EhFolder_SearchFile(pack, "CARD_Pass.bin", 0);
    s_pCardWork->int_id = EhFolder_SearchFile(pack, "CARD_IntID.bin", 0);
    s_pCardWork->genre = EhFolder_SearchFile(pack, "CARD_Genre.bin", 0);
    return 1;
}

static int lDuelCard_CallBack(void *arg, int size)
{
    gWK = 1;
    return 1;
}

int DuelCard_GetIndexFromMRK(int id)
{
    return _GetInternalID(id);
}

/* Table index of card id (ids start at 4000); 0 below that. */
int _GetInternalID(int id)
{
    if (id < 4000)
        return 0;
    return *(unsigned short *)((char *)s_pCardWork->int_id + id * 2 - 8000);
}

unsigned short *CARD_GetCardName(int id)
{
    CardDb *db = s_pCardWork;
    int i = _GetInternalID(id);

    return (unsigned short *)(db->name + db->index[i].name_off);
}

#pragma explicit_zero_data on /* zero-initialized, yet in .data in the original */
unsigned short card_empty_text[2] = { 0, 0 };
#pragma explicit_zero_data off

unsigned short *CARD_GetCardName2(void)
{
    return card_empty_text;
}

unsigned short *CARD_GetCardDesc(int id)
{
    CardDb *db = s_pCardWork;
    int i = _GetInternalID(id);

    return (unsigned short *)(db->desc + *(unsigned int *)((char *)db->index + i * 8 + 4));
}

CardProp *_GetCardProp(int id)
{
    return s_pCardWork->prop + _GetInternalID(id);
}

/* 0xFFFF when the card is in the game (bit 7 of byte 3), else 0. */
int CARD_GetCardExistFlag(int id)
{
    return _GetCardProp(id)->in_game * 0xFFFF;
}

int CARD_GetNameSort(int id)
{
    return s_pCardWork->sort[_GetInternalID(id)];
}

unsigned int CARD_GetRarity(int id)
{
    return _GetCardProp(id)->prop6_hi;
}

unsigned int CARD_GetPassword(int id)
{
    return s_pCardWork->password[_GetInternalID(id)];
}

/* Card id for an 8-digit password (-1 when unknown). */
int CARD_GetCardIDByPassword(unsigned int pass)
{
    int id = 0xFA7;

    if (pass == 0)
        return -1;
    do {
        if (CARD_GetPassword(id) == pass)
            return id;
        id++;
    } while (id < 0x1B2E);
    return -1;
}

unsigned short *DIALOG_GetDialogText(int i)
{
    return (unsigned short *)(s_pCardWork->dlg_text + s_pCardWork->dlg_index[i]);
}

unsigned short *DIALOG_GetNameOfType(int i)
{
    if (i != 0)
        return DIALOG_GetDialogText(i + 500);
    return card_empty_text;
}

unsigned short *DIALOG_GetNameOfKind(int i)
{
    if (i != 0)
        return DIALOG_GetDialogText(i + 0x226);
    return card_empty_text;
}

unsigned short *DIALOG_GetNameOfAttr(int i)
{
    if (i != 0)
        return DIALOG_GetDialogText(i + 0x212);
    return card_empty_text;
}

unsigned short *DIALOG_GetNameOfIcon(int i)
{
    if (i != 0)
        return DIALOG_GetDialogText(i + 0x23A);
    return card_empty_text;
}

unsigned int CARD_GetType(int id)
{
    return _GetCardProp(id)->type;
}

int CARD_GetAttr(int id)
{
    return _GetCardProp(id)->kind;
}

unsigned int CARD_GetLevel(int id)
{
    return _GetCardProp(id)->level;
}

unsigned int CARD_GetIcon(int id)
{
    return _GetCardProp(id)->prop5_hi;
}

unsigned int CARD_GetKind(int id)
{
    return _GetCardProp(id)->attribute;
}

int CARD_GetAtk(int id)
{
    unsigned int v = _GetCardProp(id)->atk;

    if (v == 0x1FF)
        return 0;
    return v * 10;
}

int CARD_GetDef(int id)
{
    unsigned int v = _GetCardProp(id)->def;

    if (v == 0x1FF)
        return 0;
    return v * 10;
}

/* Same as CARD_GetAtk but "?" (0x1FF) stays 0xFFFF. */
int CARD_GetAtk2(int id)
{
    unsigned int v = _GetCardProp(id)->atk;

    if (v == 0x1FF)
        return 0xFFFF;
    return v * 10;
}

int CARD_GetDef2(int id)
{
    unsigned int v = _GetCardProp(id)->def;

    if (v == 0x1FF)
        return 0xFFFF;
    return v * 10;
}

/* Copies allowed per deck: the inventory's limit, or the default table in the alternate mode. */
int CARD_GetLimitation(int id)
{
    if (YgSys_IsAutoDuel() != 0)
        return YgSys_GetLimitation_Default(id);
    return YgSys_GetLimitation(id);
}

unsigned short *DIALOG_GetNameOfGenre(int i)
{
    if (i < 0)
        return card_empty_text;
    if (i > 0x24)
        return card_empty_text;
    return DIALOG_GetDialogText(i + 0x2BD);
}

void CARD_GetCardGenreFlg(int id, unsigned short *out)
{
    unsigned short *g = (unsigned short *)((char *)s_pCardWork->genre + _GetInternalID(id) * 6);

    out[0] = g[0];
    out[1] = g[1];
    out[2] = g[2];
}

int CARD_IsCardThisGenre(int id, unsigned int bit)
{
    unsigned short *g = (unsigned short *)((char *)s_pCardWork->genre + _GetInternalID(id) * 6);
    unsigned short w = g[(int)bit >> 4];

    return (w & (1 << (bit & 0xF))) != 0;
}

unsigned short CARD_GetTopCharKindNum(void)
{
    return s_pCardWork->top[0];
}

unsigned short CARD_GetTopCharCode(unsigned short i)
{
    if (CARD_GetTopCharKindNum() < i)
        return 0;
    return *(unsigned short *)((char *)s_pCardWork->top + i * 4 + 2);
}

unsigned short CARD_GetCardIDInThisTopCharKind(unsigned short i)
{
    if (CARD_GetTopCharKindNum() < i)
        return 0;
    return *(unsigned short *)((char *)s_pCardWork->top + i * 4 + 4);
}

/* Letter group (CARD_Top entry) the card sorts into, -1 before the first. */
int CARD_WhereThisCardInTopCharKind(int id)
{
    int key = CARD_GetNameSort(id);
    int n = (unsigned short)CARD_GetTopCharKindNum();
    int i;

    for (i = 0; i < n; i++) {
        if (key < CARD_GetNameSort(CARD_GetCardIDInThisTopCharKind(i)))
            break;
    }
    return i - 1;
}

/* Alternate-art picture number of the card (1 when it has none, 0 without the table). */
unsigned short CARD_GetCardPictNum(unsigned short id)
{
    unsigned short *t = s_pCardWork->samepict;
    unsigned short r = 1;
    unsigned short idx = _GetInternalID(id);
    unsigned short *e;
    int lo, hi, mid;

    if (t == 0)
        return 0;
    e = t + 1; /* pairs {index, group} sorted by index; count in t[0] */
    hi = t[0] - 1;
    lo = 0;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (idx == e[mid * 2]) {
            r += e[mid * 2 + 1];
            break;
        }
        if (e[mid * 2] < idx)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return r;
}

/* Icon index for the attribute: 0 none/divine, 1 light-ish, 2 dark/earth, 3 water/fire, 4.. spells/traps. */
int CARD_GetFrame(int id)
{
    switch (CARD_GetKind(id)) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 3;
    case 3: return 3;
    case 4: return 2;
    case 5: return 2;
    case 6: return 1;
    case 7: return 1;
    case 8: return 1;
    case 9: return 0;
    case 10: return 4;
    case 11: return 5;
    case 12: return 6;
    case 13: return 7;
    case 14: return 8;
    case 15: return 9;
    default: return 0;
    }
}

/* Next card of an alternate-art cycle (Harpie Lady, Toon..., Dark Magician...). */
int CARD_GetSameCard(int id)
{
    int r;

    switch (id) {
    case 0xFA6: r = 0xFA7; break;
    case 0xFA7: r = 0xFA6; break;
    case 0x12E5: r = 0x1303; break;
    case 0x1303: r = 0x12E5; break;
    case 0xFC9: r = 0x142D; break;
    case 0x142D: r = 0xFC9; break;
    case 0xFE4: r = 0x1477; break;
    case 0x1477: r = 0x182A; break;
    case 0x182A: r = 0x182B; break;
    case 0x182B: r = 0x182C; break;
    case 0x182C: r = 0xFE4; break;
    case 0x10F4: r = 0x150B; break;
    case 0x150B: r = 0x10F4; break;
    case 0x14F9: r = 0x154F; break;
    case 0x154F: r = 0x1550; break;
    case 0x1550: r = 0x1551; break;
    case 0x1551: r = 0x14F9; break;
    case 0x1730: r = 0x1731; break;
    case 0x1731: r = 0x1730; break;
    case 0x1670: r = 0x1671; break;
    case 0x1671: r = 0x1672; break;
    case 0x1672: r = 0x1670; break;
    default: r = id; break;
    }
    return r;
}

/* Nonzero when a and b are the same card or alternate arts of each other. */
int CARD_IsThisSameCard(int a, int b)
{
    if (a == b)
        return 1;
    switch (a) {
    case 0xFA6: case 0xFA7:
        if ((unsigned int)(b - 0xFA6) < 2)
            return 1;
        break;
    case 0x12E5: case 0x1303:
        if (b == 0x12E5 || b == 0x1303)
            return 1;
        break;
    case 0xFC9: case 0x142D:
        if (b == 0xFC9 || b == 0x142D)
            return 1;
        break;
    case 0xFE4: case 0x1477: case 0x182A: case 0x182B: case 0x182C:
        if (b == 0xFE4 || b == 0x1477 || (unsigned int)(b - 0x182A) < 3)
            return 1;
        break;
    case 0x10F4: case 0x150B:
        if (b == 0x10F4 || b == 0x150B)
            return 1;
        break;
    case 0x14F9: case 0x154F: case 0x1550: case 0x1551:
        if (b == 0x14F9 || (unsigned int)(b - 0x154F) < 3)
            return 1;
        break;
    case 0x1730: case 0x1731:
        if ((unsigned int)(b - 0x1730) < 2)
            return 1;
        break;
    case 0x1670: case 0x1671: case 0x1672:
        if ((unsigned int)(b - 0x1670) < 3)
            return 1;
        break;
    }
    return 0;
}

int CARD_IsMonster(int id)
{
    int r = id != 0;

    if (r)
        r = CARD_GetAttr(id) < 8;
    return r;
}

int CARD_IsThisNormalMonster(int id)
{
    return CARD_GetKind(id) == 0;
}

/* 0 for monster attributes 0/2/4/9, 1 for the others. */
int CARD_IsThisEffectiveMonster(int id)
{
    switch (CARD_GetKind(id)) {
    case 1: case 3: case 5: case 6: case 7: case 8: case 10: case 11: case 12:
        return 1;
    default: /* 0, 2, 4, 9 */
        return 0;
    }
}

int CARD_IsThisFusionMonster(int id)
{
    return CARD_GetFrame(id) == 3;
}

int CARD_IsThisRitualMonster(int id)
{
    return CARD_GetFrame(id) == 2;
}

int CARD_IsThisToken(int id)
{
    return CARD_GetKind(id) == 9;
}

int CARD_IsThisToonMonster(int id)
{
    return CARD_GetKind(id) == 6;
}

int CARD_IsThisSpiritMonster(int id)
{
    return CARD_GetKind(id) == 7;
}

int CARD_IsThisUnionMonster(int id)
{
    return CARD_GetKind(id) == 8;
}

/* Hard-coded card families used by the story (archetype checks). */
int CARD_IsNamedToon(int id)
{
    switch (id) {
    case 0x1123: case 0x127D: case 0x127E: case 0x127F: case 0x12A5: case 0x12BE: case 0x154A:
    case 0x1561: case 0x1562: case 0x1563: case 0x1564: case 0x1565: case 0x1566:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDemon(int id)
{
    switch (id) {
    case 0xFBC: case 0x1070: case 0x107F: case 0x10AB: case 0x10D6: case 0x127F: case 0x12B5:
    case 0x13E3: case 0x1441: case 0x14B7: case 0x14CD: case 0x14DA: case 0x165A: case 0x1682:
    case 0x168C: case 0x168D: case 0x168E: case 0x168F: case 0x1690: case 0x1691: case 0x1692:
    case 0x169D: case 0x16A4: case 0x1911:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedGraveKeeper(int id)
{
    switch (id) {
    case 0x131D: case 0x1585: case 0x1586: case 0x1587: case 0x1588: case 0x1589: case 0x158A:
    case 0x158B: case 0x158C: case 0x158D:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedGuardian(int id)
{
    switch (id) {
    case 0xFFE: case 0x111C: case 0x11A7: case 0x1266: case 0x1452: case 0x164A: case 0x164B:
    case 0x164C: case 0x164D: case 0x164E: case 0x164F: case 0x18B0: case 0x18BA:
    case 0x152E: case 0x170B: /* appended after the sorted list: tests run in reverse source order */
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedDarkScorpion(int id)
{
    switch (id) {
    case 0x143F: case 0x1440: case 0x1531: case 0x161E: case 0x1656: case 0x1685: case 0x1686:
    case 0x169E: case 0x16A3:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedAmazoness(int id)
{
    switch (id) {
    case 0x143E: case 0x144B: case 0x14A4: case 0x14A6: case 0x14AB: case 0x14AF: case 0x14B0:
    case 0x160D: case 0x160E: case 0x160F:
        return 1;
    default:
        return 0;
    }
}

int CARD_IsNamedNinja(int id)
{
    switch (id) {
    case 0x117B: case 0x16B8: case 0x16B9: case 0x1754: case 0x17DF: case 0x18BE:
        return 1;
    default:
        return 0;
    }
}
