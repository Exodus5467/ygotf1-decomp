/* Card database (cardinfo_<lang>.ehp) and deck recipes (RCP%03d.ydc). BOOT 0x0884C8D0.. */
#ifndef CARD_DB_H
#define CARD_DB_H

#include "game.h"

typedef struct CardIndex {             /* CARD_Indx_<l>.bin[idx] */
    unsigned int name_off;             /* into CARD_Name_<l>.bin */
    unsigned int desc_off;             /* into CARD_Desc_<l>.bin */
} CardIndex;

typedef struct CardProp {              /* CARD_Prop.bin[idx], 8 bytes */
    unsigned int unk0 : 13;
    unsigned int atk : 9;              /* x10; 0x1FF = "?" */
    unsigned int def : 9;
    unsigned int in_game : 1;
    unsigned int attribute : 4;        /* 0..9 monster attributes, 10+ spell/trap kinds */
    unsigned int kind : 4;             /* < 8 monster */
    unsigned int level : 4;
    unsigned int prop5_hi : 3;
    unsigned int type : 5;
    unsigned int prop6_hi : 3;
    unsigned int pad : 1;
    unsigned int byte7 : 8;
} CardProp;

typedef struct CardDb {                /* 0x3C, in .bss; the ehp stays mounted in gDB_buf */
    int unk00;
    unsigned char *name;               /* +0x04 UCS-2 names blob */
    int unk08;
    CardIndex *index;                  /* +0x0C */
    int unk10;
    unsigned char *desc;               /* +0x14 */
    unsigned short *sort;              /* +0x18 sort key per index */
    unsigned int *dlg_index;           /* +0x1C */
    unsigned char *dlg_text;           /* +0x20 */
    unsigned short *genre;             /* +0x24 3 x u16 bits per index */
    unsigned short *top;               /* +0x28 count, then {letter, index} pairs */
    unsigned short *samepict;          /* +0x2C count, then {index, alt} pairs sorted by index */
    CardProp *prop;                    /* +0x30 */
    unsigned int *password;            /* +0x34 */
    unsigned short *int_id;            /* +0x38 id - 4000 -> index */
} CardDb;

extern CardDb *s_pCardWork;
extern CardDb card_db;
extern int gWK;
extern void *card_db_pack;
extern unsigned char gDB_buf[];
extern unsigned char _binary_interface_bin_end[];
extern unsigned short recipe_ids[0x160];

unsigned short YgSys_Recipe_GetLevel(int i);
unsigned short *YgSys_Recipe_GetNameFromID(int n);
void YgSys_Recipe_Id2Deck(int n, RecipeData *out);
int YgSys_Recipe_DoUseDuel(RecipeData *deck, int with_side);
void YgSys_Recipe_SetRentalCardInDuel(RecipeData *deck, int with_side);
void DuelCard_Init(void);
void lDuelCard_Addname(char *name);
int DuelCard_IsReady(void);
int DuelCard_GetIndexFromMRK(int id);
int _GetInternalID(int id);
unsigned short *CARD_GetCardName(int id);
unsigned short *CARD_GetCardName2(void);
unsigned short *CARD_GetCardDesc(int id);
CardProp *_GetCardProp(int id);
int CARD_GetCardExistFlag(int id);
int CARD_GetNameSort(int id);
unsigned int CARD_GetRarity(int id);
unsigned int CARD_GetPassword(int id);
int CARD_GetCardIDByPassword(unsigned int pass);
unsigned short *DIALOG_GetDialogText(int i);
unsigned short *DIALOG_GetNameOfType(int i);
unsigned short *DIALOG_GetNameOfKind(int i);
unsigned short *DIALOG_GetNameOfAttr(int i);
unsigned short *DIALOG_GetNameOfIcon(int i);
unsigned int CARD_GetType(int id);
int CARD_GetAttr(int id);
unsigned int CARD_GetLevel(int id);
unsigned int CARD_GetIcon(int id);
unsigned int CARD_GetKind(int id);
int CARD_GetAtk(int id);
int CARD_GetDef(int id);
int CARD_GetAtk2(int id);
int CARD_GetDef2(int id);
int CARD_GetLimitation(int id);
unsigned short *DIALOG_GetNameOfGenre(int i);
void CARD_GetCardGenreFlg(int id, unsigned short *out);
int CARD_IsCardThisGenre(int id, unsigned int bit);
unsigned short CARD_GetTopCharKindNum(void);
unsigned short CARD_GetTopCharCode(unsigned short i);
unsigned short CARD_GetCardIDInThisTopCharKind(unsigned short i);
int CARD_WhereThisCardInTopCharKind(int id);
unsigned short CARD_GetCardPictNum(unsigned short id);
int CARD_GetFrame(int id);
int CARD_GetSameCard(int id);
int CARD_IsThisSameCard(int a, int b);
int CARD_IsMonster(int id);
int CARD_IsThisNormalMonster(int id);
int CARD_IsThisEffectiveMonster(int id);
int CARD_IsThisFusionMonster(int id);
int CARD_IsThisRitualMonster(int id);
int CARD_IsThisToken(int id);
int CARD_IsThisToonMonster(int id);
int CARD_IsThisSpiritMonster(int id);
int CARD_IsThisUnionMonster(int id);
int CARD_IsNamedToon(int id);
int CARD_IsNamedDemon(int id);
int CARD_IsNamedGraveKeeper(int id);
int CARD_IsNamedGuardian(int id);
int CARD_IsNamedDarkScorpion(int id);
int CARD_IsNamedAmazoness(int id);
int CARD_IsNamedNinja(int id);

/* card_groups.c */
int CARD_IsNamedLevel(int id);
int CARD_IsNamedEHero(int id);
int CARD_IsNamedNeos(int id);
int CARD_IsNamedDHero(int id);
int CARD_IsNamedOjama(int id);
int CARD_IsNamedBattery(int id);
int CARD_IsNamedDarkWorld(int id);
int CARD_IsNamedBES(int id);
int CARD_IsNamedAntique(int id);
int CARD_IsNamedSphinx(int id);
int CARD_IsNamedMachiners(int id);
int CARD_IsNamedHarpie(int id);
int CARD_IsNamedRoid(int id);
int CARD_IsNamedVehicloid(int id);
int CARD_IsNamedCocoon(int id);
int CARD_IsNamedNeoSpacian(int id);
int CARD_IsNamedArien(int id);
int CARD_IsNamedWhiteKnight(int id);
int CARD_IsNamedMythicalBeast(int id);
int CARD_IsThisReverseMonster(int id);
int CARD_GetSpecialSummonMonsterType(int id);
int CARD_IsThisSpecialSummonMonster(int id);
int CARD_IsThisNormalSummonMonster(int id);
int CARD_IsSelfSpecialSummonMonster(int id);
int CARD_IsAbleToSpecialSummon(int id);
int CARD_IsAbleToSpecialSummonFromFusion(int id);
int CARD_GetSpellSpeed(int id);
int CARD_IsThisTurnCountShowCard(int id);
int CARD_GetMagicCounterCapacity(int id);
int CARD_IsThisMagicCounterGenerateCard(int id);
int CARD_IsThisCounterUseCard(int id);
int CARD_IsOnePlayerTargetCard(int id);
int CARD_IsEffectiveMonsterInHand(int id);
int CARD_IsAbleToUseEffectInRivalField(int id);
int CARD_IsThisFusionSubstitute(int id);
int CARD_IsAbleToUseSubstitute(int id);
int CARD_IsThisCantChangeController(int id);
int CARD_IsThisCantDisableCard(int id);
int CARD_IsThisMagicSetMonster(int id);
int CARD_IsThisCantSetMagic(int id);
int CARD_GetThisMonstersWeapon(int id);
int CARD_IsTextedMonster(int id, int *out);

#endif
