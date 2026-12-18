#pragma once
#include <Core/Collision/NarrowPhase/ConvexState.h>
#include <Core/Collision/NarrowPhase/ContinuousConvexState.h>
#include <Core/Collision/Geometry/Simplex.h>
#include <Core/Collision/Info/CollisionInfo.h>
#include <Core/Framework/Math/Vector3.h>
#include <array>
#include <vector>
#include <utility>

namespace SpaceZ_3D::Collision
{
    Math::Vector3 MinkowskiDiff(const Math::Vector3& dir, const ConvexState& first, const ConvexState& second);

    constexpr int MAX_ITERATION = 36;
    bool GJK(const ConvexState& first, const ConvexState& second, Simplex& simplex, Math::Vector3* separateAxis = nullptr);
    CollisionInfo EPA(const ConvexState& first, const ConvexState& second, const std::array<Math::Vector3, 4>& points);

    std::pair<bool, CollisionInfo> ContinuousDetect(ContinuousConvexState& first, ContinuousConvexState& second, float& time);

    std::vector<CollisionInfo> ContactManifold(const ConvexState& first, const ConvexState& second, const CollisionInfo& info);
}
