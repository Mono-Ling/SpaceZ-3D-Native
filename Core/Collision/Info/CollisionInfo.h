#pragma once
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    struct CollisionInfo
    {
        float depth = -1.0f;
        Math::Vector3 point;
        Math::Vector3 normal;

        constexpr operator bool() const
        {
            return depth > 0.0f;
        }
    };
}
