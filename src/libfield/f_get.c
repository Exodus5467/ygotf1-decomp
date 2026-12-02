// @range 0x08825F7C-0x08826BB0
// @rodata 0x08839368-0x08839458
/* "You got ..." messages of the map (field_get): an item with its icon, or a card that spins into
   view in 3D (its face rendered into VRAM by a model hook) and can be opened in the card viewer. */
#include "libfield.h"
#if VERSION >= VERSION_EU
#include "ocg_eu.h"
#endif

void *fld_cip_get(void);
void fmsg_lock(int on);
void fmsg_close(void);
int fmsg_moving(void);
int fmsg_done(void);
void fmsg_set_text(unsigned short *text, int title);
void fmsg_reset(int x, int w, int size, int input, int style);
int YgSys_swprintf(unsigned short *out, unsigned short *fmt, ...);
unsigned short *CARD_GetCardName(int id);
void *sceVfpuMatrix4Zero(Mat4 *out);
#ifdef __MWERKS__
Mat4 *mat4_mul_rot_y(float a, Mat4 *out, Mat4 *m);
#else
Mat4 *mat4_mul_rot_y(Mat4 *out, Mat4 *m, float a);
#define mat4_mul_rot_y(a, out, m) mat4_mul_rot_y(out, m, a) /* port: argument order of the definition */
#endif
FieldCamera *tgCamera_GetCamera(void);
int YgSys_GetCardOffset(unsigned short id);
unsigned int YgSysCIP_GetGimImage(void *handle, int id, int variant);
int YgSys_PerfectDetail_Init(unsigned short card_id, void *window_gim, void *bg_gim);
void YgSys_PerfectDetail_SetViewOCGPackList(void *list_gim, unsigned int *text_pack, unsigned short *index);
int YgSys_PerfectDetail_Main(void);
void YgSys_PerfectDetail_Draw(void);
int YgFade_IsFadeFinish(void);
void YgSys_CardDetail_Init(void *cfg);
void YgSys_CardDetail_Term(void);
void *YgSys_CardDetail_Raw_DrawCardBack(void *list, int x, int y);
void *YgSys_CardDetail_DrawSimpleFace(void *list, int x, int y, unsigned int id);
void *tgModel_Create(void *data, void **anims);
void *tgModel_SetUserCallBack(void *m, int which, void *v);
void EhGum_Perspective(float fovy, float aspect, float near, float far);
void EhGum_LoadMatrix(Mat4 *m);
void *EhPckt_GuTexFlush(void *list);
void *EhGe_StartRenderBuffer(void *list, int addr, int a, int w, int h, int fmt);
void *EhGe_FinishRenderBuffer(void *list);
void *EhPckt_GuTexMode(void *list, int mode, int a, int b, int c);
void *EhPckt_GuTexImage(void *list, int mip, int w, int h, int stride, const void *data);
void *EhPckt_GuTexFunc(void *list, int func, int comp);
void *EhPckt_GuTexWrap(void *list, int u, int v);
void *dl_tex_offset(float u, float v, void *list);
#ifdef __MWERKS__
void *dl_tex_scale(void *list, float u, float v);
#else
void *dl_tex_scale(float u, float v, void *list);
#define dl_tex_scale(list, u, v) dl_tex_scale(u, v, list) /* port: argument order of the definition */
#endif
void *EhPckt_GuBlendFunc(void *list, int op, int src, int dst, unsigned int fixa, unsigned int fixb);
void *EhPckt_GuAmbientColor(void *list, unsigned int color);
void *sceGeEdramGetAddr(void);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
void *fld_draw_cell1(void *list, int x, int y, int u, int v, int w, int h);
int YgFade_Draw(void **list);

void fget_item_update(void);
void fget_card_update(void);
void fget_item_draw(void);
void fget_card_draw(void);
int fget_card_hook(void **list, void *arg, int pass);

/* icon of each item in the item texture */
const FieldOff field_get_icons[22] = {
    { 0, 0 },     { 0, 120 },   { 24, 120 },  { 48, 120 },  { 72, 120 },  { 96, 120 },
    { 120, 120 }, { 144, 120 }, { 168, 120 }, { 192, 120 }, { 216, 120 }, { 0, 144 },
    { 48, 120 },  { 0, 120 },   { 24, 120 },  { 48, 120 },  { 0, 120 },   { 24, 120 },
    { 48, 120 },  { 0, 120 },   { 24, 120 },  { 10, 10 },
};
const FieldOff field_get_icon_pos = { 12, 12 };
const FieldSpr field_get_icon_frame = { 232, 0, 24, 24 };

void fget_clear(void)
{
    memset(&field_get, 0, sizeof(field_get));
}

void fget_free(void)
{
    tgModel_Free(field_get.card.model);
    YgSys_CardDetail_Term();
    memset(&field_get, 0, sizeof(field_get));
}

void fget_update(void)
{
    switch (field_get.kind) {
    case 1:
        fget_item_update();
        break;
    case 2:
        fget_card_update();
        break;
    }
}

void fget_draw(void)
{
    switch (field_get.kind) {
    case 1:
        fget_item_draw();
        break;
    case 2:
        fget_card_draw();
        break;
    }
}

/* loads the card model and the textures of the card renderer */
void fget_load(void)
{
    void **l;

    field_get.card.model = tgModel_Create(fld_gim_get(9), 0);
    l = field_get.card.list;
    memset(l, 0, sizeof(field_get.card.list));
    l[0] = fld_gim_get(10);
    l[1] = fld_gim_get(11);
    l[3] = fld_gim_get(15);
    l[4] = fld_gim_get(16);
    l[5] = fld_gim_get(17);
    l[7] = fld_cip_get();
    YgSys_CardDetail_Init(l);
}

/* "You got <item>." */
void fget_item_open(int item)
{
    MenuItemDef *d = fmsg_def();
    unsigned short *name = YgSys_GetStrFromResource(fld_gim_get(6), item);

    memset(&field_get, 0, 0x10C);
    field_get.id = item;
    YgSys_swprintf(field_get.text, YgSys_GetStrFromResource(fld_gim_get(5), 0x1B), name);
    fmsg_reset(0x27, 400, 14, 1, 3);
    d->pad_l = 0x28;
    d->pad_t = 5;
    fmsg_set_text(field_get.text, 0);
    field_get.kind = 1;
}

void fget_item_close(int *flag)
{
    FieldGet *g = &field_get;

    if (field_get.done != 0 && fmsg_moving() == 0) {
        g->kind = 0;
        *flag = 0;
    }
}

/* "You got <card>." (reset: also places the message window) */
void fget_card_open(int card, int reset, int close)
{
    FieldGet *g = &field_get;
    FieldGetCard *c = &field_get.card;
    MenuItemDef *d = fmsg_def();
    unsigned short *name = CARD_GetCardName(card);

    memset(g, 0, 0x10C);
    field_get.id = card;
    c->spin = 0;
    field_get.card.close = close;
    sceVfpuMatrix4Zero(&c->mtx);
    YgSys_swprintf(field_get.text, YgSys_GetStrFromResource(fld_gim_get(5), 0x1C), name);
    if (reset) {
        fmsg_reset(0x27, 400, 14, 1, 3);
        d->pad_l = 4;
        d->pad_t = 2;
    }
    fmsg_set_text(g->text, 0);
    g->kind = 2;
    fld_story_flag(0x621A, 0);
}

void fget_card_close(int *flag)
{
    FieldGet *g = &field_get;

    if (field_get.done != 0 && fmsg_moving() == 0) {
        g->kind = 0;
        *flag = 0;
    }
}

/* nonzero once the message is closed */
int fget_done(void)
{
    FieldGet *g = &field_get;

    switch (field_get.kind) {
    case 2:
        if (g->done != 0) {
            g->kind = 0;
            return 1;
        }
        return 0;
    }
    return 1;
}

void fget_item_update(void)
{
    FieldGet *g = &field_get;

    if (fmsg_done()) {
        fmsg_close();
        g->done = 1;
    }
}

void fget_item_draw(void)
{
    const FieldOff *icon = &field_get_icons[field_get.id];
    MenuItemDef *d = fmsg_def();
    void *frame = fld_gim_get(0);
    void *items = fld_gim_get(3);
    void *list;
    int x, y;

    if (frame == 0 || items == 0)
        return;
    if (fmsg_def()->visible != 0) {
        list = EhPckt_Open(4, 0);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhGimPckt_SetTextureSimple(list, frame);
        y = field_get_icon_pos.y;
        x = field_get_icon_pos.x;
        list = fld_draw_cell1(list, d->x + x, d->y + y, field_get_icon_frame.u, field_get_icon_frame.v,
                              field_get_icon_frame.w, field_get_icon_frame.h);
        list = EhGimPckt_SetTextureSimple(list, items);
        list = fld_draw_cell1(list, d->x + x, d->y + y, icon->x, icon->y, 24, 24);
        EhPckt_Close(list);
    }
}

void fget_card_update(void)
{
    FieldGet *g = &field_get;
    FieldGetCard *c = &field_get.card;
    FieldCamera *cam;
    void **lists;
    void *gim;
    float a;
#if VERSION >= VERSION_EU
    struct {
        int unused[2];
        OcgPackSet set;
    } ocg; /* the original keeps 8 bytes between the set and the matrices */
#endif
    Mat4 view;
    Mat4 t;
    Mat4 m;
    Mat4 r;

    switch (field_get.step) {
    case 0:
        gim = fld_cip_get();
        if (YgSysCIP_GetGimImage(gim, g->id, YgSys_GetCardOffset(g->id)) != 0)
            g->step = 1;
        break;
    case 1:
        cam = tgCamera_GetCamera();
        view = *(Mat4 *)cam->rot;
        view.m[12] = cam->target.x;
        view.m[13] = cam->target.y;
        view.m[14] = cam->target.z;
        sceVfpuMatrix4Unit(&t);
        t.m[13] = 0.31f;
        t.m[14] = -0.5f;
        sceVfpuMatrix4Unit(&m);
        sceVfpuMatrix4Mul(&m, &m, &view);
        sceVfpuMatrix4Mul(&m, &m, &t);
        a = (float)c->spin / 15.0f * 3.1415927f;
        sceVfpuMatrix4Unit(&r);
        mat4_mul_rot_y(a, &r, &r);
        sceVfpuMatrix4Mul(&m, &m, &r);
        if (c->spin < 15)
            c->spin++;
        else
            g->step = 2;
        c->mtx = m;
        break;
    case 2:
        if (fmsg_done()) {
            if (g->card.close != 0)
                fmsg_close();
            g->done = 1;
        }
        if (EhPad_Get()->b.trig & 0x1000) {
            YgFade_FadeOut(1, 0xFF000000, 16);
            g->step = 3;
            fmsg_lock(1);
        }
        break;
    case 3:
        if (YgFade_IsFadeFinish()) {
            gim = fld_gim_get(12);
            YgSys_PerfectDetail_Init(g->id, gim, fld_gim_get(14));
#if VERSION >= VERSION_EU
            /* EU: zones 2..6 get the OCG pack names and lists of all five languages (see ocg_eu.h) */
            switch (YgSys_GetSaleZone()) {
            case 0:
            case 1:
                lists = fld_gim_get(18);
                YgSys_PerfectDetail_SetViewOCGPackList(fld_gim_get(13), lists[1], lists[0]);
                break;
            default:
                memset(&ocg.set, 0, sizeof(ocg.set));
                ocg.set.names[6] = fld_gim_get(20);
                ocg.set.names[3] = fld_gim_get(21);
                ocg.set.names[2] = fld_gim_get(22);
                ocg.set.names[4] = fld_gim_get(23);
                ocg.set.names[5] = fld_gim_get(24);
                ocg.set.lists[6] = fld_gim_get(25);
                ocg.set.lists[3] = fld_gim_get(26);
                ocg.set.lists[2] = fld_gim_get(27);
                ocg.set.lists[4] = fld_gim_get(28);
                ocg.set.lists[5] = fld_gim_get(29);
                ehsys_0885A298(fld_gim_get(13), &ocg.set);
                break;
            }
#else
            lists = fld_gim_get(18);
            YgSys_PerfectDetail_SetViewOCGPackList(fld_gim_get(13), lists[1], lists[0]);
#endif
            g->step = 4;
        }
        break;
    case 4:
        if (YgSys_PerfectDetail_Main()) {
            YgFade_FadeIn(1, 0xFF000000, 16);
            g->step = 5;
        }
        break;
    case 5:
        if (YgFade_IsFadeFinish()) {
            g->step = 2;
            fmsg_lock(0);
        }
        break;
    }
}

void fget_card_draw(void)
{
    FieldGetCard *c = &field_get.card;
    void *model;
    void *list;
    ModelDrawOpts opts;

    switch (field_get.step) {
    case 3:
    case 5:
        list = EhPckt_Open(5, 0);
        list = EhPckt_GuDisable(list, 1);
        YgFade_Draw(&list);
        EhPckt_Close(list);
    case 0:
    case 1:
    case 2:
        model = c->model;
        memset(&opts, 0, sizeof(opts));
        EhGum_MatrixMode(0);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_Perspective(0.383972466f, 1.7647059f, 5.0f, 400.0f);
        tgModel_SetUserCallBack(model, 0, fget_card_hook);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_LoadMatrix(&c->mtx);
        opts.a = 4;
        opts.b = 4;
        tgModel_Animate(model, 0);
        tgModel_Draw(model, &opts);
        EhGum_MatrixMode(2);
        EhGum_PopMatrix();
        EhGum_MatrixMode(0);
        EhGum_PopMatrix();
        break;
    case 4:
        YgSys_PerfectDetail_Draw();
        break;
    }
}

/* draw hook of the card model: renders the back (pass 0) or the face (pass 1) of the card into VRAM
   and maps it on the model */
int fget_card_hook(void **list, void *arg, int pass)
{
    FieldGet *g = &field_get;
    void *l = *list;

    if (pass != 0 && pass != 1)
        return 0;
    l = EhPckt_GuEnable(l, 9);
    l = EhPckt_GuEnable(l, 4);
    l = EhPckt_GuTexFunc(l, 3, 1);
    l = EhPckt_GuBlendFunc(l, 0, 2, 3, 0, 0);
    l = EhPckt_GuDisable(l, 1);
    l = EhPckt_GuAmbientColor(l, 0xFFFFFFFF);
    l = EhPckt_GuTexFlush(l);
    l = EhGe_StartRenderBuffer(l, 0x160000, -1, 0x80, 0x100, 3);
    if (pass == 0)
        l = YgSys_CardDetail_Raw_DrawCardBack(l, 0, 0);
    else
        l = YgSys_CardDetail_DrawSimpleFace(l, 0, 0, g->id);
    l = EhGe_FinishRenderBuffer(l);
    l = EhPckt_GuTexFlush(l);
    l = EhPckt_GuEnable(l, 9);
    l = EhPckt_GuTexMode(l, 3, 0, 0, 0);
    l = EhPckt_GuTexImage(l, 0, 0x80, 0x100, 0x80, (char *)sceGeEdramGetAddr() + 0x160000);
    l = EhPckt_GuTexFunc(l, 3, 0);
    l = EhPckt_GuTexWrap(l, 1, 1);
    l = dl_tex_offset(0.0f, 0.6015625f, l);
    l = dl_tex_scale(l, 0.84375f, -0.6015625f);
    *list = EhPckt_GuEnable(l, 1);
    return 1;
}
