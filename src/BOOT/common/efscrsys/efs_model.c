// @range 0x0884D0FC-0x0884D2F8
/* original file: common\efscrsys\efs_model.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of card_db.c: EHF model command */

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
