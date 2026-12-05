// @range 0x08826E30-0x088279A4
// @pool-eu 0x0886E9AC 0x0886E9B0
// @data 0x088764F0-0x08876508
/* Camera and matrix helpers of the duel effects: perspective camera on a layer, viewport and
   offset, VRAM addresses of the frame buffers, billboard and model-view-projection matrices from
   the GE stacks, the duel camera or the field camera, and save/restore of the four stacks. */
#include "dd_d3.h"

void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_LoadMatrix(float *m);
void EhGum_StoreMatrix(float *m);
void EhGum_GetPerspectiveParams(float *fovy, float *aspect, float *near, float *far);
void EhGum_Perspective(float fovy, float aspect, float near, float far);
void EhGum_LookAt(float *eye, float *target, float *up);
void EhGum_Scale(float *v);
void EhGum_Translate(float *v);
float *sceVfpuMatrix4Transpose(float *out, float *m);
float *sceVfpuMatrix4Copy(float *out, float *m);
float *sceVfpuMatrix4Mul(float *out, float *a, float *b);
float *sceVfpuMatrix4Unit(float *out);
float *mat4_mul_rot_x(float *out, float *m, float a);
float *sceVfpuMatrix3Unit(float *out);
float *sceVfpuMatrix3RotX(float *out, float *m, float a);
float *sceVfpuMatrix3Mul(float *out, float *a, float *b);
float *sceVfpuVector4Set(float *out, float x, float y, float z, float w);
unsigned int *EhPckt_GuViewport(unsigned int *list, int cx, int cy, int w, int h);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhPckt_GuOffset(unsigned int *list, int x, int y);
void *sceGeEdramGetAddr(void);
unsigned int *EhGe_GetInfo(void);
float *dd_chara_view(void);            /* duel camera projection */
float *dd_chara_proj(void);            /* duel camera view */
void dd_field_view_get(float *m);          /* field camera view */
void dd_field_proj_get(float *fovy, float *aspect, float *near, float *far);

extern float dd_proj_saved[4];         /* projection replaced by dd_proj_set */
extern float dd_mtx_saved[4][16];      /* projection, view, texture, model (dd_mtx_save) */
extern float dd_proj_params[4];        /* perspective of dd_mtx_save */

void dd_cam_begin(int layer, int ox, int oy, float fovy, float aspect, float near, float far, float *eye, float *target, float *up);
void dd_mtx_strip(float *out, float *m);
void dd_mtx_mvp(float *out, float *view, float *proj);

void dd_cam_default(int layer, int ox, int oy)
{
    float eye[3] = { 0.0f, 0.0f, 500.0f };
    float target[3] = { 0 };
    float up[3] = { 0.0f, 1.0f, 0.0f };

    dd_cam_begin(layer, ox, oy, 1.2397240400f, 1.7647058964f, 100.0f, 10000.0f, eye, target, up);
}

void dd_cam_begin(int layer, int ox, int oy, float fovy, float aspect, float near, float far, float *eye, float *target, float *up)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Perspective(fovy, aspect, near, far);
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_LookAt(eye, target, up);
    list = EhPckt_GuViewport(list, ox + 0x710, oy + 0x778, 480, 272);
    EhPckt_Close(list);
}

void dd_cam_end(int layer)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    EhGum_MatrixMode(0);
    EhGum_PopMatrix();
    EhGum_MatrixMode(1);
    EhGum_PopMatrix();
    if (layer == 4)
        list = EhPckt_GuViewport(list, 0x84A, 0x7FC, 960, 544);
    else
        list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    EhPckt_Close(list);
}

void dd_clear_stencil(int layer, unsigned int s)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    list = EhPckt_GuClearDepth(list, s);
    list = EhPckt_GuClear(list, 0x14);
    EhPckt_Close(list);
}

void dd_set_offset(int layer, int x, int y)
{
    unsigned int *list = EhPckt_Open(layer, 0);

    list = EhPckt_GuOffset(list, x, y);
    EhPckt_Close(list);
}

void *dd_fb_addr(int back)
{
    unsigned char *vram = sceGeEdramGetAddr();

    if (back == 1)
        return vram + ((*EhGe_GetInfo() & 1) ? 0 : 0x88000);
    return vram + ((*EhGe_GetInfo() & 1) ? 0x88000 : 0);
}

void *dd_vram_addr(int offset)
{
    return (unsigned char *)sceGeEdramGetAddr() + offset;
}

void dd_mtx_billboard(float *out, float *m)
{
    float t[16];

    sceVfpuMatrix4Transpose(t, m);
    dd_mtx_strip(t, t);
    sceVfpuMatrix4Copy(out, t);
}

void dd_mtx_billboard_view(float *out)
{
    float m[16];

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(m);
    dd_mtx_billboard(out, m);
    EhGum_MatrixMode(2);
}

void dd_mtx_billboard_cam(float *out)
{
    dd_mtx_billboard(out, dd_chara_proj());
}

void dd_mtx_billboard_field(float *out)
{
    float m[16];

    dd_field_view_get(m);
    dd_mtx_billboard(out, m);
}

void dd_scale3(float x, float y, float z)
{
    float v[3] = { x, y, z };

    EhGum_Scale(v);
}

void dd_translate3(float x, float y, float z)
{
    float v[3] = { x, y, z };

    EhGum_Translate(v);
}

void dd_mtx_mvp(float *out, float *view, float *proj)
{
    float model[16];
    float r[16];

    EhGum_MatrixMode(2);
    EhGum_StoreMatrix(model);
    sceVfpuMatrix4Mul(r, view, model);
    sceVfpuMatrix4Mul(r, proj, r);
    sceVfpuMatrix4Copy(out, r);
}

void dd_mtx_mvp_cur(float *out)
{
    float view[16];
    float proj[16];

    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(view);
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(proj);
    dd_mtx_mvp(out, view, proj);
}

void dd_mtx_mvp_cam(float *out)
{
    float view[16];
    float proj[16];

    sceVfpuMatrix4Copy(view, dd_chara_proj());
    sceVfpuMatrix4Copy(proj, dd_chara_view());
    dd_mtx_mvp(out, view, proj);
}

void dd_proj_set(float fovy, float aspect, float near, float far)
{
    float *const save = dd_proj_saved;
    float *const cur = dd_proj_params;
    float f = cur[0], a = cur[1], n = cur[2], r = cur[3];

    save[0] = f;
    save[1] = a;
    save[2] = n;
    save[3] = r;
    if (fovy != 0.0f)
        f = fovy;
    if (aspect != 0.0f)
        a = aspect;
    if (near != 0.0f)
        n = near;
    if (far != 0.0f)
        r = far;
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(f, a, n, r);
    EhGum_MatrixMode(2);
}

void dd_proj_restore(void)
{
    float *const p = dd_proj_saved;

    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Perspective(p[0], p[1], p[2], p[3]);
    EhGum_MatrixMode(2);
}

void dd_mtx_strip(float *out, float *m)
{
    float t[16];

    sceVfpuMatrix4Copy(t, m);
    sceVfpuVector4Set(&t[12], 0.0f, 0.0f, 0.0f, 1.0f);
    t[3] = 0.0f;
    t[7] = 0.0f;
    t[11] = 0.0f;
    sceVfpuMatrix4Copy(out, t);
}

void dd_mtx_push_identity(void)
{
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_MatrixMode(3);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
}

void dd_mtx_pop_all(void)
{
    EhGum_MatrixMode(0);
    EhGum_PopMatrix();
    EhGum_MatrixMode(1);
    EhGum_PopMatrix();
    EhGum_MatrixMode(3);
    EhGum_PopMatrix();
    EhGum_MatrixMode(2);
    EhGum_PopMatrix();
}

void dd_mtx_save(void)
{
    EhGum_MatrixMode(0);
    EhGum_StoreMatrix(dd_mtx_saved[0]);
    EhGum_MatrixMode(1);
    EhGum_StoreMatrix(dd_mtx_saved[1]);
    EhGum_MatrixMode(3);
    EhGum_StoreMatrix(dd_mtx_saved[2]);
    EhGum_MatrixMode(2);
    EhGum_StoreMatrix(dd_mtx_saved[3]);
    {
        float *const p = dd_proj_params;
        EhGum_GetPerspectiveParams(&p[0], &p[1], &p[2], &p[3]);
    }
}

void dd_mtx_push_saved(void)
{
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_mtx_saved[0]);
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_mtx_saved[1]);
    EhGum_MatrixMode(3);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_mtx_saved[2]);
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_mtx_saved[3]);
}

void dd_mtx_push_cam(void)
{
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_chara_view());
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    EhGum_LoadMatrix(dd_chara_proj());
    EhGum_MatrixMode(3);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
}

void dd_mtx_push_field(void)
{
    float fovy, aspect, near, far;
    float view[16];

    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    dd_field_proj_get(&fovy, &aspect, &near, &far);
    EhGum_Perspective(fovy, aspect, near, far);
    EhGum_MatrixMode(1);
    EhGum_PushMatrix();
    dd_field_view_get(view);
    EhGum_LoadMatrix(view);
    EhGum_MatrixMode(3);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
}

void dd_mat3_rot_x(float *out, float *m, float a)
{
    float r[9];

    sceVfpuMatrix3Unit(r);
    sceVfpuMatrix3RotX(r, r, a);
    sceVfpuMatrix3Mul(out, m, r);
}

void dd_mat4_rot_x(float *out, float *m, float a)
{
    float r[16];

    sceVfpuMatrix4Unit(r);
    mat4_mul_rot_x(r, r, a);
    sceVfpuMatrix4Mul(out, m, r);
}
