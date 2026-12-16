#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/SIMD/float4x4.h>
using namespace SpaceZ_3D::SIMD;

namespace SpaceZ_3D::Math
{
    using SIMD::operator*;
    using SIMD::operator+;
    using SIMD::operator-;
    using SIMD::operator/;

    Vector3::Vector3(float4 vec)
    {
        alignas(16) float arr[4];
        Store(arr, vec);
        x = arr[0];
        y = arr[1];
        z = arr[2];
    }

    Vector3::operator SIMD::float4() const
    {
        return Set(x, y, z, 0.0f);
    }
    void Vector3::operator+=(const Vector3& other)
    {
        *this = (float4)*this + (float4)other;
    }
    void Vector3::operator-=(const Vector3& other)
    {
        *this = (float4)*this - (float4)other;
    }
    void Vector3::operator*=(float scale)
    {
        *this = (float4)*this * Set(scale, scale, scale, 0.0f);
    }
    void Vector3::operator*=(const Vector3& other)
    {
        *this = (float4)*this * (float4)other;
    }
    void Vector3::operator/=(float scale)
    {
        if (Near(scale, 0.0f))
            scale = scale > 0 ? Epsilon : -Epsilon;
        *this = (float4)*this / Set(scale, scale, scale, 1.0f);
    }
    Vector3 Vector3::operator-() const
    {
        return Vector3(-x, -y, -z);
    }
    Vector3& Vector3::operator=(SIMD::float4 vec)
    {
        alignas(16) float arr[4];
        Store(arr, vec);
        x = arr[0];
        y = arr[1];
        z = arr[2];
        return *this;
    }

    float Vector3::Length() const
    {
        return Sqrt(x * x + y * y + z * z);
    }
    float Vector3::SqrLength() const
    {
        return x * x + y * y + z * z;
    }
    Vector3 Vector3::Normalized() const
    {
        auto len = Length();
        if(Near(len, 0.0f))
            return zero;
        return *this / len;
    }
    Vector3 Vector3::ProjectionVector(const Vector3& axis) const
    {
        auto dir = axis.Normalized();
        return Dot(dir, *this) * dir;
    }

    bool operator==(const Vector3& a, const Vector3& b)
    {
        return Near(a, b);
    }
    bool operator!=(const Vector3& a, const Vector3& b)
    {
        return !(a == b);
    }
    Vector3 operator+(const Vector3& a, const Vector3& b)
    {
        return Vector3(static_cast<float4>(a) + static_cast<float4>(b));
    }
    Vector3 operator-(const Vector3& a, const Vector3& b)
    {
        return Vector3(static_cast<float4>(a) - static_cast<float4>(b));
    }
    Vector3 operator*(const Vector3& v, float scale)
    {
        return Vector3(static_cast<float4>(v) * Set(scale));
    }
    Vector3 operator*(float scale, const Vector3& v)
    {
        return Vector3(static_cast<float4>(v) * Set(scale));
    }
    Vector3 operator*(const Vector3& a, const Vector3& b)
    {
        return Vector3((float4)a * (float4)b);
    }
    Vector3 operator/(const Vector3& v, float scale)
    {
        if (Near(scale, 0.0f))
            scale = scale > 0 ? Epsilon : -Epsilon;
        return Vector3(static_cast<float4>(v) / Set(scale));
    }
    Vector3 operator/(float scale, const Vector3& v)
    {
        return Vector3
        {
            scale / Max(v.x, Epsilon),
            scale / Max(v.y, Epsilon),
            scale / Max(v.z, Epsilon),
        };
    }
    float Distance(const Vector3& a, const Vector3& b)
    {
        return (b - a).Length();
    }
    float Dot(const Vector3& a, const Vector3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
    Vector3 DotGroup(Vector3 group[4], const Vector3& vec)
    {
        if(!group)
            return Vector3::zero;
        float4x4 m
        {
            static_cast<float4>(group[0]),
            static_cast<float4>(group[1]),
            static_cast<float4>(group[2]),
            static_cast<float4>(group[3]),
        };
        float4 v = static_cast<float4>(vec);
        float4 sum = m.columns[0] * Broadcast<0>(v);
        sum = FMAdd(m.columns[1], Broadcast<1>(v), sum);
        sum = FMAdd(m.columns[2], Broadcast<2>(v), sum);
        return Vector3(sum);
    }
    Vector3 Cross(const Vector3& a, const Vector3& b)
    {
        return Vector3
        {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }
    bool IsCollinear(const Vector3& a, const Vector3& b, const Vector3& c)
    {
        return Near(Cross(b - a, c - a).Length(), 0.0f);
    }
    float PointToLineDistance(const Vector3& point, const Vector3& a, const Vector3& b)
    {
        if(Near(a, b))
            return Distance(point, a);
        auto AB = b - a;
        return Cross(point - a, AB).Length() / AB.Length();
    }
    float PointToLineSegDistance(const Vector3& point, const Vector3& a, const Vector3& b)
    {
        if(Near(a, b))
            return Distance(point, a);
        auto AB = b - a;
        if(LessNear(Dot(point - a, AB), 0.0f))
            return Distance(point, a);
        if(LessNear(Dot(point - b, a - b), 0.0f))
            return Distance(point, b);
        return Cross(point - a, AB).Length() / AB.Length();
    }

    template<>
    Vector3 Min<Vector3>(const Vector3& a, const Vector3& b)
    {
        return Vector3(SIMD::Min((float4)a, (float4)b));
    }
    template<>
    Vector3 Max<Vector3>(const Vector3& a, const Vector3& b)
    {
        return Vector3(SIMD::Max((float4)a, (float4)b));
    }
    template<>
    bool Near(const Vector3& a, const Vector3& b, float eps)
    {
        return Near(a.x, b.x, eps)
            && Near(a.y, b.y, eps)
            && Near(a.z, b.z, eps);
    }
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Vector3>(const Math::Vector3& value)
    {
        return StringFormat("(", value.x, ",", value.y, ",", value.z, ")");
    }
}
