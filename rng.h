#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/* Small deterministic PRNG. The state is passed explicitly instead of using
 * the global rand(), so world generation and combat rolls can be reproduced
 * exactly in the unit tests. */
typedef struct
{
    uint32_t state;
} Rng;

void rng_seed(Rng *rng, uint32_t seed);
uint32_t rng_next(Rng *rng);

/* Inclusive bounds. Returns low if high <= low. */
int rng_range(Rng *rng, int low, int high);

/* Returns 1 with the given probability (0-100), otherwise 0. */
int rng_chance(Rng *rng, int percent);

#endif
