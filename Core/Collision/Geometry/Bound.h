#pragma once
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    struct Bound
    {
        Math::Vector3 center;
        Math::Vector3 extents;

        Bound() = default;
        Bound(const Math::Vector3& min, const Math::Vector3& max);

        explicit operator bool() const;
        Bound& operator+=(const Bound& other);
        Bound& operator*=(float scale);
        Math::Vector3 Min() const;
        Math::Vector3 Max() const;
        float SurfaceArea() const;
    };

    bool operator==(const Bound& a, const Bound& b);
    Bound operator+(const Bound& a, const Bound& b);
    Bound operator*(const Bound& bound, float scale);
    Bound operator*(float scale, const Bound& bound);

    bool Intersect(const Bound& a, const Bound& b);
    bool Contains(const Bound& a, const Bound& b);
}
