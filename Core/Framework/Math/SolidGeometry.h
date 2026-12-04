#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <utility>

namespace SpaceZ_3D::Math
{
    using Line = std::pair<Vector3, Vector3>;

    Vector3 MulPoint(const Matrix4x4& m, const Vector3& v);
    Vector3 MulDir(const Matrix4x4& m, const Vector3& v);

    Vector3 ProjectToPlane(const Vector3& point, const Vector3& origin, const Vector3& normal);
    bool Coplanar(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d);
    bool LinePointIntersect(const Line& line, const Vector3& point);
    bool PlanarIntersectPoint(const Line& a, const Line& b, Vector3& intersect);
}
