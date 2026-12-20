#pragma once
#include <Core/Object/PhyObject.h>
#include <utility>

namespace SpaceZ_3D::Collision
{
    struct BroadCollisionPair
    {
        std::pair<ColliderHandle, ColliderHandle> colliders;
        std::pair<RigidbodyHandle, RigidbodyHandle> bodies;

        BroadCollisionPair() = default;
        BroadCollisionPair(const std::pair<ColliderHandle, ColliderHandle>& collider, const std::pair<RigidbodyHandle, RigidbodyHandle>& body)
        : colliders(collider), bodies(body) {}
    };
}
