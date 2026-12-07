#include <Core/Framework/Math/Matrix4x4.h>
using namespace SpaceZ_3D::SIMD;

namespace SpaceZ_3D::Math
{
    Matrix4x4::Matrix4x4(float4x4 m)
    {
        for(int col = 0; col < 4; col++)
            Store(value[col], m.columns[col]);
    }

    Matrix4x4::operator float4x4() const
    {
        return float4x4(value);
    }
    Matrix4x4& Matrix4x4::operator=(float4x4 m)
    {
        for(int col = 0; col < 4; col++)
            Store(value[col], m.columns[col]);
        return *this;
    }
    Matrix4x4 Matrix4x4::Transpose() const
    {
        float4x4 m = static_cast<float4x4>(*this);
        return Matrix4x4(m.Transpose());
    }
    Matrix4x4& Matrix4x4::TransposeSelf()
    {
        float4x4 m = static_cast<float4x4>(*this);
        *this = m.Transpose();
        return *this;
    }

    Matrix4x4 operator*(const Matrix4x4& a, const Matrix4x4& b)
    {
        return Matrix4x4(static_cast<float4x4>(a) * static_cast<float4x4>(b));
    }
    Vector4 operator*(const Matrix4x4& m, const Vector4& v)
    {
        return Vector4(static_cast<float4x4>(m) * static_cast<float4>(v));
    }
}
namespace SpaceZ_3D
{
    template<>
    string ToString<Math::Matrix4x4>(const Math::Matrix4x4& value)
    {
        return StringFormat("[", ToString(Math::Vector4(value.value[0])), ",",
                                 ToString(Math::Vector4(value.value[1])), ",",
                                 ToString(Math::Vector4(value.value[2])), ",",
                                 ToString(Math::Vector4(value.value[3])), "]");
    }
}
