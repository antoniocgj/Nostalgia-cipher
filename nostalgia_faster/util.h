#ifndef UTIL_H
#define UTIL_H

#include "define.h"

//get i-th bit of a dtype_t array (starting from 0)
//index 0 = leftmost  (independent of endianness)
uint8_t get_bit(dtype_t *array, uint32_t bit);


//get i-th bit of a dtype_t array of size NB_WORD with element of size WSIZE, from index NB_WORD-1
//index 0 = rightmost  
uint8_t get_bit_reversed(dtype_t *array, uint32_t bit);

//return the XOR of all bits in (32-bit) value
dtype_t xor_word_32(dtype_t value);

//compute hamming weight of a 32-bit value
uint32_t hw_32(uint32_t value);


#endif
