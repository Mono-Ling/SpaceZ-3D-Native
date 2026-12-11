#pragma once
#include <Core/Framework/Container/UnionFindSet.h>

namespace SpaceZ_3D
{
    template<typename T>
    void UnionFindSet<T>::Clear()
    {
        _set.clear();
    }

    template<typename T>
    void UnionFindSet<T>::Add(const Handle<T>& a, const Handle<T>& b)
    {
        if(!a || !b)
            return;
        Handle<T> rootA = FindRoot(a);
        Handle<T> rootB = FindRoot(b);
        if(rootA == rootB)
            return;
        _set[rootA] = rootB;
    }

    template<typename T>
    bool UnionFindSet<T>::IsSame(const Handle<T>& a, const Handle<T>& b)
    {
        if(!a || !b)
            return false;
        return FindRoot(a) == FindRoot(b);
    }

    template<typename T>
    Handle<T> UnionFindSet<T>::FindRoot(const Handle<T>& handle)
    {
        if(!handle)
            return Handle<T>::null;
        if(!_set.count(handle))
        {
            _set.emplace(handle, handle);
            return handle;
        }
        Handle<T> curr = handle;
        while(true)
        {
            auto it = _set.find(curr);
            if(it == _set.end())
                return Handle<T>::null;

            auto& next = it->second;
            if(curr == next)
                break;
            _set[curr] = _set[next];
            curr = next;
        }
        _set[handle] = curr;
        return curr;
    }
}
