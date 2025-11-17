#ifndef ROFL_H
#define ROFL_H

#include "util.h"

//initialize and return lfsr with seed and polynomial
filtered_lfsr_t init_filtered_lfsr(dtype_t seed[NB_WORD]);

//one cycle of filtered lfsr, return the output bit
dtype_t update_filtered_lfsr(filtered_lfsr_t* filtered_lfsr);

#endif


