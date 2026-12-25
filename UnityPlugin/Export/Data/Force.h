#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Object/ForceMode.h>

namespace UnityPlugin::Export
{
    struct Force
    {
        SpaceZ_3D::RigidbodyHandle handle;
        SpaceZ_3D::Math::Vector3 force;
        SpaceZ_3D::ForceMode mode;
    };
}
