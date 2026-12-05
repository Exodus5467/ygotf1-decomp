// @range 0x08822B0C-0x0882308C
// @rodata 0x088701B8-0x088701D8
/* Marks over the field zones (dd_fx_mark: selectable zones, unusable zones), refreshed from the cursor
   and from the duel's slot markers. */
#include "dd_field_ui.h"

typedef struct DdMarks {               /* 0x08C583B8, 0x180 */
    int task[2][16];                   /* +0x000 dd_fx_mark task, -1 none */
    int kind[2][16];                   /* +0x080 marker kind of the duel (7: zone unusable) */
    int layer[2][16];                  /* +0x100 2D layer, 0: 3D */
} DdMarks;

extern DdMarks dd_marks;

int dd_task_pause(int h);
DdCobj *dd_cobj_at(int player, int zone, int index);
#ifdef __MWERKS__
void dd_slot_xform(float *pos, float *rot, DdLoc at);
#else
void dd_slot_xform(float *pos, float *rot, DdPos at);
#define dd_slot_xform(pos, rot, at) dd_slot_xform(pos, rot, *(DdPos *)&(at)) /* port: the same 16 bits as DdPos */
#endif
float dd_stack_y(int n);
int dv_n_d(int side);
int dv_n_18(int side);
unsigned int dv_n_grave(int side);
unsigned int dv_n_f(int side);
int dv_zone_usable(int side, unsigned int z);
void dv_slot_markers(int side, int z, unsigned short (*out)[11]);
void func_08820A8C(float *out, float *rot, int back);
int dd_fx_mark_start(float s, int kind, float *pos, float *rot, int dur, void *term, void *arg);
#ifdef __MWERKS__
int dd_fx_mark_start_layer(float s, int layer, int kind, float *pos, float *rot, int dur, void *term, void *arg);
#else
int dd_fx_mark_start_layer(int layer, float s, int kind, float *pos, float *rot, int dur, void *term, void *arg);
#define dd_fx_mark_start_layer(s, layer, kind, pos, rot, dur, term, arg) dd_fx_mark_start_layer(layer, s, kind, pos, rot, dur, term, arg) /* port: argument order of the definition */
#endif
int func_08822E30(int player, int zone, int kind, int layer);
void func_08823068(int h);

/* clears the marks */
/* EU indexes the rows, JP/US walk a pointer */
#if VERSION >= VERSION_EU
#define MARK_ROW m->task[p]
#else
#define MARK_ROW t
#endif

void func_08822B0C(void)
{
#if VERSION >= VERSION_EU
    DdMarks *m = &dd_marks;
#else
    int *t = dd_marks.task[0];
#endif
    int p, i;

    memset(&dd_marks, 0, sizeof(DdMarks));
    for (p = 0; p < 2; p++) {
        for (i = 0; i < 16; i++)
            MARK_ROW[i] = -1;
#if VERSION < VERSION_EU
        t += 16;
#endif
    }
}

/* removes every mark */
void func_08822B90(void)
{
    int p;
    DdZone i;
#if VERSION >= VERSION_EU
    DdMarks *m = &dd_marks;
#else
    int *t = dd_marks.task[0];
#endif

    for (p = 0; p < 2; p++) {
        for (i = 0; i < 16; i++) {
            if (MARK_ROW[i] != -1) {
                dd_task_pause(MARK_ROW[i]);
                MARK_ROW[i] = -1;
                MARK_ROW[i + 32] = 0;
            }
        }
#if VERSION < VERSION_EU
        t += 16;
#endif
    }
}

/* per frame: one mark per zone that the duel marks (or that can't be used), except under the cursor */
void func_08822C2C(void)
{
#if VERSION >= VERSION_EU
    DdMarks *m = &dd_marks;
#else
    int *t = dd_marks.task[0];
#endif
    DdLoc cur;
    unsigned short mk[2][11];
#if VERSION < VERSION_EU
    unsigned short *row;
#endif
    int p;
    DdZone z;
    int kind;
    int layer;
    DdCobj *o;

    dd_cursor_get(&cur);
    dv_slot_markers(cur.player, cur.zone, mk);
#if VERSION >= VERSION_EU
#define row mk[p]
    for (p = 0; p < 2; p++) {
#else
    for (p = 0, row = mk[0]; p < 2; p++) {
#endif
        for (z = 0; z <= 10; z++) {
            kind = (unsigned char)row[z];
            layer = 0;
            if (kind != 0 && (o = dd_cobj_at(p, z, 0)) != 0 && o->t < o->dur)
                kind = 0;           /* the card is still moving */
            if (kind == 0 && dv_zone_usable(p, z) == 0) {
                kind = 7;
                layer = 3;
            }
            if (kind != 0 && (z != cur.zone || p != cur.player || (unsigned char)kind == 7)) {
#if VERSION >= VERSION_EU
                if (m->kind[p][z] != kind || m->layer[p][z] != layer) {
#else
                if ((MARK_ROW + 32)[z] != kind || (MARK_ROW + 64)[z] != layer) {
#endif
                    func_08823068(MARK_ROW[z]);
                    MARK_ROW[z] = -1;
                    MARK_ROW[z + 32] = 0;
                    MARK_ROW[z + 64] = 0;
                }
                if (MARK_ROW[z] == -1) {
                    MARK_ROW[z] = func_08822E30(p, z, kind, layer);
                    MARK_ROW[z + 32] = kind;
                    MARK_ROW[z + 64] = layer;
                }
            } else {
                if (MARK_ROW[z] != -1) {
                    func_08823068(MARK_ROW[z]);
                    MARK_ROW[z] = -1;
                    MARK_ROW[z + 32] = 0;
                    MARK_ROW[z + 64] = 0;
                }
            }
        }
#if VERSION >= VERSION_EU
#undef row
#else
        row += 11;
        t += 16;
#endif
    }
}

/* starts the mark of a zone; the piles are marked over their top card */
int func_08822E30(int player, int zone, int kind, int layer)
{
    DdLoc at = { player, zone };
    float pos[4] __attribute__((aligned(16)));
    float rot[4] __attribute__((aligned(16)));
    float rot2[4] __attribute__((aligned(16)));
    int fx;

    switch ((unsigned char)kind) {
    default: fx = 0; break;
    case 2: fx = 1; break;
    case 3: fx = 2; break;
    case 4: fx = 3; break;
    case 5: fx = 4; break;
    case 6: fx = 5; break;
    case 7: fx = 6; break;
    }
    dd_slot_xform(pos, rot, at);
    pos[1] += 0.01f;
    switch (at.zone) {
    case 14:
        pos[1] += dd_stack_y(dv_n_grave(at.player));
        break;
    case 13:
        pos[1] += dd_stack_y(dv_n_d(at.player));
        break;
    case 15:
        pos[1] += dd_stack_y(dv_n_f(at.player));
        break;
    case 12:
        pos[1] += dd_stack_y(dv_n_18(at.player));
        break;
    }
    func_08820A8C(rot2, rot, pos[2] < 0.0f);
    if (layer == 0)
        return dd_fx_mark_start(1.0f, fx, pos, rot2, -1, 0, 0);
    return dd_fx_mark_start_layer(1.0f, layer, fx, pos, rot2, -1, 0, 0);
}

/* stops a mark */
void func_08823068(int h)
{
    if (h != -1)
        dd_task_pause(h);
}
