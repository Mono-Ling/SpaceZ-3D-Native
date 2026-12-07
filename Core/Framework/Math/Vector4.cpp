#include <Core/Framework/Math/Vector4.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/SIMD/float4x4.h>
using namespace SpaceZ_3D::SIMD;

namespace SpaceZ_3D::Math
{
    using SIMD::operator+;
    using SIMD::operator-;
    using SIMD::operator*;
    using SIMD::operator/;

    Vector4::Vector4(float4 vec)
    {
        Store(value, vec);
    }

    Vector4::operator SIMD::float4() const
    {
        return Load(value);
    }
    Vector4::operator Vector3() const
    {
        return Vector3(Value<0>(), Value<1>(), Value<2>());
    }
    Vector4 Vector4::operator-() const
    {
        return Vector4(Set() - Load(value));
    }

    bool operator==(const Vector4& a, const Vector4& b)
    {
        return Near(a, b);
    }
    bool operator!=(const Vector4& a, const Vector4& b)
    {
        return !(a == b);
    }
    Vector4 operator+(const Vector4& a, const Vector4& b)
    {
        return Vector4(Load(a.value) + Load(b.value));
    }
    Vector4 operator-(const Vector4& a, const Vector4& b)
    {
        return Vector4(Load(a.value) - Load(b.value));
    }
    Vector4 operator*(const Vector4& vec, float scale)
    {
        return Vector4(Load(vec.value) * Set(scale));
    }
    Vector4 operator*(float scale, const Vector4& vec)
    {
        return Vector4(Load(vec.value) * Set(scale));
    }

    float Dot(const Vector4& a, const Vector4& b)
    {
        return a.Value<0>() * b.Value<0>()
             + a.Value<1>() * b.Value<1>()
             + a.Value<2>() * b.Value<2>()
             + a.Value<3>() * b.Value<3>();
    }
    Vector4 DotGroup(const Vector4 group[4], const Vector4& vec)
    {
        if(!group)
            return Vector4::zero;
        float4x4 m
        {
            static_cast<float4>(group[0]),
            static_cast<float4>(group[1]),
            static_cast<float4>(group[2]),
            static_cast<float4>(group[3])
        };
        return Vector4(m * static_cast<float4>(vec));
    }

    template<>
    bool Near(const Vector4& a, const Vector4& b, float eps)
    {
        return Near(a.Value<0>(), b.Value<0>(), eps)
            && Near(a.Value<1>(), b.Value<1>(), eps)
            && Near(a.Value<2>(), b.Value<2>(), eps)
            && Near(a.Value<3>(), b.Value<3>(), eps);
    }
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Vector4>(const Math::Vector4& value)
    {
        return StringFormat("(", value.Value<0>(), ",",
                                 value.Value<1>(), ",",
                                 value.Value<2>(), ",",
                                 value.Value<3>(), ")");
    }
}
