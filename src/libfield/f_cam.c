// @range 0x08818724-0x08818FFC
// @rodata 0x08838B80-0x08838B90
// @data 0x0883C88C-0x0883C8B0
/* Camera, light and render state of the field (field_cam): the GE state of a frame, the camera
   following the player, the light of the time of day, the shake command and a full-screen quad
   drawn over the scene. */
#include "libfield.h"

void *EhPckt_GuOffset(void *list, int x, int y);
void *EhPckt_GuViewport(void *list, int cx, int cy, int w, int h);
void *EhPckt_GuDepthRange(void *list, int near, int far);
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuScissor(void *list, int x, int y, int w, int h);
void *EhPckt_GuAlphaFunc(void *list, int func, int ref, int mask);
void *EhPckt_GuDepthFunc(void *list, int func);
void *EhPckt_GuFrontFace(void *list, int cw);
void *EhPckt_GuShadeModel(void *list, int mode);
void *EhPckt_GuColor(void *list, unsigned int color);
void *EhPckt_GuFog(float near, float far, void *list, unsigned int color);
void *EhPckt_GuClearColor(void *list, unsigned int color);
void *EhPckt_GuClearDepth(void *list, int s);
void *EhPckt_GuClearStencil(void *list, int z);
void *EhPckt_GuTexFilter(void *list, int min, int mag);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *EhPckt_GuDrawArray(void *list, int prim, int vtype, int count, void *indices, void *verts);
void EhGum_Scale(Vec3 *s);
void tgCamera_SetParams(Vec4 *eye, Vec4 *target, Vec4 *up);
void tgCamera_SetCurMatrix(void);
Mat4 *tgCamera_GetCamera(void);
void sceVfpuVector4Add(Vec4 *out, Vec4 *a, Vec4 *b);
void *tgLight_Set(void *list, int i, void *light);
void *tgLight_Ambient(void *list, unsigned int color);
void *tgLight_EnableLighting(void *list);
void *tgLight_Disable(void *list, int i);
int fld_bg_id(void);
FieldStory *fld_story_get(void);
void fld_player_get_pos(Vec3 *out);

void fcam_shake_tick(void);
void *fcam_setup(void *list);
void *fcam_view(void *list);
void *fcam_light(void *list);
void *fld_dl_quad(void *list, void *verts);

const Vec4 fcam_eye = { 4.0f, 4.0f, 4.0f, 1.0f };

void fcam_init(void)
{
    memset(&field_cam, 0, sizeof(field_cam));
}

void fcam_nop(void)
{
}

void fcam_nop2(void)
{
}

void fcam_update(void)
{
    EhPad_Get();
    fcam_shake_tick();
}

void fcam_begin(void)
{
    void *list = EhPckt_Open(0, 0);

    list = fcam_setup(list);
    list = fcam_view(list);
    list = fcam_light(list);
    EhPckt_Close(list);
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
}

void *fcam_apply(void *list)
{
    list = fcam_setup(list);
    list = fcam_view(list);
    return fcam_light(list);
}

/* a quad over the whole screen in color (z: depth) */
void *fld_dl_clear(void *list, short z, unsigned int color)
{
    struct {
        unsigned int color;
        short x, y, z, pad;
    } *v = EhPckt_GuGetMemory(&list, 0x18);

    memset(v, 0, 0x18);
    v[0].x = 0;
    v[0].y = 0;
    v[0].z = z;
    v[0].color = color;
    v[1].x = 480;
    v[1].y = 272;
    v[1].z = z;
    v[1].color = color;
    list = fld_dl_quad(list, v);
    return list;
}

Vec4 *fld_light_dir(void)
{
    return &field_cam.light_dir;
}

void fld_light_set(int light)
{
    FieldCam *const c = &field_cam;

    field_cam.mode = light;
    switch (fld_bg_id()) {
    case 3:
    case 0x15:
    case 4:
    case 2:
    case 5:
        if (*(int *)fld_story_get()->w[3] >= 0x16)
            c->mode = 2;
        break;
    }
}

void fcam_cmd_shake(int *a)
{
    FieldShake *const s = &field_cam.shake;

    field_cam.shaking = 1;
    memset(s, 0, sizeof(*s));
    s->forever = a[0] == 0;
    s->power = a[1];
    s->frames = a[0];
}

int fcam_shake_done(void)
{
    return (field_cam.shaking != 0) ^ 1;
}

void fcam_cmd_stop(void)
{
    field_cam.shaking = 0;
    field_cam.x04 = 0;
}

int fcam_stop_done(void)
{
    return (field_cam.x04 != 0) ^ 1;
}

void *fcam_setup(void *list)
{
    list = EhPckt_GuOffset(list, 0x710, 0x778);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
    list = EhPckt_GuDepthRange(list, 0xFFFF, 0);
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuDisable(list, 4);
    list = EhPckt_GuScissor(list, 0, 0, 480, 272);
    list = EhPckt_GuEnable(list, 2);
    list = EhPckt_GuAlphaFunc(list, 6, 0, 0xFF);
    list = EhPckt_GuDisable(list, 0);
    list = EhPckt_GuDepthFunc(list, 7);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuFrontFace(list, 1);
    list = EhPckt_GuEnable(list, 5);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuShadeModel(list, 1);
    list = EhPckt_GuEnable(list, 8);
    list = EhPckt_GuColor(list, 0xFF0000FF);
    list = EhPckt_GuFog(50.0f, 100.0f, list, 0x404040);
    list = EhPckt_GuDisable(list, 7);
    EhGum_MatrixMode(0);
    EhGum_LoadIdentity();
    EhGum_Ortho(-240.0f, 240.0f, -136.0f, 136.0f, -10000.0f, 10000.0f);
    {
        Vec3 s = { 64.0f, 64.0f, 64.0f };

        EhGum_Scale(&s);
    }
    EhGum_MatrixMode(1);
    EhGum_LoadIdentity();
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    list = EhPckt_GuClearColor(list, 0);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    return EhPckt_GuTexFilter(list, 1, 1);
}

void *fcam_view(void *list)
{
    FieldCam *const c = &field_cam;
    FieldShake *const sh = &field_cam.shake;
    Vec3 p;
    Vec4 eye;
    Vec4 target;
    Vec4 up = { 0.0f, 1.0f, 0.0f, 0.0f };
    Mat4 *m;

    EhGum_MatrixMode(1);
    fld_player_get_pos(&p);
    target.x = p.x;
    eye.x = p.x + fcam_eye.x;
    target.y = p.y;
    eye.y = p.y + fcam_eye.y;
    eye.z = p.z + fcam_eye.z;
    eye.w = 1.0f;
    target.w = 1.0f;
    target.z = p.z;
    if (field_cam.shaking) {
        sceVfpuVector4Add(&eye, &eye, &sh->off);
        sceVfpuVector4Add(&target, &target, &sh->off);
    }
    tgCamera_SetParams(&eye, &target, &up);
    tgCamera_SetCurMatrix();
    m = tgCamera_GetCamera();
    c->light_dir = ((Vec4 *)m)[3];
    EhGum_MatrixMode(2);
    EhGum_LoadIdentity();
    return list;
}

void *fcam_light(void *list)
{
    int *const l = field_cam.light;
    unsigned char r, g, b;

    switch (field_cam.mode) {
    case 0:
        r = 0xFF;
        g = 0xFF;
        b = 0xFF;
        break;
    case 1:
        r = 0xFF;
        g = 200;
        b = 0x5A;
        break;
    case 2:
        r = 0x78;
        g = 0x8C;
        b = 0xFF;
        break;
    }
    memset(l, 0, sizeof(field_cam.light));
    list = tgLight_Set(list, 0, l);
    list = tgLight_Ambient(list, (r | g << 8) | b << 16 | 0xFF000000);
    list = tgLight_EnableLighting(list);
    return tgLight_Disable(list, 0);
}

void fcam_shake_tick(void)
{
    FieldShake *const s = &field_cam.shake;
    FieldCam *const c = &field_cam;
    float k;

    if (s->forever != 0 || s->count < s->frames) {
        switch (s->power) {
        case 0:
            k = 0.005f;
            break;
        case 1:
            k = 0.01f;
            break;
        case 2:
            k = 0.02f;
            break;
        case 3:
            k = 0.04f;
            break;
        }
        s->off.x = k * ((int)(rand() & 0xFFFF) % 10);
        s->off.y = k * ((int)(rand() & 0xFFFF) % 10);
        s->off.z = k * ((int)(rand() & 0xFFFF) % 10);
        s->count++;
    } else {
        c->shaking = 0;
    }
}

void *fld_dl_quad(void *list, void *verts)
{
    list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
    list = EhPckt_GuEnable(list, 4);
    list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
    list = EhPckt_GuDisable(list, 9);
    list = EhPckt_GuDisable(list, 1);
    list = EhPckt_GuDrawArray(list, 6, 0x80011C, 2, 0, verts);
    list = EhPckt_GuEnable(list, 9);
    return EhPckt_GuEnable(list, 1);
}
