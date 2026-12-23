#pragma once
#include <Core/Solver/SolverBody.h>
#include <Core/Solver/SolvePair.h>
#include <Core/Solver/IslandDivider.h>
#include <Core/Solver/SolveCollisionReq.h>
#include <Core/Solver/IslandDivideReq.h>
#include <Core/Framework/Container/Pool.h>
#include <Core/Framework/Container/HandleMap.h>
#include <Core/Framework/Thread/ThreadPool.h>
#include <memory>
#include <vector>
#include <utility>
#include <functional>

namespace SpaceZ_3D::Solver
{
    class PhySolver
    {
        std::size_t _iteration;
        std::shared_ptr<ObjectPool<SolverBody>> _solverBodyPool;
        HandleMap<SolverBody, PoolPtr<SolverBody>, PoolPtrGetter<SolverBody>> _dynamicBodies;
        std::vector<PoolPtr<SolverBody>> _staticBodies;
        IslandDivider _divider;

    public:
        PhySolver(std::size_t iteration)
        : _iteration(iteration >= 1 ? iteration : 1), _solverBodyPool(std::make_shared<ObjectPool<SolverBody>>()) {}

        void Solve(const std::vector<SolveCollisionReq>& reqs, Thread::ThreadPool& threadPool);
        void ForEachDynamicBodies(const std::function<void(const SolverBodyHandle&, const SolverBody&)>& func);

    private:
        std::pair<SolverBodyHandle, SolverBody*> CreateSolverBody(const Collider* collider, const Rigidbody* body);
        void CreateDivideReq(const SolveCollisionReq& req, std::vector<IslandDivideReq>& ans);

        void IterationSolve(std::vector<std::vector<SolvePair>>& islands, Thread::ThreadPool& threadPool);
    };
}
