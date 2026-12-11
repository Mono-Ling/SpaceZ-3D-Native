#pragma once
#include <Core/Framework/Handle.h>
#include <unordered_map>

namespace SpaceZ_3D
{
    template<typename T>
    class UnionFindSet
    {
        std::unordered_map<Handle<T>, Handle<T>> _set;

    public:
        void Clear();
        void Add(const Handle<T>& a, const Handle<T>& b);
        bool IsSame(const Handle<T>& a, const Handle<T>& b);

    private:
        Handle<T> FindRoot(const Handle<T>& handle);
    };
}
#include <Core/Framework/Container/UnionFindSet.tpp>
