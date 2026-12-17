#pragma once
#include <Core/Collision/NarrowPhase/ConvexState.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>

namespace SpaceZ_3D::Collision
{
    struct ContinuousConvexState
    {
        Math::Vector3 linearVelocity;
        Math::Vector3 angularVelocity;
        ConvexState state;

        inline operator bool() const
        {
            return state;
        }

        inline void Step(float dt)
        {
            if(dt <= 0.0f)
                return;
            state.Step(linearVelocity * dt, Math::Quaternion(angularVelocity * dt));
        }
    };
}
