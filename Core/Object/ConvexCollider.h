#pragma once
#include <Core/Object/Collider.h>
#include <Core/Collision/Convex/Convex.h>
#include <Core/Collision/Convex/Box.h>
#include <Core/Collision/Convex/Sphere.h>
#include <Core/Collision/Convex/Capsule.h>
#include <concepts>

namespace SpaceZ_3D
{
    template<typename T>
    requires std::derived_from<T, Collision::Convex>
    class ConvexCollider : public Collider
    {
    public:
        T convex;

        using Collider::Collider;

    protected:
        const Collision::Convex* ConvexPtr() const override
        {
            return &convex;
        }
    };

    using BoxCollider = ConvexCollider<Collision::Box>;
    using SphereCollider = ConvexCollider<Collision::Sphere>;
    using CapsuleCollider = ConvexCollider<Collision::Capsule>;
}
