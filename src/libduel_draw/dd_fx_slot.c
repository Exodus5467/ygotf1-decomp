// @range 0x08838CDC-0x088395D4
// @rodata 0x088701F4-0x088707A4
/* Visual effects attached to a card model: four slots (dd_fx_table), the dispatcher that maps an effect
   id (13-376) to the task that draws it, and the two extra slots (+0xB0, +0xB4) for the special
   summon effects. */
#include "dd_fx.h"
#include "region.h"

void *tgModel_SetUserCallBack(void *m, int which, void *v);
void YgSys_SndStopSEOnly(void);

/* the effect tasks (start functions; the task's user data is the DdFxSlot) */
int dd_fx13_start(DdFxSlot *s, int a, int b);          /* 13-23 */
int dd_fx13_start_b(DdFxSlot *s, int a, int b);        /* 13-23 on a kind 19 owner */
int dd_fx27_start(DdFxSlot *s, int a, int b);              /* 27-31, 38-41, 54 */
int dd_fx32_start(DdFxSlot *s, int arg, int a, int b);     /* 32-37, 52-53 */
int dd_fx51_start(DdFxSlot *s, int a, int b);               /* 51, 55-62 */
int dd_fx42_start(DdFxSlot *s, int a, int b);               /* 42-50, 63-64, 71-77, 82 */
int dd_fx78_arg(DdFxOwner *o);
int dd_fx78_start(DdFxSlot *s, int arg, int a, int b);      /* 78-81 */
int dd_fx83_start(DdFxSlot *s, int arg, int a, int b);      /* 83-90, 118-128 */
int dd_fx_nsea_start(DdFxSlot *s, int a, int b);               /* 24-26, 100-101, 113-114 */
int dd_fx_lines_start(DdFxSlot *s, int a, int b);               /* 102-106 */
int dd_fx_flare_start(DdFxSlot *s, int a, int b);               /* 247-281 */
int dd_fx_hit_se_start(DdFxSlot *s, int a, int b);               /* 204-376 */
int dd_fx_glow_start(DdFxSlot *s, int a, int b);
int dd_fx_eyes_start(DdFxSlot *s, int a, int b);
int dd_fx_aura_start(DdFxSlot *s, int a, int b);
void dd_fx_fade_set(int a, int b);
int dd_fx_fade_cb(void **plist, int a, int layer, int b, int pass);                                   /* model hook of the kind 28 effects */
void dd_chr_flag_set(DdFxOwner *o, int v);                    /* sets o->+0x158 */
void dd_ryusen_set_alpha(int level, int flag);                    /* dims the field behind the effect */

void dd_fx_init(void)
{
    DdFxTable *const t = &dd_fx_table;

    memset(t, 0, sizeof(*t));
    t->slot[0].task = -1;
    t->slot[1].task = -1;
    t->slot[2].task = -1;
    t->slot[3].task = -1;
}

/* takes a free slot and records who asked for it */
static DdFxSlot *dd_fx_alloc(int type, int sub, int id, DdFxOwner *o)
{
    DdFxTable *t = &dd_fx_table;
    DdFxSlot *s;
    int i;

    for (i = 0; i < 4; i++) {
        s = &t->slot[i];
        if (s->task == -1) {
            s->param = 0;
            s->type = type;
            s->sub = sub;
            s->id = id;
            s->owner = o;
            return s;
        }
    }
    return 0;
}

/* starts effect `id` on `o` (one at a time per owner) and dims the field while it plays */
void dd_fx_start(DdFxOwner *o, int id)
{
    int type;
    int sub;
    DdFxTable *t = &dd_fx_table;
    DdFxSlot *s = 0;
    int ok = 1;
    int dim = ok;
    int level = 96;
    int arg;

    dd_pair_get(o, &type, &sub);
    if (o->fx != 0) {
        ok = 0;
    } else {
        switch (id) {
        case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
            s = dd_fx_alloc(type, sub, id, o);
            if (s == 0)
                break;
            if (type != 19)
                s->task = dd_fx13_start(s, 0, 0);
            else
                s->task = dd_fx13_start_b(s, 0, 0);
            break;
        case 27: case 28: case 29: case 30: case 31: case 38: case 39: case 40: case 41: case 54:
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx27_start(s, 0, 0);
            break;
        case 32: case 33: case 34: case 35: case 36: case 37: case 52: case 53:
            arg = t->arg0;
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx32_start(s, arg, 0, 0);
            break;
        case 51: case 55: case 56: case 57: case 58: case 59: case 60: case 61: case 62:
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx51_start(s, 0, 0);
            break;
        case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49: case 50: case 63: case 64:
        case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 82:
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx42_start(s, 0, 0);
            break;
        case 78: case 79: case 80: case 81:
            arg = dd_fx78_arg(o);
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx78_start(s, arg, 0, 0);
            break;
        case 83: case 84: case 85: case 86: case 87: case 88: case 89: case 90: case 118: case 119:
        case 120: case 121: case 122: case 123: case 124: case 125: case 126: case 127: case 128:
            arg = t->arg4;
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx83_start(s, arg, 0, 0);
            break;
        case 24: case 25: case 26: case 100: case 101: case 113: case 114:
            s = dd_fx_alloc(type, sub, id, o);
            if (s != 0)
                s->task = dd_fx_nsea_start(s, 0, 0);
            break;
        case 102: case 103: case 104: case 105: case 106:
            if (t->enable8 == 1) {
                s = dd_fx_alloc(type, sub, id, o);
                if (s != 0)
                    s->task = dd_fx_lines_start(s, 0, 0);
            } else {
                ok = 0;
                dim = 0;
            }
            break;
        case FXID(248): case FXID(249): case FXID(250): case FXID(251): case FXID(252): case FXID(254): case FXID(255): case FXID(256): case FXID(257): case FXID(258):
        case FXID(259): case FXID(260): case FXID(261): case FXID(262): case FXID(263): case FXID(264): case FXID(265): case FXID(267): case FXID(268): case FXID(269):
        case FXID(270): case FXID(271): case FXID(272): case FXID(273): case FXID(274): case FXID(275): case FXID(277): case FXID(278): case FXID(280): case FXID(281):
        case FXID(282):
            s = dd_fx_alloc(type, sub, id, o);
            dd_chr_flag_set(o, 0);
            if (type == 12)
                level = 0;
            if (s != 0)
                s->task = dd_fx_flare_start(s, 0, 0);
            break;
        case FXID(253): case FXID(279): case FXID(283): case FXID(284): case FXID(285): case FXID(287): case FXID(288): case FXID(289): case FXID(290): case FXID(333):
            dd_chr_flag_set(o, 0);
            ok = 0;
            dim = 0;
            break;
        case FXID(205): case FXID(206): case FXID(207): case FXID(208): case FXID(209): case FXID(210): case FXID(211): case FXID(212): case FXID(213): case FXID(214):
        case FXID(215): case FXID(216): case FXID(217): case FXID(218): case FXID(219): case FXID(220): case FXID(221): case FXID(222): case FXID(224): case FXID(225):
        case FXID(226): case FXID(227): case FXID(228): case FXID(229): case FXID(230): case FXID(231): case FXID(232): case FXID(233): case FXID(234): case FXID(235):
        case FXID(236): case FXID(237): case FXID(238): case FXID(239): case FXID(240): case FXID(241): case FXID(242): case FXID(243): case FXID(244): case FXID(245):
        case FXID(246): case FXID(247): case FXID(291): case FXID(292): case FXID(293): case FXID(294): case FXID(297): case FXID(298): case FXID(299): case FXID(300):
        case FXID(301): case FXID(302): case FXID(303): case FXID(304): case FXID(305): case FXID(306): case FXID(307): case FXID(308): case FXID(309): case FXID(311):
        case FXID(312): case FXID(313): case FXID(314): case FXID(315): case FXID(316): case FXID(317): case FXID(318): case FXID(319): case FXID(320): case FXID(321):
        case FXID(322): case FXID(323): case FXID(324): case FXID(325): case FXID(326): case FXID(327): case FXID(328): case FXID(329): case FXID(330): case FXID(331):
        case FXID(332): case FXID(334): case FXID(335): case FXID(336): case FXID(337): case FXID(338): case FXID(340): case FXID(341): case FXID(342): case FXID(343):
        case FXID(344): case FXID(345): case FXID(346): case FXID(347): case FXID(348): case FXID(349): case FXID(350): case FXID(351): case FXID(352): case FXID(354):
        case FXID(355): case FXID(356): case FXID(357): case FXID(358): case FXID(359): case FXID(360): case FXID(361): case FXID(362): case FXID(363): case FXID(364):
        case FXID(365): case FXID(366): case FXID(367): case FXID(368): case FXID(369): case FXID(370): case FXID(371): case FXID(372): case FXID(373): case FXID(374):
        case FXID(375): case FXID(376): case FXID(377):
            s = dd_fx_alloc(type, sub, id, o);
            dim = 0;
            if (s != 0)
                s->task = dd_fx_hit_se_start(s, 0, 0);
            break;
        default:
            ok = 0;
            dim = 0;
            break;
        }
    }
    if (ok == 1 && (s == 0 || s->task == -1))
        ok = 0;
    if (ok == 1)
        o->fx = s;
    if (dim == 0) {
        if (type == 18 && sub == 0)
            dim = 1;
        if (id >= 91 && id < 102 && id != 101 && id != 100)
            dim = 1;
    }
    if (dim == 1)
        dd_ryusen_set_alpha(level, 1);
    else
        dd_ryusen_set_alpha(255, 1);
}

void dd_fx_stop(DdFxOwner *o)
{
    DdFxSlot *s = o->fx;

    if (s != 0) {
        dd_task_kill(s->task);
        s->task = -1;
        o->fx = 0;
    }
}

/* the value arrives in the fifth argument register; the other three are not read */
void dd_fx_set_param(DdFxOwner *o, int a, int b, int c, int v)
{
    if (o->fx != 0)
        o->fx->param = v;
}

/* second slot: the summon effect of kind 18 (sub 0) owners and effect 250 of kind 12 owners */
void dd_fx2_start(DdFxOwner *o, int id)
{
    int type;
    int sub;
    DdFxSlot *s = 0;
    int ok = 1;

    if (o->fx2 != 0) {
        ok = 0;
    } else {
        dd_pair_get(o, &type, &sub);
        switch (type) {
        case 12:
            if (id == FXID(251)) {
                s = dd_fx_alloc(type, sub, id, o);
                if (s != 0)
                    s->task = dd_fx_eyes_start(s, 0, 0);
            } else {
                ok = 0;
            }
            break;
        case 18:
            if (sub == 0) {
                s = dd_fx_alloc(type, sub, id, o);
                if (s != 0)
                    s->task = dd_fx_glow_start(s, 0, 0);
            } else {
                ok = 0;
            }
            break;
        default:
            ok = 0;
            break;
        }
    }
    if (ok == 1 && (s == 0 || s->task == -1))
        ok = 0;
    if (ok == 1)
        o->fx2 = s;
}

void dd_fx2_stop(DdFxOwner *o)
{
    DdFxSlot *s = o->fx2;

    if (s != 0) {
        dd_task_kill(s->task);
        s->task = -1;
        o->fx2 = 0;
    }
}

void dd_fx2_set_param(DdFxOwner *o, int a, int b, int c, int v)
{
    if (o->fx2 != 0)
        o->fx2->param = v;
}

/* third slot: any owner; kind 28 owners also get a model hook for effects 100, 101, 113 and 114 */
void dd_fx3_start(DdFxOwner *o, int id)
{
    int type;
    int sub;
    DdFxSlot *s = 0;
    int ok = 1;

    dd_pair_get(o, &type, &sub);
    if (o->fx3 != 0) {
        ok = 0;
    } else {
        s = dd_fx_alloc(type, sub, id, o);
        if (s != 0)
            s->task = dd_fx_aura_start(s, 0, 0);
    }
    if (ok == 1 && (s == 0 || s->task == -1))
        ok = 0;
    if (ok == 1)
        o->fx3 = s;
    switch (type) {
    case 28:
        switch (id) {
        case 100:
            dd_fx_fade_set(71, 15);
            tgModel_SetUserCallBack(o->model, 1, dd_fx_fade_cb);
            break;
        case 101:
            dd_fx_fade_set(61, 15);
            tgModel_SetUserCallBack(o->model, 1, dd_fx_fade_cb);
            break;
        case 113: case 114:
            dd_fx_fade_set(1, 15);
            tgModel_SetUserCallBack(o->model, 1, dd_fx_fade_cb);
            break;
        default:
            tgModel_SetUserCallBack(o->model, 1, 0);
            break;
        }
        break;
    default:
        tgModel_SetUserCallBack(o->model, 1, 0);
        break;
    }
}

void dd_fx3_stop(DdFxOwner *o)
{
    DdFxSlot *s = o->fx3;

    if (s != 0) {
        YgSys_SndStopSEOnly();
        dd_task_kill(s->task);
        s->task = -1;
        o->fx3 = 0;
    }
}

void dd_fx3_set_param(DdFxOwner *o, int a, int b, int c, int v)
{
    if (o->fx3 != 0)
        o->fx3->param = v;
}
