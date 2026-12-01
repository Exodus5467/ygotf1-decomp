// @range 0x0884D404-0x0884D794
// @data 0x088EEE88-0x088EEF4C
// @rodata 0x088AEAE0-0x088AEB10
/* original file: src\duel_card\duel_card.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of card_db.c: card database load */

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

CardDb *s_pCardWork = &card_db; /* .data slot between the recipe and the cardinfo literals */

const char lang_name[6][8] = { "jpn", "eng", "ger", "fra", "ita", "spa" };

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
