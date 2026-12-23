#pragma once
#include <Core/System/ObjectManager.h>
#include <Core/Framework/Container/HandleSet.h>
#include <Core/Collision/BroadPhase/BVHTree.h>
#include <Core/System/CollisionPairBuffer.h>
#include <Core/Solver/PhySolver.h>
#include <Core/Object/Rigidbody.h>
#include <Core/Object/Collider.h>
#include <Core/Object/PhyObject.h>
#include <Core/Object/ColliderType.h>
#include <Core/Object/ForceMode.h>
#include <Core/Object/CollisionMode.h>
#include <Core/Collision/Info/LayerMask.h>
#include <Core/Collision/NarrowPhase/ConvexState.h>
#include <Core/Collision/NarrowPhase/ContinuousConvexState.h>
#include <Core/Collision/Info/CollisionPair.h>
#include <Core/Collision/Geometry/Ray.h>
#include <Core/Collision/Info/RayHit.h>
#include <Core/Solver/SolveCollisionReq.h>
#include <Core/Framework/Thread/ThreadPool.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <unordered_set>
#include <unordered_map>
#include <concepts>
#include <functional>
#include <utility>

namespace SpaceZ_3D
{
    class PhySystem
    {
        int _subStep;

        ObjectManager<Rigidbody> _bodies;
        ObjectManager<Collider> _colliders;
        std::unordered_map<RigidbodyHandle, HandleSet<Collider>> _dynamicColliders;

        HandleSet<Rigidbody> _dirtyBodies;
        HandleSet<Collider> _dirtyColliders;
        HandleSet<Collider> _continuousColliders;

        Collision::BVHTree _broadPhase;
        CollisionPairBuffer _collisionPairBuffer;
        Solver::PhySolver _solver;
        mutable Thread::ThreadPool _threadPool;

    public:
        PhySystem(int subStep, int iteration)
        : _subStep(subStep >= 1 ? subStep : 1), _solver(iteration >= 1 ? iteration : 1) {}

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

        void SyncTransform();
        void Step(float dt);

        int DirtyBodyCount() const;
        /// @brief 遍历更改刚体
        /// @param func (handle, position, rotation, linearV, angularV)
        void ForeachDirtyBodies(const std::function<void(const RigidbodyHandle&, const Math::Vector3&, const Math::Quaternion&, const Math::Vector3&, const Math::Vector3&)>&) const;
        const CollisionPairBuffer& CollisionBuffer() const;

        std::pair<ColliderHandle, Collision::RayHit> Raycast(const Math::Vector3& origin, const Math::Vector3& dir, float maxDis, const Collision::LayerMask& layer) const;
        std::vector<std::pair<ColliderHandle, Collision::RayHit>> RayAll(const Math::Vector3& origin, const Math::Vector3& dir, float maxDis, const Collision::LayerMask& layer) const;
        bool Linecast(const Math::Vector3& start, const Math::Vector3& end, const Collision::LayerMask& layer) const;

        std::vector<ColliderHandle> OverlapBox(const Math::Vector3& center, const Math::Vector3& halfSize, const Math::Quaternion rot, const Collision::LayerMask& layer) const;
        std::vector<ColliderHandle> OverlapSphere(const Math::Vector3& center, float radius, const Collision::LayerMask& layer) const;
        std::vector<ColliderHandle> OverlapCapsule(const Math::Vector3& center, float radius, float height, const Math::Quaternion rot, const Collision::LayerMask& layer) const;

    private:
        template<typename T>
        requires std::derived_from<T, Collider>
        T* TryGetCollider(const ColliderHandle& handle) const;

        template<>
        Collider* TryGetCollider<Collider>(const ColliderHandle& handle) const;
        Rigidbody* TryGetBody(const RigidbodyHandle& handle) const;

        bool IsContinuousCollider(const ColliderHandle& handle) const;
        void ClearColliderRef(const ColliderHandle& handle);

        void SyncDynamicCollider(const RigidbodyHandle& handle);
        void SyncDirtyCollider();
        void SyncDiscreteBroadPhase(const Collider* collider);
        void SyncContinuousBroadPhase();
        void SyncContinuousBroadPhase(float dt);

        Collision::ConvexState CreateShape(const ColliderHandle&) const;
        Collision::ContinuousConvexState CreateContinuousShape(const ColliderHandle&, const RigidbodyHandle&) const;
        Solver::SolveCollisionReq CreateCollisionSolve(const Collision::CollisionPair&) const;

        void ContinuousCollisionStep(float& time, std::vector<Collision::CollisionPair>&);
        void DiscreteCollisionStep(std::vector<Collision::CollisionPair>&);

        void SubStep(float dt);
        void BodyStep(float dt);
        void TransformStep(float dt);
        void SolveCollisionStep(const std::vector<Solver::SolveCollisionReq>&);

        void ResetBodyForce();

        std::vector<ColliderHandle> OverlapConvex(const Collision::ConvexState& convex, const Collision::LayerMask& layer) const;
    };
}
