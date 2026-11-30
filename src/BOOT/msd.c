// @range 0x088668C0-0x08868DC8
// @data 0x088F07A4-0x088F07AC
// @rodata 0x088EB030-0x088EB050
/* Save-data front end ("msd"): one state machine per operation, driven once per frame by
   YgSys_Ms_UtilityAct. Each machine shows in-game message boxes (msgbox_*) around the
   sceUtilitySavedata / sceUtilityMsgDialog calls started in savedata.c. States 96..99 are
   shared: 96 waits msd_wait frames, 97 waits for the message box and jumps to
   msd_next[result], 98 frees everything, 99 returns msd_result. */
#include "psp.h"
#include "libc.h"
#include "savedata.h"

extern unsigned short msd_mode;        /* 0x08E1FD48 operation, see YgSys_Ms_UtilityAct */
extern unsigned short msd_dialog;      /* 0x08E1FD4A 1 savedata utility, 2 message dialog */
extern unsigned short msd_box_result;  /* 0x08E1FD4C last YgSys_SysMsg_Draw result */
extern unsigned short msd_state;       /* 0x08E1FD4E */
extern unsigned short msd_wait;        /* 0x08E1FD50 */
extern unsigned short msd_next[6];     /* 0x08E1FD54 next state per msgbox result; [5] also after waits */
extern int msd_pack_ready;             /* 0x08E1FD60 */
extern int msd_box_busy;               /* 0x08E1FD64 */
extern int msd_status;                 /* 0x08E1FD68 utility status */
extern int msd_result;                 /* 0x08E1FD6C 2 ok, 3 failed/cancelled */
extern unsigned char s_size32Str[8];      /* 0x08E1FD40 */
extern void *msd_heap;                 /* 0x08E1FD70 */
extern SaveParam *msd_param;           /* 0x08E1FD74 */
extern void *msd_data;                 /* 0x08E1FD78 */
extern void *msd_pack;                 /* 0x08E1FD7C */
extern unsigned short *msd_buffer;     /* 0x08E1FD80 */

void *EhHeap_Alloc(void *heap, int size);
int EhFile_GetFileSize(int dir, const char *name);
int EhFile_NbRead(int dir, const char *name, void *buf, int size, int (*cb)(void *), void *arg);
void EhFolder_CreateFromMemory(int slot, void *pack);
void YgSys_SoftResetDisable(int v);
void YgSys_SetGameData(int v);
void *YgSys_GetPersonalInfoPtr(void);
int YgSys_GetPersonalInfoSize(void);
void YgSys_IsUpdatedPersonalInfo(void);
void sceGuSync(int a, int b);
int YgSys_SysMsg_Init(unsigned short *text, void *heap, int type, int flag);
int YgSys_SysMsg_Draw(int *pad);
int YgSys_SysMsg_FinishRequest(void);
void lMs_UtilityTerm(void);
void lMs_Utility_MsgDialog(int msg);
void lMs_UtilityGetMsg(int msg, unsigned short *out);
void lMs_UtilityInit_GetSize(void);
void lMs_UtilityInit_Check(void);
void lMs_UtilityInit_Load(void);
void lMs_UtilityInit_Save(void);
void lMs_UtilityInit_Delete(void);
int sceUtilitySavedataGetStatus(void);
int sceUtilitySavedataShutdownStart(void);
int sceUtilitySavedataUpdate(int n);
int sceUtilityMsgDialogGetStatus(void);
int sceUtilityMsgDialogShutdownStart(void);
int sceUtilityMsgDialogUpdate(int n);


#define SAVE_MAGIC 0x10002

/* Message box with sysmsg text `msg`. */
#define MSD_BOX(msg, type)                                  \
    memset(msd_buffer, 0, 0x200);                           \
    lMs_UtilityGetMsg(msg, msd_buffer);                   \
    YgSys_SysMsg_Init(msd_buffer, msd_heap, type, 0);             \
    msd_box_busy = 1

/* Mode 3: autoload at boot, no message unless the data is broken. */
int msd_run_autoload(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        lMs_UtilityInit_Load();
        msd_dialog = 1;
        msd_state++;
        break;
    case 1:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7];
            if (err == 2) {
                msd_state = 0;
                break;
            }
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                if (*(int *)p->data_buf != SAVE_MAGIC) {
                    msd_state = 98;
                    msd_result = 3;
                } else {
                    memcpy(YgSys_GetPersonalInfoPtr(), p->data_buf, YgSys_GetPersonalInfoSize());
                    YgSys_IsUpdatedPersonalInfo();
                    YgSys_SetGameData(1);
                    msd_state = 98;
                    msd_result = 2;
                }
                break;
            case 0x80110327:
            case 0x80110321:
            case 0x80110322:
            case 0x8011032A:
            case 0x80110325:
            default:
                msd_state = 98;
                msd_result = 3;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 2: check that the save exists (size query). */
int lMs_UtilityAct_Check2(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 98;
                msd_result = 2;
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 5;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 4;
                break;
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        msd_status = sceUtilityMsgDialogGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            msd_state = msd_next[5];
            break;
        case 3:
            sceUtilityMsgDialogShutdownStart();
            break;
        }
        break;
    case 4:
        MSD_BOX(10, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 3;
        break;
    case 5:
        MSD_BOX(0xB, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 3;
        break;
    case 6:
        MSD_BOX(0x19, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 3;
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 1: start a new game. Lists the saves first to read the save code, then warns when a save
   already exists or the card is full. */
int lMs_UtilityAct_Check(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 94;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7];
            if (err == 2) {
                msd_state = 1;
                break;
            }
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 98;
                msd_result = 2;
                break;
            case 0x80110327:
                if (((int *)p->size_info)[9] != 0) {
                    msd_next[2] = 4;
                } else {
                    msd_result = 2;
                    msd_next[2] = 98;
                }
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                break;
            case 0x8011032A:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 0;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 5;
                break;
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 3;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        msd_status = sceUtilityMsgDialogGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            msd_state = msd_next[5];
            break;
        case 3:
            sceUtilityMsgDialogShutdownStart();
            break;
        }
        break;
    case 4:
        MSD_BOX(2, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 5:
        MSD_BOX(4, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 6:
        MSD_BOX(5, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 2;
        break;
    case 94:
        lMs_UtilityInit_GetSize();
        msd_dialog = 1;
        msd_state++;
        break;
    case 95:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            if (p->base[7] == 2) {
                msd_state = 94;
            } else {
                memcpy(s_size32Str, (unsigned char *)p->utility_data + 0x14, 8);
                msd_state = 1;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

#define MSD_POLL_DIALOG()                                   \
    msd_status = sceUtilityMsgDialogGetStatus();            \
    if (msd_status == 4 || msd_status == 1 || msd_status == 2) { \
        break;                                              \
    }                                                       \
    switch (msd_status) {                                   \
    case 0:                                                 \
        msd_dialog = 0;                                     \
        msd_state = msd_next[5];                            \
        break;                                              \
    case 3:                                                 \
        sceUtilityMsgDialogShutdownStart();                 \
        break;                                              \
    }

/* Modes 4 and 7: load the save (7 skips the closing "loaded" message). */
int lMs_UtilityAct_Load(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 9;
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 8;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        lMs_UtilityInit_Load();
        msd_dialog = 1;
        msd_state++;
        break;
    case 4:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                if (*(int *)p->data_buf != SAVE_MAGIC) {
                    YgSys_SysMsg_FinishRequest();
                    lMs_Utility_MsgDialog(0x80110326);
                    msd_dialog = 2;
                    msd_state = 5;
                    msd_next[5] = 6;
                    break;
                }
                memcpy(YgSys_GetPersonalInfoPtr(), p->data_buf, YgSys_GetPersonalInfoSize());
                YgSys_IsUpdatedPersonalInfo();
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_next[2] = 10;
                msd_state = 97;
                if (msd_mode == 7) {
                    msd_result = 2;
                    msd_next[2] = 98;
                }
                break;
            case 0x80110327:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 8;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 6:
        MSD_BOX(6, 2);
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        msd_result = 3;
        break;
    case 7:
        MSD_BOX(10, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 8:
        MSD_BOX(0xB, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 9:
        MSD_BOX(8, 0);
        msd_next[5] = 3;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 10:
        MSD_BOX(9, 1);
        msd_next[5] = 98;
        msd_state = 97;
        msd_result = 2;
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 5: save. Asks before overwriting; on a full card offers to delete the old save. */
int lMs_UtilityAct_Save(void)
{
    SaveParam *p = msd_param;
    int res;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        lMs_UtilityInit_Check();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            YgSys_SetGameData(0);
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_SysMsg_FinishRequest();
                msd_state = 3;
                break;
            case 0x80110327:
                if (((int *)p->size_info)[9] != 0) {
                    msd_next[2] = 8;
                } else {
                    msd_next[2] = 3;
                }
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                break;
            case 0x80110321:
            case 0x80110322:
                YgSys_SysMsg_FinishRequest();
                msd_state = 97;
                msd_next[2] = 7;
                break;
            case 0x8011032A:
            case 0x80110325:
            default:
                YgSys_SysMsg_FinishRequest();
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 3:
        lMs_UtilityInit_Save();
        msd_dialog = 1;
        msd_state++;
        break;
    case 4:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            res = p->base[7];
            err = res == 2 ? p->abort_status : res;
            switch (err) {
            case 0:
                YgSys_SetGameData(1);
                YgSys_IsUpdatedPersonalInfo();
                msd_result = 2;
                msd_state = 98;
                break;
            case 1:
                if (res == 2) {
                    msd_box_busy = 1;
                    msd_next[5] = 6;
                    msd_wait = 0x10;
                    msd_state = 96;
                } else {
                    msd_result = 3;
                    msd_state = 98;
                }
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                if (p->base[7] == 2) {
                    msd_next[5] = 6;
                } else {
                    msd_next[5] = 98;
                    msd_result = 3;
                }
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 6:
        MSD_BOX(7, 2);
        msd_result = 3;
        msd_next[3] = 98;
        msd_next[4] = 0;
        msd_state = 97;
        break;
    case 7:
        MSD_BOX(10, 1);
        msd_next[5] = 6;
        msd_state = 97;
        break;
    case 8:
        MSD_BOX(3, 2);
        msd_next[3] = 10;
        msd_next[4] = 6;
        msd_state = 97;
        break;
    case 10:
        lMs_UtilityInit_Delete();
        msd_dialog = 1;
        msd_state++;
        break;
    case 11:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            switch (err) {
            case 0:
            case 0x80110347:
            case 1:
                msd_state = 6;
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 6;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

/* Mode 6: delete the save. */
int lMs_UtilityAct_Delete(void)
{
    SaveParam *p = msd_param;
    int err;

    switch (msd_state) {
    case 0:
        MSD_BOX(1, 0);
        msd_next[5] = 1;
        msd_wait = 0x14;
        msd_state = 96;
        break;
    case 1:
        YgSys_SysMsg_FinishRequest();
        lMs_UtilityInit_Delete();
        msd_dialog = 1;
        msd_state++;
        break;
    case 2:
        msd_status = sceUtilitySavedataGetStatus();
        if (msd_status == 4 || msd_status == 1 || msd_status == 2) {
            break;
        }
        switch (msd_status) {
        case 0:
            msd_dialog = 0;
            err = p->base[7] == 2 ? p->abort_status : p->base[7];
            msd_result = 2;
            switch (err) {
            case 0:
            case 0x80110347:
            case 1:
                msd_result = 2;
                msd_state = 98;
                break;
            default:
                lMs_Utility_MsgDialog(err);
                msd_dialog = 2;
                msd_state = 5;
                msd_next[5] = 98;
                break;
            }
            break;
        case 3:
            sceUtilitySavedataShutdownStart();
            break;
        }
        break;
    case 5:
        MSD_POLL_DIALOG();
        break;
    case 96:
        if (msd_wait != 0) {
            msd_wait--;
        } else {
            msd_state = msd_next[5];
        }
        break;
    case 97:
        if (msd_box_busy == 0) {
            msd_state = msd_next[msd_box_result];
        }
        break;
    case 98:
        lMs_UtilityTerm();
        msd_state = 99;
        return msd_result;
    case 99:
        return msd_result;
    }
    return 1;
}

static int lMs_LoadIconCB(void *arg)
{
    msd_pack_ready = 1;
    EhFolder_CreateFromMemory(0, msd_pack);
    return 1;
}

/* Exported: start save-data operation `mode` (see YgSys_Ms_UtilityAct) with buffers from `heap`. */
int YgSys_Ms_UtilityInit(int mode, void *heap)
{
    int size;

    memset(&msd_mode, 0, 0x3C);
    msd_mode = mode;
    msd_heap = heap;
    msd_buffer = EhHeap_Alloc(heap, 0x200);
    if (msd_buffer == 0) {
        return 0;
    }
    size = EhFile_GetFileSize(6, "msd.ehp");
    msd_pack = EhHeap_Alloc(msd_heap, size);
    if (msd_pack == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    msd_param = EhHeap_Alloc(msd_heap, 0x950);
    if (msd_param == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    memset(msd_param, 0, 0x950);
    msd_data = EhHeap_Alloc(msd_heap, 0x10000);
    if (msd_data == 0) {
        lMs_UtilityTerm();
        return 0;
    }
    if (msd_pack != 0) {
        EhFile_NbRead(6, "msd.ehp", msd_pack, size, lMs_LoadIconCB, msd_pack);
    }
    msd_state = 0;
    return 1;
}

/* Exported: run one frame of the operation; returns 1 while busy, then msd_result. */
int YgSys_Ms_UtilityAct(void)
{
    int r;

    if (msd_pack != 0 && msd_pack_ready == 0) {
        r = 1;
    } else {
        switch (msd_mode) {
        case 1:
            r = lMs_UtilityAct_Check();
            break;
        case 2:
            r = lMs_UtilityAct_Check2();
            break;
        case 3:
            r = msd_run_autoload();
            break;
        case 4:
        case 7:
            r = lMs_UtilityAct_Load();
            break;
        case 5:
            r = lMs_UtilityAct_Save();
            break;
        case 6:
            r = lMs_UtilityAct_Delete();
            break;
        default:
            r = 1;
            break;
        }
    }
    if (r == 1) {
        YgSys_SoftResetDisable(1);
    } else {
        YgSys_SoftResetDisable(0);
    }
    return r;
}

/* Exported: per-frame draw-side update of the message box and the utility dialogs. */
void YgSys_Ms_UtilityDraw(void)
{
    if (msd_box_busy != 0) {
        msd_box_result = YgSys_SysMsg_Draw(0);
        if (msd_box_result != 1) {
            msd_box_busy = 0;
        }
    }
    sceGuSync(0, 0);
    switch (msd_status) {
    case 2:
        if (msd_dialog == 1) {
            sceUtilitySavedataUpdate(2);
        } else {
            sceUtilityMsgDialogUpdate(2);
        }
        break;
    }
}
