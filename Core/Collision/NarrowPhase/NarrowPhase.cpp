#pragma once
#include <Core/Collision/NarrowPhase/NarrowPhase.h>
#include <Core/Collision/Geometry/Polyhedron.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    Vector3 MinkowskiDiff(const Math::Vector3& dir, const ConvexState& first, const ConvexState& second)
    {
        if(!first || !second)
            return Vector3::zero;
        return first.Support(dir) - second.Support(-dir);
    }
    bool GJK(const ConvexState& first, const ConvexState& second, Simplex& simplex, Math::Vector3* separateAxis)
    {
        simplex.Reset();
        if(separateAxis)
            *separateAxis = Vector3::zero;
        if(!first || !second)
            return false;
        Vector3 dir = second.Position() - first.Position();
        if(Near(dir, Vector3::zero))
            dir = Vector3::up;
        for(int i = 0; i < MAX_ITERATION; i++)
        {
            Vector3 point = MinkowskiDiff(dir, first, second);
            if(LessNear(Dot(point, dir), 0.0f))
            {
                if(separateAxis)
                    *separateAxis = dir;
                return false;
            }
            if(!simplex.AddPoint(point))
            {
                dir = simplex.UpdateDir();
                continue;
            }

            if(simplex.ContainOrigin() && simplex.IsComplete())
                return true;
            dir = simplex.UpdateDir();
        }
        if(separateAxis)
            *separateAxis = dir;
        return false;
    }
    CollisionInfo EPA(const ConvexState& first, const ConvexState& second, const array<Vector3, 4>& points)
    {
        CollisionInfo ans;
        if(!first || !second)
            return ans;

        Polyhedron polyhedron(points);
        if(!polyhedron)
            return ans;

        Vector3 dir;
        float depth = 0.0f;
        for(int i = 0; i < MAX_ITERATION; i++)
        {
            polyhedron.MinFaceToOriginDis(dir, depth);
            Vector3 point = MinkowskiDiff(dir, first, second);
            if(polyhedron.IsApproachBound(point))
                break;
            polyhedron.AddPoint(point);
        }
        ans.normal = dir.Normalized();
        ans.depth = depth;
        ans.point = (first.Support(dir) + second.Support(-dir)) / 2.0f;
        return ans;
    }
}
