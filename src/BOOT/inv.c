// @range 0x0883F340-0x08840478
/* Card inventory records (one 4-byte bitfield per card index), the current deck, tag partner slots
   and the player name inside the save state. Continues the game.c unit. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"

int DuelCard_GetIndexFromMRK(int id);
int CARD_IsThisToken(int id);
int CARD_IsThisFusionMonster(int id);
unsigned short *YgSys_wcsncpy(unsigned short *, const unsigned short *, int);
unsigned short *YgSys_GetSysMessage(int i);

static InvRec *YgSys_GetTrunkFromMRK(int id)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    int idx = DuelCard_GetIndexFromMRK(id);

    if (idx == 0 || CARD_IsThisToken(id))
        return 0;
    return &s->inv[idx];
}

int YgSys_GetTrunk(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->count;
    return 0;
}

void YgSys_SetTrunk(unsigned short id, int n)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (n > 99) {
        if (n < 0) /* sic: unreachable */
            return;
    }
    if (r->count == 0) {
        if (n)
            r->state = 1;
        else
            r->state = 0;
    } else {
        r->state = 2;
    }
    r->count = n;
}

/* dir 0: one less (not below 0); otherwise one more (up to 99) and mark as seen */
void YgSys_UpdateTrunk(unsigned short id, int dir)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (dir != 0) {
        if (r->state == 0)
            r->state = 1;
        if (r->count < 99)
            r->count = r->count + 1;
    } else {
        if (r->count != 0)
            r->count--;
    }
}

void YgSys_SetMarkNormal(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->state = 2;
}

int YgSys_IsMarkNew(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->state == 1;
    return 0;
}

int YgSys_GetMark(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->state;
    return 0;
}

void YgSys_SetDelivery(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->bit7 = 1;
}

int YgSys_IsDelivery(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->bit7;
    return 1;
}

void YgSys_SetVisible(unsigned short id, int on)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (on)
        r->flag7b = 1;
    else
        r->flag7b = 0;
}

int YgSys_IsVisible(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag7b;
    return 0;
}

void YgSys_SetRental(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->flag0 = 1;
}

int YgSys_IsRental(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag0;
    return 0;
}

void YgSys_SetReplace(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0)
        r->flag3 = 1;
}

int YgSys_IsReplace(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->flag3;
    return 0;
}

void YgSys_SetCardOffset(unsigned short id, int v)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r != 0 && v >= 0 && v < 8)
        r->hi = v;
}

int YgSys_GetCardOffset(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->hi;
    return 0;
}

void YgSys_SetLimitationTitle(const unsigned short *name)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s == 0)
        return;
    memset(s->player_name, 0, sizeof s->player_name);
    YgSys_wcsncpy(s->player_name, name, PLAYER_NAME_LEN - 1);
}

unsigned short *YgSys_GetLimitationTitle(void)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (s)
        return s->player_name;
    return 0;
}

void YgSys_SetLimitation(unsigned short id, unsigned short v)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r == 0)
        return;
    if (v >= 0 && v < 4)
        r->limit = v;
}

int YgSys_GetLimitation(unsigned short id)
{
    InvRec *r = YgSys_GetTrunkFromMRK(id);

    if (r)
        return r->limit;
    return 3;
}

void YgSys_SetDefaultLimitationList(void)
{
    int i;

    for (i = 4007; i < 0x1B2E; i++)
        YgSys_SetLimitation(i, 3);
    for (i = 0; i < sizeof(s_stLimitation) / sizeof(s_stLimitation[0]); i += 2)
        YgSys_SetLimitation(s_stLimitation[i], s_stLimitation[i + 1]);
    YgSys_SetLimitationTitle(YgSys_GetSysMessage(0x17));
}

unsigned short YgSys_GetLimitation_Default(unsigned short id)
{
    unsigned int i;

    for (i = 0; i < 0xA6; i += 2) {
        if (id == s_stLimitation[i])
            return s_stLimitation[i + 1];
    }
    return 3;
}

RecipeData *YgSys_GetDeckPtr(void)
{
    return &YgSys_GetPersonalInfoPtr()->deck;
}

void YgSys_CopyDeck(RecipeData *dst)
{
    memcpy(dst, YgSys_GetDeckPtr(), sizeof(RecipeData));
}

void YgSys_GetDeckName(void *dst)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(dst, s->deck_name, sizeof s->deck_name);
}

void YgSys_SetDeckName(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(s->deck_name, src, sizeof s->deck_name);
}

void YgSys_CleanDeck(void)
{
    memset(YgSys_GetDeckPtr(), 0, sizeof(RecipeData));
}

int YgSys_GetDeckCount(int which)
{
    RecipeData *d = YgSys_GetDeckPtr();

    switch (which) {
    case 1:
        return d->n_main;
    case 2:
        return d->n_extra;
    case 3:
        return d->n_side;
    }
    return 0;
}

void YgSys_SetDeckCount(int which, unsigned int n)
{
    RecipeData *d = YgSys_GetDeckPtr();

    switch (which) {
    case 1:
        d->n_main = n;
        break;
    case 2:
        d->n_extra = n;
        break;
    case 3:
        d->n_side = n;
        break;
    }
}

unsigned short YgSys_GetCardInDeck(int which, int i)
{
    RecipeData *d = YgSys_GetDeckPtr();

    if (i < 0)
        return 0;
    switch (which) {
    case 1:
        if (i < 80)
            return d->main_ids[i];
        break;
    case 2:
        if (i < 15)
            return d->extra_ids[i];
        break;
    case 3:
        if (i < 30)
            return d->side_ids[i];
        break;
    }
    return 0;
}

void YgSys_SetCardInDeck(int which, int i, unsigned short id)
{
    RecipeData *d = YgSys_GetDeckPtr();

    if (i < 0)
        return;
    switch (which) {
    case 1:
        if (i < 80)
            d->main_ids[i] = id;
        break;
    case 2:
        if (i < 15)
            d->extra_ids[i] = id;
        break;
    case 3:
        if (i < 30)
            d->side_ids[i] = id;
        break;
    }
}

void YgSys_AddCardInDeck(int which, unsigned short id)
{
    RecipeData *d = YgSys_GetDeckPtr();
    unsigned int n;

    switch (which) {
    case 1:
        n = d->n_main;
        if (n < 0x4F) {
            d->n_main = n + 1;
            d->main_ids[n] = id;
        }
        break;
    case 2:
        n = d->n_extra;
        if (n < 0xE) {
            d->n_extra = n + 1;
            d->extra_ids[n] = id;
        }
        break;
    case 3:
        n = d->n_side;
        if (n < 0x1D) {
            d->n_side = n + 1;
            d->side_ids[n] = id;
        }
        break;
    }
}

int YgSys_GetRentalCount(void)
{
    return YgSys_GetPersonalInfoPtr()->partner_count;
}

void YgSys_SetRentalCount(unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (v >= 0 && v < 4)
        s->partner_count = v;
}

unsigned short YgSys_GetRentalCard(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0 || i >= 3)
        return 0;
    return s->partner_ids[i];
}

void YgSys_SetRentalCard(int i, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i < 0 || i >= 3)
        return;
    s->partner_ids[i] = v;
}

int YgSys_GetRentalTo(int i)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i >= 0) {
        if (i < 3)
            return s->partner_state[i];
    }
    return 0;
}

void YgSys_SetRentalTo(int i, unsigned short v)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (i >= 0 && i < 3)
        s->partner_state[i] = v;
}

/* Partners in state 1 or 3, plus state 2 when `include2` */
int YgSys_GetRentalInDeck(int include2)
{
    int i;
    int n = 0;

    for (i = 0; i < YgSys_GetRentalCount(); i++) {
        switch (YgSys_GetRentalTo(i)) {
        case 1:
        case 3:
            n++;
            break;
        case 2:
            if (include2)
                n++;
            break;
        }
    }
    return n;
}

#define DECK_FREE_COUNT(NAME)                                                   \
int NAME(unsigned short id)                                                     \
{                                                                               \
    int in_deck = 0;                                                            \
    int in_partner = 0;                                                         \
    int have = YgSys_GetTrunk(id);                                               \
    int i;                                                                      \
    int st;                                                                     \
                                                                                \
    YgSys_GetDeckPtr();                                                                 \
    if (CARD_IsThisFusionMonster(id)) {                                          \
        for (i = 0; i < YgSys_GetDeckCount(3); i++)                                     \
            if (id == YgSys_GetCardInDeck(3, i))                                      \
                in_deck++;                                                      \
    } else {                                                                    \
        for (i = 0; i < YgSys_GetDeckCount(1); i++)                                     \
            if (id == YgSys_GetCardInDeck(1, i))                                      \
                in_deck++;                                                      \
        for (i = 0; i < YgSys_GetDeckCount(2); i++)                                     \
            if (id == YgSys_GetCardInDeck(2, i))                                      \
                in_deck++;                                                      \
    }                                                                           \
    for (i = 0; i < YgSys_GetRentalCount(); i++) {                                 \
        if (id == YgSys_GetRentalCard(i)) {                                          \
            st = YgSys_GetRentalTo(i);                                          \
            switch (st) {                                                       \
            case 1:                                                             \
            case 2:                                                             \
            case 3:                                                             \
                in_partner++;                                                   \
                break;                                                          \
            }                                                                   \
        }                                                                       \
    }                                                                           \
    return have - (in_deck - in_partner);                                       \
}

/* Copies owned minus copies already in the deck (partner cards count as available). Two identical
   exported copies exist in the original. */
DECK_FREE_COUNT(YgSys_HowManyUseTrade)
DECK_FREE_COUNT(YgSys_HowManyTheCardInTrunk)

void YgSys_GetWordList(void *dst)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(dst, s->blob, sizeof s->blob);
}

void YgSys_SetWordList(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    memcpy(s->blob, src, sizeof s->blob);
}

FlagRec *YgSys_GetBoxPtr(int id)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();

    if (id >= 0x30)
        return 0;
    return &s->flagrec[id];
}
