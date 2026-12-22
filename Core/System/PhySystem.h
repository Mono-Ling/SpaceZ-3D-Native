#pragma once
#include <Core/System/ObjectManager.h>
#include <Core/Framework/Container/HandleSet.h>
#include <Core/Collision/BroadPhase/BVHTree.h>
#include <Core/Object/PhyObject.h>
#include <Core/Object/ColliderType.h>
#include <Core/Object/ForceMode.h>
#include <Core/Object/CollisionMode.h>
#include <Core/Collision/Info/LayerMask.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <unordered_set>
#include <unordered_map>
#include <concepts>

namespace SpaceZ_3D
{
    class PhySystem
    {
        ObjectManager<Rigidbody> _bodies;
        ObjectManager<Collider> _colliders;
        std::unordered_map<RigidbodyHandle, HandleSet<Collider>> _dynamicColliders;

        HandleSet<Rigidbody> _dirtyBodies;
        HandleSet<Collider> _dirtyColliders;
        HandleSet<Collider> _continuousColliders;

        Collision::BVHTree _broadPhase;

    public:
        RigidbodyHandle CreateBody();
        ColliderHandle CreateCollider(ColliderType type);
        bool DestroyBody(const RigidbodyHandle& handle);
        bool DestroyCollider(const ColliderHandle& handle);
        void SetColliderBody(const ColliderHandle& handle, const RigidbodyHandle& body);

        void SetBodyProperty(const RigidbodyHandle& handle, float mass, const Math::Vector3& inertia, bool useGravity, float lDrag, float aDrag);
        void SetVelocity(const RigidbodyHandle& handle, const Math::Vector3& lv, const Math::Vector3& av);

        void SetColliderProperty(const ColliderHandle& handle, float sf, float df, float e);
        void SetColliderCollision(const ColliderHandle& handle, const Collision::LayerMask& layer, CollisionMode mode);

        void SetTransform(const RigidbodyHandle& handle, const Math::Vector3& pos, const Math::Quaternion& rot, const Math::Vector3& scale);
        void SetLocalTransform(const ColliderHandle& handle, const Math::Vector3& pos, const Math::Quaternion& rot, const Math::Vector3& scale);

        void SetBoxCollider(const ColliderHandle& handle, const Math::Vector3& halfSize);
        void SetSphereCollider(const ColliderHandle& handle, float r);
        void SetCapsuleCollider(const ColliderHandle& handle, float r, float h);

        void AddForce(const RigidbodyHandle& handle, const Math::Vector3& force, ForceMode mode);
        void AddTorque(const RigidbodyHandle& handle, const Math::Vector3& torque, ForceMode mode);

    private:
        template<typename T>
        requires std::derived_from<T, Collider>
        T* TryGetCollider(const ColliderHandle& handle) const;

        template<>
        Collider* TryGetCollider<Collider>(const ColliderHandle& handle) const;
        Rigidbody* TryGetBody(const RigidbodyHandle& handle) const;

        bool IsContinuousCollider(const ColliderHandle& handle) const;
        void ClearColliderRef(const ColliderHandle& handle);

        void SynDynamicCollider(const RigidbodyHandle& handle);
        void SynDirtyCollider();
        void SynDiscreteBroadPhase(const Collider* collider);
        void SynContinuousBroadPhase(float dt);
    };
}
