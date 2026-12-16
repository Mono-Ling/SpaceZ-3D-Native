#pragma once
#include <Core/Collision/Convex/Convex.h>

namespace SpaceZ_3D::Collision
{
    class Sphere : public Convex
    {
    public:
        float radius = 0.5f;

    protected:
        inline Math::Vector3 LocalSupport(const Math::Vector3& dir) const override
        {
            return dir.Normalized() * radius;
        }
        inline std::vector<Math::Vector3> LocalPlane(const Math::Vector3& normal) const override
        {
            if(Math::Near(normal, Math::Vector3::zero))
                return {};
            return {normal.Normalized() * -radius};
        }
    };
}
