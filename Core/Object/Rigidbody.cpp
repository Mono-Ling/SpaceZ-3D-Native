#pragma once
#include <Core/Object/Rigidbody.h>
#include <Core/Solver/PhyQuantities.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Solver::PhyQuantities;
using namespace SpaceZ_3D::Math;

namespace SpaceZ_3D
{
    void Rigidbody::AddForce(const Vector3& f, ForceMode mode)
    {
        switch(mode)
        {
        case ForceMode::Impulse:
            ApplyImpulse(f);
            break;

        case ForceMode::Sustain:
            this->force += f;
            break;
        }
    }
    void Rigidbody::AddTorque(const Vector3& t, ForceMode mode)
    {
        switch(mode)
        {
        case ForceMode::Impulse:
            ApplyImpulseMoment(t);
            break;

        case ForceMode::Sustain:
            this->torque += t;
            break;
        }
    }
    bool Rigidbody::Step(float dt)
    {
        if(dt < 0.0f)
            return false;

        if(!useGravity && Near(force, Vector3::zero) && Near(torque, Vector3::zero))
            return false;

        if(useGravity)
            ApplyImpulse(dt * mass * GRAVITY_ACCELERATION * -Vector3::up);

        ApplyImpulse(dt * force);
        ApplyImpulseMoment(dt * torque);
        return true;
    }
    bool Rigidbody::StepTransform(float dt)
    {
        if(dt < 0.0f)
            return false;

        linearVelocity *= Exp(-linearDrag * dt);
        angularVelocity *= Exp(-angularDrag * dt);

        if(Near(linearVelocity, Vector3::zero) && Near(angularVelocity, Vector3::zero))
            return false;

        Transform& transform = *_transform;
        transform.LocalPosition(dt * linearVelocity + transform.Position());
        transform.LocalRotation(Quaternion(angularVelocity * dt) * transform.Rotation());

        return true;
    }
    void Rigidbody::ResetForce()
    {
        force = Vector3::zero;
        torque = Vector3::zero;
    }

    void Rigidbody::ApplyImpulse(const Vector3& impulse)
    {
        linearVelocity += impulse / Max(mass, Epsilon);
    }
    void Rigidbody::ApplyImpulseMoment(const Vector3& moment)
    {
        Vector3 invInertia
        {
            1.0f / Max(inertia.x, Epsilon),
            1.0f / Max(inertia.y, Epsilon),
            1.0f / Max(inertia.z, Epsilon),
        };
        angularVelocity += moment * invInertia;
    }
}
