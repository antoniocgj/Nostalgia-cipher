#include "util.h"

//get i-th bit of a dtype_t array (starting from 0)
//index 0 = leftmost  (independent of endianness)
uint8_t get_bit(dtype_t *array, uint32_t bit){ 

	uint32_t target_word = bit/WSIZE;
	uint32_t target_bit_in_word = bit%WSIZE;

	return ((array[target_word])>>(WSIZE-1-target_bit_in_word))&1;

}


//get i-th bit of a dtype_t array of size NB_WORD with element of size WSIZE, from index NB_WORD-1
//index 0 = rightmost  
uint8_t get_bit_reversed(dtype_t *array, uint32_t bit){ 

	uint32_t target_word = (LFSR_SIZE - 1 - bit)/WSIZE;
	uint32_t target_bit_in_word = bit%WSIZE;

	return ((array[target_word])>>(target_bit_in_word))&1;

}


//return the XOR of all bits in (32-bit) value
dtype_t xor_word_32(dtype_t value){

	value ^= value>>16;
	value ^= value>>8;
	value ^= value>>4;
	value ^= value>>2;
	value ^= value>>1;
	
	return value&1;

}

//compute hamming weight of a 32-bit value
uint32_t hw_32(uint32_t value){

	value = value - ((value >> 1) & 0x55555555);
	value = (value & 0x33333333) + ((value >> 2) & 0x33333333); 
	value = (((value + (value >> 4)) & 0xF0F0F0F) * 0x1010101) >> 24;

	return value;

}


