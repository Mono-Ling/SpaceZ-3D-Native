#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <memory>

namespace SpaceZ_3D
{
    class Transform
    {
        mutable bool _dirty = false;
        Math::Vector3 _position;
        Math::Quaternion _rotation;
        Math::Vector3 _scale = Math::Vector3::one;

        std::weak_ptr<Transform> _parent;

        mutable Math::Matrix4x4 _local2parent;
        mutable Math::Matrix4x4 _parent2local;
        mutable Math::Matrix4x4 _local2world;
        mutable Math::Matrix4x4 _world2local;

    public:
        Math::Matrix4x4 LocalToWorldMatrix() const;
        Math::Matrix4x4 WorldToLocalMatrix() const;

        Math::Vector3 Position() const;
        Math::Quaternion Rotation() const;

        void LocalPosition(const Math::Vector3& pos);
        void LocalRotation(const Math::Quaternion& rot);
        void LocalScale(const Math::Vector3& scale);

        void SetParent(const std::shared_ptr<Transform>& parent);

    private:
        void UpdateMatrix() const;
    };
}
