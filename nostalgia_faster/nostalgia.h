#ifndef NOSTALGIA_H
#define NOSTALGIA_H

#include "util.h"

//initialize and return lfsr with seed and polynomial
filtered_lfsr_t init_filtered_lfsr(dtype_t seed[NB_WORD]);

//one cycle of filtered lfsr, return the output bit
dtype_t update_filtered_lfsr(filtered_lfsr_t* filtered_lfsr);


filtered_lfsr_buffer_t init_filtered_lfsr_buff(dtype_t seed[NB_WORD]);

void update_lfsr_buff(filtered_lfsr_buffer_t *filtered_lfsr );

dtype_t update_lfsr_test(filtered_lfsr_t *filtered_lfsr );

uint8_t update_filtered_lfsr_buff(filtered_lfsr_buffer_t* filtered_lfsr);
#endif


