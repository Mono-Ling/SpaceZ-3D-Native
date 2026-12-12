#pragma once
#include <Core/Object/PhyObject.h>
#include <Core/Collision/Info/CollisionInfo.h>
#include <utility>
#include <vector>

namespace SpaceZ_3D::Solver
{
    struct SolveCollisionReq
    {
        std::pair<Collider*, Collider*> colliders;
        std::pair<Rigidbody*, Rigidbody*> bodies;
        std::vector<Collision::CollisionInfo> infos;

        inline operator bool() const
        {
            return colliders.first && colliders.second
                && (bodies.first || bodies.second)
                && !infos.empty();
        }
    };
}
