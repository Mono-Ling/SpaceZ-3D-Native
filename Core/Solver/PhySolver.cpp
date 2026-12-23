#include <Core/Solver/PhySolver.h>
#include <Core/Object/Rigidbody.h>
#include <Core/Object/Collider.h>
#include <Core/Framework/Debug/Debug.h>
using namespace SpaceZ_3D::Thread;
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Solver
{
    void PhySolver::Solve(const vector<SolveCollisionReq>& reqs, ThreadPool& threadPool)
    {
        _dynamicBodies.Clear();
        _staticBodies.clear();

        vector<IslandDivideReq> divideReqs;
        for (auto& req : reqs)
            CreateDivideReq(req, divideReqs);

        auto islands = _divider.IslandDivide(move(divideReqs));
        IterationSolve(islands, threadPool);
    }
    void PhySolver::ForEachDynamicBodies(
        const function<void(const SolverBodyHandle&, const SolverBody&)>& func)
    {
        if (!func)
            return;
        _dynamicBodies.ForEach([&](const SolverBodyHandle& handle, SolverBody& body)
                               { func(handle, body); });
    }

    pair<SolverBodyHandle, SolverBody*> PhySolver::CreateSolverBody(const Collider* collider,
                                                                    const Rigidbody* body)
    {
        if (!collider)
            return {SolverBodyHandle::null, nullptr};

        SolverBodyHandle handle;
        SolverBody* ptr = nullptr;
        if (body)
        {
            handle = SolverBodyHandle(body->Handle());
            if (!_dynamicBodies.TryGet(handle, ptr))
            {
                PoolPtr<SolverBody> poolPtr = _solverBodyPool->Get();
                if (!poolPtr)
                {
                    Debug::LogError("[PhySolver] 解算刚体创建失败");
                    return {SolverBodyHandle::null, nullptr};
                }
                ptr = poolPtr.GetPtr();
                if (!_dynamicBodies.TryAdd(handle, move(poolPtr)))
                {
                    Debug::LogError("[PhySolver] 动态解算刚体注册失败");
                    return {SolverBodyHandle::null, nullptr};
                }

                auto& target = *ptr;
                auto& source = *body;
                auto& transform = source.GetTransform();
                target.SetBody(source.mass, source.inertia);
                target.position = transform.Position();
                target.rotation = transform.Rotation();
                target.linearVelocity = source.linearVelocity;
                target.angularVelocity = source.angularVelocity;
            }
        }
        else
        {
            handle = SolverBodyHandle::null;
            PoolPtr<SolverBody> poolPtr = _solverBodyPool->Get();
            if (!poolPtr)
            {
                Debug::LogError("[PhySolver] 解算刚体创建失败");
                return {SolverBodyHandle::null, nullptr};
            }
            ptr = poolPtr.GetPtr();
            _staticBodies.emplace_back(move(poolPtr));

            auto& target = *ptr;
            auto& source = *collider;
            target.SetBody();
            target.position = source.Position();
            target.rotation = source.Rotation();
            target.linearVelocity = Vector3::zero;
            target.angularVelocity = Vector3::zero;
        }
        return {handle, ptr};
    }
    void PhySolver::CreateDivideReq(const SolveCollisionReq& req, vector<IslandDivideReq>& ans)
    {
        if (!req)
            return;
        auto firstBody = CreateSolverBody(req.colliders.first, req.bodies.first);
        auto secondBody = CreateSolverBody(req.colliders.second, req.bodies.second);
        if (!firstBody.second || !secondBody.second)
            return;
        SolvePair solvePair(req.infos, firstBody.second, secondBody.second);
        if (!solvePair)
            return;
        solvePair.SetContact(
            {
                req.colliders.first->staticFriction,
                req.colliders.second->staticFriction,
            },
            {
                req.colliders.first->dynamicFriction,
                req.colliders.second->dynamicFriction,
            },
            {
                req.colliders.first->elasticity,
                req.colliders.second->elasticity,
            });
        IslandDivideReq divideReq(firstBody.first, secondBody.first, move(solvePair));
        if (divideReq)
            ans.emplace_back(divideReq);
    }
    void PhySolver::IterationSolve(vector<vector<SolvePair>>& islands, ThreadPool& threadPool)
    {
        threadPool.Reset(islands.size());
        for (auto& island : islands)
        {
            auto& curr = island;
            size_t it = _iteration;
            threadPool.Run(
                [&curr, it]()
                {
                    for (auto& p : curr)
                        p.Precompute();

                    for (int i = 0; i < it; i++)
                        for (auto& p : curr)
                        {
                            p.ApplyNormalImpulse();
                            p.ApplyTangentImpulse();
                        }

                    for (int i = 0; i < it; i++)
                        for (auto& p : curr)
                            p.ApplyPositionCorrection();
                });
        }
        threadPool.Wait();
    }
}
