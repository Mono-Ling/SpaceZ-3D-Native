#pragma once
#include <Core/Framework/SIMD/float4.h>
#include <cstdint>

namespace SpaceZ_3D::SIMD
{
    struct alignas(16) float4x4
    {
        float4 columns[4];

        float4x4()
        {
            for(int i = 0; i < 4; i++)
                columns[i] = Set();
        }
        float4x4(float4 a, float4 b, float4 c, float4 d)
        : columns{ a, b, c, d} {}
        explicit float4x4(const float arr[4][4])
        {
            if(!arr)
            {
                for(int i = 0; i < 4; i++)
                    columns[i] = Set();
                return;
            }
            std::uintptr_t addr = reinterpret_cast<std::uintptr_t>(arr);
            if(addr % 16 == 0)
                for(int i = 0; i < 4; i++)
                    columns[i] = Load(arr[i]);
            else
                for(int i = 0; i < 4; i++)
                    columns[i] = UnalignLoad(arr[i]);
        }

        inline float4x4 Transpose() const
        {
            float4x4 m;
            float4 t0 = UnpackInterleaveLow(columns[0], columns[1]);
            float4 t1 = UnpackInterleaveHigh(columns[0], columns[1]);
            float4 t2 = UnpackInterleaveLow(columns[2], columns[3]);
            float4 t3 = UnpackInterleaveHigh(columns[2], columns[3]);
            m.columns[0] = MoveLowHigh(t0, t2);
            m.columns[1] = MoveHighLow(t2, t0);
            m.columns[2] = MoveLowHigh(t1, t3);
            m.columns[3] = MoveHighLow(t3, t1);
            return m;
        }
    };

    inline float4 operator*(float4x4 m, float4 v)
    {
        float4 ans = m.columns[0] * Broadcast<0>(v);
        ans = FMAdd(m.columns[1], Broadcast<1>(v), ans);
        ans = FMAdd(m.columns[2], Broadcast<2>(v), ans);
        ans = FMAdd(m.columns[3], Broadcast<3>(v), ans);
        return ans;
    }
    inline float4x4 operator*(float4x4 a, float4x4 b)
    {
        float4x4 m;
        for(int col = 0; col < 4; col++)
        {
            float4 v = b.columns[col];
            float4 sum = a.columns[0] * Broadcast<0>(v);
            sum = FMAdd(a.columns[1], Broadcast<1>(v), sum);
            sum = FMAdd(a.columns[2], Broadcast<2>(v), sum);
            sum = FMAdd(a.columns[3], Broadcast<3>(v), sum);
            m.columns[col] = sum;
        }
        return m;
    }
}
