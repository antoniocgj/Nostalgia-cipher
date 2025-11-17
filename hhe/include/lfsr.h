#include <mosfhet.h>

typedef struct _GadgetRLWE{
  TRLWE * samples;
  uint64_t ell, Bg_bit;
} * GadgetRLWE;

typedef struct _tmp{
  GadgetRLWE gadget;
  TRLWE_DFT * rlwe_dft;
  TRLWE * rlwe, * rlwe2;
  TLWE * lwe;
  DFT_Polynomial dft_poly;
  TorusPolynomial poly;
  // version 2
  TRGSW * rgsw;
  TRGSW_DFT * rgsw_dft;
} * tmp_buffer;

typedef struct _LFSR_cipher{
  TRLWE_KS_Key * ksk_gadget_to_RGSW;
  TRLWE_KS_Key packing_ks_key;
  TRLWE_KS_Key relin_key;
  tmp_buffer tmp;
  DFT_Polynomial _x, _1;
  uint8_t ** update_matrix;
} * LFSR_cipher;

LFSR_cipher new_LFSR_cipher(TRGSW_Key rgsw_key, uint64_t ell_lvl2, uint64_t Bg_bit_lvl2, uint64_t base_bit, uint64_t t);
GadgetRLWE new_gadgetRLWE(uint64_t ell, uint64_t Bg_bit, uint64_t k, uint64_t N);
void gadgetToRGSW(TRGSW_DFT out, GadgetRLWE in, TRLWE_KS_Key * ksk);
uint8_t ** init_update_matrix(uint64_t size);