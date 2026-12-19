#pragma once
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    struct Ray
    {
        float maxDistance;
        Math::Vector3 center;
        Math::Vector3 direction;

        Ray(const Math::Vector3& center, const Math::Vector3& dir, float maxDis)
        : maxDistance(maxDis), center(center), direction(dir) {}
    };
}
