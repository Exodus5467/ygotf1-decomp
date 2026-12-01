// @range 0x0884D2F8-0x0884D404
/* original file: src\ygefscrsys\ygefs_flow.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of card_db.c: EHF flag conditions */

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
