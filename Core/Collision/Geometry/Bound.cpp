#include <Core/Collision/Geometry/Bound.h>
using namespace SpaceZ_3D::Math;

namespace SpaceZ_3D::Collision
{
    Bound::Bound(const Vector3& min, const Vector3& max)
    {
        Vector3 realMin = Math::Min(min, max);
        Vector3 realMax = Math::Max(min, max);

        center = (realMin + realMax) / 2.0f;
        extents = (realMax - realMin) / 2.0f;
    }

    Bound::operator bool() const
    {
        return extents.x > 0.0f && extents.y > 0.0f && extents.z > 0.0f;
    }
    Bound& Bound::operator+=(const Bound& other)
    {
        Vector3 min = Math::Min(Min(), other.Min());
        Vector3 max = Math::Max(Max(), other.Max());

        center = (min + max) / 2.0f;
        extents = (max - min) / 2.0f;

        return *this;
    }
    Bound& Bound::operator*=(float scale)
    {
        extents *= scale;
        return *this;
    }
    Vector3 Bound::Min() const
    {
        return center - extents;
    }
    Vector3 Bound::Max() const
    {
        return center + extents;
    }
    float Bound::SurfaceArea() const
    {
        return (extents.x * extents.y + extents.x * extents.z + extents.y * extents.z) * 8.0f;
    }

    bool operator==(const Bound& a, const Bound& b)
    {
        return Near(a.center, b.center) && Near(a.extents, b.extents);
    }
    Bound operator+(const Bound& a, const Bound& b)
    {
        return Bound(Min(a.Min(), b.Min()), Max(a.Max(), b.Max()));
    }
    Bound operator*(const Bound& bound, float scale)
    {
        Bound ans(bound);
        ans.extents *= scale;
        return ans;
    }
    Bound operator*(float scale, const Bound& bound)
    {
        return bound * scale;
    }

    bool Intersect(const Bound& a, const Bound& b)
    {
        Vector3 minA = a.Min();
        Vector3 minB = b.Min();
        Vector3 maxA = a.Max();
        Vector3 maxB = b.Max();

        if(minA.x > maxB.x || maxA.x < minB.x)
            return false;
        if(minA.y > maxB.y || maxA.y < minB.y)
            return false;
        if(minA.z > maxB.z || maxA.z < minB.z)
            return false;
        return true;
    }
    bool Contains(const Bound& a, const Bound& b)
    {
        Vector3 minA = a.Min();
        Vector3 minB = b.Min();
        Vector3 maxA = a.Max();
        Vector3 maxB = b.Max();

        if(minB.x < minA.x || maxB.x > maxA.x)
            return false;
        if(minB.y < minA.y || maxB.y > maxA.y)
            return false;
        if(minB.z < minA.z || maxB.z > maxA.z)
            return false;
        return true;
    }
}
