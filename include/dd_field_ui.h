/* libduel_draw, range 0x088143A4-0x08825DDC (field cursor, cut-ins, duel events, card list window,
   scene modes, presentation tasks, card effects, message windows): the BOOT (libehsys) calls and the
   cross-file calls of these files. Private to them; the shared types are in libduel_draw.h. */
#ifndef DD_FIELD_UI_H
#define DD_FIELD_UI_H

#include "ehsys.h"
#include "font.h"
#include "menu.h"
#include "game.h"
#include "libc.h"
#include "psp.h"
#include "allegrex.h"
#include "libduel_draw.h"

unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *YgSys_CardDetail_DrawSimpleFace(unsigned int *list, int x, int y, int id);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuTexFlush(unsigned int *list);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *EhPckt_GuTexEnvColor(unsigned int *list, unsigned int color);
unsigned int *EhGimPckt_SetTextureFrame(unsigned int *list, void *gim, int frame);
int strcmp(const char *a, const char *b);
int YgSys_GetChrPatternID(int id, int a1);
int YgSys_SndGetDuelVoice_PlayingID(int ch);
int YgSys_SndGetWaveVolumeVoice(int h, int what);
unsigned int *EhGe_GetInfo(void);
unsigned int *EhPckt_Open(int layer, int *size);
int EhPckt_GetCurType(void);
int EhPckt_Close(unsigned int *list);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Translate(float *v);
void EhGum_MultMatrix(float *m);
void EhGum_StoreMatrix(float *m);
float *sceVfpuQuaternionToMatrix(float *out, float *q);
void sceVfpuMatrix4Mul(float *r, float *a, float *b);
void tgModel_Draw(void *mdl, void *draw);
void *tgModel_SetUserCallBack(void *mdl, int which, void *fn);
float sceVfpuVector4DistanceXYZ(float *a, float *b);
unsigned int *EhPckt_GuAlphaFunc(unsigned int *list, int func, int ref, int mask);
unsigned int *EhPckt_GuDepthMask(unsigned int *list, int mask);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
unsigned int *EhGimPckt_SetTextureSimple(unsigned int *list, void *gim);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
void YgSys_SndPlaySE(int id);
unsigned int *EhfDraw_SetupViewPre(unsigned int *list);
unsigned int *EhfDraw_SetupViewPost(unsigned int *list);
int EhfDraw_GetCurrentFrame(void *e);
int EhfDraw_GetFrameMarker(void *e);
unsigned int *EhfDraw_DrawParam(unsigned int *list, void *e, void *opts);
int EhfDraw_GetLastFrame(void *e);
void EhfDraw_GetLoopRange(void *e, int *target, int *limit);
int EhfDraw_SetCurrentFrame(void *e, int frame);
int EhfDraw_SetLoopRange(void *e, int target, int limit);
void YgSys_xDuel_SetBusy(int i);
int YgSys_GetDuelActionSpeed(void);
int YgSys_GetLang(void);
int YgSys_IsNetActive(void);

/* cross-file calls of this range */
void dd_cursor_set(int player, int zone, int idx, int save);
void dd_cursor_restore(void);
void dd_cursor_get(DdLoc *out);
void dd_cursor_first_target(void);
void dd_cutin_play(DdCutinDesc *d);
void dd_ev_reset(int player);
void dd_ev_slot_set(int i, int a, int b, int c);
void dd_ev_8817670(int v);
unsigned short *DIALOG_GetDialogText(int id);
unsigned short YgSys_GetAssignButton(int flag);
unsigned int YgSys_IsDuelOption(int which);
int CARD_GetAtk(int id);
int CARD_GetDef(int id);
int CARD_IsThisToken(int id);

/* message window (dd_msg_win.c): one MenuWidget shared by the duel's questions and choices */
typedef struct DdMsgWin {              /* 0x08C58A40, 0x144 */
    MenuWidget w;                      /* +0x000 */
    void (*on_close)(void);            /* +0x120 called once by func_08825778 */
    void *(*draw_hook)(void *dl);      /* +0x124 drawing before the window */
    void (*on_move)(MenuWidget *w, int old, int cur); /* +0x128 the cursor moved */
    int (*update)(void);               /* +0x12C replaces the menu update */
    int result;                        /* +0x130 YgSelWnd_Cont's last answer */
    unsigned short *title;             /* +0x134 heap copies of the texts */
    unsigned short *text;              /* +0x138 */
    int x13c;                          /* +0x13C */
    int hidden;                        /* +0x140 */
} DdMsgWin;

typedef struct DdNumPrompt {           /* 0x08C58A2C: number choice (dd_prompt_win.c, drawn by dd_msg_win.c) */
    int min;
    int max;
    int step;
    int fmt;                           /* dialog text id of the number format */
    MenuWidget *w;                     /* +0x10 */
} DdNumPrompt;

extern DdMsgWin dd_msg_win;
extern DdNumPrompt dd_num_prompt;
extern unsigned short dd_num_text[256]; /* 0x08C5882C */

#endif
