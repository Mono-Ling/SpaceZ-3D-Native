#include <Core/Solver/SolveCollisionPoint.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Solver/PhyQuantities.h>
using namespace SpaceZ_3D::Math;
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Solver::PhyQuantities;
using namespace std;

namespace SpaceZ_3D::Solver
{
    SolveCollisionPoint::SolveCollisionPoint(const CollisionInfo& info, const SolverBody* first, const SolverBody* second)
    {
        point = info.point;
        normal = info.normal.Normalized();

        if(!first || !second)
            return;

        radiusVector =
        {
            point - first->position,
            point - second->position,
        };

        Vector3 offset = normal * info.depth / 2.0f;
        anchorPoint =
        {
            first->PointWorldToLocal(point + offset),
            second->PointWorldToLocal(point - offset),
        };

        invNormalEffMass = first->InvEffMass(radiusVector.first, normal)
                         + second->InvEffMass(radiusVector.second, normal);
    }

    void SolveCollisionPoint::SetTargetRelatVelocity(float elasticity, const SolverBody* first, const SolverBody* second)
    {
        if(!first || !second)
            return;
        Vector3 currRelat = first->RealVelocity(radiusVector.first) - second->RealVelocity(radiusVector.second);
        float vN = Dot(currRelat, normal);
        targetRelatVelocity = vN > Epsilon ? -elasticity * vN : 0.0f;
    }
    Vector3 SolveCollisionPoint::GetDeltaNormalImpulse(const SolverBody* first, const SolverBody* second) const
    {
        if(!first || !second)
            return Vector3::zero;

        auto relat = first->RealVelocity(radiusVector.first) - second->RealVelocity(radiusVector.second);
        float vN = Dot(relat, normal);

        float deltaI = (vN - targetRelatVelocity) / Max(invNormalEffMass, Epsilon);
        float totalI = Max(normalImpulse + deltaI, 0.0f);

        deltaI = totalI - normalImpulse;
        normalImpulse = totalI;

        return normal * deltaI;
    }
    Vector3 SolveCollisionPoint::GetDeltaTangentImpulse(float sf, float df, const SolverBody* first, const SolverBody* second) const
    {
        if(!first || !second)
            return Vector3::zero;

        auto relat = first->RealVelocity(radiusVector.first) - second->RealVelocity(radiusVector.second);
        relat -= relat.ProjectionVector(normal);
        auto tangent = relat.Normalized();
        auto invEffMass = first->InvEffMass(radiusVector.first, tangent) + second->InvEffMass(radiusVector.second, tangent);
        float deltaI = relat.Length() / Max(invEffMass, Epsilon);

        float fI = normalImpulse * sf;
        if(Abs(tangentImpulse + deltaI) > fI)
            fI = normalImpulse * df;

        float totalI = Clamp(tangentImpulse + deltaI, -fI, fI);
        deltaI = totalI - tangentImpulse;
        tangentImpulse = totalI;

        return tangent * deltaI;
    }

    Vector3 SolveCollisionPoint::GetPositionCorrection(const SolverBody* first, const SolverBody* second) const
    {
        if(!first || !second)
            return Vector3::zero;

        auto offset = first->PointLocalToWorld(anchorPoint.first) - second->PointLocalToWorld(anchorPoint.second) ;
        float depth = Dot(offset, normal);

        if(LessNear(depth, 0.0f, PENETRATE_SLOP))
            return Vector3::zero;

        depth = Clamp(depth, 0.0f, MAX_POS_CORRECTION);
        float corr = RELAXATION * depth / Max(invNormalEffMass, Epsilon);

        return corr * normal;
    }
}
