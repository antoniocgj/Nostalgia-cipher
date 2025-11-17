#include <lfsr.h>
#include <test_data.h>

// #define MEASURE_NOISE
#define DECRYPTION_FUNCTION
#include <noise_util.h>
#include <benchmark_util.h>


void tlwe_print(TLWE c, TLWE_Key key, uint64_t prec){
  printf("%lu", torus2int(tlwe_phase(c, key), prec));
}

void trlwe_print(TRLWE c, TRLWE_Key key, uint64_t prec, bool print_poly){
  TorusPolynomial tmp = polynomial_new_torus_polynomial(c->b->N);
  trlwe_phase(tmp, c, key);
  if(print_poly){
    for (int64_t i = c->b->N - 1; i >= 0; i--){
      const uint64_t val = torus2int(tmp->coeffs[i], prec);
      if(val){
        printf("+ %lux^%ld ", val, i);
      }
    }
  }else{
    for (int64_t i = 0; i < 128; i++){
      const uint64_t val = torus2int(tmp->coeffs[i], prec);
      printf("%lu, ", val);
    }
  }
  printf("\n");
  free_polynomial(tmp);
}

void trlwe_dft_print(TRLWE_DFT c, TRLWE_Key key, uint64_t prec, bool print_poly){
  TRLWE tmp = trlwe_alloc_new_sample(c->k, c->b->N);
  trlwe_from_DFT(tmp, c);
  trlwe_print(tmp, key, prec, print_poly);
  free_trlwe(tmp);
}


#define REPETITIONs 1
#define OUTPUT_SIZE 1000
#define LFSR_size 1024
#define LFSR_k 128
#define LFSR_m (LFSR_k/3)
#define LFSR_POLY_SIZE 4
const int LFSR_idx[LFSR_k] = {0, 2, 5, 9, 10, 15, 17, 20, 24, 25, 28, 32, 36, 40, 41, 51, 58, 62, 66, 77, 79, 83, 99, 100, 104, 124, 129, 131, 137, 160, 177, 178, 193, 194, 197, 200, 201, 216, 218, 228, 230, 238, 240, 250, 281, 298, 307, 316, 324, 328, 335, 342, 347, 350, 361, 375, 377, 378, 379, 381, 387, 390, 397, 430, 440, 456, 457, 469, 476, 484, 501, 531, 535, 536, 541, 557, 565, 566, 568, 569, 575, 581, 603, 608, 609, 624, 638, 639, 647, 651, 661, 681, 696, 697, 699, 700, 701, 702, 710, 712, 726, 752, 759, 769, 780, 781, 791, 792, 808, 813, 814, 827, 857, 866, 874, 893, 899, 932, 956, 961, 963, 964, 975, 976, 997, 1000, 1014, 1021};


const uint64_t poly[LFSR_POLY_SIZE] = {0,5,18,1023};


void update_update_matrix(uint8_t ** update_matrix){
  uint8_t * new_line = update_matrix[0];
  // compute new_line
  for (size_t i = 0; i < LFSR_size; i++){
    for (size_t j = 1; j < LFSR_POLY_SIZE; j++){
      new_line[i] ^= update_matrix[poly[j]][i];
    }
  }
  for (size_t i = 0; i < LFSR_size - 1; i++){ // rotate
    update_matrix[i] = update_matrix[i+1]; 
  }
  update_matrix[LFSR_size - 1] = new_line;
}


TRLWE_Key _glb_debug_trlwe_key;
TLWE_Key _glb_debug_tlwe_key;


// B = B xor A
void RLWE_xorto(TRLWE B, TRGSW_DFT A, TRLWE tmp, Torus one, TRLWE_DFT tmp2){
  // (1 - 2B)
  for (size_t i = 0; i < B->k; i++){
    for (size_t j = 0; j < B->a[i]->N; j++){
      tmp->a[i]->coeffs[j] = -2*B->a[i]->coeffs[j];
    }
  }
  for (uint64_t j = 0; j < B->b->N; j++) {
    tmp->b->coeffs[j] = -2*B->b->coeffs[j];
  }
  tmp->b->coeffs[0] += one;
  // A(1 - 2B) 
  trgsw_mul_trlwe_DFT(tmp2, tmp, A);
  trlwe_from_DFT(tmp, tmp2);
  // A(1 - 2B) + B
  trlwe_addto(B, tmp); 
}

void LFSR_step(GadgetRLWE out, TRGSW_DFT * K, uint8_t * indices){
  const uint64_t in_ell = K[0]->l, k = out->samples[0]->k, N = out->samples[0]->b->N, Bg_bit_in = K[0]->Bg_bit, Bg_bit_out = out->Bg_bit;
 
  TRLWE tmp = trlwe_alloc_new_sample(k, N);
  TRLWE_DFT tmp_dft = trlwe_alloc_new_DFT_sample(k, N);
  // chain of XORs
  bool first_bit = true;
  uint64_t hw_line = 0; 
  for (size_t i = 0; i < LFSR_size; i++){
    if(!indices[i]) continue;
    if(first_bit){ // just copy first bit
      for (size_t j = 0; j < out->ell; j++){
        trlwe_from_DFT(out->samples[j], K[i]->samples[in_ell*k + j + 1]);
        trlwe_scale(out->samples[j], out->samples[j], 1ULL<<(2*Bg_bit_in - Bg_bit_out));
      }
      first_bit = false;
    }else{
      // out = OUT + K[i] - 2 * OUT * K[i]
      for (size_t j = 0; j < out->ell; j++){
        const Torus one = int2torus(1, Bg_bit_out*(j+1));
        RLWE_xorto(out->samples[j], K[i], tmp, one, tmp_dft);
      }
    }
    hw_line++;
  }
  // printf("HW: %ld \n", hw_line);
  free_trlwe(tmp);
  free_trlwe(tmp_dft);
}

void step_LFSR_state(TRGSW_DFT * initial_LFSR, TRGSW_DFT * current_LFSR, LFSR_cipher cipher, uint64_t step_size){
  const GadgetRLWE new_bit = cipher->tmp->gadget;
  uint8_t ** update_matrix = cipher->update_matrix;
  for (size_t i = 0; i < step_size; i++){
    update_update_matrix(update_matrix);
  }
  for (size_t i = 0; i < LFSR_size; i++){
    LFSR_step(new_bit, initial_LFSR, update_matrix[i]);
    gadgetToRGSW(current_LFSR[i], new_bit, cipher->ksk_gadget_to_RGSW);
  }
}

void update_LFSR(TRGSW_DFT * initial_LFSR, TRGSW_DFT * current_LFSR, LFSR_cipher cipher){
  const GadgetRLWE new_bit = cipher->tmp->gadget;
  uint8_t ** update_matrix = cipher->update_matrix;
  // compute new bit
  update_update_matrix(update_matrix);
  LFSR_step(new_bit, initial_LFSR, update_matrix[LFSR_size - 1]);
  // rotate
  TRGSW_DFT LFSR_0 = current_LFSR[0];
  for (size_t i = 0; i < LFSR_size - 1; i++){ 
    current_LFSR[i] = current_LFSR[i+1]; 
  }
  current_LFSR[LFSR_size - 1] = LFSR_0;
  // update new bit
  // current_LFSR[LFSR_size - 1] = new_bit;
  gadgetToRGSW(current_LFSR[LFSR_size - 1], new_bit, cipher->ksk_gadget_to_RGSW);
}

uint64_t __debug_LFSR_step(uint64_t * s, uint8_t * indices){
  uint64_t result = 0;
  for (size_t i = 0; i < LFSR_size; i++){
    if(indices[i]) result ^= s[i];
  }
  return result;
}

void repack_g3(TRLWE out, TRLWE * in, LFSR_cipher cipher){
  TLWE * tmp = cipher->tmp->lwe;
  for (size_t i = 0; i < 128; i++){
    trlwe_extract_tlwe(tmp[i], in[i], 0);
  }
  trlwe_full_packing_keyswitch(out, tmp, 128, cipher->packing_ks_key);
}

void apply_filter2(TLWE result, TRGSW_DFT * current_LFSR, LFSR_cipher cipher){
  const uint64_t ell = current_LFSR[0]->l, Bg_bit = current_LFSR[0]->Bg_bit, k = current_LFSR[0]->samples[0]->k, N = current_LFSR[0]->samples[0]->b->N;
  const uint64_t k_modmask = LFSR_k - 1, N_modmask = N - 1;
  #ifdef MEASURE_NOISE
  TorusPolynomial __debug_poly = polynomial_new_torus_polynomial(current_LFSR[0]->samples[0]->b->N);
  #endif
  // select tap bits
  TRGSW_DFT filtered_lfsr[LFSR_k];
   for (size_t i = 0; i < LFSR_k; i++){
    filtered_lfsr[i] = current_LFSR[LFSR_idx[i]];
  }
  // compute p0
  const TRGSW_DFT p0 = cipher->tmp->rgsw_dft[0];
  const TRGSW p0_coeff = cipher->tmp->rgsw[0],
              tmp_rgsw = cipher->tmp->rgsw[1];
  TRLWE * K_rlwe = cipher->tmp->rlwe,
           * p1i = cipher->tmp->rlwe2,
              p2 = cipher->tmp->rlwe[0],
        tmp_rlwe = cipher->tmp->rlwe[1];
  const TRLWE_DFT p1 = cipher->tmp->rlwe_dft[0],
        tmp_rlwe_dft = cipher->tmp->rlwe_dft[1];
  trgsw_from_DFT(p0_coeff, filtered_lfsr[0]);
  trlwe_scale(K_rlwe[0], p0_coeff->samples[k*ell], 1<<(Bg_bit - 1));
  for (size_t i = 1; i < LFSR_k; i++){
    trgsw_from_DFT(tmp_rgsw, filtered_lfsr[i]);
    trlwe_scale(K_rlwe[i], tmp_rgsw->samples[k*ell], 1<<(Bg_bit - 1));
    trgsw_mul_by_xai_addto(p0_coeff, tmp_rgsw, i);
  }
  #ifdef MEASURE_NOISE
  printf("P0 ");
  trlwe_phase(__debug_poly, p0_coeff->samples[0], _glb_debug_trlwe_key);
  ARRAY_LOG_BY_PREC(__debug_poly->coeffs, Bg_bit, __debug_poly->N);
  print_reset_noise();
  #endif

  trgsw_to_DFT(p0, p0_coeff);
  // compute each function
  for (size_t h = 0; h < LFSR_k; h++){
    trlwe_noiseless_trivial_sample(p1i[h], NULL);
    p1i[h]->b->coeffs[(N - h)&N_modmask] = int2torus(1,1);
    for (size_t j = 1; j < LFSR_m + 1; j++){
      const uint64_t idx_in = (2*j - 1 + h)&k_modmask;
      const uint64_t idx_out = (N - ((h - j)&k_modmask))&N_modmask;
      trlwe_mul_by_xai_addto(p1i[h], K_rlwe[idx_in], idx_out);
    }
    trgsw_mul_trlwe_DFT(p1, p1i[h], p0);
    trlwe_from_DFT(p1i[h], p1);
    #ifdef MEASURE_NOISE
    trlwe_phase(__debug_poly, p1i[h], _glb_debug_trlwe_key);
    ARRAY_LOG_BY_PREC(__debug_poly->coeffs, 1, __debug_poly->N);
    #endif
  }
  #ifdef MEASURE_NOISE
  printf("P0*P1 ");
  print_reset_noise();
  #endif

  // select correct functions
  repack_g3(tmp_rlwe, p1i, cipher);

#ifdef MEASURE_NOISE
  printf("P2 ");
  trlwe_phase(__debug_poly, tmp_rlwe, _glb_debug_trlwe_key);
  ARRAY_LOG_BY_PREC(__debug_poly->coeffs, 1, __debug_poly->N);
  print_reset_noise();
#endif

  trlwe_mul_by_xai(p2, tmp_rlwe, 1); // subtract 1 from HW
  // rotate p0
  for (size_t i = 0; i < LFSR_k; i++){
    trlwe_mul_by_xai_minus_1(tmp_rlwe, p2, -1);
    trgsw_mul_trlwe_DFT(tmp_rlwe_dft, tmp_rlwe, filtered_lfsr[i]);
    trlwe_from_DFT(tmp_rlwe, tmp_rlwe_dft);
    trlwe_addto(p2, tmp_rlwe);
  }

#ifdef MEASURE_NOISE
  printf("Rotated P2 ");
  trlwe_phase(__debug_poly, p2, _glb_debug_trlwe_key);
  ARRAY_LOG_BY_PREC(__debug_poly->coeffs, 1, __debug_poly->N);
  print_reset_noise();
#endif

  trlwe_extract_tlwe(result, p2, 0);
}

void test_filter(){
  // set 2
  const int N = 512, k = 4, Bg_bit = 9, l = 4, ell_lvl2 = 1, Bg_bit_lvl2 = 12, base_bit = 19, t = 1;
  const double rlwe_std_dev = pow(2, -47);
  TRLWE_Key key = trlwe_new_sparse_ternary_key(N, k, 128, rlwe_std_dev);
  TRGSW_Key rgsw_key = trgsw_new_key(key, l, Bg_bit);
  TRGSW_Key rgsw_key_lvl2 = trgsw_new_key(key, ell_lvl2, Bg_bit);
  TLWE_Key tlwe_key = tlwe_alloc_key(k*N, rlwe_std_dev);
  trlwe_extract_tlwe_key(tlwe_key, key);
  _glb_debug_trlwe_key = key;
  _glb_debug_tlwe_key = tlwe_key;

  printf("Generating keys and encrypting...\n");
  LFSR_cipher cipher = new_LFSR_cipher(rgsw_key, ell_lvl2, Bg_bit_lvl2, base_bit, t);
  
  // encrypt
  TRGSW_DFT * K = trgsw_alloc_new_DFT_sample_array(LFSR_size, l, Bg_bit, k, N);
  TRGSW_DFT * tildeK = trgsw_alloc_new_DFT_sample_array(LFSR_size, ell_lvl2, Bg_bit_lvl2, k, N);
  TRGSW tmp = trgsw_alloc_new_sample(l, Bg_bit, k, N);
  TRGSW tmp_lvl2 = trgsw_alloc_new_sample(ell_lvl2, Bg_bit_lvl2, k, N);
  for (size_t i = 0; i < LFSR_size; i++){
    trgsw_monomial_sample(tmp, _test_secret_key[i], 0, rgsw_key);
    trgsw_to_DFT(K[i], tmp);
    trgsw_monomial_sample(tmp_lvl2, _test_secret_key[i], 0, rgsw_key_lvl2);
    trgsw_to_DFT(tildeK[i], tmp_lvl2);
  }
  
  // warming up
  printf("Warming up (skipping first 20000 bits)...\n");
  step_LFSR_state(K, tildeK, cipher, 20000);


  #ifdef MEASURE_NOISE
  TorusPolynomial __debug_poly = polynomial_new_torus_polynomial(N);
  for (size_t i = 0; i < LFSR_size; i++){
    trlwe_from_DFT(tmp->samples[0], tildeK[i]->samples[0]);
    trlwe_phase(__debug_poly, tmp->samples[0], _glb_debug_trlwe_key);
    ARRAY_LOG_BY_PREC(__debug_poly->coeffs, Bg_bit_lvl2, __debug_poly->N);
  }
  printf("\nLFSR noise: ");
  print_reset_noise();
  #endif

  #ifdef CHECK_RESULT
  uint8_t result_array[OUTPUT_SIZE];
  uint64_t fail = 0;
  #endif

  TLWE result = tlwe_alloc_sample(N*k);
  printf("Cipher execution time for %d bits\n", OUTPUT_SIZE);
  MEASURE_TIME("", 1, "Time", 
  for (size_t i = 0; i < OUTPUT_SIZE; i++){
    apply_filter2(result, tildeK, cipher);
    #ifdef CHECK_RESULT
    printf("\n[%lu] ", i);
    const uint64_t res_phase = tlwe_phase(result, tlwe_key);
    LOG_NOISE_BY_PREC(res_phase, 1);
    result_array[i] = torus2int(res_phase, 1);
    printf("Result: %d, Expected: %d", result_array[i], expected_after20000[i]);
    fail += result_array[i]!=expected_after20000[i];
    #endif
    update_LFSR(K, tildeK, cipher);
    }
  );
  #ifdef CHECK_RESULT
  printf("\nOutput noise ");
  print_reset_noise();
  printf("Failed: %ld\n", fail);
  #endif

}

int main(int argc, char const *argv[])
{
  test_filter();
  return 0;
}
