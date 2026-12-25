#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>

namespace UnityPlugin::Export
{
    struct Transform
    {
        SpaceZ_3D::Math::Vector3 position;
        SpaceZ_3D::Math::Quaternion rotation;
        SpaceZ_3D::Math::Vector3 scale;
    };
}
