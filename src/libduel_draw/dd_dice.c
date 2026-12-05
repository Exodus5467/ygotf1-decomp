// @range 0x0882A94C-0x0882BF00
// @data 0x088769F0-0x08876A68
// @rodata 0x088701D8-0x088701F4
/* Coin and die windows: the coin or die model rendered into a 128x128 VRAM texture with two
   rotating lights and drawn as a sprite; the window where the player picks die faces (one or
   more, with their dice shown above) and the OK button window below it. */
#include "dd_d3.h"

typedef struct DdCamera {              /* BOOT camera, 0xC0 */
    FxVec4 pos, target, up;
    unsigned char rest[0x90];
} DdCamera;

typedef struct DdDiceLight {               /* BOOT light, 0x3C */
    int type;
    unsigned int ambient, diffuse, specular;
    float pos[3];
    float dir[3];
    float spot[2];
    float att[3];
} DdDiceLight;

typedef struct DdModelDraw {           /* BOOT tgModel_Draw options, 0x34 */
    int layer[2];
    int pad08[8];
    signed char front : 1;             /* +0x28 */
    signed char pad28 : 7;
    unsigned char pad29[7];
    void *user;
} DdModelDraw;

typedef struct DdDice {                /* 0x08C5A9D8, 0x14C */
    MenuWidget *menu;                  /* +0x000 face list */
    MenuWidget ok;                     /* +0x004 OK button */
    int state;                         /* +0x124 0 picking, 1 on OK, 2 done */
    int picked[6];                     /* +0x128 faces picked (1..6) */
    int n_picked;                      /* +0x140 */
    int max;                           /* +0x144 */
    unsigned int allowed;              /* +0x148 bit per face (bit 1 = face 1) */
} DdDice;

extern DdDice dd_dice;

typedef struct DdVec3f {
    float x, y, z;
} DdVec3f;

unsigned int *EhGe_StartRenderBuffer(unsigned int *list, int base, unsigned int fbp, int w, int h, int psm);
unsigned int *EhGe_FinishRenderBuffer(unsigned int *list);
unsigned int *EhPckt_GuOffset(unsigned int *list, int x, int y);
unsigned int *EhPckt_GuViewport(unsigned int *list, int cx, int cy, int w, int h);
unsigned int *EhPckt_GuClearColor(unsigned int *list, unsigned int color);
unsigned int *EhPckt_GuClearDepth(unsigned int *list, unsigned int s);
unsigned int *EhPckt_GuClearStencil(unsigned int *list, unsigned int z);
unsigned int *EhPckt_GuClear(unsigned int *list, unsigned int flags);
unsigned int *EhPckt_GuTexMode(unsigned int *list, int psm, int maxmips, int a2, int swizzle);
unsigned int *EhPckt_GuTexImage(unsigned int *list, int mip, int w, int h, int tbw, void *addr);
int EhPckt_GetCurType(void);
void EhGum_MatrixMode(int mode);
void EhGum_PushMatrix(void);
void EhGum_PopMatrix(void);
void EhGum_LoadIdentity(void);
void EhGum_Ortho(float left, float right, float bottom, float top, float near, float far);
void EhGum_Scale(float *v);
void EhGum_RotateX(float a);
void EhGum_RotateY(float a);
DdCamera *tgCamera_GetCamera(void);
void tgCamera_SetParams(FxVec4 *pos, FxVec4 *target, FxVec4 *up);
void tgCamera_SetCurMatrix(void);
unsigned int *EhGe_GetInfo(void);
float sceVfpuScalarCos(float x);
float sceVfpuScalarSin(float x);
float *sceVfpuVector3Normalize(float *out, float *v);
unsigned int *tgLight_EnableLighting(unsigned int *list);
unsigned int *tgLight_DisableLighting(unsigned int *list);
unsigned int *tgLight_Ambient(unsigned int *list, unsigned int color);
unsigned int *tgLight_Set(unsigned int *list, int n, DdDiceLight *l);
unsigned int *tgLight_Enable(unsigned int *list, int n);
void tgModel_Animate(void *m, float *dt);
void tgModel_Draw(void *m, DdModelDraw *c);
void *dd_model_get(int id);           /* model of the duel resources */
void *sceGeEdramGetAddr(void);
void *EhGimPckt_SetTextureSimple(void *list, void *gim);
unsigned int *EhPckt_GuSpriteMode(unsigned int *list, int tw, int th, int w, int h);
unsigned int *EhPckt_GuDrawSprite(unsigned int *list, int x, int y, int z, int u, int v, int flip_uv, int flip_xy);
unsigned short *DIALOG_GetDialogText(int i);
int YgSys_SndPlaySE(int id);
void func_08825824(int a, int b, int c, void *setup);
void dd_mode_push(int a);
void dd_mode_set_flag(int a);
void func_088259FC(void *fn);
void func_08825A08(void *fn);
int func_08825728(void);
void func_08825B9C(MenuWidget *w);
void *dd_text(int a);
int dv_w624_set(unsigned int mask);

/* x * k with the literal k as the second operand of mul.s */
static inline float dd_dice_mul(float x, float k) { return x * k; }

unsigned int *dd_coin_tex(float scale, unsigned int *list, int x, int y, int w, int h, int back)
{


    list = EhGe_StartRenderBuffer(list, 0x160000, 0xFFFFFFFF, 128, 128, 3);
    list = EhPckt_GuOffset(list, 0x7C0, 0x7C0);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 128, 128);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuClearColor(list, 0x6000);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Ortho(-64.0f, 64.0f, -64.0f, 64.0f, -100.0f, 100.0f);
    {
        DdVec3f s = { scale, scale, scale };
        DdCamera saved;
        DdDiceLight l1;
        DdDiceLight l0;
        DdModelDraw md;
        void *model;
        EhGum_Scale(&s.x);
        {
            FxVec4 eye = { 0.0f, 0.0f, -1.0f, 0.0f };
            FxVec4 at = { 0 };
            FxVec4 up = { 0.0f, 1.0f, 0.0f, 0.0f };
            saved = *tgCamera_GetCamera();
            tgCamera_SetParams(&eye, &at, &up);
        }
        EhGum_MatrixMode(1);
        tgCamera_SetCurMatrix();
        scale = (float)*EhGe_GetInfo() / 20.0f;     /* now the light angle */
        l0.ambient = 0xFF000000;
        l0.specular = 0xFF000000;
        l0.diffuse = 0xFF808080;
        l0.type = 0;           /* directional: the other fields stay as they are */
        {
            DdVec3f d = { sceVfpuScalarCos(scale), sceVfpuScalarSin(scale), -1.0f };
            *(DdVec3f *)l0.pos = d;
        }
        sceVfpuVector3Normalize(l0.pos, l0.pos);
        scale *= 1.25f;
        l1.ambient = 0xFF000000;
        l1.specular = 0xFF000000;
        l1.diffuse = 0xFF808080;
        l1.type = 0;           /* directional: the other fields stay as they are */
        {
            DdVec3f d = { sceVfpuScalarCos(scale), sceVfpuScalarSin(scale), -1.0f };
            *(DdVec3f *)l1.pos = d;
        }
        sceVfpuVector3Normalize(l1.pos, l1.pos);
        list = tgLight_EnableLighting(list);
        list = tgLight_Ambient(list, 0xFF101010);
        list = tgLight_Set(list, 0, &l0);
        list = tgLight_Set(list, 1, &l1);
        list = tgLight_Enable(list, 0);
        list = tgLight_Enable(list, 1);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        if (back)
            EhGum_RotateY(3.1415927f);
        EhGum_RotateY(dd_dice_mul(sceVfpuScalarCos((float)*EhGe_GetInfo() / 30.0f), 0.15707964f));
        EhGum_RotateX(dd_dice_mul(sceVfpuScalarSin((float)*EhGe_GetInfo() / 30.0f), 0.15707964f));


        memset(&md, 0, sizeof(md));
        md.layer[0] = EhPckt_GetCurType();
        md.layer[1] = md.layer[0];
        md.front = 1;
        EhPckt_Close(list);
        model = dd_model_get(0x10021);
        if (model != 0) {
            tgModel_Animate(model, 0);
            tgModel_Draw(model, &md);
        }
        list = EhPckt_Open(md.layer[0], 0);
        tgCamera_SetParams(&saved.pos, &saved.target, &saved.up);
        list = tgLight_DisableLighting(list);
        EhGum_MatrixMode(2);
        EhGum_PopMatrix();
        EhGum_MatrixMode(0);
        EhGum_PopMatrix();
        list = EhGe_FinishRenderBuffer(list);
        list = EhPckt_GuOffset(list, 0x710, 0x778);
        list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
        list = EhPckt_GuTexImage(list, 0, 128, 128, 128, (unsigned char *)sceGeEdramGetAddr() + 0x160000);
        list = EhPckt_GuTexFunc(list, 3, 1);
        list = EhPckt_GuTexWrap(list, 0, 0);
        list = dl_tex_offset(list, 0.0f, 0.0f);
        list = dl_tex_scale(list, 1.0f, 1.0f);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuDisable(list, 1);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuSpriteMode(list, w, h, w, h);
        list = EhPckt_GuDrawSprite(list, x, y, 0, (128 - w) / 2, (128 - h) / 2, 0, 0);
        return EhPckt_GuEnable(list, 1);
    }
}

unsigned int *dd_die_tex(unsigned int *list, int x, int y, int w, int h, int face, float scale)
{


    list = EhGe_StartRenderBuffer(list, 0x160000, 0xFFFFFFFF, 128, 128, 3);
    list = EhPckt_GuOffset(list, 0x7C0, 0x7C0);
    list = EhPckt_GuViewport(list, 0x800, 0x800, 128, 128);
    list = EhPckt_GuEnable(list, 1);
    list = EhPckt_GuClearColor(list, 0x6000);
    list = EhPckt_GuClearDepth(list, 0);
    list = EhPckt_GuClearStencil(list, 0);
    list = EhPckt_GuClear(list, 0x17);
    EhGum_MatrixMode(0);
    EhGum_PushMatrix();
    EhGum_LoadIdentity();
    EhGum_Ortho(-64.0f, 64.0f, -64.0f, 64.0f, -100.0f, 100.0f);
    {
        DdVec3f s = { scale, scale, scale };
        DdCamera saved;
        DdDiceLight l1;
        DdDiceLight l0;
        DdModelDraw md;
        void *model;
        EhGum_Scale(&s.x);
        {
            FxVec4 eye = { 0.0f, 0.0f, -1.0f, 0.0f };
            FxVec4 at = { 0 };
            FxVec4 up = { 0.0f, 1.0f, 0.0f, 0.0f };
            saved = *tgCamera_GetCamera();
            tgCamera_SetParams(&eye, &at, &up);
        }
        EhGum_MatrixMode(1);
        tgCamera_SetCurMatrix();
        scale = (float)*EhGe_GetInfo() / 20.0f;     /* now the light angle */
        l0.ambient = 0xFF000000;
        l0.specular = 0xFF000000;
        l0.diffuse = 0xFF808080;
        l0.type = 0;           /* directional: the other fields stay as they are */
        {
            DdVec3f d = { sceVfpuScalarCos(scale), sceVfpuScalarSin(scale), -1.0f };
            *(DdVec3f *)l0.pos = d;
        }
        sceVfpuVector3Normalize(l0.pos, l0.pos);
        scale *= 1.25f;
        l1.ambient = 0xFF000000;
        l1.specular = 0xFF000000;
        l1.diffuse = 0xFF808080;
        l1.type = 0;           /* directional: the other fields stay as they are */
        {
            DdVec3f d = { sceVfpuScalarCos(scale), sceVfpuScalarSin(scale), -1.0f };
            *(DdVec3f *)l1.pos = d;
        }
        sceVfpuVector3Normalize(l1.pos, l1.pos);
        list = tgLight_EnableLighting(list);
        list = tgLight_Ambient(list, 0xFF101010);
        list = tgLight_Set(list, 0, &l0);
        list = tgLight_Set(list, 1, &l1);
        list = tgLight_Enable(list, 0);
        list = tgLight_Enable(list, 1);
        EhGum_MatrixMode(2);
        EhGum_PushMatrix();
        EhGum_LoadIdentity();
        EhGum_RotateY(dd_dice_mul(sceVfpuScalarCos((float)*EhGe_GetInfo() / 30.0f), 0.15707964f));
        EhGum_RotateX(dd_dice_mul(sceVfpuScalarSin((float)*EhGe_GetInfo() / 30.0f), 0.15707964f));
        switch (face) {             /* turn the face up */
        case 0:
        case 5:
            break;
        case 1:
            EhGum_RotateX(4.712389f);
            break;
        case 2:
            EhGum_RotateY(3.1415927f);
            break;
        case 3:
            EhGum_RotateY(1.5707964f);
            break;
        case 4:
            EhGum_RotateY(4.712389f);
            break;
        case 6:
            EhGum_RotateX(1.5707964f);
            EhGum_RotateY(1.5707964f);
            break;
        }

        memset(&md, 0, sizeof(md));
        md.layer[0] = EhPckt_GetCurType();
        md.layer[1] = md.layer[0];
        md.front = 1;
        EhPckt_Close(list);
        model = dd_model_get(0x10026);
        if (model != 0) {
            tgModel_Animate(model, 0);
            tgModel_Draw(model, &md);
        }
        list = EhPckt_Open(md.layer[0], 0);
        tgCamera_SetParams(&saved.pos, &saved.target, &saved.up);
        list = tgLight_DisableLighting(list);
        EhGum_MatrixMode(2);
        EhGum_PopMatrix();
        EhGum_MatrixMode(0);
        EhGum_PopMatrix();
        list = EhGe_FinishRenderBuffer(list);
        list = EhPckt_GuOffset(list, 0x710, 0x778);
        list = EhPckt_GuViewport(list, 0x800, 0x800, 480, 272);
        list = EhPckt_GuEnable(list, 9);
        list = EhPckt_GuTexMode(list, 3, 0, 0, 0);
        list = EhPckt_GuTexImage(list, 0, 128, 128, 128, (unsigned char *)sceGeEdramGetAddr() + 0x160000);
        list = EhPckt_GuTexFunc(list, 3, 1);
        list = EhPckt_GuTexWrap(list, 0, 0);
        list = dl_tex_offset(list, 0.0f, 0.0f);
        list = dl_tex_scale(list, 1.0f, 1.0f);
        list = EhPckt_GuTexFilter(list, 0, 0);
        list = EhPckt_GuEnable(list, 4);
        list = EhPckt_GuBlendFunc(list, 0, 2, 3, 0, 0);
        list = EhPckt_GuDisable(list, 1);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuSpriteMode(list, w, h, w, h);
        list = EhPckt_GuDrawSprite(list, x, y, 0, (128 - w) / 2, (128 - h) / 2, 0, 0);
        return EhPckt_GuEnable(list, 1);
    }
}

void dd_dice_setup(MenuWidget *w, int init);
void dd_dice_mask(void);
int dd_dice_update(void);
void dd_dice_ok_open(void);
void dd_dice_ok_reset(void);
int dd_dice_ok_update(void);
unsigned int *dd_dice_ok_draw(unsigned int *list, int x, int y);
unsigned int *dd_dice_draw(unsigned int *list, int x, int y);
unsigned int *dd_die_tex(unsigned int *list, int x, int y, int w, int h, int face, float scale);

void dd_dice_open(int a, int max, unsigned int allowed)
{
    memset(&dd_dice, 0, sizeof(dd_dice));
    dd_dice.n_picked = 0;
    dd_dice.max = max;
    dd_dice.allowed = allowed;
    func_08825824(0, a, 0x30, dd_dice_setup);
    dd_mode_push(4);
    dd_mode_set_flag(0x31);
    func_088259FC(dd_dice_mask);
    func_08825A08(dd_dice_update);
    YgSys_SndPlaySE(0x621A);
}

void dd_dice_setup(MenuWidget *w, int init)
{
    DdDice *d = &dd_dice;

    if (init == 0)
        return;
    d->menu = w;
    w->keep_open = 1;
    w->cancel_blocked = 0;
    w->skip_disabled = 1;
    w->disabled = ~(d->allowed >> 1);
    w->count = 6;
    w->rows = 1;
    w->item_w = 100;
    w->item_h = 140;
    w->draw_all = (MenuDrawRectFn)dd_dice_draw;
}

void dd_dice_mask(void)
{
    DdDice *d = &dd_dice;
    unsigned int m = 0;
    int i;

    for (i = 0; i < d->n_picked; i++)
        m |= 1 << d->picked[i];
    dv_w624_set(m);
}

int dd_dice_update(void)
{
    MenuWidget *w = dd_dice.menu;
    DdDice *d = &dd_dice;
    int r;

    switch (dd_dice.state) {
    case 0:
        r = YgSelWnd_Cont(w);
        if (r >= 0 && d->n_picked < d->max) {
            d->picked[d->n_picked] = r + 1;
            d->n_picked++;
            w->disabled |= 1 << r;
            w->cancelled = w->accepted = 0;
            if (d->n_picked >= d->max) {
                dd_dice_ok_open();
                d->state = 1;
            }
        } else if (r == -2) {
            if (d->n_picked > 0) {
                d->n_picked--;
                w->disabled &= ~(1 << (d->picked[d->n_picked] - 1));
            }
            w->cancelled = w->accepted = 0;
        }
        break;
    case 1:
        r = dd_dice_ok_update();
        if (r == 2) {
            dd_dice_ok_reset();
            YgSelWnd_ReqestCloseAnim(w);
            d->state = 2;
        } else if (r == 3 || r == -2) {
            dd_dice_ok_reset();
            d->n_picked--;
            w->disabled &= ~(1 << (d->picked[d->n_picked] - 1));
            d->state = 0;
        }
        break;
    case 2:
        YgSelWnd_Cont(w);
        break;
    }
    return !func_08825728();
}

#if VERSION >= VERSION_EU
unsigned int *dd_dice_draw(unsigned int *list, int x, int y)
{
    DdDice *d = &dd_dice;
    MenuWidget *w = dd_dice.menu;
    int i;
    int inner = w->def.w - w->def.pad_l - w->def.pad_r - 9;
    int cx = x + (inner - dd_dice.n_picked * 40) / 2;
    unsigned short face;
    int px;

    for (i = 0; i < d->n_picked; i++)
        list = dd_die_tex(list, cx + i * 40, y, 40, 40, d->picked[i], 0.7f);
    if (d->state == 0) {
        face = w->scroll + w->cursor;
        px = x + (inner - 100) / 2;
        list = EhPckt_GuTexFunc(list, 0, 0);
        list = YgSelWnd_DrawSelectCsr(list, w, px + 4, y + 44, 92, 92);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 1);
        list = dd_die_tex(list, px, y + 40, 100, 100, face + 1, 1.5f);
        list = EhPckt_GuDisable(list, 1);
        list = EhGimPckt_SetTextureSimple(list, w->icon_gim);
        list = YgSelWnd_DrawScrollTriangle(list, px, y + 88, 2);
        list = YgSelWnd_DrawScrollTriangle(list, px + 100, y + 88, 3);
        list = EhPckt_GuEnable(list, 1);
    }
    if (d->state == 1)
        list = dd_dice_ok_draw(list, x + inner / 2, y + 60);
    return list;
}
#else
unsigned int *dd_dice_draw(unsigned int *list, int x, int y)
{
    DdDice *d = &dd_dice;
    MenuWidget *w = dd_dice.menu;
    int i;
    int inner = w->def.w - w->def.pad_l - w->def.pad_r - 9;
    int x0 = x;
    int cx = x + (inner - dd_dice.n_picked * 40) / 2;
    unsigned short face;

    for (i = 0; i < d->n_picked; cx += 40, i++)
        list = dd_die_tex(list, cx, y, 40, 40, d->picked[i], 0.7f);
    if (d->state == 0) {
        face = w->scroll + w->cursor;
        x += (inner - 100) / 2;
        list = EhPckt_GuTexFunc(list, 0, 0);
        list = YgSelWnd_DrawSelectCsr(list, w, x + 4, y + 44, 92, 92);
        list = EhPckt_GuAmbientColor(list, 0xFFFFFFFF);
        list = EhPckt_GuTexFilter(list, 0, 1);
        list = dd_die_tex(list, x, y + 40, 100, 100, face + 1, 1.5f);
        list = EhPckt_GuDisable(list, 1);
        list = EhGimPckt_SetTextureSimple(list, w->icon_gim);
        list = YgSelWnd_DrawScrollTriangle(list, x, y + 88, 2);
        list = YgSelWnd_DrawScrollTriangle(list, x + 100, y + 88, 3);
        list = EhPckt_GuEnable(list, 1);
    }
    if (d->state == 1)
        list = dd_dice_ok_draw(list, x0 + inner / 2, y + 60);
    return list;
}
#endif

void dd_dice_ok_open(void)
{
    MenuWidget *w = &dd_dice.ok;

    func_08825B9C(w);
    w->def.title = DIALOG_GetDialogText(590);
    w->def.text = dd_text(32);
    w->def.pad_l = 20;
    w->def.pad_r = 20;
    w->def.pad_t = 10;
    w->def.pad_b = 10;
    w->def.w = 0;
    w->cancel_blocked = 0;
    w->cancel_resets = 1;
    w->initial = 3;
    w->buttons = 3;
    YgSelWnd_Init(w);
}

void dd_dice_ok_reset(void)
{
    YgSelWnd_Term(&dd_dice.ok);
}

int dd_dice_ok_update(void)
{
    return YgSelWnd_Cont(&dd_dice.ok);
}

unsigned int *dd_dice_ok_draw(unsigned int *list, int x, int y)
{
    MenuWidget *w = &dd_dice.ok;

    w->def.x = x - w->def.w / 2;
    w->def.y = y;
    menu_draw((void **)&list, w);
    return list;
}
