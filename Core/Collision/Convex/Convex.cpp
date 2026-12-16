#include <Core/Collision/Convex/Convex.h>
#include <Core/Framework/Math/SolidGeometry.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    Vector3 Convex::Support(const Vector3& dir, const Matrix4x4& local2world) const
    {
        Vector3 localDir = MulDir(local2world.Transpose(), dir);
        return MulPoint(local2world, LocalSupport(localDir));
    }
    vector<Vector3> Convex::Plane(const Vector3& normal, const Matrix4x4& local2world) const
    {
        Vector3 localN = MulDir(local2world.Transpose(), normal);
        auto plane = LocalPlane(localN);
        for(auto& vertex : plane)
            vertex = MulPoint(local2world, vertex);
        return plane;
    }
}
