// @range 0x08827F68-0x088282E4
// @data 0x08876508-0x0887653C
/* Sound cues of the effect scripts: play a sound effect (or stop/fade the music) once when the
   frame counter reaches a given frame, tracked by a bit of a flags word; a random hit sound and
   the speed tables of the duel animation setting. */
#include "dd_d3.h"

typedef struct DdRandSeed {            /* BOOT rand3_seeds entry, 12 bytes */
    unsigned int lcg;
    unsigned int b, c;
} DdRandSeed;

extern int gEhMath_nRandIndex;
extern DdRandSeed rand3_seeds[];

int YgSys_SndPlaySE(int id);
int YgSys_SndPlaySE_FadeIn(int id, int pan);
int YgSys_SndStop(int x);
int YgSys_SndStop_FadeOut(int x, int ms);
unsigned int YgSys_GetDuelActionSpeed(void);

int dd_cue_se(int id, int now, int at, unsigned int *flags, unsigned int bit)
{
    if (at < 0)
        return 0;
    if (((*flags & bit) ? 1 : 0) == 0 && now >= at) {
        *flags |= bit;
        return YgSys_SndPlaySE(id);
    }
    return 0;
}

int dd_cue_se_f(int id, float now, float at, unsigned int *flags, unsigned int bit)
{
    if (at < 0.0f)
        return 0;
    if (((*flags & bit) ? 1 : 0) == 0 && now >= at) {
        *flags |= bit;
        return YgSys_SndPlaySE(id);
    }
    return 0;
}

int dd_cue_se_at(int id, int now, int at, int frames, unsigned int *flags, unsigned int bit)
{
    if (at < 0)
        return 0;
    if (((*flags & bit) ? 1 : 0) == 0 && now >= at) {
        *flags |= bit;
        return YgSys_SndPlaySE_FadeIn(id, frames * 1000 / 30);
    }
    return 0;
}

int dd_cue_bgm_stop(int x, int now, int at, unsigned int *flags, unsigned int bit)
{
    if (at < 0)
        return 0;
    if (((*flags & bit) ? 1 : 0) == 0 && now >= at) {
        *flags |= bit;
        return YgSys_SndStop(x);
    }
    return 0;
}

int dd_cue_bgm_fade(int x, int now, int at, int frames, unsigned int *flags, unsigned int bit)
{
    if (at < 0)
        return 0;
    if (((*flags & bit) ? 1 : 0) == 0 && now >= at) {
        *flags |= bit;
        return YgSys_SndStop_FadeOut(x, frames * 1000 / 30);
    }
    return 0;
}

int dd_rand_hit_se(void)
{
    int ids[5] = { 0x623D, 0x623E, 0x623F, 0x6240, 0x6241 };
    DdRandSeed *r = &rand3_seeds[gEhMath_nRandIndex];

    r->lcg *= 0x41C64E6D;
    r->lcg += 0x3039;
    return ids[(int)(r->lcg >> 16 & 0x7FFF) % 5];
}

float dd_anim_speed(void)
{
    float speed[4] = { 0.5f, 1.0f, 2.0f, 3.0f };

    return speed[YgSys_GetDuelActionSpeed()];
}

int dd_anim_step(void)
{
    int step[4] = { 1, 1, 2, 2 };

    return step[YgSys_GetDuelActionSpeed()];
}
