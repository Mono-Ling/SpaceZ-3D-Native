#pragma once
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/SIMD/float4.h>
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D::Math
{
    struct Vector3
    {
        float x, y, z;

        constexpr Vector3() : x(0.0f), y(0.0f), z(0.0f) {}
        constexpr Vector3(float x, float y, float z)
        : x(x), y(y), z(z) {}
        explicit Vector3(SIMD::float4 vec);

        explicit operator SIMD::float4() const;
        void operator+=(const Vector3& other);
        void operator-=(const Vector3& other);
        void operator*=(float scale);
        void operator*=(const Vector3& other);
        void operator/=(float scale);
        Vector3 operator-() const;
        Vector3& operator=(SIMD::float4 vec);

        float Length() const;
        float SqrLength() const;
        Vector3 Normalized() const;
        Vector3 ProjectionVector(const Vector3& axis) const;

        static const Vector3 zero;
        static const Vector3 one;
        static const Vector3 right;
        static const Vector3 up;
        static const Vector3 forward;
    };

    inline constexpr Vector3 Vector3::zero{};
    inline constexpr Vector3 Vector3::one{1.0f, 1.0f, 1.0f};
    inline constexpr Vector3 Vector3::right{1.0f, 0.0f, 0.0f};
    inline constexpr Vector3 Vector3::up{0.0f, 1.0f, 0.0f};
    inline constexpr Vector3 Vector3::forward{0.0f, 0.0f, 1.0f};

    bool operator==(const Vector3& a, const Vector3& b);
    bool operator!=(const Vector3& a, const Vector3& b);
    Vector3 operator+(const Vector3& a, const Vector3& b);
    Vector3 operator-(const Vector3& a, const Vector3& b);
    Vector3 operator*(const Vector3& v, float scale);
    Vector3 operator*(float scale, const Vector3& v);
    Vector3 operator*(const Vector3& a, const Vector3& b);
    Vector3 operator/(const Vector3& v, float scale);
    Vector3 operator/(float scale, const Vector3& v);
    float Distance(const Vector3& a, const Vector3& b);
    float Dot(const Vector3& a, const Vector3& b);
    Vector3 DotGroup(Vector3 group[4], const Vector3& vec);
    Vector3 Cross(const Vector3& a, const Vector3& b);
    bool IsCollinear(const Vector3& a, const Vector3& b, const Vector3& c);
    float PointToLineDistance(const Vector3& point, const Vector3& a, const Vector3& b);
    float PointToLineSegDistance(const Vector3& point, const Vector3& a, const Vector3& b);

    template<>
    Vector3 Min<Vector3>(const Vector3& a, const Vector3& b);
    template<>
    Vector3 Max<Vector3>(const Vector3& a, const Vector3& b);
    template<>
    bool Near(const Vector3& a, const Vector3& b, float eps);
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Vector3>(const Math::Vector3& value);
}
