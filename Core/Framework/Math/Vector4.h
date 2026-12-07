#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/SIMD/float4.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D::Math
{
    struct Vector4
    {
        alignas(16) float value[4];

        constexpr Vector4() : value{0.0f, 0.0f, 0.0f, 0.0f} {}
        constexpr explicit Vector4(const float (&arr)[4])
        : value{arr[0], arr[1], arr[2], arr[3]} {}
        constexpr Vector4(float x, float y, float z, float w)
        : value{x, y, z, w} {}
        constexpr Vector4(const Vector3& vec, float w)
        : value{vec.x, vec.y, vec.z, w} {}
        explicit Vector4(SIMD::float4 vec);

        explicit operator SIMD::float4() const;
        operator Vector3() const;
        Vector4 operator-() const;

        template<int idx>
        float Value() const = delete;

        template<int idx>
        requires (idx >= 0) && (idx < 4)
        constexpr float Value() const { return value[idx]; }

        static const Vector4 zero;
    };

    inline constexpr Vector4 Vector4::zero = Vector4();

    bool operator==(const Vector4& a, const Vector4& b);
    bool operator!=(const Vector4& a, const Vector4& b);
    Vector4 operator+(const Vector4& a, const Vector4& b);
    Vector4 operator-(const Vector4& a, const Vector4& b);
    Vector4 operator*(const Vector4& vec, float scale);
    Vector4 operator*(float scale, const Vector4& vec);

    float Dot(const Vector4& a, const Vector4& b);
    Vector4 DotGroup(const Vector4 group[4], const Vector4& vec);

    template<>
    bool Near(const Vector4& a, const Vector4& b, float eps);
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Vector4>(const Math::Vector4& value);
}
