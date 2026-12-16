#include <Core/Collision/Convex/Box.h>
#include <Core/Framework/Math/Math.h>
#include <algorithm>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    Vector3 Box::LocalSupport(const Vector3& dir) const
    {
        return Vector3
        {
            dir.x > 0 ? extents.x : -extents.x,
            dir.y > 0 ? extents.y : -extents.y,
            dir.z > 0 ? extents.z : -extents.z,
        };
    }
    vector<Vector3> Box::LocalPlane(const Vector3& normal) const
    {
        if(Near(normal, Vector3::zero))
            return {};

        const float n[3] = {normal.x, normal.y, normal.z};
        const float e[3] = {extents.x, extents.y, extents.z};
        // 与法线相关的轴：分量非近零；其余轴在平面内自由
        int axes[3];
        int axisCount = 0;
        for(int i = 0; i < 3; ++i)
        {
            if(!Near(n[i], 0.0f))
                axes[axisCount++] = i;
        }

        // 内法线：顶点取法线反向一侧
        auto side = [&](int axis) { return n[axis] > 0.0f ? -e[axis] : e[axis]; };
        auto make = [](const float c[3]) { return Vector3(c[0], c[1], c[2]); };

        if(axisCount == 3)
        {
            const float c[3] = {side(0), side(1), side(2)};
            return {make(c)};
        }
        if(axisCount == 2)
        {
            // 两轴相交的棱，自由轴取两端（顺序不要求）
            const int free = 3 - axes[0] - axes[1];
            float c[3] = {};
            c[axes[0]] = side(axes[0]);
            c[axes[1]] = side(axes[1]);
            c[free] = e[free];
            const Vector3 head = make(c);
            c[free] = -e[free];
            return {head, make(c)};
        }
        if(axisCount == 1)
        {
            // 沿单轴的面：其余两轴在平面内
            const int axis = axes[0];
            int u = (axis + 1) % 3;
            int v = (axis + 2) % 3;
            // 循环基满足 e_u × e_v = +axis；绕法线顺时针要求叉积与法线反向，故法线分量为正时交换
            if(n[axis] > 0.0f)
                swap(u, v);

            float c[3] = {};
            c[axis] = side(axis);
            // 顶点顺序使 (p1 - p0) × (p2 - p0) 与法线反向（从法线箭头端看去为顺时针）
            const float quad[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};
            vector<Vector3> plane;
            plane.reserve(4);
            for(const auto& corner : quad)
            {
                c[u] = corner[0] * e[u];
                c[v] = corner[1] * e[v];
                plane.push_back(make(c));
            }
            return plane;
        }
        return {};
    }
}
