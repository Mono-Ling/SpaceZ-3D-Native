#include <Core/Object/Transform.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <mutex>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
    Matrix4x4 Transform::LocalToWorldMatrix() const
    {
       shared_ptr<Transform> parent;
        {
            shared_lock<shared_mutex> lock(_mutex);
            parent = _parent.lock();
            if(!_dirty)
                return (bool)parent ? parent->LocalToWorldMatrix() * _local2parent : _local2parent;
        }
        Matrix4x4 local2parent;
        UpdateMatrix(&local2parent);
        return (bool)parent ? parent->LocalToWorldMatrix() * local2parent : local2parent;
    }
    Matrix4x4 Transform::WorldToLocalMatrix() const
    {
        shared_ptr<Transform> parent;
        {
            shared_lock<shared_mutex> lock(_mutex);
            parent = _parent.lock();
            if(!_dirty)
                return (bool)parent ? _parent2local * parent->WorldToLocalMatrix() : _parent2local;
        }
        Matrix4x4 parent2local;
        UpdateMatrix(nullptr, &parent2local);
        return (bool)parent ? parent2local * parent->WorldToLocalMatrix() : parent2local;
    }
    Vector3 Transform::Position() const
    {
        Matrix4x4 m;
        shared_lock<shared_mutex> lock(_mutex);
        if(auto parent = _parent.lock())
            m = parent->LocalToWorldMatrix();
        return MulPoint(m, _position);
    }
    Quaternion Transform::Rotation() const
    {
        Matrix4x4 m;
        shared_lock<shared_mutex> lock(_mutex);
        if(auto parent = _parent.lock())
            m = parent->LocalToWorldMatrix();
        return Quaternion(m) * _rotation;
    }
    void Transform::LocalPosition(const Vector3& pos)
    {
        unique_lock<shared_mutex> lock(_mutex);
        _dirty = true;
        _position = pos;
    }
    void Transform::LocalRotation(const Quaternion& rot)
    {
        unique_lock<shared_mutex> lock(_mutex);
        _dirty = true;
        _rotation = rot;
    }
    void Transform::LocalScale(const Math::Vector3& scale)
    {
        unique_lock<shared_mutex> lock(_mutex);
        _dirty = true;
        _scale = scale;
    }
    void Transform::SetParent(const shared_ptr<Transform>& parent)
    {
        unique_lock<shared_mutex> lock(_mutex);
        _parent = weak_ptr(parent);
    }

    void Transform::UpdateMatrix(Matrix4x4* local2parent, Matrix4x4* parent2local) const
    {
        unique_lock<shared_mutex> lock(_mutex);
        _local2parent = TRS(_position, _rotation, _scale);
        _parent2local = InverseTRS(_position, _rotation, _scale);
        _dirty = false;
        if(local2parent)
            *local2parent = _local2parent;
        if(parent2local)
            *parent2local = _parent2local;
    }
}
