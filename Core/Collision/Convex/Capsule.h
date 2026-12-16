#pragma once
#include <Core/Collision/Convex/Convex.h>
#include <Core/Framework/Math/Math.h>

namespace SpaceZ_3D::Collision
{
    class Capsule : public Convex
    {
    public:
        float radius = 0.5f;
        float height = 1.0f;

    protected:
        inline Math::Vector3 LocalSupport(const Math::Vector3& dir) const override
        {
            float halfH = height / 2.0f;
            float y = dir.y > 0.0f ? halfH : (dir.y < 0.0f ? -halfH : 0.0f);
            return Math::Vector3(0.0f, y, 0.0f) + dir.Normalized() * radius;
        }
        inline std::vector<Math::Vector3> LocalPlane(const Math::Vector3& normal) const override
        {
            if(Math::Near(normal, Math::Vector3::zero))
                return {};
            float halfH = height / 2.0f;
            if(Math::Near(Math::Dot(normal, Math::Vector3::up), 0.0f))
            {
                Math::Vector3 offset = normal.Normalized() * -radius;
                return
                {
                    Math::Vector3::up * -halfH + offset,
                    Math::Vector3::up * halfH + offset,
                };
            }
            return {LocalSupport(-normal)};
        }
    };
}
