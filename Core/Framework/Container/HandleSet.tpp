#pragma once
#include <Core/Framework/Container/HandleSet.h>

namespace SpaceZ_3D
{
    template<typename T>
    std::size_t HandleSet<T>::Capacity() const
    {
        return _set.size();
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
        return true;
    }

    template<typename T>
    bool HandleSet<T>::TryRemove(const Handle<T>& handle)
    {
        if(!Contains(handle))
            return false;

        int id = handle.Id();
        _set[id] = Handle<T>::null;

        return true;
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
