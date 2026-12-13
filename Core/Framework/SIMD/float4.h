#pragma once
#include <Core/Framework/SIMD/SIMD.h>

namespace SpaceZ_3D::SIMD
{
#pragma region  X86
#ifdef SIMD_X86

    using float4 = __m128;

    inline float4 Load(const float arr[4]) { return _mm_load_ps(arr); }
    inline float4 UnalignLoad(const float arr[4]) { return _mm_loadu_ps(arr); }
    inline float4 Set(float a, float b, float c, float d) { return _mm_set_ps(d, c, b, a); }
    inline float4 Set(float value) { return _mm_set_ps1(value); }
    inline float4 Set() { return _mm_setzero_ps(); }

    inline void Store(float* addr, float4 vec)
    {
        if(!addr)
            return;
        _mm_store_ps(addr, vec);
    }
    inline void UnalignStore(float* addr, float4 vec)
    {
        if(!addr)
            return;
        _mm_storeu_ps(addr, vec);
    }

    template <int LANE>
    float4 Broadcast(float4 vec) = delete;
    template <int LANE>
    requires (LANE >= 0) && (LANE < 4)
    inline float4 Broadcast(float4 vec)
    {
        return _mm_shuffle_ps(vec, vec, _MM_SHUFFLE(LANE, LANE, LANE, LANE));
    }

    inline float4 operator+(float4 a, float4 b) { return _mm_add_ps(a, b); }
    inline float4 operator-(float4 a, float4 b) { return _mm_sub_ps(a, b); }
    inline float4 operator*(float4 a, float4 b) { return _mm_mul_ps(a, b); }
    inline float4 operator/(float4 a, float4 b) { return _mm_div_ps(a, b); }
    inline float4 Sqrt(float4 vec) { return _mm_sqrt_ps(vec); }
    inline float4 Min(float4 a, float4 b) { return _mm_min_ps(a, b); }
    inline float4 Max(float4 a, float4 b) { return _mm_max_ps(a, b); }
    inline float4 FMAdd(float4 a, float4 b, float4 add)
    {
    #if defined(SPACEZ_HAS_AVX2)
        return _mm_fmadd_ps(a, b, add);
    #else
        return a * b + add;
    #endif
    }

    inline float4 UnpackInterleaveHigh(float4 a, float4 b) { return _mm_unpackhi_ps(a, b); }
    inline float4 UnpackInterleaveLow(float4 a, float4 b) { return _mm_unpacklo_ps(a, b); }
    inline float4 MoveLowHigh(float4 a, float4 b) { return _mm_movelh_ps(a, b); }
    inline float4 MoveHighLow(float4 a, float4 b) { return _mm_movehl_ps(a, b); }

#endif
#pragma endregion

#pragma region ARM
#ifdef SIMD_ARM

    using float4 = float32x4_t;

    inline float4 Load(const float arr[4]) { return vld1q_f32(arr); }
    inline float4 UnalignLoad(const float arr[4]) { return vld1q_f32(arr); }
    inline float4 Set(float a, float b, float c, float d)
    {
        float4 vec = vdupq_n_f32(0.0f);
        vec = vsetq_lane_f32(a, vec, 0);
        vec = vsetq_lane_f32(b, vec, 1);
        vec = vsetq_lane_f32(c, vec, 2);
        vec = vsetq_lane_f32(d, vec, 3);
        return vec;
    }
    inline float4 Set(float value) { return vdupq_n_f32(value); }
    inline float4 Set() { return vdupq_n_f32(0.0f); }

    inline void Store(float* addr, float4 vec)
    {
        if(!addr)
            return;
        vst1q_f32(addr, vec);
    }
    inline void UnalignStore(float* addr, float4 vec)
    {
        if(!addr)
            return;
        vst1q_f32(addr, vec);
    }

    template <int LANE>
    float4 Broadcast(float4 vec) = delete;
    template <int LANE>
    requires (LANE >= 0) && (LANE < 4)
    inline float4 Broadcast(float4 vec)
    {
        return vdupq_laneq_f32(vec, LANE);
    }

    inline float4 operator+(float4 a, float4 b) { return vaddq_f32(a, b); }
    inline float4 operator-(float4 a, float4 b) { return vsubq_f32(a, b); }
    inline float4 operator*(float4 a, float4 b) { return vmulq_f32(a, b); }
    inline float4 operator/(float4 a, float4 b) { return vdivq_f32(a, b); }
    inline float4 Sqrt(float4 vec) { return vsqrtq_f32(vec); }
    inline float4 Min(float4 a, float4 b) { return vminq_f32(a, b); }
    inline float4 Max(float4 a, float4 b) { return vmaxq_f32(a, b); }
    inline float4 FMAdd(float4 a, float4 b, float4 add) { return vfmaq_f32(add, a, b); }

    inline float4 UnpackInterleaveLow(float4 a, float4 b) { return vzip1q_f32(a, b); }
    inline float4 UnpackInterleaveHigh(float4 a, float4 b) { return vzip2q_f32(a, b); }
    inline float4 MoveLowHigh(float4 a, float4 b)
    {
        return vcombine_f32(vget_low_f32(a), vget_low_f32(b));
    }
    inline float4 MoveHighLow(float4 a, float4 b)
    {
        return vcombine_f32(vget_high_f32(b), vget_high_f32(a));
    }

#endif
#pragma endregion

#pragma region FALLBACK
#ifdef SIMD_FALLBACK

    struct alignas(16) float4
    {
        float value[4];
    };

    inline float4 Load(const float arr[4])
    {
        return float4{ { arr[0], arr[1], arr[2], arr[3] } };
    }
    inline float4 UnalignLoad(const float arr[4]) { return Load(arr); }
    inline float4 Set(float a, float b, float c, float d)
    {
        return float4{ { a, b, c, d } };
    }
    inline float4 Set(float value)
    {
        return float4{ { value, value, value, value } };
    }
    inline float4 Set()
    {
        return float4{ { 0.0f, 0.0f, 0.0f, 0.0f } };
    }

    inline void Store(float* addr, float4 vec)
    {
        if(!addr)
            return;
        for(int i = 0; i < 4; i++)
            addr[i] = vec.value[i];
    }
    inline void UnalignStore(float* addr, float4 vec) { Store(addr, vec); }

    template <int LANE>
    float4 Broadcast(float4 vec) = delete;
    template <int LANE>
    requires (LANE >= 0) && (LANE < 4)
    inline float4 Broadcast(float4 vec)
    {
        return Set(vec.value[LANE]);
    }

    inline float4 operator+(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] + b.value[i];
        return ans;
    }
    inline float4 operator-(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] - b.value[i];
        return ans;
    }
    inline float4 operator*(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] * b.value[i];
        return ans;
    }
    inline float4 operator/(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] / b.value[i];
        return ans;
    }
    inline float4 Sqrt(float4 vec)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = std::sqrt(vec.value[i]);
        return ans;
    }

    inline float4 Min(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] < b.value[i] ? a.value[i] : b.value[i];
        return ans;
    }
    inline float4 Max(float4 a, float4 b)
    {
        float4 ans;
        for(int i = 0; i < 4; i++)
            ans.value[i] = a.value[i] > b.value[i] ? a.value[i] : b.value[i];
        return ans;
    }
    inline float4 FMAdd(float4 a, float4 b, float4 add) { return a * b + add; }

    inline float4 UnpackInterleaveHigh(float4 a, float4 b)
    {
        return float4{ { a.value[2], b.value[2], a.value[3], b.value[3] } };
    }
    inline float4 UnpackInterleaveLow(float4 a, float4 b)
    {
        return float4{ { a.value[0], b.value[0], a.value[1], b.value[1] } };
    }
    inline float4 MoveLowHigh(float4 a, float4 b)
    {
        return float4{ { a.value[0], a.value[1], b.value[0], b.value[1] } };
    }
    inline float4 MoveHighLow(float4 a, float4 b)
    {
        return float4{ { b.value[2], b.value[3], a.value[2], a.value[3] } };
    }

#endif
#pragma endregion
}
