#include <Core/Collision/NarrowPhase/Raycast.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Math;

namespace SpaceZ_3D::Collision
{
    namespace
    {
        static Vector3 LineMinkowskiDiff(const Vector3& dir, const Vector3& start, const Vector3& end, const ConvexState& convex)
        {
            if(!convex)
                return Vector3::zero;
            Vector3 support = Dot(start, dir) > Dot(end, dir) ? start : end;
            return support - convex.Support(-dir);
        }
    }

    bool LineGJK(const Vector3& start, const Vector3& end, const ConvexState& convex, Simplex& simplex)
    {
        simplex.Reset();
        if(!convex)
            return false;
        Vector3 dir = convex.Position() - (start + end) / 2.0f;
        if(Near(dir, Vector3::zero))
            dir = Vector3::up;
        for(int i = 0; i < MAX_RAY_ITERATION; i++)
        {
            Vector3 point = LineMinkowskiDiff(dir, start, end, convex);
            if(Dot(point, dir) < 0.0f)
                return false;
            if(!simplex.AddPoint(point))
            {
                dir = simplex.UpdateDir();
                continue;
            }
            if(simplex.ContainOrigin())
                return true;
            dir = simplex.UpdateDir();
        }
        return false;
    }
    bool PointGJK(const ConvexState& convex, const Vector3& point, Simplex& simplex, Vector3* separateAxis)
    {
        simplex.Reset();
        if(separateAxis)
            *separateAxis = Vector3::zero;
        if(!convex)
            return false;
        Vector3 dir = point - convex.Position();
        if(Near(dir, Vector3::zero))
            dir = Vector3::up;
        for(int i = 0; i < MAX_RAY_ITERATION; i++)
        {
            Vector3 support = convex.Support(dir) - point;
            if(Dot(support, dir) < 0.0f)
            {
                if(separateAxis)
                    *separateAxis = dir;
                return false;
            }
            if(!simplex.AddPoint(support))
            {
                dir = simplex.UpdateDir();
                continue;
            }
            if(simplex.ContainOrigin())
                return true;
            dir = simplex.UpdateDir();
        }
        if(separateAxis)
            *separateAxis = dir;
        return false;
    }
    bool Raycast(const Ray& ray, const ConvexState& convex, RayHit& hit)
    {
        hit = {};
        if(!convex)
            return false;
        Simplex simplex;
        float distance = 0.0f;
        Vector3 dir = ray.direction.Normalized();
        Vector3 curr = ray.center;
        if(!LineGJK(ray.center, curr + dir * ray.maxDistance, convex, simplex))
            return false;
        Vector3 separateAxis, preSeparateAxis = -dir;
        bool isIntersect = PointGJK(convex, curr, simplex, &separateAxis);
        for(int i = 0; i < MAX_RAY_ITERATION && !isIntersect; i++)
        {
            if(Near(separateAxis, Vector3::zero))
            {
                if(GreaterNear(distance, ray.maxDistance))
                    break;
                distance += Epsilon;
                curr += Epsilon * dir;
                preSeparateAxis = -dir;
                isIntersect = PointGJK(convex, curr, simplex, &separateAxis);
                continue;
            }
            separateAxis = separateAxis.Normalized();
            Vector3 offset = curr - convex.Support(separateAxis);
            float proj = Dot(-separateAxis, dir);

            if(LessNear(proj, 0.0f))
                break;

            float dx = Dot(offset, separateAxis) / proj;
            if(distance + dx > ray.maxDistance)
                break;

            dx = Max(dx, Epsilon);
            distance += dx;
            curr += dir * dx;
            preSeparateAxis = separateAxis;
            isIntersect = PointGJK(convex, curr, simplex, &separateAxis);
        }
        if(!isIntersect)
            return false;
        hit.distance = distance;
        hit.point = curr;
        hit.normal = preSeparateAxis;
        return true;
    }
}
