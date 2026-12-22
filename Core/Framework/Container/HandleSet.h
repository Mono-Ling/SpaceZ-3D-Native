#pragma once
#include <Core/Framework/Handle.h>
#include <vector>
#include <functional>

namespace SpaceZ_3D
{
    template<typename T>
    class HandleSet
    {
        std::size_t _size = 0;
        std::vector<Handle<T>> _set;

    public:
        std::size_t Size() const;
        std::size_t Capacity() const;
        void Clear();
        bool Contains(const Handle<T>& handle) const;
        bool TryAdd(const Handle<T>& handle);
        bool TryRemove(const Handle<T>& handle);
        void ForEach(const std::function<void(const Handle<T>&)>& func) const;

    private:
        bool IsFree(const Handle<T>& handle) const;
    };
}
#include <Core/Framework/Container/HandleSet.tpp>
