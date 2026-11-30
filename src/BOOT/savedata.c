// @range 0x08866068-0x088668C0
// @data 0x088F078C-0x088F07A4
/* Save data through sceUtilitySavedata: fills the 0x600-byte param block (SFO texts from sysmsg,
   icon0/pic1 from msd.ehp, the fixed encryption key), message dialog, and the per-mode init
   helpers (autosave, save, load, delete, size query). The update state machines that follow stay
   in asm for now. */
#include "psp.h"
#include "libc.h"
#include "savedata.h"

extern char s_size32Str[8];               /* 0x08E1FD40 */
extern void *msd_heap;                 /* 0x08E1FD70 */
extern SaveParam *msd_param;           /* 0x08E1FD74 */
extern void *msd_data;                 /* 0x08E1FD78 */
extern void *msd_pack;                 /* 0x08E1FD7C */
extern void *msd_buffer;               /* 0x08E1FD80 */
extern unsigned char s_secID[16];      /* 0x088EAFD0 */
extern char savedata_data0[];          /* "DATA0", defined in sndapi.c */

unsigned short *YgSys_GetSysMessage(int i);
void sceCccUTF16toUTF8(char *dst, int size, unsigned short *src);
int YgSys_GetParentalLevel(void);
void *EhFolder_SearchFile(void *pack, const char *name, int flags);
int EhFolder_GetFileSize(void *pack, const char *name);
void EhHeap_Free(void *heap, void *p);
void lMs_UtilityInitBase(int *p, int size);
void lMs_UtilitySetTitles(char *p);
unsigned char *YgSys_GetPersonalInfoPtr(void);
unsigned int YgSys_GetPersonalInfoSize(void);
int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
int sceUtilityMsgDialogInitStart(void *p);
int sceUtilitySavedataInitStart(void *p);

/* SFO texts: title, save title, detail from sysmsg 0xC..0xF. */
void lMs_Utility_InitSysFile(SaveSfo *sfo)
{
    sceCccUTF16toUTF8(sfo->title, 0x80, YgSys_GetSysMessage(0xC));
    sceCccUTF16toUTF8(sfo->savedata_title, 0x80, YgSys_GetSysMessage(0xD));
    sceCccUTF16toUTF8(msd_param->title_buf, 0x80, YgSys_GetSysMessage(0xE));
    sceCccUTF16toUTF8(sfo->detail, 0x400, YgSys_GetSysMessage(0xF));
    sfo->parental_level = YgSys_GetParentalLevel();
    sfo->unk[0] = 4;
}

void lMs_Utility_InitIconParam(void)
{
    SaveParam *p = msd_param;
    SaveNewData *nd = &msd_param->new_buf;

    p->icon0.buf = EhFolder_SearchFile(msd_pack, "icon0.png", 0);
    p->icon0.size = p->icon0.bufsize = EhFolder_GetFileSize(msd_pack, "icon0.png");
    p->pic1.buf = EhFolder_SearchFile(msd_pack, "pic1.png", 0);
    p->pic1.size = p->pic1.bufsize = EhFolder_GetFileSize(msd_pack, "pic1.png");
    nd->icon0 = p->icon0;
    nd->title = msd_param->title_buf;
    p->new_data = nd;
}

void lMs_Utility_MsgDialog(int msg)
{
    unsigned char *d = msd_param->dialog;

    memset(d, 0, 0x244);
    lMs_UtilityInitBase((int *)d, 0x244);
    *(int *)(d + 0x34) = 0;
    *(int *)(d + 0x38) = msg;
    sceUtilityMsgDialogInitStart(d);
}

void lMs_UtilityTerm(void)
{
    if (msd_param != 0) {
        EhHeap_Free(msd_heap, msd_param);
        msd_param = 0;
    }
    if (msd_data != 0) {
        EhHeap_Free(msd_heap, msd_data);
        msd_data = 0;
    }
    if (msd_pack != 0) {
        EhHeap_Free(msd_heap, msd_pack);
        msd_pack = 0;
    }
    if (msd_buffer != 0) {
        EhHeap_Free(msd_heap, msd_buffer);
        msd_buffer = 0;
    }
}

/* Message text for dialog `msg`, with the save code (8 bytes) or "!" where the message has %s/%c. */
void lMs_UtilityGetMsg(int msg, unsigned short *out)
{
    unsigned short code[8];

    switch (msg) {
    case 1:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122, 0x2122);
        break;
    case 2:
    case 3:
    case 4:
        memset(code, 0, 0x10);
        code[0] = s_size32Str[0];
        code[1] = s_size32Str[1];
        code[2] = s_size32Str[2];
        code[3] = s_size32Str[3];
        code[4] = s_size32Str[4];
        code[5] = s_size32Str[5];
        code[6] = s_size32Str[6];
        code[7] = s_size32Str[7];
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122, code);
        break;
    case 5:
        memset(code, 0, 0x10);
        code[0] = s_size32Str[0];
        code[1] = s_size32Str[1];
        code[2] = s_size32Str[2];
        code[3] = s_size32Str[3];
        code[4] = s_size32Str[4];
        code[5] = s_size32Str[5];
        code[6] = s_size32Str[6];
        code[7] = s_size32Str[7];
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), code);
        break;
    case 8:
    case 10:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg), 0x2122);
        break;
    case 6:
    case 7:
    case 9:
    case 11:
    case 25:
        YgSys_swprintf(out, YgSys_GetSysMessage(msg));
        break;
    }
}

#define SAVE_COMMON(MODE, OVERWRITE)                              \
    memset(msd_param, 0, 0x600);                                  \
    lMs_UtilityInitBase((int *)p, 0x600);                        \
    p->mode = MODE;                                               \
    p->overwrite = OVERWRITE;                                     \
    lMs_UtilitySetTitles((char *)p);                               \
    p->data_buf = msd_data;                                       \
    p->data_size = 0x10000;                                       \
    p->data_buf_size = 0x10000

#define SAVE_LIST_TAIL()                                          \
    q = msd_param;                                                \
    p->size_info = q->size_info_buf;                              \
    q->size_info_buf[0] = 1;                                      \
    q->size_info_buf[1] = 0;                                      \
    r = msd_param;                                                \
    e = &r->list;                                                 \
    *(SaveListEntry **)&q->size_info_buf[2] = e;                  \
    r->list.a = 0x10000;                                          \
    r->list.b = 0;                                                \
    strcpy(e->name, savedata_data0)

/* Mode 8: list save. */
void lMs_UtilityInit_GetSize(void)
{
    SaveParam *p = msd_param;
    SaveParam *q, *r;
    SaveListEntry *e;

    SAVE_COMMON(8, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    p->utility_data = msd_param->util_data;
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    SAVE_LIST_TAIL();
    sceUtilitySavedataInitStart(p);
}

/* Mode 0x16: size query of the list save. */
void lMs_UtilityInit_Check(void)
{
    SaveParam *p = msd_param;
    SaveParam *q, *r;
    SaveListEntry *e;

    SAVE_COMMON(0x16, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    SAVE_LIST_TAIL();
    sceUtilitySavedataInitStart(p);
}

/* Mode 0: autoload. */
void lMs_UtilityInit_Load(void)
{
    SaveParam *p = msd_param;

    SAVE_COMMON(0, 0);
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    p->focus = 3;
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}

/* Mode 3: save, copying the whole system state into the data buffer. */
void lMs_UtilityInit_Save(void)
{
    SaveParam *p = msd_param;

    SAVE_COMMON(3, 1);
    memcpy(p->data_buf, YgSys_GetPersonalInfoPtr(), YgSys_GetPersonalInfoSize());
    lMs_Utility_InitSysFile(&p->sfo);
    lMs_Utility_InitIconParam();
    memcpy(p->key, s_secID, 0x10);
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}

/* Mode 7: delete. */
void lMs_UtilityInit_Delete(void)
{
    SaveParam *p = msd_param;

    memset(msd_param, 0, 0x600);
    lMs_UtilityInitBase((int *)p, 0x600);
    p->mode = 7;
    p->secure_version = 0;
    p->multi_status = 0;
    sceUtilitySavedataInitStart(p);
}
