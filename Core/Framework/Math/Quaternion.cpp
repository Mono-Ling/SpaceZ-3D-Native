#include <Core/Framework/Math/Quaternion.h>

namespace SpaceZ_3D::Math
{
    Quaternion::Quaternion(const Vector3& eulerAngles)
    {
        float hx = eulerAngles.x * 0.5f;
        float hy = eulerAngles.y * 0.5f;
        float hz = eulerAngles.z * 0.5f;

        float sx = Sin(hx), cx = Cos(hx);
        float sy = Sin(hy), cy = Cos(hy);
        float sz = Sin(hz), cz = Cos(hz);

        Quaternion qx(sx, 0.0f, 0.0f, cx);
        Quaternion qy(0.0f, sy, 0.0f, cy);
        Quaternion qz(0.0f, 0.0f, sz, cz);

        // R = Ry·Rx·Rz  <=>  q = qy * qx * qz
        *this = qy * qx * qz;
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
