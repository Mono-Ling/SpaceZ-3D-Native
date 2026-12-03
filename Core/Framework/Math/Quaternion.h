#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Matrix4x4.h>

namespace SpaceZ_3D::Math
{
    struct Quaternion
    {
        float x, y, z, w;

        constexpr Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
        constexpr Quaternion(float x, float y, float z, float w)
        : x(x), y(y), z(z), w(w) {}
        explicit Quaternion(const Vector3& eulerAngles);

        Quaternion operator-() const;
        Matrix4x4 ToMatrix() const;
        // 反解欧拉角（弧度），与 explicit Quaternion(const Vector3&) 互逆。
        // 旋转顺序固定为 R = Ry·Rx·Rz（等价 Unity 的 ZXY）。
        // 返回值区间：x ∈ [-π/2, π/2]，y、z ∈ (-π, π]。
        // 万向锁（|x| 与 90° 相差 0.03° 以内）时约定 z = 0、由 y 承担全部偏航，
        // 此时返回的角与输入不是同一组但代表同一旋转。
        // 精度：远离万向锁时往返偏差 < 2e-4°；锁死邻域内最坏 0.04°（y/z 分量本身病态，
        // 需要稳定的分量值请在调用侧自行对 x 吸附）。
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
