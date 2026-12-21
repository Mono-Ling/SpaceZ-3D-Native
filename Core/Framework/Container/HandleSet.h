#pragma once
#include <Core/Framework/Handle.h>
#include <vector>

namespace SpaceZ_3D
{
    template<typename T>
    class HandleSet
    {
        std::vector<Handle<T>> _set;

    public:
        std::size_t Capacity() const;
        bool Contains(const Handle<T>& handle) const;
        bool TryAdd(const Handle<T>& handle);
        bool TryRemove(const Handle<T>& handle);

    private:
        bool IsFree(const Handle<T>& handle) const;
    };
}
#include <Core/Framework/Container/HandleSet.tpp>
