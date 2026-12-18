#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <utility>

namespace SpaceZ_3D::Math
{
    using Line = std::pair<Vector3, Vector3>;

    Vector3 MulPoint(const Matrix4x4& m, const Vector3& v);
    Vector3 MulDir(const Matrix4x4& m, const Vector3& v);

    Matrix4x4 TranslateMatrix(const Vector3& pos);
    Matrix4x4 RotateMatrix(const Quaternion& rot);
    Matrix4x4 ScaleMatrix(const Vector3& scale);
    Matrix4x4 TRS(const Vector3& pos, const Quaternion& rot, const Vector3& scale);
    Matrix4x4 InverseTRS(const Vector3& pos, const Quaternion& rot, const Vector3& scale);
    Matrix4x4 TR(const Vector3& pos, const Quaternion& rot);
    Matrix4x4 InverseTR(const Vector3& pos, const Quaternion& rot);

    Vector3 DecomposeTranslation(const Matrix4x4& m);
    Quaternion DecomposeRotation(const Matrix4x4& m);
    Vector3 DecomposeScale(const Matrix4x4& m);

    Vector3 ProjectToPlane(const Vector3& point, const Vector3& origin, const Vector3& normal);
    bool Coplanar(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d);
    bool LinePointIntersect(const Line& line, const Vector3& point);
    std::pair<bool, Vector3> PlanarIntersectPoint(const Line& a, const Line& b, bool limited = true);
    std::pair<bool, Line> ClipSegment(const Line& a, const Line& b);
}
