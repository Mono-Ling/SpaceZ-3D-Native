#pragma once

#if defined(__SSE__) || defined(__AVX__) || defined(__AVX2__)
    #define SIMD_X86
#elif defined(__ARM_NEON)
    #define SIMD_ARM
#else
    #pragma message("None SIMD Support, fall back to scalar implementation")
    #define SIMD_FALLBACK
#endif

#ifdef SIMD_X86
    #include <immintrin.h>
#elif defined(SIMD_ARM)
    #include <arm_neon.h>
#elif defined(SIMD_FALLBACK)
    #include <cmath>
#endif
