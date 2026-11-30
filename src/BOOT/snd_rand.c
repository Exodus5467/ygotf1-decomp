// @range 0x08862C5C-0x08862D28
/* Sound library random generator (state is volatile: the original reloads it at every use) (shift-register pair), used for random sound variations. The
   SAS wrappers right after this file come from a different toolchain (sw ra,0(sp) prologue) and
   stay in asm. */

extern volatile unsigned int snd_RandBuf;     /* 0x08C1AFC0 */
extern volatile unsigned int snd_rng_a;     /* 0x08C1AFC4 */

unsigned int snd_rand(void);

void Sndi_RandSeed(unsigned int seed)
{
    snd_rng_a = seed;
    snd_RandBuf = seed;
}

unsigned int snd_rand(void)
{
    unsigned int t = (snd_rng_a << 31) | (snd_RandBuf >> 1);

    snd_rng_a += snd_rng_a + (snd_RandBuf & 1);
    t ^= snd_RandBuf << 12;
    return snd_RandBuf = t ^ (t >> 20);
}

/* 0..n-1 */
int Sndi_GetLimRand(int n)
{
    if (n < 2)
        return 0;
    return (unsigned int)(n * (unsigned short)snd_rand()) >> 16;
}
