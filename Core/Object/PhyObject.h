#pragma once
#include <Core/Framework/Handle.h>

namespace SpaceZ_3D
{
    class Rigidbody;
    class Collider;

    using RigidbodyHandle = Handle<Rigidbody>;
    using ColliderHandle = Handle<Collider>;
}
