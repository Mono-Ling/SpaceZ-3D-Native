#pragma once
#include <Core/Collision/Geometry/Bound.h>
#include <Core/Collision/Info/LayerMask.h>
#include <Core/Collision/Info/BroadCollisionPair.h>

namespace SpaceZ_3D::Collision
{
    struct BVHObject
    {
        LayerMask layer;
        ColliderHandle collider;
        RigidbodyHandle body;
        Bound bound;

        BVHObject() = default;
        BVHObject(const ColliderHandle& collider, const RigidbodyHandle& body, const LayerMask& layer, const Bound& bound)
        : collider(collider), body(body), layer(layer), bound(bound) {}

        inline explicit operator bool() const
        {
            return (bool)collider;
        }
    };
    inline bool Intersect(const BVHObject& a, const BVHObject& b)
    {
        if(a.body == b.body)
            return false;
        return Intersects(a.layer, b.layer)
            && Intersect(a.bound, b.bound);
    }
    inline BroadCollisionPair GetCollisionPair(const BVHObject& a, const BVHObject& b)
    {
        return BroadCollisionPair({a.collider, b.collider}, {a.body, b.body});
    }
}
