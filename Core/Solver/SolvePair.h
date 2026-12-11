#pragma once
#include <Core/Solver/SolverBody.h>
#include <Core/Solver/SolveCollisionPoint.h>
#include <utility>
#include <vector>

namespace SpaceZ_3D::Solver
{
    struct SolvePair
    {
        SolverBody* first = nullptr;
        SolverBody* second = nullptr;

        float staticFriction = 0;
        float dynamicFriction = 0;
        float elasticity = 0;

    private:
        std::vector<SolveCollisionPoint> _solvePoints;
        std::vector<Math::Vector3> _tempList;

    public:
        SolvePair(const std::vector<Collision::CollisionInfo>& infos, SolverBody* f, SolverBody* s);

        explicit operator bool() const;
        void SetContact(const std::pair<float, float>& sf, const std::pair<float, float>& df, const std::pair<float, float>& e);
        void Precompute();

        void ApplyNormalImpulse();
        void ApplyTangentImpulse();
        void ApplyPositionCorrection();
    };
}
