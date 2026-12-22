#include <Core/Object/Collider.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;

namespace SpaceZ_3D
{
    ConvexState Collider::BakeConvexState() const
    {
        return ConvexState(ConvexPtr(), transform.LocalToWorldMatrix());
    }
    Bound Collider::BakeBound() const
    {
        Matrix4x4 local2world = transform.LocalToWorldMatrix();
        return BakeBound(local2world);
    }
    Bound Collider::BakeBound(const Matrix4x4& local2world) const
    {
        Vector3 max
        {
            Support(Vector3::right, local2world).x,
            Support(Vector3::up, local2world).y,
            Support(Vector3::forward, local2world).z,
        };
        Vector3 min
        {
            Support(-Vector3::right, local2world).x,
            Support(-Vector3::up, local2world).y,
            Support(-Vector3::forward, local2world).z,
        };
        return Bound(min, max);
    }
    // 暂不保证旋转扫掠
    Bound Collider::SweepBound(const Vector3& dx, const Vector3& dr) const
    {
        Matrix4x4 local2world = transform.LocalToWorldMatrix();
        Bound start = BakeBound(local2world);
        if(Near(dx, Vector3::zero) && Near(dr, Vector3::zero))
            return start;

        Vector3 t = DecomposeTranslation(local2world);
        Matrix4x4 T = TranslateMatrix(t);
        Matrix4x4 invT = TranslateMatrix(-t);

        Matrix4x4 RS = invT * local2world;
        local2world = TranslateMatrix(dx) * T * RotateMatrix(Quaternion(dr)) * RS;

        Bound end = BakeBound(local2world);
        return start + end;
    }

    Vector3 Collider::Support(const Vector3& dir, const Matrix4x4& local2world) const
    {
        const Convex* convex = ConvexPtr();
        if(!convex)
            return Vector3::zero;
        return convex->Support(dir, local2world);
    }
}
