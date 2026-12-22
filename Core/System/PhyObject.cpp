#include <Core/System/PhySystem.h>
#include <Core/Object/ConvexCollider.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Debug/Debug.h>
#include <memory>
#include <utility>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
#pragma region Public
    RigidbodyHandle PhySystem::CreateBody()
    {
        RigidbodyHandle handle = _bodies.PeekNextHandle();
        if(!_bodies.TryAdd(handle, make_unique<Rigidbody>(handle)))
        {
            Debug::LogError("[PhyObject] 刚体创建失败");
            return RigidbodyHandle::null;
        }
        _dynamicColliders.emplace(handle, HandleSet<Collider>());
        return handle;
    }
    ColliderHandle PhySystem::CreateCollider(ColliderType type)
    {
        ColliderHandle handle = _colliders.PeekNextHandle();
        unique_ptr<Collider> ptr;
        switch(type)
        {
        case ColliderType::Box:
            ptr = make_unique<BoxCollider>(handle);
            break;

        case ColliderType::Sphere:
            ptr = make_unique<SphereCollider>(handle);
            break;

        case ColliderType::Capsule:
            ptr = make_unique<CapsuleCollider>(handle);
            break;

        default:
            Debug::LogWarning("[PhyObject] 无效碰撞体类型，碰撞体创建失败");
            return ColliderHandle::null;
        }

        if(!_colliders.TryAdd(handle, move(ptr)))
        {
            Debug::LogError("[PhyObject] 碰撞体创建失败");
            return ColliderHandle::null;
        }
        _dirtyColliders.TryAdd(handle);
        return handle;
    }
    bool PhySystem::DestroyBody(const RigidbodyHandle& handle)
    {
        if(!_bodies.TryRemove(handle))
            return false;
        auto it = _dynamicColliders.find(handle);
        if(it == _dynamicColliders.end())
            return true;
        auto& colliders = it->second;
        colliders.ForEach([&](const ColliderHandle& collider)
        {
            _colliders.TryRemove(collider);
            ClearColliderRef(collider);
        });
        _dynamicColliders.erase(it);
        return true;
    }
    bool PhySystem::DestroyCollider(const ColliderHandle& handle)
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return false;
        RigidbodyHandle body = collider->Body();
        if(!_colliders.TryRemove(handle))
            return false;

        ClearColliderRef(handle);

        if(!_bodies.Contains(body))
            return true;
        auto it = _dynamicColliders.find(body);
        if(it == _dynamicColliders.end())
            return true;
        it->second.TryRemove(handle);
        return true;
    }
    void PhySystem::SetColliderBody(const ColliderHandle& handle, const RigidbodyHandle& body)
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return;
        RigidbodyHandle oldBody = collider->Body();
        if(oldBody == body)
            return;
        if(_bodies.Contains(oldBody))
        {
            auto it = _dynamicColliders.find(oldBody);
            if(it != _dynamicColliders.end())
                it->second.TryRemove(handle);
            collider->transform.SetParent({});
        }

        // 无效 body 与 null 同路径降级为静态

        Rigidbody* bodyPtr = TryGetBody(body);
        if(bodyPtr)
        {
            _dynamicColliders[body].TryAdd(handle);
            collider->transform.SetParent(bodyPtr->TransformPtr());
            collider->Body(body);
        }
        else
            collider->Body(RigidbodyHandle::null);

        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::SetBodyProperty(const RigidbodyHandle& handle, float mass, const Vector3& inertia, bool useGravity, float lDrag, float aDrag)
    {
        Rigidbody* body = TryGetBody(handle);
        if(!body)
            return;
        body->mass = Max(mass, Epsilon);
        body->inertia = Max(inertia, Vector3(Epsilon, Epsilon, Epsilon));
        body->useGravity = useGravity;
        body->linearDrag = Clamp01(lDrag);
        body->angularDrag = Clamp01(aDrag);
    }
    void PhySystem::SetVelocity(const RigidbodyHandle& handle, const Vector3& lv, const Vector3& av)
    {
        Rigidbody* body = TryGetBody(handle);
        if(!body)
            return;
        body->linearVelocity = lv;
        body->angularVelocity = av;
    }
    void PhySystem::SetColliderProperty(const ColliderHandle& handle, float sf, float df, float e)
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return;
        collider->staticFriction = Max(sf, 0.0f);
        collider->dynamicFriction = Max(df, 0.0f);
        collider->elasticity = Clamp01(e);
    }
    void PhySystem::SetColliderCollision(const ColliderHandle& handle, const Collision::LayerMask& layer, CollisionMode mode)
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return;
        if(collider->layer == layer && collider->collisionMode == mode)
            return;

        collider->layer = layer;
        collider->collisionMode = mode;

        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::SetTransform(const RigidbodyHandle& handle, const Vector3& pos, const Quaternion& rot, const Vector3& scale)
    {
        Rigidbody* body = TryGetBody(handle);
        if(!body)
            return;

        Transform& transform = body->GetTransform();
        transform.LocalPosition(pos);
        transform.LocalRotation(rot);
        transform.LocalScale(scale);

        auto& colliders = _dynamicColliders[handle];
        colliders.ForEach([&](const ColliderHandle& collider)
        {
            _dirtyColliders.TryAdd(collider);
        });
    }
    void PhySystem::SetLocalTransform(const ColliderHandle& handle, const Vector3& pos, const Quaternion& rot, const Vector3& scale)
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return;

        Transform& transform = collider->transform;
        transform.LocalPosition(pos);
        transform.LocalRotation(rot);
        transform.LocalScale(scale);

        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::SetBoxCollider(const ColliderHandle& handle, const Vector3& halfSize)
    {
        BoxCollider* collider = TryGetCollider<BoxCollider>(handle);
        if(!collider)
            return;
        collider->convex.extents = Vector3(Abs(halfSize.x), Abs(halfSize.y), Abs(halfSize.z));
        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::SetSphereCollider(const ColliderHandle& handle, float r)
    {
        SphereCollider* collider = TryGetCollider<SphereCollider>(handle);
        if(!collider)
            return;
        collider->convex.radius = Abs(r);
        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::SetCapsuleCollider(const ColliderHandle& handle, float r, float h)
    {
        CapsuleCollider* collider = TryGetCollider<CapsuleCollider>(handle);
        if(!collider)
            return;
        collider->convex.radius = Abs(r);
        collider->convex.height = Abs(h);
        _dirtyColliders.TryAdd(handle);
    }
    void PhySystem::AddForce(const RigidbodyHandle& handle, const Vector3& force, ForceMode mode)
    {
        Rigidbody* body = TryGetBody(handle);
        if(!body)
            return;
        body->AddForce(force, mode);
    }
    void PhySystem::AddTorque(const RigidbodyHandle& handle, const Vector3& torque, ForceMode mode)
    {
        Rigidbody* body = TryGetBody(handle);
        if(!body)
            return;
        body->AddTorque(torque, mode);
    }
#pragma endregion

#pragma region Private
    template<typename T>
    requires derived_from<T, Collider>
    T* PhySystem::TryGetCollider(const ColliderHandle& handle) const
    {
        Collider* ptr = nullptr;
        if(!_colliders.TryGet(handle, ptr) || !ptr)
            return nullptr;
        return dynamic_cast<T*>(ptr);
    }

    template<>
    Collider* PhySystem::TryGetCollider<Collider>(const ColliderHandle& handle) const
    {
        Collider* ptr = nullptr;
        if(!_colliders.TryGet(handle, ptr))
            return nullptr;
        return ptr;
    }
    Rigidbody* PhySystem::TryGetBody(const RigidbodyHandle& handle) const
    {
        Rigidbody* ptr = nullptr;
        if(!_bodies.TryGet(handle, ptr))
            return nullptr;
        return ptr;
    }

    bool PhySystem::IsContinuousCollider(const ColliderHandle& handle) const
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return false;
        if(collider->collisionMode != CollisionMode::Continuous)
            return false;
        return _bodies.Contains(collider->Body());
    }
    void PhySystem::ClearColliderRef(const ColliderHandle& handle)
    {
        _broadPhase.Remove(handle);
        _dirtyColliders.TryRemove(handle);
        _continuousColliders.TryRemove(handle);
    }

    void PhySystem::SyncDynamicCollider(const RigidbodyHandle& handle)
    {
        if(!_bodies.Contains(handle))
            return;
        auto& colliders = _dynamicColliders[handle];
        colliders.ForEach([&](const ColliderHandle& handle)
        {
            _dirtyColliders.TryAdd(handle);
        });
    }
    void PhySystem::SyncDirtyCollider()
    {
        if(!_dirtyColliders.Size())
            return;

        _dirtyColliders.ForEach([&](const ColliderHandle& handle)
        {
            Collider* collider = TryGetCollider<Collider>(handle);
            if(!collider)
                return;

            if(!IsContinuousCollider(handle))
            {
                SyncDiscreteBroadPhase(collider);
                _continuousColliders.TryRemove(handle);
            }
            else
                _continuousColliders.TryAdd(handle);
        });

        _dirtyColliders.Clear();
    }
    void PhySystem::SyncDiscreteBroadPhase(const Collider* collider)
    {
        if(!collider)
            return;

        Bound bound = collider->BakeBound();
        if(!_broadPhase.Update(collider->Handle(), collider->Body(), collider->layer, bound))
            _broadPhase.Insert(collider->Handle(), collider->Body(), collider->layer, bound);
    }
    void PhySystem::SyncContinuousBroadPhase()
    {
        if(!_continuousColliders.Size())
            return;
        _continuousColliders.ForEach([&](const ColliderHandle& handle)
        {
            Collider* collider = TryGetCollider<Collider>(handle);
            if(!collider)
                return;
            Bound bound = collider->BakeBound();
            if(!_broadPhase.Update(collider->Handle(), collider->Body(), collider->layer, bound))
                _broadPhase.Insert(collider->Handle(), collider->Body(), collider->layer, bound);
        });
    }
    void PhySystem::SyncContinuousBroadPhase(float dt)
    {
        if(dt < 0.0f || !_continuousColliders.Size())
            return;
        _continuousColliders.ForEach([&](const ColliderHandle& handle)
        {
            Collider* collider = TryGetCollider<Collider>(handle);
            if(!collider)
                return;
            Rigidbody* body = TryGetBody(collider->Body());
            if(!body)
            {
                Debug::LogErrorFormat("[PhyObject] 无效（静态）连续碰撞检测刚体，状态泄露 Handle:", handle);
                return;
            }

            Vector3 dx = body->linearVelocity * dt;
            Vector3 dr = body->angularVelocity * dt;
            Bound sweep = collider->SweepBound(dx, dr);
            if(!_broadPhase.Update(collider->Handle(), collider->Body(), collider->layer, sweep))
                _broadPhase.Insert(collider->Handle(), collider->Body(), collider->layer, sweep);
        });
    }
#pragma endregion
}
