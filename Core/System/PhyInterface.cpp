#include <Core/System/PhySystem.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
    void PhySystem::SyncTransform()
    {
        SyncDirtyCollider();
        SyncContinuousBroadPhase();
    }

    int PhySystem::GetDirtyBodyCount() const
    {
        return (int)_dirtyBodies.Size();
    }

    void PhySystem::ForeachDirtyBodies(const function<void(const RigidbodyHandle&, const Vector3&, const Quaternion&, const Vector3&, const Vector3&)>& func) const
    {
        if(!_dirtyBodies.Size() || !func)
            return;
        _dirtyBodies.ForEach([&](const RigidbodyHandle& handle)
        {
            Rigidbody* body = TryGetBody(handle);
            if(!body)
                return;

            func(handle, body->Position(), body->Rotation(), body->linearVelocity, body->angularVelocity);
        });
    }
}
