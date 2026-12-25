#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Object/CollisionMode.h>
#include <Core/Collision/Info/LayerMask.h>

namespace UnityPlugin::Export
{
    struct ColliderCollision
    {
        SpaceZ_3D::ColliderHandle handle;
        SpaceZ_3D::Collision::LayerMask layer;
        SpaceZ_3D::CollisionMode collisionMode;
    };
}
