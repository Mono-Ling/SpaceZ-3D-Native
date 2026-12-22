#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Object/Transform.h>
#include <Core/Object/CollisionMode.h>
#include <Core/Collision/Info/LayerMask.h>
#include <Core/Collision/Geometry/Bound.h>
#include <Core/Collision/Convex/Convex.h>
#include <Core/Collision/NarrowPhase/ConvexState.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>

namespace SpaceZ_3D
{
    class Collider
    {
        ColliderHandle _handle;
        RigidbodyHandle _body;

    public:
        float staticFriction = 0.0f;
        float dynamicFriction = 0.0f;
        float elasticity = 0.0f;

        CollisionMode collisionMode = CollisionMode::Discrete;
        Collision::LayerMask layer = Collision::LayerMask::Default;

        Transform transform;

        Collider(const ColliderHandle& handle) : _handle(handle) {}
        virtual ~Collider() = default;

        inline ColliderHandle Handle() const { return _handle; }
        inline RigidbodyHandle Body() const { return _body; }
        inline void Body(const RigidbodyHandle& body) { _body = body; }
        inline Math::Vector3 Position() const { return transform.Position(); }
        inline Math::Quaternion Rotation() const { return transform.Rotation(); }

        Collision::ConvexState BakeConvexState() const;
        Collision::Bound BakeBound() const;
        Collision::Bound BakeBound(const Math::Matrix4x4& local2world) const;
        Collision::Bound SweepBound(const Math::Vector3& dx, const Math::Vector3& dr) const;

    protected:
        virtual const Collision::Convex* ConvexPtr() const = 0;

    private:
        Math::Vector3 Support(const Math::Vector3& dir, const Math::Matrix4x4& local2world) const;
    };
}
