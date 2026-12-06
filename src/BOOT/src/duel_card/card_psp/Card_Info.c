// @range 0x0884D794-0x0884DF78
// @data 0x088EEF4C-0x088EEF50
/* original file: src\duel_card\card_psp\Card_Info.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of card_db.c: card properties and texts */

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
    while (id < 0x1B2E) {
        if (CARD_GetPassword(id) == pass)
            return id;
        id++;
    }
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
    int i;

    for (i = 0; i < 3; i++) {
        out[i] = g[i];
    }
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
