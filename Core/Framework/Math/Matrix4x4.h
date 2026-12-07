#pragma once
#include <Core/Framework/Math/Vector4.h>
#include <Core/Framework/SIMD/float4x4.h>
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D::Math
{
    struct Matrix4x4
    {
        // { x0, y0, z0, w0 }
        // { x1, y1, z1, w1 }
        // { x2, y2, z2, w2 }
        // { x3, y3, z3, w3 }
        alignas(16) float value[4][4];

        constexpr Matrix4x4()
        : value
        {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        } {}
        constexpr Matrix4x4(const Vector4& col0, const Vector4& col1, const Vector4& col2, const Vector4& col3)
        : value
        {
            col0.value[0], col0.value[1], col0.value[2], col0.value[3],
            col1.value[0], col1.value[1], col1.value[2], col1.value[3],
            col2.value[0], col2.value[1], col2.value[2], col2.value[3],
            col3.value[0], col3.value[1], col3.value[2], col3.value[3],
        } {}
        explicit Matrix4x4(SIMD::float4x4 m);

        explicit operator SIMD::float4x4() const;
        Matrix4x4& operator=(SIMD::float4x4 m);

        Matrix4x4 Transpose() const;
        Matrix4x4& TransposeSelf();

        static const Matrix4x4 identity;
    };

    inline constexpr Matrix4x4 Matrix4x4::identity{};

    Matrix4x4 operator*(const Matrix4x4& a, const Matrix4x4& b);
    Vector4 operator*(const Matrix4x4& m, const Vector4& v);
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Matrix4x4>(const Math::Matrix4x4& value);
}
