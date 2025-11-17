#include "nostalgia.h"

#include "stdio.h"

//list of the taps
uint32_t taps[FILTER_SIZE] = {0,2,5,9,10,15,17,20,24,25,28,32,36,40,41,51,58,62,66,77,79,83,99,100,104,124,129,131,137,160,177,178,193,194,197,200,201,216,218,228,230,238,240,250,281,298,307,316,324,328,335,342,347,350,361,375,377,378,379,381,387,390,397,430,440,456,457,469,476,484,501,531,535,536,541,557,565,566,568,569,575,581,603,608,609,624,638,639,647,651,661,681,696,697,699,700,701,702,710,712,726,752,759,769,780,781,791,792,808,813,814,827,857,866,874,893,899,932,956,961,963,964,975,976,997,1000,1014,1021};

//initialize and return lfsr with seed and polynomial
filtered_lfsr_t init_filtered_lfsr(dtype_t seed[NB_WORD]){ 

	filtered_lfsr_t filtered_lfsr;
	
	memcpy(filtered_lfsr.lfsr_state, seed, NB_WORD*sizeof(dtype_t));
	
	return filtered_lfsr;
}


//one cycle of lfsr update
void update_lfsr(filtered_lfsr_t *filtered_lfsr ){

	int i;

	//apply the feedback polynomial of the 1024 bits LFSR: 1+x5+x18+x1023+x1024
	dtype_t new_bit=  filtered_lfsr->lfsr_state[0]>>(WSIZE-1);
	new_bit ^= xor_word_32( filtered_lfsr->lfsr_state[ NB_WORD-1 ] & 0x00040021);

	//update lfsr with the shifting on the "right"
	for(i=31; i > 0 ;i--){
		filtered_lfsr->lfsr_state[i] = filtered_lfsr->lfsr_state[i]>>1 ^ ((filtered_lfsr->lfsr_state[i-1])<<(WSIZE-1)) ;
	}
	filtered_lfsr->lfsr_state[0] = filtered_lfsr->lfsr_state[0]>>1 ^ (new_bit<<(WSIZE-1)) ;
	 
}



//get the filter state from the LFSR
void get_filter_state( filtered_lfsr_t* filtered_lfsr){

	int i;
	int cur_word_in_filter,cur_bit_in_filter;
		
	memset(filtered_lfsr->filter_state, 0, NB_WORD_FILTER*sizeof(dtype_t));	
		
	for (i = 0; i < FILTER_SIZE ; i++){
		cur_word_in_filter = i/WSIZE;
		cur_bit_in_filter = i%WSIZE;
	
		filtered_lfsr->filter_state[cur_word_in_filter] |= get_bit_reversed(filtered_lfsr->lfsr_state,taps[i])<<(WSIZE-1-cur_bit_in_filter);
	}
	
	
}

//return the Hamming weight of the filter state
uint32_t get_hw_filter(filtered_lfsr_t* filtered_lfsr){

	dtype_t hw=0;
	int i;
	
	for (i = 0; i < NB_WORD_FILTER ;i++){
		hw += hw_32(filtered_lfsr->filter_state[i]);
	}
	
	return hw;
}

//compute the Hamming weight of the filter state, then apply the filter function. return the output bit
dtype_t apply_function_filter(filtered_lfsr_t* filtered_lfsr){

	//get the hamming weight of the filter state, minus one to correct the indexes
	uint32_t filter_hw = (get_hw_filter(filtered_lfsr)-1)%FILTER_SIZE;
	
	dtype_t ret= get_bit(filtered_lfsr->filter_state, filter_hw);
	
	uint32_t i;
	

	for (i = 1; i <= FINAL_INDEX_F_FILTERED ; i++){
		ret ^= get_bit(filtered_lfsr->filter_state, (filter_hw-i)%FILTER_SIZE) & get_bit(filtered_lfsr->filter_state, (filter_hw+ 2*i-1)%FILTER_SIZE );
	} 
	
	return ret;

}





//one cycle of filtered lfsr, return the output bit
dtype_t update_filtered_lfsr(filtered_lfsr_t* filtered_lfsr){

	//extract the filter state from the LFSR state
	get_filter_state(filtered_lfsr);
	
	//apply the filter function
	dtype_t ret = apply_function_filter(filtered_lfsr);
	
	//update the LFSR
	update_lfsr(filtered_lfsr);
	
	return ret;
}



///////////


///////////


//initialize and return lfsr with seed and polynomial
filtered_lfsr_buffer_t init_filtered_lfsr_buff(dtype_t seed[NB_WORD]){ 

	filtered_lfsr_buffer_t filtered_lfsr;
	
	int i;
	
	for(i=0; i < LFSR_SIZE ; i++){
		//filtered_lfsr.lfsr_state[i] = (uint8_t) get_bit(seed,i);
		filtered_lfsr.lfsr_state[i] = (uint8_t) get_bit_reversed(seed,i);
	}
	
	filtered_lfsr.cursor = 0;
	
	return filtered_lfsr;
}


//reset lfsr cursor at position 0
void reset_lfsr_cursor(filtered_lfsr_buffer_t *filtered_lfsr ){

	int i;
	
	//recopy lfsr at cursor position 0
	for (i = 0 ; i < LFSR_SIZE ; i++){
		filtered_lfsr->lfsr_state[i] = filtered_lfsr->lfsr_state[filtered_lfsr->cursor+i];
	}

	filtered_lfsr->cursor = 0;
}


//one cycle of lfsr update
void update_lfsr_buff(filtered_lfsr_buffer_t *filtered_lfsr ){

	int i;

	//apply the feedback polynomial of the 1024 bits LFSR: 1+x5+x18+x1023+x1024
	uint8_t new_bit = filtered_lfsr->lfsr_state[filtered_lfsr->cursor]; //x0
	new_bit ^= filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 5]; //x5
	new_bit ^= filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 18]; //x18
	new_bit ^= filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 1023]; //x1023	
	
	
	//printf("%d", filtered_lfsr->lfsr_state[filtered_lfsr->cursor]);
	//printf(" %d", filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 5]);
	//printf(" %d", filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 18]);
	//printf(" %d\n", filtered_lfsr->lfsr_state[filtered_lfsr->cursor + 1023]);
	
	if ( ((filtered_lfsr->cursor) +1)==ADD_BUFF_SIZE){
		reset_lfsr_cursor(filtered_lfsr);
	}
	
	filtered_lfsr->lfsr_state[filtered_lfsr->cursor+LFSR_SIZE] = new_bit;
	filtered_lfsr->cursor +=1;
	

}


//get the filter state from the LFSR and return HW of filter, and apply filter function/
//return the output bit
uint8_t apply_filter_function_from_lfsr_buff(filtered_lfsr_buffer_t* filtered_lfsr){

	int i;
	uint32_t hw = 0;
	uint8_t ret;
	
	//printf("cursor = %d\n",filtered_lfsr->cursor);
	
	for (i = 0; i < FILTER_SIZE ; i++){
		filtered_lfsr->filter_state[i] = filtered_lfsr->lfsr_state[ filtered_lfsr->cursor + taps[i] ];
		hw+= filtered_lfsr->filter_state[i];
	}
	
	

	hw = (hw-1)%FILTER_SIZE;

	
	ret = filtered_lfsr->filter_state[hw];
	
	for (i = 1; i <= FINAL_INDEX_F_FILTERED ; i++){
		ret ^= filtered_lfsr->filter_state[(hw-i)%FILTER_SIZE] & filtered_lfsr->filter_state[(hw+2*i-1)%FILTER_SIZE];
	}
	
	return ret;
}



//get the filter state from the LFSR and return HW of filter, and apply filter function/
//return the output bit
uint8_t apply_filter_function_from_lfsr_buff2(filtered_lfsr_buffer_t* filtered_lfsr){

	int i;
	uint32_t hw = 0;
	uint8_t ret;
	
	//printf("cursor = %d\n",filtered_lfsr->cursor);
	
	for (i = 0; i < FILTER_SIZE ; i++){
		//filtered_lfsr->filter_state[i] = filtered_lfsr->lfsr_state[ filtered_lfsr->cursor + taps[i] ];
		hw+= filtered_lfsr->lfsr_state[ filtered_lfsr->cursor + taps[i] ];
	}
	
	

	hw = (hw-1)%FILTER_SIZE;

	
	ret = filtered_lfsr->lfsr_state[ filtered_lfsr->cursor + taps[hw]];
	
	for (i = 1; i <= FINAL_INDEX_F_FILTERED ; i++){
		ret ^= filtered_lfsr->lfsr_state[ filtered_lfsr->cursor +  taps[(hw-i)%FILTER_SIZE]  ] & filtered_lfsr->lfsr_state[ filtered_lfsr->cursor +  taps[ (hw+2*i-1)%FILTER_SIZE ] ];
	}
	
	return ret;
}


//one cycle of filtered lfsr, return the output bit
uint8_t update_filtered_lfsr_buff(filtered_lfsr_buffer_t* filtered_lfsr){
	
	//apply the filter function
	uint8_t ret = apply_filter_function_from_lfsr_buff(filtered_lfsr);
	
	//update the LFSR
	update_lfsr_buff(filtered_lfsr);
	
	return ret;
}






