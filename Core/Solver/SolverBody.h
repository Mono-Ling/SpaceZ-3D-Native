#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <Core/Framework/Handle.h>

namespace SpaceZ_3D::Solver
{
    class SolverBody
    {
    public:
        float invMass = 0.0f;
        Math::Vector3 invInertia;

        Math::Vector3 position;
        Math::Vector3 linearVelocity;

        Math::Vector3 angularVelocity;
        Math::Quaternion rotation;

        void SetBody();
        void SetBody(float mass, const Math::Vector3& inertia);

        Math::Vector3 RealVelocity(const Math::Vector3& r) const;
        float InvEffMass(const Math::Vector3& r, const Math::Vector3& dir) const;
        Math::Vector3 PointLocalToWorld(const Math::Vector3& point) const;
        Math::Vector3 PointWorldToLocal(const Math::Vector3& point) const;

        void ApplyImpulse(const Math::Vector3& impulse);
        void ApplyImpulseMoment(const Math::Vector3& moment);

        void ApplyPositionImpulse(const Math::Vector3& p);
        void ApplyAngleImpulse(const Math::Vector3& m);
    };

    using SolverBodyHandle = Handle<SolverBody>;
}
