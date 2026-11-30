// @range 0x08840478-0x08840DC4
// @asm 0x08840A78-0x08840D08
/* Save-state flag records, options bitfields and the session game state (player slots filled from
   recipes / saved decks). Continues the game.c unit. */
#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "game.h"

unsigned short *YgSys_GetChrNameFromID(int i, int j);
void YgFont_DelRubyFromText(unsigned short *dst, const unsigned short *src);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);

void YgSys_SetBoxStock(int id, unsigned char v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        r->byte0 = v;
}

unsigned char YgSys_GetBoxStock(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->byte0;
    return 0;
}

void YgSys_SetBoxStatus(int id, int v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        r->val = v & 3;
}

int YgSys_GetBoxStatus(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->val;
    return 0;
}

unsigned short *YgSys_GetBoxLogPtr(int id)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r)
        return r->data;
    return 0;
}

void YgSys_SetBoxLog(int id, int i, unsigned short v)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r && i < 0x14)
        r->data[i] = v;
}

unsigned short YgSys_GetBoxLog(int id, int i)
{
    FlagRec *r = YgSys_GetBoxPtr(id);

    if (r == 0)
        return 0;
    if (i >= 0x14)
        return 0;
    return r->data[i];
}

void lYgSys_ResetAllPackStock(void)
{
    int i;

    for (i = 0; i < 0x30; i++) {
        YgSys_SetBoxStock(i, 0xAA);
        memset(YgSys_GetBoxLogPtr(i), 0, 0x28);
    }
}

SysConfig *YgSys_GetOption(void) /* also called from asm (YgSys_GetLang, ...) */
{
    return &YgSys_GetPersonalInfoPtr()->cfg;
}

unsigned char YgSys_GetDeckViewMode(void)
{
    return YgSys_GetOption()->hi2;
}

void YgSys_SetDeckViewMode(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->hi2 = v & 3;
}

unsigned char YgSys_GetDeckMenuType(void)
{
    return YgSys_GetOption()->b1_0_2;
}

void YgSys_SetDeckMenuType(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->b1_0_2 = v & 7;
}

unsigned int YgSys_GetMessageSpeed(void)
{
    return YgSys_GetOption()->bits4_5;
}

void YgSys_SetMessageSpeed(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->bits4_5 = v & 3;
}

void YgSys_SetSndVolume(int i, int v)
{
    unsigned char *c = (unsigned char *)YgSys_GetOption();
    c[i + 3] = v & 0xF;
}

unsigned char YgSys_GetSndVolume(int i)
{
    unsigned char *c = (unsigned char *)YgSys_GetOption();
    return c[i + 3];
}

void YgSys_SetTutolial(int on)
{
    SysConfig *c = YgSys_GetOption();

    if (on)
        c->bit3 = 1;
    else
        c->bit3 = 0;
}

int YgSys_IsTutolial(void)
{
    return YgSys_GetOption()->bit3 == 1;
}

void YgSys_SetDuelOption(int which, int on)
{
    SysConfig *c = YgSys_GetOption();
    int b = on != 0;

    switch (which) {
    case 0:
        c->flag0 = b;
        break;
    case 1:
        c->flag1 = b;
        break;
    case 2:
        c->flag2 = b;
        break;
    case 3:
        c->flag3 = b;
        break;
    }
}

unsigned int YgSys_IsDuelOption(int which)
{
    SysConfig *c = YgSys_GetOption();

    switch (which) {
    case 0:
        return c->flag0;
    case 1:
        return c->flag1;
    case 2:
        return c->flag2;
    case 3:
        return c->flag3;
    }
    return 0;
}

void YgSys_SetDuelActionSpeed(int v)
{
    SysConfig *c = YgSys_GetOption();
    c->b1_3_4 = v & 3;
}

unsigned int YgSys_GetDuelActionSpeed(void)
{
    return YgSys_GetOption()->b1_3_4;
}

GameState *YgSys_GetDuelSettingPtr(void)
{
    return &gYgSys.game_state;
}

#ifdef NON_MATCHING
/* Loads a 0x740 game-state image and resolves each player slot's name and deck. Equivalent to
   0x08840A78 except one temporary register (type in $a1); kept in asm via @asm. */
void YgSys_DuelOrder(const void *src)
{
    SysSave *s = YgSys_GetPersonalInfoPtr();
    GameState *gs = YgSys_GetDuelSettingPtr();
    PlayerSlot *slot;
    SaveRec *rec;
    unsigned short *name;
    int type, deck;
    int i;

    memcpy(gs, src, sizeof *gs);
    for (i = 0; i < 4; i++) {
        slot = &gs->slot[i];
        type = slot->type;
        switch (type) {
        case 0:
            break;
        case 1:
            memcpy(slot->name, YgSys_GetUserName(), sizeof slot->name);
            break;
        default:
            if (type < 0x98)
                YgFont_DelRubyFromText(slot->name, YgSys_GetChrNameFromID(0, type));
            break;
        }
        deck = slot->deck_id;
        if (deck < 0x163) {
            switch (deck) {
            case 0x15F:
                break;
            case 0x160:
                rec = YgSys_GetUserRecipePtr(slot->rec_index);
                if (rec->used != 0) {
                    memcpy(slot->deck_name, rec->name, sizeof slot->deck_name);
                    memcpy(&slot->recipe, &rec->recipe, sizeof slot->recipe);
                } else {
                    memset(slot->deck_name, 0, sizeof slot->deck_name);
                    memset(&slot->recipe, 0, sizeof slot->recipe);
                }
                break;
            case 0x161:
                memset(slot->deck_name, 0, sizeof slot->deck_name);
                memset(&slot->recipe, 0, sizeof slot->recipe);
                break;
            case 0x162:
                YgSys_GetDeckName(slot->deck_name);
                YgSys_CopyDeck(&slot->recipe);
                break;
            default:
                name = YgSys_Recipe_GetNameFromID(deck);
                if (name != 0) {
                    memcpy(slot->deck_name, name, sizeof slot->deck_name);
                    YgSys_Recipe_Id2Deck(slot->deck_id, &slot->recipe);
                } else {
                    memset(slot->deck_name, 0, sizeof slot->deck_name);
                    memset(&slot->recipe, 0, sizeof slot->recipe);
                }
                break;
            }
            if (slot->type == 1) {
                if (slot->deck_id == 0x162) {
                    YgSys_CopyDeck(&gs->deck);
                    memcpy(gs->extra, s->partner_state, sizeof gs->extra);
                } else {
                    memcpy(&gs->deck, &slot->recipe, sizeof gs->deck);
                    gs->extra[0] = 4;
                    gs->extra[1] = 4;
                    gs->extra[2] = 4;
                }
            }
        } else {
            memset(slot->deck_name, 0, sizeof slot->deck_name);
            memset(&slot->recipe, 0, sizeof slot->recipe);
        }
    }
}
#endif

DeckCur *YgSys_GetChapterPtr(void)
{
    return &YgSys_GetPersonalInfoPtr()->deck_cur;
}

DeckSlot *YgSys_GetUnlockNpcPtr(void)
{
    return YgSys_GetPersonalInfoPtr()->deck_slots;
}

DeckName *YgSys_GetFixRecipePtr(void)
{
    return YgSys_GetPersonalInfoPtr()->deck_names;
}

unsigned char *YgSys_GetDuelResultLatestPtr(void)
{
    return gYgSys.game_state2;
}

unsigned char *YgSys_GetStoryMemoryPtr(void)
{
    return YgSys_GetPersonalInfoPtr()->unk97f0;
}

int YgSys_GetChapterNum(void)
{
    return YgSys_GetPersonalInfoPtr()->unk97e8;
}
