#pragma once
#include <Core/Solver/SolverBody.h>
#include <Core/Collision/Info/CollisionInfo.h>
#include <utility>

namespace SpaceZ_3D::Solver
{
    struct SolveCollisionPoint
    {
        float invNormalEffMass = 0;

        float targetRelatVelocity = 0;
        mutable float normalImpulse = 0.0f;
        mutable float tangentImpulse = 0.0f;

        Math::Vector3 point = Math::Vector3::zero;
        Math::Vector3 normal = Math::Vector3::zero; // first -> second

        // 刚体本地坐标系下（含缩放）碰撞点
        std::pair<Math::Vector3, Math::Vector3> anchorPoint;
        std::pair<Math::Vector3, Math::Vector3> radiusVector;

        SolveCollisionPoint(const Collision::CollisionInfo& info, const SolverBody* first, const SolverBody* second);

        void SetTargetRelatVelocity(float elasticity, const SolverBody* first, const SolverBody* second);
        Math::Vector3 GetDeltaNormalImpulse(const SolverBody* first, const SolverBody* second) const;
        Math::Vector3 GetDeltaTangentImpulse(float sf, float df, const SolverBody* first, const SolverBody* second) const;
        Math::Vector3 GetPositionCorrection(const SolverBody* first, const SolverBody* second) const;
    };
}
