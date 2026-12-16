#pragma once
#include <Core/Collision/Convex/Convex.h>
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    class Box : public Convex
    {
    public:
        Math::Vector3 extents = Math::Vector3::one;

    protected:
        Math::Vector3 LocalSupport(const Math::Vector3& dir) const override;
        std::vector<Math::Vector3> LocalPlane(const Math::Vector3& normal) const override;
    };
}
