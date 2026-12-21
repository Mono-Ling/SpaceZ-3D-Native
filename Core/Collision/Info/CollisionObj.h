#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Framework/Hash/HashCode.h>
#include <utility>
#include <functional>

namespace SpaceZ_3D::Collision
{
    struct CollisionObj
    {
        std::pair<ColliderHandle, ColliderHandle> colliders;
        std::pair<RigidbodyHandle, RigidbodyHandle> bodies;

        CollisionObj() = default;
        CollisionObj(const std::pair<ColliderHandle, ColliderHandle>& c, const std::pair<RigidbodyHandle, RigidbodyHandle>& b)
        : colliders(c), bodies(b) {}

        inline explicit operator bool() const
        {
            return colliders.first && colliders.second
                && (bodies.first || bodies.second);
        }
        inline CollisionObj Normalized() const
        {
            if(colliders.first < colliders.second)
                return *this;
            return CollisionObj
            {
                {
                    colliders.second,
                    colliders.first,
                },
                {
                    bodies.second,
                    bodies.first,
                },
            };
        }
        inline std::size_t GetHashCode() const
        {
            CollisionObj normal = Normalized();
            return HashCombine
            (
                normal.colliders.first,
                normal.colliders.second,
                normal.bodies.first,
                normal.bodies.second
            );
        }
    };

    inline bool operator==(const CollisionObj& a, const CollisionObj& b)
    {
        CollisionObj f = a.Normalized();
        CollisionObj s = b.Normalized();
        return f.colliders == s.colliders
            && f.bodies == s.bodies;
    }
}

namespace std
{
    template<>
    struct hash<SpaceZ_3D::Collision::CollisionObj>
    {
        inline size_t operator()(const SpaceZ_3D::Collision::CollisionObj& obj) const
        {
            return obj.GetHashCode();
        }
    };
}
