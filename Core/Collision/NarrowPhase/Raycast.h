#pragma once
#include <Core/Collision/NarrowPhase/ConvexState.h>
#include <Core/Collision/Info/RayHit.h>
#include <Core/Collision/Geometry/Ray.h>
#include <Core/Collision/Geometry/Simplex.h>
#include <Core/Framework/Math/Vector3.h>

namespace SpaceZ_3D::Collision
{
    constexpr int MAX_RAY_ITERATION = 36;

    bool LineGJK(const Math::Vector3& start, const Math::Vector3& end, const ConvexState& convex, Simplex& simplex);
    bool PointGJK(const ConvexState& convex, const Math::Vector3& point, Simplex& simplex, Math::Vector3* separateAxis = nullptr);

    bool Raycast(const Ray& ray, const ConvexState& convex, RayHit& hit);
}
