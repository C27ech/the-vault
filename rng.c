#include "rng.h"

void rng_seed(Rng *rng, uint32_t seed)
{
    /* xorshift32 must never be seeded with zero. */
    rng->state = (seed == 0u) ? 0x9E3779B9u : seed;
}

uint32_t rng_next(Rng *rng)
{
    uint32_t x = rng->state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    rng->state = x;
    return x;
}

int rng_range(Rng *rng, int low, int high)
{
    if (high <= low)
    {
        return low;
    }

    return low + (int)(rng_next(rng) % (uint32_t)(high - low + 1));
}

int rng_chance(Rng *rng, int percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    if (percent >= 100)
    {
        return 1;
    }

    return (int)(rng_next(rng) % 100u) < percent;
}
