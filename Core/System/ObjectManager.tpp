#pragma once
#include <Core/System/ObjectManager.h>
#include <utility>

namespace SpaceZ_3D
{
    template<typename T>
    Handle<T> ObjectManager<T>::PeekNextHandle() const
    {
        if(!_handleBuffer.empty())
            return _handleBuffer.top();
        return Handle<T>((int)_map.Capacity());
    }

    template<typename T>
    bool ObjectManager<T>::Contains(const Handle<T>& handle) const
    {
        return _map.Contains(handle);
    }

    template<typename T>
    bool ObjectManager<T>::TryAdd(const Handle<T>& handle, std::unique_ptr<T>&& ptr)
    {
        if(!ptr)
            return false;
        if(handle != PeekNextHandle())
            return false;
        if(!_map.TryAdd(handle, std::move(ptr)))
            return false;
        Carry();
        return true;
    }

    template<typename T>
    bool ObjectManager<T>::TryRemove(const Handle<T>& handle)
    {
        if(!_map.TryRemove(handle))
            return false;
        _handleBuffer.emplace(handle.Carry());
        return true;
    }

    template<typename T>
    bool ObjectManager<T>::TryGet(const Handle<T>& handle, T*& ptr) const
    {
        return _map.TryGet(handle, ptr);
    }

    template<typename T>
    void ObjectManager<T>::ForEach(const std::function<void(const Handle<T>&, T&)>& func)
    {
        _map.ForEach(func);
    }

    template<typename T>
    void ObjectManager<T>::Carry()
    {
        if(!_handleBuffer.empty())
            _handleBuffer.pop();
    }
}
