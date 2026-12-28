#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <Core/Framework/Math/Quaternion.h>
#include <Core/Framework/Math/Matrix4x4.h>
#include <memory>
#include <shared_mutex>

namespace SpaceZ_3D
{
    class Transform
    {
        mutable bool _dirty = false;
        mutable std::shared_mutex _mutex;
        Math::Vector3 _position;
        Math::Quaternion _rotation;
        Math::Vector3 _scale = Math::Vector3::one;

        std::weak_ptr<Transform> _parent;

        mutable Math::Matrix4x4 _local2parent;
        mutable Math::Matrix4x4 _parent2local;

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
        void UpdateMatrix(Math::Matrix4x4* local2parent = nullptr, Math::Matrix4x4* parent2local = nullptr) const;
    };
}
