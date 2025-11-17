# Nostalgia

## Build

For processors with `AVX-512` and `VAES`:

``` make -B ```

For processors with only `AVX2/FMA`:

``` make -B FFT_LIB=spqlios A_PRNG=none ENABLE_VAES=false ```

For other cases, see [MOSFHET](https://github.com/antoniocgj/MOSFHET) compiling options. 

### Compiling options:

- Checks if the output is correct and computes the noise of the output ciphertext. Given the noise, the probability of failure can be computed as $P_{fail} = 1 - \mathsf{erf}(1/(4\sqrt{2 \sigma^2})$.
  
  ```make -B CHECK_RESULT=1 && ./main```

- Computes the noise step by step (used only for debug):

  ```make -B MEASURE_NOISE=1 && ./main```

> [!Warning]
> - Measuring noise or checking correctness affects the execution time. Benchmark it without it.
> - Do not forget to add `FFT_LIB=spqlios A_PRNG=none ENABLE_VAES=false` to the `make` command if you **don't** have AVX512. 
> - MOSFHET is optimized for AVX-512. It can be significantly slower without it.
> - Correctness checks are done against a fixed test vector, computed from the reference implementation.


## Run

```./main```

> [!Note]
> We include a 20000-bit warm-up phase in the implementation. This guarantees that the update polynomial (p' in Algorithm 3 of the paper) is dense enough, so that the output noise and execution time are consistent for benchmarking. This warm-up phase is **NOT** necessary, and could be removed for practical applications.
