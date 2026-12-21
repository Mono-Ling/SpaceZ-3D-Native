#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Object/Transform.h>
#include <Core/Object/ForceMode.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <memory>

namespace SpaceZ_3D
{
    class Rigidbody
    {
        RigidbodyHandle _handle;
        std::shared_ptr<Transform> _transform;

    public:
        bool useGravity = true;
        float mass = 1.0f;
        Math::Vector3 inertia = Math::Vector3::one;

        float linearDrag = 0.0f;
        float angularDrag = 0.05f;

        Math::Vector3 linearVelocity;
        Math::Vector3 angularVelocity;

        Math::Vector3 force;
        Math::Vector3 torque;

        Rigidbody(const RigidbodyHandle& handle)
        : _handle(handle), _transform(std::make_shared<Transform>()) {}

        inline RigidbodyHandle Handle() const { return _handle; }
        inline const std::shared_ptr<Transform>& TransformPtr() const { return _transform; }
        inline Math::Vector3 Position() const { return _transform->Position(); }
        inline Math::Quaternion Rotation() const { return _transform->Rotation(); }
        inline const Transform& GetTransform() const { return *_transform; }
        inline Transform& GetTransform() { return *_transform; }

        void AddForce(const Math::Vector3& force, ForceMode mode);
        void AddTorque(const Math::Vector3& torque, ForceMode mode);
        void Step(float dt);
        bool StepTransform(float dt);
        void ResetForce();

    private:
        void ApplyImpulse(const Math::Vector3& impulse);
        void ApplyImpulseMoment(const Math::Vector3& moment);
    };
}
