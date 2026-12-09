#pragma once
#include <Core/Framework/Container/HandleSet.h>
#include <stdexcept>

namespace SpaceZ_3D
{
    template<typename T>
    T* UniquePtrGetter<T>::operator()(const std::unique_ptr<T>& ptr)
    {
        return ptr.get();
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    std::size_t HandleSet<T, Ptr, Getter>::Capacity() const
    {
        return _set.size();
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    void HandleSet<T, Ptr, Getter>::Clear()
    {
        _set.clear();
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    bool HandleSet<T, Ptr, Getter>::Contains(const Handle<T>& handle) const
    {
        if(!handle)
            return false;
        int id = handle.Id();
        if(id < 0 || id >= _set.size())
            return false;
        return _set[id].first == handle;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    bool HandleSet<T, Ptr, Getter>::TryAdd(const Handle<T>& handle , Ptr&& ptr)
    {
        if(!IsFree(handle))
            return false;

        int id = handle.Id();
        if(id >= _set.size())
            _set.resize(id + 1);

        _set[id].second = std::move(ptr);
        _set[id].first = handle;

        return true;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    bool HandleSet<T, Ptr, Getter>::TryRemove(const Handle<T>& handle)
    {
        if(!Contains(handle))
            return false;

        int id = handle.Id();
        _set[id].second = Ptr{};
        _set[id].first = Handle<T>::null;

        return true;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    bool HandleSet<T, Ptr, Getter>::TryGet(const Handle<T>& handle, T*& ptr) const
    {
        ptr = nullptr;
        if(!Contains(handle))
            return false;

        ptr = Getter{}(_set[handle.Id()].second);

        return true;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    T& HandleSet<T, Ptr, Getter>::operator[](const Handle<T>& handle)
    {
        if(!Contains(handle))
            throw std::runtime_error("[HandleSet] invalid handle");
        T* ptr = Getter{}(_set[handle.Id()].second);
        if(!ptr)
            throw std::runtime_error("[HandleSet] null pointer");
        return *ptr;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    const T& HandleSet<T, Ptr, Getter>::operator[](const Handle<T>& handle) const
    {
        if(!Contains(handle))
            throw std::runtime_error("[HandleSet] invalid handle");
        T* ptr = Getter{}(_set[handle.Id()].second);
        if(!ptr)
            throw std::runtime_error("[HandleSet] null pointer");
        return *ptr;
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    void HandleSet<T, Ptr, Getter>::ForEach(const std::function<void(const Handle<T>&, T&)>& func)
    {
        for(auto& p : _set)
        {
            if(!p.first)
                continue;
            auto handle = p.first;
            T* ptr = Getter{}(_set[handle.Id()].second);
            if(!ptr)
                continue;
            func(handle, *ptr);
        }
    }

    template<typename T, typename Ptr, typename Getter>
    requires PtrGetter<T, Ptr, Getter>
    bool HandleSet<T, Ptr, Getter>::IsFree(const Handle<T>& handle) const
    {
        if(!handle)
            return false;
        if(Contains(handle))
            return false;

        int id = handle.Id();
        if(id >= _set.size())
            return true;
        return !_set[id].first;
    }
}
