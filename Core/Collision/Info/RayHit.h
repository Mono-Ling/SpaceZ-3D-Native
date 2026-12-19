#pragma once
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    struct RayHit
    {
        float distance = -1.0f;
        Math::Vector3 point;
        Math::Vector3 normal;
    };
}
