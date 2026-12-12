#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Object/Transform.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>

namespace SpaceZ_3D
{
    class Collider
    {
        ColliderHandle _handle;
        RigidbodyHandle _body;

    public:
        float staticFriction = 0.0f;
        float dynamicFriction = 0.0f;
        float elasticity = 0.0f;

        Transform transform;

        Collider(const ColliderHandle& handle) : _handle(handle) {}

        inline ColliderHandle Handle() const { return _handle; }
        inline RigidbodyHandle Body() const { return _body; }
        inline void Body(const RigidbodyHandle& body) { _body = body; }
        inline Math::Vector3 Position() const { return transform.Position(); }
        inline Math::Quaternion Rotation() const { return transform.Rotation(); }
    };
}
