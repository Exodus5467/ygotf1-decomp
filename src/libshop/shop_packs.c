// @range 0x0880A960-0x0880C238
/* The 48 pack kinds: which are on sale (unlocked by story progress, days, decks and collection),
   their prices and messages, the completion of each, and the opening of a pack: the rarity of the
   best card is drawn from a 20-slot cycle saved per pack (14 rare, 4 super, 2 ultra), the other cards
   are commons, and three late packs favour cards the player does not own yet. */
#include "libshop.h"

int YgSys_GetBoxStatus(int id);
void YgSys_SetBoxStatus(int id, int v);
int YgSys_IsExtra(unsigned int bit);
unsigned char YgSys_GetBoxStock(int id);
void YgSys_SetBoxStock(int id, unsigned char v);
unsigned short *YgSys_GetBoxLogPtr(int id);
void YgSys_SetBoxLog(int id, int i, unsigned short v);
int YgSys_GetMark(unsigned short id);
int YgSys_GetTrunk(unsigned short id);
int CARD_GetCardExistFlag(int id);
void YgSys_GetChapter(short *out);
unsigned short YgSys_GetTrust(int i);
unsigned short YgSys_GetAlbumCardCollect(void);
int YgSys_GetLevel(void);
unsigned char *YgSys_GetDuelRecordPtr(void);
int YgSys_GetNpcType(int v);
unsigned int YgSys_rand(void);

typedef struct ShopFlagEnt {    /* entry of a recipe/character table: bit 0 counts */
    unsigned char on;
    unsigned char pad;
} ShopFlagEnt;

extern ShopFlagEnt shop_tab_a[40];     /* 0x088200C8 */
extern ShopFlagEnt shop_tab_b[83];     /* 0x08820118 */
extern ShopFlagEnt shop_tab_c[118];    /* 0x088201C0 */
extern short shop_rarity_slots[4];     /* 0x088202AC: 0, 14, 4, 2 */

void shop_packs_unlock(void);
unsigned short shop_pack_complete(ShopCardList *l);
int shop_card_in(unsigned short id, unsigned short *list, unsigned short n);

/* refreshes the state, completion and stock of every pack kind */
void shop_packs_refresh(void)
{
    int i;

    shop_packs_unlock();
    for (i = 0; i < 48; i++) {
        shop_pack_defs[i].state = YgSys_GetBoxStatus(i);
        shop_pack_defs[i].complete = shop_pack_complete(shop_pack_defs[i].lists);
        shop.stock[i] = YgSys_GetBoxStock(i);
    }
}

/* writes the stock back to the save */
void shop_stock_save(void)
{
    int i;

    for (i = 0; i < 48; i++)
        YgSys_SetBoxStock(i, shop.stock[i]);
}

/* name of pack `pack` */
unsigned short *shop_pack_name(unsigned short pack)
{
    int *t = (int *)shop_str_get(0xC002);

    return (unsigned short *)((char *)t + t[0] + t[pack * 3 + 1]);
}

/* the clerk's line about pack `pack` (two clerks) */

unsigned short *shop_pack_msg(unsigned short pack, unsigned short alt)
{
    int *t = (int *)shop_str_get(0xC002);
    int *e = t + 1;
    char *base = (char *)t + t[0];
    int i = pack * 3;

    i++;
    if (alt == 1)
        i++;
    return (unsigned short *)(base + e[i]);
}

int shop_pack_can_buy(unsigned short pack)
{
    return shop_pack_defs[pack].state;
}

unsigned short shop_pack_price(unsigned short pack)
{
    return shop_pack_defs[pack].price;
}

int shop_pack_n_cards(unsigned short pack)
{
    return shop_pack_defs[pack].n_cards;
}

unsigned short shop_pack_rank(unsigned short pack)
{
    return shop_pack_defs[pack].rank;
}

unsigned char shop_pack_get_complete(unsigned short pack)
{
    return shop_pack_defs[pack].complete;
}

/* percent of the cards of the four lists the player owns */
unsigned short shop_pack_complete(ShopCardList *lists)
{
    unsigned short own;
    unsigned short all;
    int k;
    int i;
    ShopCardList *l;

    own = 0;
    all = 0;
    l = lists;
    for (k = 0; k < 4; k++, l++) {
        unsigned short *id = l->ids;
        int n = l->n;
        if (id) {
            for (i = 0; i < n; i++, id++) {
                if (YgSys_GetMark(*id))
                    own++;
            }
            all += n;
        }
    }
    if (all <= 0)
        return 0;
    return own * 100 / all;
}

/* packs bought this visit */
int shop_bought_total(void)
{
    int n = 0;
    int i;

    for (i = 0; i < 48; i++)
        n += shop.bought[i];
    return n;
}

/* the cards of one pack of kind `pack` into `out` */
void shop_pack_open(int pack, unsigned short *out)
{
    ShopPackDef *d = &shop_pack_defs[pack];
    ShopCardList *own = 0;
    int n = 0;
    unsigned short left[4];
    unsigned short slots[20];
    unsigned short *save;
    int i, k, m;
    int rarity;
    ShopCardList *l;
    int cnt = 0;
    unsigned short *ids;
    int r;

    left[0] = shop_rarity_slots[0];
    left[1] = shop_rarity_slots[1];
    left[2] = shop_rarity_slots[2];
    left[3] = shop_rarity_slots[3];
    save = YgSys_GetBoxLogPtr(pack);
    for (k = 0, i = 0; i < 20; k++, i++) {
        if (save[i] <= 0 || save[i] >= 4)
            break;
        left[save[i]]--;
    }
    if (k >= 20) {
        memset(save, 0, 40);
        left[1] = 14;
        left[2] = 4;
        left[3] = 2;
    }
    memset(slots, 0, sizeof(slots));
    m = 0;
    for (i = 0; i < (unsigned short)left[3]; i++)
        slots[m++] = 3;
    for (i = 0; i < (unsigned short)left[2]; i++)
        slots[m++] = 2;
    for (i = 0; i < (unsigned short)left[1]; i++)
        slots[m++] = 1;
    rarity = slots[(int)YgSys_rand() % m];
    YgSys_SetBoxLog(pack, 20 - m, rarity);
    switch (pack) {
    case 15: case 28: case 47:
      own = EhHeap_Alloc(shop.heap, 0x20);
      if (own != 0) {
        for (k = 0; k < 4; k++) {
            if (d->lists[k].n > 0)
                own[k].ids = EhHeap_Alloc(shop.heap, d->lists[k].n * 2);
        }
        for (k = 0; k < 4; k++) {
            own[k].n = 0;
            if (own[k].ids) {
                int j;
                i = 0;
                for (j = 0; j < d->lists[k].n; j++) {
                    unsigned short id = d->lists[k].ids[j];
                    if (YgSys_GetTrunk(id) <= 0)
                        own[k].ids[i++] = id;
                }
                own[k].n = i;
            }
        }
        for (k = 0; k < 4; k++) {
            if (own[k].ids && own[k].n <= 0) {
                int j;
                i = 0;
                for (j = 0; j < d->lists[k].n; j++) {
                    unsigned short id = d->lists[k].ids[j];
                    if (YgSys_GetTrunk(id) < 3)
                        own[k].ids[i++] = id;
                }
                own[k].n = i;
            }
        }
      }
    }
    for (; rarity >= 0; rarity--) {
        if (own && own[rarity].ids && own[rarity].n > 0 && (int)YgSys_rand() % 10 < 5) {
            ids = own[rarity].ids;
            cnt = own[rarity].n;
        } else {
            ids = d->lists[rarity].ids;
            cnt = d->lists[rarity].n;
        }
        if (cnt > 0) {
            out[0] = ids[(int)YgSys_rand() % cnt];
            n++;
            break;
        }
    }
    l = d->lists;
    ids = l->ids;
    cnt = l->n;
    k = 0;
    if (ids == 0 || cnt == 0) {
        int j;
        for (l++, j = 1; j <= 3; j++, l++) {
            ids = l->ids;
            cnt = l->n;
            if (ids && cnt > 0) {
                k = j;
                break;
            }
        }
    }
    while (n < d->n_cards) {
        unsigned short id;
        if (own && own[k].ids && own[k].n > 0 && (int)YgSys_rand() % 10 < 3)
            id = own[k].ids[(int)YgSys_rand() % own[k].n];
        else
            id = ids[(int)YgSys_rand() % cnt];
        if (CARD_GetCardExistFlag(id) && !shop_card_in(id, out, n))
            out[n++] = id;
    }
    r = out[0];
    out[0] = out[n - 1];
    out[n - 1] = r;
    if (own) {
        for (k = 0; k < 4; k++) {
            if (own[k].ids)
                EhHeap_Free(shop.heap, own[k].ids);
        }
        EhHeap_Free(shop.heap, own);
    }
}

/* 1 if `id` is among the first n of `list` */
int shop_card_in(unsigned short id, unsigned short *list, unsigned short n)
{
    int i;

    for (i = 0; i < n; i++, list++) {
        if (id == *list)
            return 1;
    }
    return 0;
}

typedef struct ShopDeckFlags {         /* YgSys_GetChapter (DeckFlags of libtitle.h) */
    unsigned short b0 : 1;
    unsigned short kind : 3;
    unsigned short chara : 8;
    unsigned short rest : 4;
} ShopDeckFlags;

/* unlocks the pack kinds whose condition is met */
void shop_packs_unlock(void)
{
    ShopDeckFlags deck;
    int best;
    int k;
    int i;

    if (YgSys_GetBoxStatus(6) != 2 || YgSys_GetBoxStatus(7) != 2 || YgSys_GetBoxStatus(8) != 2) {
        unsigned short own = 0, all = 0;
        for (i = 3; i <= 5; i++) {
            int j;
            ShopCardList *l;
            for (k = 0, l = shop_pack_defs[i].lists; k < 4; k++, l++) {
                unsigned short *id = l->ids;
                int n = l->n;
                if (id) {
                    for (j = 0; j < n; j++, id++) {
                        if (YgSys_GetMark(*id))
                            own++;
                    }
                    all += n;
                }
            }
        }
        if (own >= all * 80 / 100) {
            YgSys_SetBoxStatus(6, 2);
            YgSys_SetBoxStatus(7, 2);
            YgSys_SetBoxStatus(8, 2);
        }
    }
    YgSys_GetChapter((short *)&deck);
    if (deck.kind == 1 && shop.arg == 1)
        YgSys_SetBoxStatus(9, 2);
    else
        YgSys_SetBoxStatus(9, 1);
    if (deck.kind == 1 && shop.arg == 2)
        YgSys_SetBoxStatus(10, 2);
    else
        YgSys_SetBoxStatus(10, 1);
    if (deck.kind == 1 && shop.arg == 3)
        YgSys_SetBoxStatus(11, 2);
    else
        YgSys_SetBoxStatus(11, 1);
    if (deck.kind == 1 && shop.arg == 4)
        YgSys_SetBoxStatus(12, 2);
    else
        YgSys_SetBoxStatus(12, 1);
    if (deck.kind == 1 && shop.arg == 5)
        YgSys_SetBoxStatus(13, 2);
    else
        YgSys_SetBoxStatus(13, 1);
    if (deck.kind == 1 && shop.arg == 6)
        YgSys_SetBoxStatus(14, 2);
    else
        YgSys_SetBoxStatus(14, 1);
    if (YgSys_GetLevel() >= 5)
        YgSys_SetBoxStatus(16, 2);
    if (YgSys_GetLevel() >= 10)
        YgSys_SetBoxStatus(17, 2);
    if (YgSys_GetLevel() >= 15)
        YgSys_SetBoxStatus(18, 2);
    if (YgSys_GetLevel() >= 20)
        YgSys_SetBoxStatus(19, 2);
    if (YgSys_GetLevel() >= 25)
        YgSys_SetBoxStatus(20, 2);
    if (YgSys_GetLevel() >= 30)
        YgSys_SetBoxStatus(21, 2);
    if (YgSys_GetLevel() >= 35)
        YgSys_SetBoxStatus(22, 2);
    if (YgSys_GetLevel() >= 40)
        YgSys_SetBoxStatus(23, 2);
    if (YgSys_GetLevel() >= 45)
        YgSys_SetBoxStatus(24, 2);
    if (YgSys_GetLevel() >= 50)
        YgSys_SetBoxStatus(0x1C, 2);
    if (YgSys_GetBoxStatus(0x1A) != 2) {
        unsigned char *x = YgSys_GetDuelRecordPtr();
        unsigned short got = 0, all = 0;
        for (i = 0; i < 40; i++) {
            if (shop_tab_a[i].on & 1) {
                all++;
                got++;
            }
        }
        for (i = 0; i < 83; i++) {
            if (shop_tab_b[i].on & 1) {
                all++;
                if (x[0xCC + i] > 0)
                    got++;
            }
        }
        for (i = 0; i < 118; i++) {
            if (shop_tab_c[i].on & 1) {
                all++;
                if (x[0x120 + i] > 0)
                    got++;
            }
        }
        if (got >= all * 50 / 100)
            YgSys_SetBoxStatus(0x1A, 2);
    }
    if (deck.kind == 1) {
        best = 0;
        for (i = 2; i <= 8; i++) {
            if (YgSys_GetTrust(i) > best)
                best = YgSys_GetTrust(i);
        }
    }
    if (YgSys_GetBoxStatus(31))
        YgSys_SetBoxStatus(31, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(2) && best > 0)
            YgSys_SetBoxStatus(31, 2);
    } else if (deck.chara == 2) {
        YgSys_SetBoxStatus(31, 2);
    }
    if (YgSys_GetBoxStatus(32))
        YgSys_SetBoxStatus(32, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(3) && best > 0)
            YgSys_SetBoxStatus(32, 2);
    } else if (deck.chara == 3) {
        YgSys_SetBoxStatus(32, 2);
    }
    if (YgSys_GetBoxStatus(33))
        YgSys_SetBoxStatus(33, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(4) && best > 0)
            YgSys_SetBoxStatus(33, 2);
    } else if (deck.chara == 4) {
        YgSys_SetBoxStatus(33, 2);
    }
    if (YgSys_GetBoxStatus(34))
        YgSys_SetBoxStatus(34, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(5) && best > 0)
            YgSys_SetBoxStatus(34, 2);
    } else if (deck.chara == 5) {
        YgSys_SetBoxStatus(34, 2);
    }
    if (YgSys_GetBoxStatus(35))
        YgSys_SetBoxStatus(35, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(6) && best > 0)
            YgSys_SetBoxStatus(35, 2);
    } else if (deck.chara == 6) {
        YgSys_SetBoxStatus(35, 2);
    }
    if (YgSys_GetBoxStatus(36))
        YgSys_SetBoxStatus(36, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(7) && best > 0)
            YgSys_SetBoxStatus(36, 2);
    } else if (deck.chara == 7) {
        YgSys_SetBoxStatus(36, 2);
    }
    if (YgSys_GetBoxStatus(37))
        YgSys_SetBoxStatus(37, 1);
    if (deck.kind == 1) {
        if (best == YgSys_GetTrust(8) && best > 0)
            YgSys_SetBoxStatus(37, 2);
    } else if (deck.chara == 8) {
        YgSys_SetBoxStatus(37, 2);
    }
    if (YgSys_GetBoxStatus(0x26))
        YgSys_SetBoxStatus(0x26, 1);
    if (deck.kind > 1 && YgSys_GetNpcType(deck.chara) == 2)
        YgSys_SetBoxStatus(0x26, 2);
    if (YgSys_GetBoxStatus(0x27))
        YgSys_SetBoxStatus(0x27, 1);
    if (deck.kind > 1 && YgSys_GetNpcType(deck.chara) == 3)
        YgSys_SetBoxStatus(0x27, 2);
    if (YgSys_GetBoxStatus(0x28))
        YgSys_SetBoxStatus(0x28, 1);
    if (deck.kind - 2 < 2u)
        YgSys_SetBoxStatus(0x28, 2);
    if (YgSys_GetBoxStatus(0x2B)) {
        YgSys_SetBoxStatus(0x2B, 1);
        if (shop_clerk.alt == 0)
            YgSys_SetBoxStatus(0x2B, 2);
    }
    if (YgSys_GetBoxStatus(0x2C)) {
        YgSys_SetBoxStatus(0x2C, 1);
        if (shop_clerk.alt == 1)
            YgSys_SetBoxStatus(0x2C, 2);
    }
    if (shop.code_done)
        YgSys_SetBoxStatus(0x2D, 2);
    if (YgSys_IsExtra(1))
        YgSys_SetBoxStatus(0x2E, 2);
    if (YgSys_GetAlbumCardCollect() >= 900)
        YgSys_SetBoxStatus(0x2F, 2);
}
