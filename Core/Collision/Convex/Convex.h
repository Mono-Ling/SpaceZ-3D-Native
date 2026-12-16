#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <vector>

namespace SpaceZ_3D::Collision
{
    class Convex
    {
    public:
        virtual ~Convex() = default;

        Math::Vector3 Support(const Math::Vector3& dir, const Math::Matrix4x4& local2world) const;

        /// @param normal 内法线
        std::vector<Math::Vector3> Plane(const Math::Vector3& normal, const Math::Matrix4x4& local2world) const;

    protected:
        virtual Math::Vector3 LocalSupport(const Math::Vector3& dir) const = 0;
        virtual std::vector<Math::Vector3> LocalPlane(const Math::Vector3& normal) const = 0;
    };
}
