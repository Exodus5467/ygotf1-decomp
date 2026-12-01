// @range 0x088592E4-0x08859824
// @data 0x088EFFF8-0x088F00E4
/* original file: common\ehsys\ehmodule.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was the end of modmgr.c
   The module manager: system/user module table, loads and unloads with reference counts. */

#include "psp.h"
#include "libc.h"
#include "ehsys.h"
#include "ehfile.h"
#include "modmgr.h"
#include "allegrex.h"
int EhFile_NbReadModule(int dir, const char *name, EhfileCallback cb, void *arg);
int lEhModule_Load_EndCallback(void *arg, int module_id);
int lEhModule_Compare_Item(const void *a, const void *b);
static void lEhModule_IncLoadCount(ModEntry *m);
static void lEhModule_DecLoadCount(ModEntry *m);
ModTableEntry SYSTEM_MODULES[] = {
    { 1, -2, "libfont.prx", 0, 0 },
    { 2, -1, "videocodec.prx", 0xFF, 0 },
    { 3, -1, "audiocodec.prx", 2, 0 },
    { 4, -1, "mpegbase.prx", 0xFF, 0 },
#if VERSION == VERSION_JP
    { 5, -2, "mpeg.prx", 0, 0 },
    { 6, -2, "libatrac3plus.prx", 0, 0 },
#else
    { 5, -2, "mpeg.prx", 2, 3 },
    { 6, -2, "libatrac3plus.prx", 2, 2 },
#endif
    { 7, -1, "sc_sascore.prx", 2, 1 },
    { 0, 0, 0, 0, 0 },
};

void EhModule_Init(int arg_m1, int arg_m2)
{
    ModTableEntry *e = SYSTEM_MODULES;

    memset(&modmgr, 0, sizeof modmgr);
    if (SYSTEM_MODULES[0].name) {
        do {
            switch (e->arg) { /* mwcc tests cases in reverse source order: -2 is tested first */
            case -1:
                e->arg = arg_m1;
                break;
            case -2:
                e->arg = arg_m2;
                break;
            }
            e++;
        } while (e->name);
    }
    EhModule_RegistUserPrx(SYSTEM_MODULES);
}

int EhModule_Load(int id)
{
    return EhModule_LoadEx(id, 0, 0, &modmgr_status_by_id, 0);
}

int EhModule_LoadEx(int id, int argsize, void *argp, int *status, void *opt)
{
    ModEntry *m;

    m = lEhModule_SearchItem(id);
    if (m == 0)
        return 1;
    if (status == 0)
        status = &modmgr_status_default;
    lEhModule_IncLoadCount(m);
    if (m->state != 0)
        return 0;
    switch (m->type) {
    case -1:
        return 0;
    case 0:
        EhFile_NbReadModule(m->arg, m->name, lEhModule_Load_EndCallback, m);
        m->state = 1;
        m->argsize = argsize;
        m->argp = argp;
        m->status = status;
        m->opt = opt;
        return 0;
    case 1:
        sceUtilityLoadNetModule(m->handle);
        break;
    case 2:
        sceUtilityLoadAvModule(m->handle);
        break;
    case 3:
        sceUtilityLoadUsbModule(m->handle);
        break;
    }
    m->state = 2;
    return 0;
}

int EhModule_IsAllLoaded(void)
{
    ModMgr *mm = &modmgr;
    int i;

    for (i = 0; i < mm->count; i++)
        if (mm->entries[i].state == 1)
            return 0;
    return 1;
}

int EhModule_Unload(int id)
{
    ModEntry *m;
    int status;

    m = lEhModule_SearchItem(id);
    if (m == 0)
        return 1;
    switch (m->state) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        lEhModule_DecLoadCount(m);
        if (m->refcount <= 0) {
            switch (m->type) {
            case -1:
                break;
            case 0:
                sceKernelStopModule(m->module_id, 0, 0, &status, 0);
                sceKernelUnloadModule(m->module_id);
                m->module_id = 0;
                break;
            case 1:
                sceUtilityUnloadNetModule(m->handle);
                break;
            case 2:
                sceUtilityUnloadAvModule(m->handle);
                break;
            case 3:
                sceUtilityUnloadUsbModule(m->handle);
                break;
            }
            m->state = 0;
        }
        break;
    }
    return 0;
}

int EhModule_RegistUserPrx(const ModTableEntry *t)
{
    ModMgr *mm = &modmgr;
    ModEntry *m;
    int dup = 0;
    int i;

    while (t->name) {
        for (i = 0; i < mm->count; i++) {
            if (t->id == mm->entries[i].id) {
                dup = 1;
                break;
            }
        }
        if (i == mm->count) {
            m = &mm->entries[mm->count];
            memset(m, 0, sizeof *m);
            m->id = t->id;
            m->arg = t->arg;
            m->type = t->type;
            m->handle = t->handle;
            strncpy(m->name, t->name, 0x20);
            m->name[0x1F] = 0;
            mm->count++;
        }
        t++;
    }
    qsort(mm->entries, mm->count, sizeof(ModEntry), lEhModule_Compare_Item);
    return dup;
}

ModEntry *lEhModule_SearchItem(int id)
{
    int key = id;
    return bsearch(&key, modmgr.entries, modmgr.count, sizeof(ModEntry), lEhModule_Compare_Item);
}

/* ehfile callback: the PRX is loaded, start it with the saved arguments. */
int lEhModule_Load_EndCallback(void *arg, int module_id)
{
    ModEntry *m = arg;

    if (module_id <= 0)
        return 0;
    m->module_id = module_id;
    sceKernelStartModule(module_id, m->argsize, m->argp, m->status, m->opt);
    m->state = 2;
    return 1;
}

int lEhModule_Compare_Item(const void *a, const void *b)
{
    return *(const int *)b - *(const int *)a;
}

static void lEhModule_IncLoadCount(ModEntry *m)
{
    m->refcount++;
}

static void lEhModule_DecLoadCount(ModEntry *m)
{
    m->refcount--;
}
