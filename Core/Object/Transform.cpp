#include <Core/Object/Transform.h>
#include <Core/Framework/Math/SolidGeometry.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D
{
    Matrix4x4 Transform::LocalToWorldMatrix() const
    {
        UpdateMatrix();
        return _local2world;
    }
    Matrix4x4 Transform::WorldToLocalMatrix() const
    {
        UpdateMatrix();
        return _world2local;
    }
    Vector3 Transform::Position() const
    {
        Matrix4x4 m;
        if(auto parent = _parent.lock())
            m = parent->LocalToWorldMatrix();
        return MulPoint(m, _position);
    }
    Quaternion Transform::Rotation() const
    {
        Matrix4x4 m;
        if(auto parent = _parent.lock())
            m = parent->LocalToWorldMatrix();
        return Quaternion(m) * _rotation;
    }
    void Transform::LocalPosition(const Vector3& pos)
    {
        _dirty = true;
        _position = pos;
    }
    void Transform::LocalRotation(const Quaternion& rot)
    {
        _dirty = true;
        _rotation = rot;
    }
    void Transform::LocalScale(const Math::Vector3& scale)
    {
        _dirty = true;
        _scale = scale;
    }
    void Transform::SetParent(const shared_ptr<Transform>& parent)
    {
        _parent = weak_ptr(parent);
    }

    void Transform::UpdateMatrix() const
    {
        if(_dirty)
        {
            _local2parent = TRS(_position, _rotation, _scale);
            _parent2local = InverseTRS(_position, _rotation, _scale);

            _dirty = false;
        }

        auto parent = _parent.lock();
        if(!parent)
        {
            _local2world = _local2parent;
            _world2local = _parent2local;
            return;
        }
        _local2world = parent->LocalToWorldMatrix() * _local2parent;
        _world2local = _parent2local * parent->WorldToLocalMatrix();
    }
}
