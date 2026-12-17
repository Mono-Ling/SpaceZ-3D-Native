#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D::Math
{
    struct Quaternion
    {
        float x, y, z, w;

        constexpr Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
        constexpr Quaternion(float x, float y, float z, float w)
        : x(x), y(y), z(z), w(w) {}
        // 旋转向量：方向为旋转轴，模长为旋转角（弧度）
        explicit Quaternion(const Vector3& rotationVector);
        explicit Quaternion(const Matrix4x4& m);

        Quaternion operator-() const;
        Matrix4x4 ToMatrix() const;
        Vector3 ToEuler() const;
        float Length() const;
        float SqrLength() const;
        Quaternion Normalized() const;
        Quaternion Conjugate() const;
        Quaternion Inverse() const;
        bool IsIdentity(float eps = Epsilon) const;

        static const Quaternion identity;
    };

    inline constexpr Quaternion Quaternion::identity{};

    bool operator==(const Quaternion& a, const Quaternion& b);
    bool operator!=(const Quaternion& a, const Quaternion& b);

    Quaternion operator*(const Quaternion& a, const Quaternion& b);
    Vector3 operator*(const Quaternion& q, const Vector3& v);

    float Dot(const Quaternion& a, const Quaternion& b);
    float Angle(const Quaternion& a, const Quaternion& b);
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Quaternion>(const Math::Quaternion& value);
}
