#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Framework/Math/Vector3.h>

namespace UnityPlugin::Export
{
    struct BodyVelocity
    {
        SpaceZ_3D::RigidbodyHandle handle;
        SpaceZ_3D::Math::Vector3 linearVelocity;
        SpaceZ_3D::Math::Vector3 angularVelocity;
    };
}
