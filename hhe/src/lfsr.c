#include <lfsr.h>

LFSR_cipher new_LFSR_cipher(TRGSW_Key rgsw_key, uint64_t ell_lvl2, uint64_t Bg_bit_lvl2, uint64_t base_bit, uint64_t t){
  const TRLWE_Key rlwe_key = rgsw_key->trlwe_key;
  const uint64_t ell = rgsw_key->l, k = rlwe_key->k, N = rlwe_key->s[0]->N, Bg_bit = rgsw_key->Bg_bit;
  LFSR_cipher cipher = (LFSR_cipher) safe_malloc(sizeof(*cipher));
  // tmp buffer
  cipher->tmp = (tmp_buffer) safe_malloc(sizeof(*cipher->tmp));
  cipher->tmp->gadget = new_gadgetRLWE(ell_lvl2, Bg_bit_lvl2, k, N);
  cipher->tmp->dft_poly = polynomial_new_DFT_polynomial(N);
  cipher->tmp->poly = polynomial_new_torus_polynomial(N);
  cipher->tmp->lwe = tlwe_alloc_sample_array(128, N*k);
  cipher->tmp->rlwe = trlwe_alloc_new_sample_array(128, k, N);
  cipher->tmp->rlwe_dft = trlwe_alloc_new_DFT_sample_array(10, k, N);
  // 
  cipher->tmp->rlwe2 = trlwe_alloc_new_sample_array(128, k, N);
  cipher->tmp->rgsw = trgsw_alloc_new_sample_array(128, ell_lvl2, Bg_bit_lvl2, k, N);
  cipher->tmp->rgsw_dft = trgsw_alloc_new_DFT_sample_array(128, ell_lvl2, Bg_bit_lvl2, k, N);

  // useful constants
  cipher->_x = polynomial_new_DFT_polynomial(N);
  cipher->_1 = polynomial_new_DFT_polynomial(N);
  memset(cipher->tmp->poly->coeffs, 0, sizeof(Torus)*N);
  cipher->tmp->poly->coeffs[1] = 1;
  polynomial_torus_to_DFT(cipher->_x, cipher->tmp->poly);
  cipher->tmp->poly->coeffs[1] = 0; cipher->tmp->poly->coeffs[0] = 1<<(Bg_bit-1); 
  polynomial_torus_to_DFT(cipher->_1, cipher->tmp->poly);
  // eval keys
  TLWE_Key lwe_key = tlwe_alloc_key(k*N, rlwe_key->sigma);
  trlwe_extract_tlwe_key(lwe_key, rlwe_key);
  cipher->packing_ks_key = trlwe_new_full_packing_KS_key(rlwe_key, lwe_key, t, base_bit);
  cipher->ksk_gadget_to_RGSW = trlwe_new_gadget_to_RGSW_KS( rlwe_key, ell, Bg_bit);
  // state
  cipher->update_matrix = init_update_matrix(1024);
  // return 
  return cipher;
}

GadgetRLWE new_gadgetRLWE(uint64_t ell, uint64_t Bg_bit, uint64_t k, uint64_t N){
  GadgetRLWE res = (GadgetRLWE) safe_malloc(sizeof(*res));
  res->samples = trlwe_alloc_new_sample_array(ell, k, N);
  res->ell = ell;
  res->Bg_bit = Bg_bit;
  return res;
}

void gadgetToRGSW(TRGSW_DFT out, GadgetRLWE in, TRLWE_KS_Key * ksk){
  trgsw_from_gadget(out, in->samples, ksk);
}

uint8_t ** init_update_matrix(uint64_t size){
  uint8_t ** result = (uint8_t **) safe_malloc(sizeof(uint8_t *)*size);
  for (size_t i = 0; i < size; i++){
    result[i] = (uint8_t *) safe_aligned_malloc(sizeof(uint8_t) * size);
    memset(result[i], 0, size);
    result[i][i] = 1;
  }
  return result;
}