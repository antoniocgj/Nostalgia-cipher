#include "nostalgia.h"
#include <stdio.h>

//notations are in big endian
int main(){

	//initial state of the LFSR
	dtype_t init_state[NB_WORD] = {0xea697eb9,0xfe8d4b7d,0xd60515b9,0x56dea62b,0xddc04136,0x8c66ff65,0xa77f164b,0x76e7036e,0x0988b16e,0x81ad40c5,0x2e134c83,0x8e324f12,0x2a23ac11,0x3e09bb41,0x919af897,0x62367c04,0x775160c3,0xc7814d56,0x767c1e5f,0xf381543c,0x5f957fe8,0x53a20714,0x9633ca89,0x0a829fbc,0x7bf78c2f,0xe081aa0a,0xd8b26eb4,0xf91c02d6,0x1ac53725,0xbe17ac5f,0x2fbd204d,0x2863a70e};

	//initialize the filtered lfsr structure from the initial state of the LFSR
	//the feedback polynomial 1+x5+x18+x1023+x1024  is hardcoded within the function "update_lfsr" of rofl.c
	filtered_lfsr_buffer_t filtered_lfsr = init_filtered_lfsr_buff( init_state);
	
	int nb_output_bit = 30;
	int i;
	
	printf("output filtered lfsr bits = (");
	for (i = 0 ; i < nb_output_bit; i++){
		printf("%d,", (int) update_filtered_lfsr_buff(&filtered_lfsr));
	}
	printf("%d", (int) update_filtered_lfsr_buff(&filtered_lfsr));
	printf(")\n");
	

	return 0;
	
	return 0;
}
