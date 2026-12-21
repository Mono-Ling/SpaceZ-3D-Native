#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Collision/Info/CollisionInfo.h>
#include <utility>
#include <vector>

namespace SpaceZ_3D::Collision
{
    struct CollisionPair
    {
        std::pair<ColliderHandle, ColliderHandle> colliders;
        std::pair<RigidbodyHandle, RigidbodyHandle> bodies;
        std::vector<CollisionInfo> infos;

        inline explicit operator bool() const
        {
            return colliders.first && colliders.second
                && (bodies.first || bodies.second)
                && !infos.empty();
        }
    };
}
