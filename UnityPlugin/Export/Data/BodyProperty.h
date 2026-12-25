#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Framework/Math/Vector3.h>

namespace UnityPlugin::Export
{
    struct BodyProperty
    {
        SpaceZ_3D::RigidbodyHandle handle;
        float mass;
        SpaceZ_3D::Math::Vector3 inertia;
        bool useGravity;
        float linearDrag;
        float angularDrag;
    };
}
