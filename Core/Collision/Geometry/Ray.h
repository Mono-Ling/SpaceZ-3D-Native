#pragma once
#include <Core/Collision/Geometry/Bound.h>
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Math.h>
#include <utility>
#include <cfloat>

namespace SpaceZ_3D::Collision
{
    struct Ray
    {
        float maxDistance;
        Math::Vector3 center;
        Math::Vector3 direction;

        Ray(const Math::Vector3& center, const Math::Vector3& dir, float maxDis)
        : maxDistance(maxDis), center(center), direction(dir) {}

        inline bool IsIntersect(const Bound& bound)
        {
            const Math::Vector3 bMin = bound.Min();
            const Math::Vector3 bMax = bound.Max();

            float tXMin, tXMax;
            float tYMin, tYMax;
            float tZMin, tZMax;

            // X slab
            if (Math::Abs(direction.x) < Math::Epsilon)
            {
                if (center.x < bMin.x || center.x > bMax.x)
                    return false;
                tXMin = -FLT_MAX;
                tXMax = FLT_MAX;
            }
            else
            {
                float invDx = 1.0f / direction.x;
                tXMin = (bMin.x - center.x) * invDx;
                tXMax = (bMax.x - center.x) * invDx;
                if (tXMin > tXMax) std::swap(tXMin, tXMax);
            }

            // Y slab
            if (Math::Abs(direction.y) < Math::Epsilon)
            {
                if (center.y < bMin.y || center.y > bMax.y)
                    return false;
                tYMin = -FLT_MAX;
                tYMax = FLT_MAX;
            }
            else
            {
                float invDy = 1.0f / direction.y;
                tYMin = (bMin.y - center.y) * invDy;
                tYMax = (bMax.y - center.y) * invDy;
                if (tYMin > tYMax) std::swap(tYMin, tYMax);
            }

            // Z slab
            if (Math::Abs(direction.z) < Math::Epsilon)
            {
                if (center.z < bMin.z || center.z > bMax.z)
                    return false;
                tZMin = -FLT_MAX;
                tZMax = FLT_MAX;
            }
            else
            {
                float invDz = 1.0f / direction.z;
                tZMin = (bMin.z - center.z) * invDz;
                tZMax = (bMax.z - center.z) * invDz;
                if (tZMin > tZMax) std::swap(tZMin, tZMax);
            }

            float tNear = Math::Max(tXMin, Math::Max(tYMin, tZMin));
            float tFar  = Math::Min(tXMax, Math::Min(tYMax, tZMax));

            if (tNear > tFar)
                return false;

            float tEnter = Math::Max(tNear, 0.0f);
            return tEnter <= tFar && tEnter <= maxDistance;
        }
    };
}
