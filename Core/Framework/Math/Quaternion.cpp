#include <Core/Framework/Math/Quaternion.h>

namespace SpaceZ_3D::Math
{
    namespace
    {
        // 单位化；长度过小视为退化，避免除 0
        bool NormalizeSafe(Vector3& v)
        {
            float len = v.Length();
            if (len < Epsilon)
                return false;
            v *= 1.0f / len;
            return true;
        }

        // 由矩阵的三个列（含缩放 / 剪切）构造右手正交基，即最近的真旋转。
        // 依次单位化并正交化，退化轴用叉乘补。
        bool Orthonormalize(Vector3& c0, Vector3& c1, Vector3& c2)
        {
            if (!NormalizeSafe(c0))
            {
                // 该轴缩放为 0：由另两列的叉乘补回
                c0 = Cross(c1, c2);
                if (!NormalizeSafe(c0))
                    return false;
            }
            // 列 1 只保留垂直于列 0 的分量
            c1 -= c0 * Dot(c1, c0);
            if (!NormalizeSafe(c1))
            {
                // 列 1 与列 0 共线：由列 2 与列 0 定出
                c1 = Cross(c2, c0);
                if (!NormalizeSafe(c1))
                    return false;
            }
            // 列 2 去掉落在列 0、列 1 上的分量；退化为共面时由前两轴叉乘补
            c2 -= c0 * Dot(c2, c0) + c1 * Dot(c2, c1);
            if (!NormalizeSafe(c2))
                c2 = Cross(c0, c1);
            return true;
        }
    }

    Quaternion::Quaternion(const Vector3& rotationVector)
    {
        // 旋转向量：方向为旋转轴 u，模长为旋转角 θ（弧度）
        // q = (u * sin(θ/2), cos(θ/2)) = (r * sin(θ/2) / θ, cos(θ/2))
        float angle = rotationVector.Length();
        if (angle < Epsilon)
        {
            // 小角度极限 sin(θ/2)/θ → 1/2；同时也覆盖零向量（返回 identity）
            x = rotationVector.x * 0.5f;
            y = rotationVector.y * 0.5f;
            z = rotationVector.z * 0.5f;
            w = 1.0f;
            return;
        }

        float half = angle * 0.5f;
        float s = Sin(half) / angle;
        x = rotationVector.x * s;
        y = rotationVector.y * s;
        z = rotationVector.z * s;
        w = Cos(half);
    }

    Quaternion::Quaternion(const Matrix4x4& m)
    {
        // 只取左上 3x3 的旋转块，第 4 列是平移；列主序：m.value[col][row] == R[row][col]
        Vector3 c0(m.value[0][0], m.value[0][1], m.value[0][2]);
        Vector3 c1(m.value[1][0], m.value[1][1], m.value[1][2]);
        Vector3 c2(m.value[2][0], m.value[2][1], m.value[2][2]);

        // 非均匀缩放：列向量长度即该轴的缩放因子，单位化后即剥掉缩放。
        // 纯 R*S 时三列本来就正交，单位化可精确还原 R；带剪切时等价于取最近旋转。
        float s0 = c0.Length(), s1 = c1.Length(), s2 = c2.Length();
        if (!Orthonormalize(c0, c1, c2))
        {
            *this = identity;
            return;
        }
        // 负缩放（镜像）会把基变成左手系：把符号归给缩放最小的轴，
        // 使结果仍是真旋转，且对原始列的改动最小。
        // 多轴缩放等长时优先翻索引小的轴，保证结果可预期。
        if (Dot(c0, Cross(c1, c2)) < 0.0f)
        {
            float a0 = Abs(s0), a1 = Abs(s1), a2 = Abs(s2);
            if (a0 <= a1 * (1.0f + 1.0e-5f) && a0 <= a2 * (1.0f + 1.0e-5f))
                c0 = -c0;
            else if (a1 <= a2 * (1.0f + 1.0e-5f))
                c1 = -c1;
            else
                c2 = -c2;
        }

        float r00 = c0.x, r01 = c1.x, r02 = c2.x;
        float r10 = c0.y, r11 = c1.y, r12 = c2.y;
        float r20 = c0.z, r21 = c1.z, r22 = c2.z;

        // Shepperd 法：以 trace 与三条对角线中最大者展开。
        // 选最大者可保证分母 4*分量 >= 2，不会因小量作除数放大误差。
        float trace = r00 + r11 + r22;
        if (trace > 0.0f)
        {
            float s = 2.0f * Sqrt(trace + 1.0f);   // s = 4w
            w = 0.25f * s;
            x = (r21 - r12) / s;
            y = (r02 - r20) / s;
            z = (r10 - r01) / s;
        }
        else if (r00 >= r11 && r00 >= r22)
        {
            float s = 2.0f * Sqrt(1.0f + r00 - r11 - r22);   // s = 4x
            w = (r21 - r12) / s;
            x = 0.25f * s;
            y = (r01 + r10) / s;
            z = (r02 + r20) / s;
        }
        else if (r11 >= r22)
        {
            float s = 2.0f * Sqrt(1.0f + r11 - r00 - r22);   // s = 4y
            w = (r02 - r20) / s;
            x = (r01 + r10) / s;
            y = 0.25f * s;
            z = (r12 + r21) / s;
        }
        else
        {
            float s = 2.0f * Sqrt(1.0f + r22 - r00 - r11);   // s = 4z
            w = (r10 - r01) / s;
            x = (r02 + r20) / s;
            y = (r12 + r21) / s;
            z = 0.25f * s;
        }
        *this = Normalized();
    }

    Quaternion Quaternion::operator-() const
    {
        return Quaternion(-x, -y, -z, -w);
    }
    Matrix4x4 Quaternion::ToMatrix() const
    {
        auto q = Normalized();

        float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
        float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
        float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;

        // 列主序写入：value[col][row] = R[row][col]
        Matrix4x4 m;
        m.value[0][0] = 1.0f - 2.0f * (yy + zz);
        m.value[0][1] = 2.0f * (xy + wz);
        m.value[0][2] = 2.0f * (xz - wy);
        m.value[1][0] = 2.0f * (xy - wz);
        m.value[1][1] = 1.0f - 2.0f * (xx + zz);
        m.value[1][2] = 2.0f * (yz + wx);
        m.value[2][0] = 2.0f * (xz + wy);
        m.value[2][1] = 2.0f * (yz - wx);
        m.value[2][2] = 1.0f - 2.0f * (xx + yy);
        return m;
    }
    Vector3 Quaternion::ToEuler() const
    {
        auto q = Normalized();
        float r00 = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
        float r01 = 2.0f * (q.x * q.y - q.w * q.z);
        float r02 = 2.0f * (q.x * q.z + q.w * q.y);
        float r10 = 2.0f * (q.x * q.y + q.w * q.z);
        float r11 = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);
        float r22 = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);

        // R12 = -sin(x)
        float sx = -2.0f * (q.y * q.z - q.w * q.x);
        // cos²(x) = R02² + R22²
        float cx2 = r02 * r02 + r22 * r22;

        if (cx2 < 3.0e-7f)
        {
            float ex = sx > 0.0f ? PI * 0.5f : -PI * 0.5f;
            float ey = sx > 0.0f ? Atan2(r01, r00) : Atan2(-r01, r00);
            return Vector3(ex, ey, 0.0f);
        }
        return Vector3(Asin(sx), Atan2(r02, r22), Atan2(r10, r11));
    }

    float Quaternion::Length() const
    {
        return Sqrt(x * x + y * y + z * z + w * w);
    }
    float Quaternion::SqrLength() const
    {
        return x * x + y * y + z * z + w * w;
    }
    Quaternion Quaternion::Normalized() const
    {
        float len = Length();
        if (Near(len, 0.0f))
            return identity;
        float inv = 1.0f / len;
        return Quaternion(x * inv, y * inv, z * inv, w * inv);
    }
    Quaternion Quaternion::Conjugate() const
    {
        return Quaternion(-x, -y, -z, w);
    }
    Quaternion Quaternion::Inverse() const
    {
        float sqr = SqrLength();
        if (Near(sqr, 0.0f))
            return identity;
        float inv = 1.0f / sqr;
        return Quaternion(-x * inv, -y * inv, -z * inv, w * inv);
    }
    bool Quaternion::IsIdentity(float eps) const
    {
        return Near(x, 0.0f, eps)
            && Near(y, 0.0f, eps)
            && Near(z, 0.0f, eps)
            && Near(Abs(w), 1.0f, eps);
    }

    bool operator==(const Quaternion& a, const Quaternion& b)
    {
        return Near(a.x, b.x)
            && Near(a.y, b.y)
            && Near(a.z, b.z)
            && Near(a.w, b.w);
    }
    bool operator!=(const Quaternion& a, const Quaternion& b)
    {
        return !(a == b);
    }

    Quaternion operator*(const Quaternion& a, const Quaternion& b)
    {
        return Quaternion
        {
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
        };
    }
    Vector3 operator*(const Quaternion& q, const Vector3& v)
    {
        // v' = v + 2w(u×v) + 2u×(u×v)，令 t = 2(u×v) 后只需两次叉积
        Vector3 u(q.x, q.y, q.z);
        Vector3 t = Cross(u, v) * 2.0f;
        return v + t * q.w + Cross(u, t);
    }

    float Dot(const Quaternion& a, const Quaternion& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    }

    float Angle(const Quaternion& a, const Quaternion& b)
    {
        // |dot| 同时处理 q 与 -q 同旋转的情况，结果落在 [0, π]
        float d = Abs(Dot(a.Normalized(), b.Normalized()));
        return 2.0f * Acos(d);
    }
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Quaternion>(const Math::Quaternion& value)
    {
        return StringFormat("(", value.x, ",",
                                 value.y, ",",
                                 value.z, ",",
                                 value.w, ")");
    }
}
