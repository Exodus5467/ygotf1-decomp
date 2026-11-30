/* Private declarations of the duel UI files of libduel_draw (0x08857100-0x0886B25C): BOOT calls
   and functions of other ranges of the module. Types live in libduel_draw.h. */
#ifndef DD_DUELUI_H
#define DD_DUELUI_H

#include "ehsys.h"
#include "font.h"
#include "menu.h"
#include "card_db.h"
#include "libc.h"
#include "libduel_draw.h"

int YgSys_GetChrPatternID(int ch, int *kind_out);
int YgSys_GetChrComponent(int code, DdCharPos *out);
extern DdPopup popup;
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *EhPckt_GuSpriteMode(void *list, int tw, int th, int w, int h);
void *EhPckt_GuDrawSprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void EhGum_MatrixMode(int mode);
void EhGum_StoreMatrix(DdMat4 *m);
void sceVfpuMatrix4Mul(DdMat4 *out, DdMat4 *a, DdMat4 *b);
void sceVfpuMatrix4Transform(DdVec4A *out, DdMat4 *m, DdVec4A *v);
void YgSys_SndPlaySE(int id);
void *EhPckt_GuEnable(void *list, int state);
void *EhPckt_GuDisable(void *list, int state);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
float sceVfpuScalarCeil(float x);
unsigned short *YgSys_GetStrFromResource(void *t, unsigned int i);
unsigned int *EhGe_GetInfo(void);
int YgSys_GetSaleZone(void);
unsigned short YgSys_GetAssignButton(int flag);
PadState *EhPad_Get(void);
void list_reset(DdList *l);
void list_layout(DdList *l);
void *list_draw(void *dl, DdList *l);
void list_term(DdList *l);
void list_set_active(DdList *l, int on);
int list_cursor(DdList *l);
void list_set_cursor(DdList *l, int c);
void listw_input_reset(DdList *l);
void listw_input(DdList *l);
void listw_term(DdList *l);
void listw_set_active(DdList *l, int on);
int listw_cursor(DdList *l);
void listw_set_cursor(DdList *l, int c);
int dd_mon_on_start(void *self, void *a, void *b);
int dd_mon_on_event(void *self, int ev, void *a, void *b);
int dd_mon_on_frame(void *self, void *a, void *b, void *c, void *d);
void dd_mon_bone(void *self, void *a, void *b, int c, float d);
#ifdef __MWERKS__
int dd_fx2_start(void *self, void *a, void *b);
#else
void dd_fx2_start(void *self, int id);
#define dd_fx2_start(self, a, b) dd_fx2_start(self, (int)(a)) /* port: the definition takes (owner, id) */
#endif
#ifdef __MWERKS__
int dd_fx2_stop(void *self, int ev, void *a, void *b);
#else
void dd_fx2_stop(void *self);
#define dd_fx2_stop(self, ev, a, b) dd_fx2_stop(self) /* port: the definition takes the owner only */
#endif
int dd_fx2_set_param(void *self, void *a, void *b, void *c, void *d);

#endif
