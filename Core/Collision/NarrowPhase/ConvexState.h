#pragma once
#include <Core/Collision/Convex/Convex.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <vector>

namespace SpaceZ_3D::Collision
{
    struct ConvexState
    {
    private:
        const Convex* _convex = nullptr;
        Math::Matrix4x4 _local2world;

    public:
        ConvexState() = default;
        ConvexState(const Convex* convex, const Math::Matrix4x4& local2world)
        : _convex(convex), _local2world(local2world) {}

        inline operator bool() const
        {
            return _convex;
        }
        inline Math::Vector3 Support(const Math::Vector3& dir) const
        {
            if(!_convex)
                return Math::Vector3::zero;
            return _convex->Support(dir, _local2world);
        }
        inline std::vector<Math::Vector3> Plane(const Math::Vector3& normal) const
        {
            if(!_convex)
                return {};
            return _convex->Plane(normal, _local2world);
        }

        inline Math::Vector3 Position() const
        {
            if(!_convex)
                return Math::Vector3::zero;
            return DecomposeTranslation(_local2world);
        }
        inline void Step(const Math::Vector3& dt, const Math::Quaternion& dr)
        {
            Math::Vector3 pos = Math::DecomposeTranslation(_local2world);
            Math::Matrix4x4 invT = Math::TranslateMatrix(-pos);
            Math::Matrix4x4 T = Math::TranslateMatrix(pos);

            //  deltaT * T * deltaR * RS
            Math::Matrix4x4 RS = invT * _local2world;
            _local2world = Math::TranslateMatrix(dt) * T * Math::RotateMatrix(dr) * RS;
        }
    };
}
