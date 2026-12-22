#pragma once
#include <Core/Framework/Container/HandleSet.h>

namespace SpaceZ_3D
{
    template<typename T>
    std::size_t HandleSet<T>::Size() const
    {
        return _size;
    }

    template<typename T>
    std::size_t HandleSet<T>::Capacity() const
    {
        return _set.size();
    }

    template<typename T>
    void HandleSet<T>::Clear()
    {
        _set.clear();
        _size = 0;
    }

    template<typename T>
    bool HandleSet<T>::Contains(const Handle<T>& handle) const
    {
        if(!handle)
            return false;
        int id = handle.Id();
        if(id < 0 || id >= _set.size())
            return false;
        return _set[id] == handle;
    }

    template<typename T>
    bool HandleSet<T>::TryAdd(const Handle<T>& handle)
    {
        if(!IsFree(handle))
            return false;

        int id = handle.Id();
        if(id >= _set.size())
            _set.resize(id + 1);

        _set[id] = handle;
        ++_size;
        return true;
    }

    template<typename T>
    bool HandleSet<T>::TryRemove(const Handle<T>& handle)
    {
        if(!Contains(handle))
            return false;

        int id = handle.Id();
        _set[id] = Handle<T>::null;
        --_size;

        return true;
    }

    template<typename T>
    void HandleSet<T>::ForEach(const std::function<void(const Handle<T>&)>& func) const
    {
        if(!func)
            return;
        for(auto& handle : _set)
            if(handle)
                func(handle);
    }

    template<typename T>
    bool HandleSet<T>::IsFree(const Handle<T>& handle) const
    {
        if(!handle)
            return false;
        if(Contains(handle))
            return false;
        int id = handle.Id();
        if(id >= _set.size())
            return true;
        return _set[id] == Handle<T>::null;
    }
}
