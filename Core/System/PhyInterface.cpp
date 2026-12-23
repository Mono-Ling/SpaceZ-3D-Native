#include <Core/System/PhySystem.h>
#include <Core/Collision/NarrowPhase/NarrowPhase.h>
#include <Core/Collision/NarrowPhase/Raycast.h>
#include <Core/Collision/Convex/Box.h>
#include <Core/Collision/Convex/Sphere.h>
#include <Core/Collision/Convex/Capsule.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Framework/Math/Math.h>
#include <mutex>
#include <algorithm>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
    void PhySystem::SyncTransform()
    {
        SyncDirtyCollider();
        SyncContinuousBroadPhase();
    }

    int PhySystem::DirtyBodyCount() const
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

    const CollisionPairBuffer& PhySystem::CollisionBuffer() const
    {
        return _collisionPairBuffer;
    }

#pragma region  Overlap
    vector<ColliderHandle> PhySystem::OverlapBox(const Vector3& center, const Vector3& halfSize, const Quaternion rot, const LayerMask& layer) const
    {
        Box box;
        box.extents = Vector3(Abs(halfSize.x), Abs(halfSize.y), Abs(halfSize.z));
        ConvexState convex(&box, TR(center, rot));
        return OverlapConvex(convex, layer);
    }
    vector<ColliderHandle> PhySystem::OverlapSphere(const Math::Vector3& center, float radius, const LayerMask& layer) const
    {
        Sphere sphere;
        sphere.radius = Abs(radius);
        ConvexState convex(&sphere, TranslateMatrix(center));
        return OverlapConvex(convex, layer);
    }
    vector<ColliderHandle> PhySystem::OverlapCapsule(const Vector3& center, float radius, float height, const Quaternion rot, const LayerMask& layer) const
    {
        Capsule capsule;
        capsule.radius = Abs(radius);
        capsule.height = Abs(height);
        ConvexState convex(&capsule, TR(center, rot));
        return OverlapConvex(convex, layer);
    }
    vector<ColliderHandle> PhySystem::OverlapConvex(const ConvexState& convex, const LayerMask& layer) const
    {
        if(!convex)
            return {};

        Vector3 max
        {
            convex.Support(Vector3::right).x,
            convex.Support(Vector3::up).y,
            convex.Support(Vector3::forward).z,
        };
        Vector3 min
        {
            convex.Support(-Vector3::right).x,
            convex.Support(-Vector3::up).y,
            convex.Support(-Vector3::forward).z,
        };
        Bound bound(min, max);
        auto broadPairs = _broadPhase.BoundOverlap(bound, layer);

        mutex objLock;
        mutex ansLock;
        vector<ColliderHandle> ans;
        _threadPool.Reset(broadPairs.size());
        for(auto& bp : broadPairs)
        {
            auto& p = bp;
            _threadPool.Run([&]()
            {
                ConvexState curr;
                {
                    lock_guard<mutex> guard(objLock);
                    curr = CreateShape(p.first);
                }
                if(!curr)
                    return;

                Simplex simplex;
                if(!GJK(convex, curr, simplex))
                    return;

                lock_guard<mutex> guard(ansLock);
                ans.emplace_back(p.first);
            });
        }
        _threadPool.Wait();
        return ans;
    }

    vector<pair<ColliderHandle, RayHit>> PhySystem::RayAll(const Vector3& origin, const Vector3& dir, float maxDis, const LayerMask& layer) const
    {
        if(Near(dir, Vector3::zero) || LessNear(maxDis, 0.0f))
            return {};

        Ray ray(origin, dir.Normalized(), maxDis);
        auto broadPairs = _broadPhase.Overlap([&](const Bound& b, const LayerMask& l)
        {
            return Intersects(l, layer) && ray.IsIntersect(b);
        });

        mutex objLock;
        mutex ansLock;
        vector<pair<ColliderHandle, RayHit>> ans;
        _threadPool.Reset(broadPairs.size());
        for(auto& bp : broadPairs)
        {
            auto& p = bp;
            _threadPool.Run([&]()
            {
                ConvexState curr;
                {
                    lock_guard<mutex> guard(objLock);
                    curr = CreateShape(p.first);
                }
                if(!curr)
                    return;

                RayHit hit;
                if(!Collision::Raycast(ray, curr, hit) || hit.distance < 0.0f)
                    return;

                lock_guard<mutex> guard(ansLock);
                ans.emplace_back(p.first, hit);
            });
        }
        _threadPool.Wait();

        static auto compare = [](const pair<ColliderHandle, RayHit>& a, const pair<ColliderHandle, RayHit>& b)
        {
            return a.second.distance < b.second.distance;
        };

        sort(ans.begin(), ans.end(), compare);
        return ans;
    }
#pragma endregion

#pragma region Raycast
    pair<ColliderHandle, RayHit> PhySystem::Raycast(const Vector3& origin, const Vector3& dir, float maxDis, const LayerMask& layer) const
    {
        if(Near(dir, Vector3::zero) || LessNear(maxDis, 0.0f))
            return {ColliderHandle::null, {}};

        auto hits = RayAll(origin, dir, maxDis, layer);
        if(hits.empty())
            return {ColliderHandle::null, {}};

        return hits.front();
    }
    bool PhySystem::Linecast(const Vector3& start, const Vector3& end, const LayerMask& layer) const
    {
        if(Near(start, end))
            return false;
        Vector3 offset = end - start;
        Ray ray(start, offset.Normalized(), offset.Length());
        auto broadPairs = _broadPhase.Overlap([&](const Bound& b, const LayerMask& l)
        {
            return Intersects(l, layer) && ray.IsIntersect(b);
        });

        mutex objLock;
        atomic<bool> ans(false);
        _threadPool.Reset(broadPairs.size());
        for(auto& bp : broadPairs)
        {
            auto& p = bp;
            _threadPool.Run([&]()
            {
                ConvexState curr;
                {
                    lock_guard<mutex> guard(objLock);
                    curr = CreateShape(p.first);
                }
                if(!curr)
                    return;

                Simplex simlex;
                if(!Collision::LineGJK(start, end, curr, simlex))
                    return;

                if(!ans)
                    ans.store(true);
            });
        }
        _threadPool.Wait();

        return ans;
    }
#pragma endregion
}
