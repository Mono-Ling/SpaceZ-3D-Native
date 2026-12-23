#include <Core/System/PhySystem.h>
#include <Core/Collision/NarrowPhase/NarrowPhase.h>
#include <mutex>
#include <algorithm>
#include <utility>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Solver;
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
    constexpr float MIN_CCD_STEP = 0.001f;
    constexpr int MAX_CCD_ITERATION = 16;

#pragma region Data
    ConvexState PhySystem::CreateShape(const ColliderHandle& handle) const
    {
        Collider* collider = TryGetCollider<Collider>(handle);
        if(!collider)
            return {};
        return collider->BakeConvexState();
    }
    ContinuousConvexState PhySystem::CreateContinuousShape(const ColliderHandle& c, const RigidbodyHandle& b) const
    {
        Collider* collider = TryGetCollider<Collider>(c);
        Rigidbody* body = TryGetBody(b);

        ContinuousConvexState ans;
        if(!collider)
            return ans;
        ans.state = collider->BakeConvexState();
        if(body)
        {
            ans.linearVelocity = body->linearVelocity;
            ans.angularVelocity = body->angularVelocity;
        }
        return ans;
    }
    SolveCollisionReq PhySystem::CreateCollisionSolve(const CollisionPair& p) const
    {
        SolveCollisionReq req;
        if(!p)
            return req;

        req.colliders =
        {
            TryGetCollider<Collider>(p.colliders.first),
            TryGetCollider<Collider>(p.colliders.second),
        };
        req.bodies =
        {
            TryGetBody(p.bodies.first),
            TryGetBody(p.bodies.second),
        };
        req.infos = p.infos;
        return req;
    }
#pragma endregion

#pragma region Collision
    void PhySystem::ContinuousCollisionStep(float& time, vector<CollisionPair>& ans)
    {
        ans.clear();
        if(time <= 0.0f)
            return;

        SyncDirtyCollider();
        SyncContinuousBroadPhase(time);

        if(!_continuousColliders.Size())
            return;

        auto broadPairs = _broadPhase.CollisionPairs();
        if(broadPairs.empty())
            return;

        mutex pairsLock;
        mutex objLock;
        vector<pair<float, CollisionPair>> narrowPairs;
        _threadPool.Reset(broadPairs.size());
        for(auto& bp : broadPairs)
        {
            auto& p = bp;
            _threadPool.Run([&]()
            {
                if(!IsContinuousCollider(p.colliders.first) && !IsContinuousCollider(p.colliders.second))
                    return;
                ContinuousConvexState first, second;
                {
                    lock_guard<mutex> lock(objLock);
                    first = CreateContinuousShape(p.colliders.first, p.bodies.first);
                    second = CreateContinuousShape(p.colliders.second, p.bodies.second);
                }

                if(!first || !second)
                    return;

                float toi = time;
                auto cAns = ContinuousDetect(first, second, toi);

                if(!cAns.first)
                    return;

                CollisionPair collisionPair;
                collisionPair.colliders = p.colliders;
                collisionPair.bodies = p.bodies;
                collisionPair.infos = ContactManifold(first.state, second.state, cAns.second);

                if(!collisionPair)
                    return;

                lock_guard<mutex> guard(pairsLock);
                narrowPairs.emplace_back(toi, collisionPair);
            });
        }
        _threadPool.Wait();

        static auto compare = [](const pair<float, CollisionPair>& a, const pair<float, CollisionPair>& b)
        {
            return a.first < b.first;
        };
        static auto upper = [](float val, const pair<float, CollisionPair>& p)
        {
            return val < p.first;
        };

        float minStep = MIN_CCD_STEP * time;
        sort(narrowPairs.begin(), narrowPairs.end(), compare);
        auto it = upper_bound(narrowPairs.begin(), narrowPairs.end(), minStep, upper);

        time = it != narrowPairs.end() ? it->first : time;
        for(auto& p : narrowPairs)
            if(p.first <= time)
                ans.emplace_back(move(p.second));
    }
    void PhySystem::DiscreteCollisionStep(vector<CollisionPair>& ans)
    {
        ans.clear();
        SyncTransform();

        auto broadPairs = _broadPhase.CollisionPairs();
        if(broadPairs.empty())
            return;

        mutex pairsLock;
        mutex objLock;
        _threadPool.Reset(broadPairs.size());
        for(auto& bp : broadPairs)
        {
            auto& curr = bp;
            _threadPool.Run([&]()
            {
                ConvexState first, second;
                {
                    lock_guard<mutex> lock(objLock);
                    first = CreateShape(curr.colliders.first);
                    second = CreateShape(curr.colliders.second);
                }

                if(!first || !second)
                    return;

                Simplex simplex;
                if(!GJK(first, second, simplex))
                    return;

                CollisionPair collisionPair;
                collisionPair.colliders = curr.colliders;
                collisionPair.bodies = curr.bodies;
                collisionPair.infos = ContactManifold(first, second, EPA(first, second, simplex.Points()));

                if(!collisionPair)
                    return;

                lock_guard<mutex> guard(pairsLock);
                ans.emplace_back(move(collisionPair));
            });
        }
        _threadPool.Wait();
    }
#pragma endregion

#pragma region Step
    void PhySystem::Step(float dt)
    {
        if(dt <= 0.0f)
            return;

        _dirtyBodies.Clear();
        _collisionPairBuffer.ResetVisible();

        float step = dt / _subStep;
        for(int i = 0; i < _subStep; i++)
            SubStep(step);

        ResetBodyForce();
        SyncTransform();
        _collisionPairBuffer.DiffExitPairs();
    }
    void PhySystem::SubStep(float dt)
    {
        if(dt <= 0.0f)
            return;
        vector<CollisionPair> collisionPairs;
        vector<SolveCollisionReq> solveReqs;
        for(int i = 0; i < MAX_CCD_ITERATION; i++)
        {
            float toi = dt;
            ContinuousCollisionStep(toi, collisionPairs);
            for(auto& p : collisionPairs)
            {
                solveReqs.emplace_back(CreateCollisionSolve(p));
                _collisionPairBuffer.MovePair(move(p));
            }
            TransformStep(toi);
            BodyStep(toi);
            SolveCollisionStep(solveReqs);
            solveReqs.clear();
            dt -= toi;
            if(dt <= 0.0f)
                break;
        }
        if(dt > 0.0f)
        {
            TransformStep(dt);
            BodyStep(dt);
        }
        DiscreteCollisionStep(collisionPairs);
        for(auto& p : collisionPairs)
        {
            solveReqs.emplace_back(CreateCollisionSolve(p));
            _collisionPairBuffer.MovePair(move(p));
        }
        SolveCollisionStep(solveReqs);
    }

    void PhySystem::BodyStep(float dt)
    {
        if(dt <= 0.0f)
            return;
        _bodies.ForEach([&](const RigidbodyHandle& handle, Rigidbody& body)
        {
            if(body.Step(dt))
                _dirtyBodies.TryAdd(handle);
        });
    }
    void PhySystem::TransformStep(float dt)
    {
        if(dt <= 0.0f)
            return;
        _bodies.ForEach([&](const RigidbodyHandle& handle, Rigidbody& body)
        {
            if(!body.StepTransform(dt))
                return;

            SyncDynamicCollider(handle);
            _dirtyBodies.TryAdd(handle);
        });
    }
    void PhySystem::SolveCollisionStep(const vector<SolveCollisionReq>& reqs)
    {
        if(reqs.empty())
            return;
        _solver.Solve(reqs, _threadPool);
        _solver.ForEachDynamicBodies([&](const SolverBodyHandle& solveHandle, const SolverBody& solveBody)
        {
            RigidbodyHandle handle(solveHandle);
            Rigidbody* body = TryGetBody(handle);
            if(!body)
                return;

            Transform& transform = body->GetTransform();
            transform.LocalPosition(solveBody.position);
            transform.LocalRotation(solveBody.rotation);
            body->linearVelocity = solveBody.linearVelocity;
            body->angularVelocity = solveBody.angularVelocity;

            SyncDynamicCollider(handle);
            _dirtyBodies.TryAdd(handle);
        });
    }
    void PhySystem::ResetBodyForce()
    {
        _bodies.ForEach([&](const RigidbodyHandle&, Rigidbody& body)
        {
            body.ResetForce();
        });
    }
#pragma endregion
}
