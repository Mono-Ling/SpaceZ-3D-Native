#pragma once
#include <Core/Object/PhyObject.h>

namespace UnityPlugin::Export
{
    struct ColliderProperty
    {
        SpaceZ_3D::ColliderHandle handle;
        float staticFriction;
        float dynamicFriction;
        float elasticity;
    };
}
