#pragma once

#if defined(__x86_64__) || defined(_M_IX86) || defined(_M_X64) || defined(__i386__)
    #define SIMD_X86
#elif defined(__ARM_NEON) || defined(_M_ARM64) || defined(_M_ARM64EC)
    #define SIMD_ARM
#else
    #error None SIMD Support
#endif

#ifdef SIMD_X86
    #include <immintrin.h>
#elif defined(SIMD_ARM)
    #include <arm_neon.h>
#endif
