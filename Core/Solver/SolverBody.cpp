#include <Core/Solver/SolverBody.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Math/SolidGeometry.h>
using namespace SpaceZ_3D::Math;

namespace SpaceZ_3D::Solver
{
    void SolverBody::SetBody()
    {
        invMass = 0.0f;
        invInertia = Vector3::zero;
    }
    void SolverBody::SetBody(float mass, const Vector3& inertia)
    {
        invMass = 1.0f / Max(mass, Epsilon);
        invInertia = Vector3
        {
            1.0f / Max(inertia.x, Epsilon),
            1.0f / Max(inertia.y, Epsilon),
            1.0f / Max(inertia.z, Epsilon),
        };
    }

    Vector3 SolverBody::RealVelocity(const Vector3& r) const
    {
        return linearVelocity + Cross(angularVelocity, r);
    }
    float SolverBody::InvEffMass(const Vector3& r, const Vector3& dir) const
    {
        Vector3 cross = Cross(r, dir);
        cross *= cross;
        return invMass + Dot(cross, invInertia);
    }
    Vector3 SolverBody::PointLocalToWorld(const Vector3& point) const
    {
        return MulPoint(TR(position, rotation), point);
    }
    Vector3 SolverBody::PointWorldToLocal(const Vector3& point) const
    {
        return MulPoint(InverseTR(position, rotation), point);
    }

    void SolverBody::ApplyImpulse(const Vector3& impulse)
    {
        linearVelocity += invMass * impulse;
    }
    void SolverBody::ApplyImpulseMoment(const Vector3& moment)
    {
        angularVelocity += invInertia * moment;
    }

    void SolverBody::ApplyPositionImpulse(const Vector3& p)
    {
        position += invMass * p;
    }
    void SolverBody::ApplyAngleImpulse(const Vector3& m)
    {
        rotation = (Quaternion(invInertia * m) * rotation).Normalized();
    }
}
