#ifndef PCG_H
#define PCG_H

// *Really* minimal PCG32 code / (c) 2014 M.E. O'Neill / pcg-random.org
// Licensed under Apache License 2.0 (NO WARRANTY, etc. see website)

#include <stdint.h>

typedef struct {
  uint64_t state;
  uint64_t inc;
} pcg32_random_t;

// Seed the rng with a seed and starting sequence
void pcg32_srandom_r(pcg32_random_t *rng, uint64_t initstate, uint64_t initseq);
// Get a uniform random 32 bit unsigned int
uint32_t pcg32_random_r(pcg32_random_t *rng);
// Get a uniform random 32 bit unsigned int between [0,bound). This function
// uses rejection sampling.
uint32_t pcg32_boundedrand_r(pcg32_random_t *rng, uint32_t bound);

#endif
