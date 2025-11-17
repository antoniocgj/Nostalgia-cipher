#ifndef DEFINE_H
#define DEFINE_H

#include <stdint.h>
#include <string.h>


#define WSIZE 32 //architecture size in bits
//only supports 32 for now


//to support other architecture sizes (not yet done)
#if WSIZE==8
#define dtype_t uint8_t
#elif WSIZE==16
#define dtype_t uint16_t
#elif WSIZE==32
#define dtype_t uint32_t
#elif WSIZE==64
#define dtype_t uint64_t
#endif

#define LFSR_SIZE 1024  //size of the LFSR in bits
#define NB_WORD LFSR_SIZE/WSIZE //number of word for the LFSR

#define FILTER_SIZE 128 //size of the filter in bits
#define NB_WORD_FILTER FILTER_SIZE/WSIZE

#define FINAL_INDEX_F_FILTERED (uint32_t) FILTER_SIZE/3 //final indexing for the sum of the filter function

typedef struct{

	dtype_t lfsr_state[NB_WORD]; //big endian
	dtype_t filter_state[NB_WORD_FILTER];

}filtered_lfsr_t;



#endif
