/* Private header of the 0x08825DDC-0x08837098 files of libduel_draw: BOOT calls, the module
   functions they share and the helpers of the effect tasks (dd_fx_*.c). */
#ifndef DD_D3_H
#define DD_D3_H

#include "ehsys.h"
#include "menu.h"
#include "libc.h"
#include "psp.h"
#include "libduel_draw.h"

/* BOOT display-list calls (signatures of src/BOOT) */
unsigned int *EhPckt_Open(int layer, int *size);
int EhPckt_Close(unsigned int *list);
unsigned int *EhPckt_GuEnable(unsigned int *list, int state);
unsigned int *EhPckt_GuDisable(unsigned int *list, int state);
unsigned int *EhPckt_GuColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuLightMode(unsigned int *list, int mode);
unsigned int *EhPckt_GuAmbient(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuAmbientColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuModelColor(unsigned int *list, unsigned int emissive, unsigned int ambient, unsigned int diffuse, unsigned int specular);
unsigned int *EhPckt_GuColorMaterial(unsigned int *list, int comps);
unsigned int *EhPckt_GuShadeModel(unsigned int *list, int mode);
unsigned int *EhPckt_GuFrontFace(unsigned int *list, int cw);
unsigned int *EhPckt_GuTexMapMode(unsigned int *list, int mode, int a, int b);
#ifdef __MWERKS__
unsigned int *dl_tex_offset(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_offset(float u, float v, unsigned int *list);
#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list) /* port: argument order of the definition */
#endif
#ifdef __MWERKS__
unsigned int *dl_tex_scale(unsigned int *list, float u, float v);
#else
unsigned int *dl_tex_scale(float u, float v, unsigned int *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
unsigned int *EhPckt_GuAlphaFunc(unsigned int *list, int func, int ref, int mask);
unsigned int *EhPckt_GuDepthFunc(unsigned int *list, int func);
unsigned int *EhPckt_GuDepthMask(unsigned int *list, int mask);
unsigned int *EhPckt_GuTexFilter(unsigned int *list, int min, int mag);
unsigned int *EhPckt_GuTexFunc(unsigned int *list, int func, int comp);
unsigned int *EhPckt_GuTexWrap(unsigned int *list, int u, int v);
unsigned int *EhPckt_GuBlendFunc(unsigned int *list, int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);

void *dd_fb_addr(int back);            /* VRAM address of the front (0) or back (1) frame buffer */
void *dd_vram_addr(int offset);
int dd_task_create(DdTaskUpdateFn update, DdTaskTermFn term, void *arg, int size);
int dd_task_kill(int id);
int dd_task_alive(int id);
void *dd_task_mem(int id);
int dd_task_flag_set(int id, unsigned int flags);
int dd_task_flag_test(int id, unsigned int flags);
int dd_task_pause(int id);

#ifdef DD_FX
typedef struct DdTexVert {             /* float texture + float position (0x183) */
    float u, v;
    float x, y, z;
} DdTexVert;

typedef struct DdRandSeed {
    unsigned int lcg;
    unsigned int b, c;
} DdRandSeed;

extern int gEhMath_nRandIndex;
extern DdRandSeed rand3_seeds[];

#define DD_RAND(r) ((r)->lcg *= 0x41C64E6D, (r)->lcg += 0x3039, (int)((r)->lcg >> 16 & 0x7FFF))

float *sceVfpuVector3Copy(float *out, float *v);
float *sceVfpuVector3Set(float *out, float x, float y, float z);
float *sceVfpuVector3Add(float *out, float *a, float *b);
float *sceVfpuVector3Sub(float *out, float *a, float *b);
float *sceVfpuVector3Mul(float *out, float *a, float *b);
float *vec3_scale(float *out, float *v, float s);
float *sceVfpuVector3Normalize(float *out, float *v);
float *sceVfpuMatrix3Unit(float *out);
float *sceVfpuMatrix3Rot(float *out, float *m, float *angles);
float *sceVfpuMatrix3Transform(float *out, float *m, float *v);
float sinf(float x);
float cosf(float x);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Translate(float *v);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
void EhGum_RotateZ(float a);
void EhGum_RotateZYX(float *v);
void EhGum_Scale(float *v);
void EhGum_MultMatrix(float *m);
unsigned int *EhGumPckt_DrawArray(unsigned int *list, int prim, int vtype, int count, void *indices, void *verts);
unsigned int *dd_tex_pack(unsigned int *list, int i);
unsigned int *dd_tex_card(unsigned int *list, int id, int mode);
unsigned int *dd_tex_enable(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v);
unsigned int *dd_tex_enable_ofs(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v, float u, float v);
unsigned int *dd_tex_enable_uv(unsigned int *list, int on, int min, int mag, int func, int comp, int wrap_u, int wrap_v, float u, float v, float su, float sv);
unsigned int *dd_depth_enable(unsigned int *list, int on, int mask);
unsigned int *dd_blend_enable(unsigned int *list, int on, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void dd_card_quad_draw(int id, float *pos, float *rot, float *scale, int alpha, float t);
void dd_card_quad_draw1(int id, float *pos, float *rot, int alpha, float t);
void dd_mtx_billboard_view(float *out);
void dd_scale3(float x, float y, float z);
void dd_translate3(float x, float y, float z);
float dd_ease_lin(int t, int n);
float dd_ease_lin_inv(int t, int n);
float dd_ease_lin_out(int t, int n, int end);
float dd_ease_sin(int t, int n, int k);
float dd_ease_sin_inv(int t, int n, int k);
float dd_ease_cos(int t, int n, int k);
float dd_ease_cos_out(int t, int n, int end, int k);
float dd_ease_cos_inv(int t, int n, int k);
int dd_step_clamp(int v, int d, int lim);
int dd_anim_step(void);
int dd_cue_se(int id, int now, int at, unsigned int *flags, unsigned int bit);
#endif

#endif
