// @range 0x0885DEE8-0x0885E2C0
/* original file: common\snd\snd_data.c (JP BOOT debug info, symbols/jp/BOOT.files.tsv); was part of snd_bank.c: sound data tables */

#include "psp.h"
#include "libc.h"
typedef struct SndEntry {              /* 8 bytes per sound id */
    unsigned char kind;                /* low nibble: kind */
    unsigned char prio;                /* low 5 bits */
    unsigned char b2, b3;
    unsigned char flags4, flags5;
    unsigned char pad[2];
} SndEntry;
typedef struct SndGroup {              /* 0x10 per group */
    int data;                          /* loaded data or 0 */
    int unk4;
    int unk8;
    unsigned char state;
    unsigned char pad[3];
} SndGroup;
typedef struct SndBank {               /* "SHDS" */
    unsigned int magic;
    int unk4;
    unsigned short version;
    unsigned short pad0a;
    unsigned short n_groups_a;
    unsigned short n_entries_extra;
    unsigned short n_groups_b;
    unsigned short pad12;
    SndEntry *entries;                 /* +0x14 filled by Sndi_AssignHeadData */
    SndGroup *groups;                  /* +0x18 */
    unsigned int *offsets;             /* +0x1C */
    unsigned short *base_ids;          /* +0x20 first sound id of each group */
    int pad24[4];
    unsigned char data[1];             /* +0x34 */
} SndBank;
typedef struct SndList {               /* intrusive list: links at node + link_off */
    void *head;
    void *tail;
    unsigned short count;
    unsigned short link_off;
} SndList;
typedef struct SndLink {
    void *prev;
    void *next;
} SndLink;
typedef struct SndHandle {             /* 16 cached handles */
    int data;
    int key;
    unsigned short id;
    signed char flags;                 /* bit 7: used */
    unsigned char pad;
    unsigned short refs;
    unsigned short pad2;
} SndHandle;
typedef struct SndCallbacks {
    int (*read)(void *name, void *buf, int size, int off);
    void *(*alloc)(int size);
    void (*free)(void *p);
    void *unk0C;
    void *unk10;
} SndCallbacks;
extern short AtracFilterBuf[][16][2];     /* 0x08BF64E8 per voice */
extern unsigned char AtracOutBuf[][0x6000]; /* 0x08BF6EC0 per voice */
extern SndBank *snd_bank;                  /* 0x08C1D88C */
extern int snd_EntryNumAll;                  /* 0x08C1D8A8 */
extern int snd_PackNoLim;                   /* 0x08C1D8AC */
extern SndHandle snd_FileEnv[16];          /* 0x08C1AEC0 */
SndGroup *Snd_DataGetPacInfo(unsigned int g);
void *Snd_FndGetNextListObject(SndList *l, void *node);

int Snd_DataGetDatTypFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].kind & 0xF;
}

int Snd_DataGetChannelFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].prio & 0x1F;
}

int Snd_DataGetPlayNumFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].b2;
}

int Snd_DataGetPriFromID(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].b3;
}

/* Group containing sound id `id` (base_ids is sorted), -1 when none. */
int Snd_DataGetPacNoFromID(unsigned int id)
{
    int n = snd_PackNoLim;
    SndBank *b = snd_bank;
    unsigned int key;
    int i;

    if (b != 0 && n != 0) {
        i = -1;
        key = id & 0xFFFF;
        while (++i < n) {
            if (b->base_ids[i] > key)
                break;
        }
        return i - 1;
    }
    return -1;
}

int Snd_DataGetLoadPacAddressFromID(unsigned int id)
{
    int g = Snd_DataGetPacNoFromID(id);
    if (g < 0)
        return 0;
    return snd_bank->groups[g].data;
}

int Snd_DataGetLoadPacAddress(unsigned int g)
{
    return snd_bank->groups[g & 0xFFFF].data;
}

SndGroup *Snd_DataGetPacInfo(unsigned int g)
{
    if (snd_bank == 0)
        return 0;
    if ((g & 0xFFFF) >= snd_PackNoLim)
        return 0;
    return &snd_bank->groups[g & 0xFFFF];
}

unsigned int Snd_DataAllInFileOffsetFromPackNo(unsigned int g)
{
    if (snd_bank == 0)
        return 0;
    if ((g & 0xFFFF) >= snd_PackNoLim)
        return 0;
    return snd_bank->offsets[g & 0xFFFF];
}

int Snd_DataGetPacSize(unsigned int g)
{
    return ((SndGroup *)((g & 0xFFFF) * 0x10 + (unsigned char *)snd_bank->groups))->unk8;
}

int Snd_DataGetTopIDFromID(unsigned int id)
{
    int g = Snd_DataGetPacNoFromID(id);
    if (g < 0)
        return -1;
    return snd_bank->base_ids[g];
}

/* 0x20-byte descriptor of sound `id` inside its loaded group data. */
unsigned char *Snd_DataGetHedDatAddressFromID(unsigned int id)
{
    int base = Snd_DataGetTopIDFromID(id);
    int data = Snd_DataGetLoadPacAddressFromID(id);

    if (base < 0 || data == 0)
        return 0;
    return (unsigned char *)data + *(int *)(data + 8) + ((id & 0xFFFF) - base) * 0x20;
}

unsigned char *Snd_DataGetWaveBankDatAddress(unsigned char *data, unsigned char *desc, int i)
{
    return data + *(int *)(data + 0xC) + *(int *)(desc + 8) + i * 8;
}

unsigned char *Snd_DataGetToneDatAddressFromWaveBank(unsigned char *data, unsigned char *desc)
{
    return data + *(int *)(data + 0x18) + *(int *)(desc + 4);
}

unsigned char *Snd_DataGetVagDatAddressFromWaveBank(unsigned char *data, int *desc)
{
    return data + *(int *)(data + 0x10) + *desc;
}

int Snd_DataChkDataFlag(unsigned int id, int mask)
{
    return mask & snd_bank->entries[id & 0xFFFF].flags4;
}

int Snd_DataGetVolumeBase(unsigned int id)
{
    signed char *d = (signed char *)Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return 0;
    return *d;
}

int Snd_DataGetAtt(unsigned int id)
{
    unsigned char *d = Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return -1;
    return d[2];
}

int Snd_DataChkSysBit(unsigned int id, int mask)
{
    return mask & snd_bank->entries[id & 0xFFFF].flags5;
}

int Snd_DataGetSysBit(unsigned int id)
{
    return snd_bank->entries[id & 0xFFFF].flags5;
}

int Snd_DataGetGrp3D(unsigned int id)
{
    unsigned char *d = Snd_DataGetHedDatAddressFromID(id);
    if (d == 0)
        return -1;
    return d[7];
}
