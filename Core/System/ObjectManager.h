#pragma once
#include <Core/Framework/Container/HandleMap.h>
#include <stack>
#include <memory>

namespace SpaceZ_3D
{
    template<typename T>
    class ObjectManager
    {
        std::stack<Handle<T>> _handleBuffer;
        HandleMap<T> _map;

    public:
        Handle<T> PeekNextHandle() const;
        bool Contains(const Handle<T>& handle) const;
        bool TryAdd(const Handle<T>& handle, std::unique_ptr<T>&& ptr);
        bool TryRemove(const Handle<T>& handle);
        bool TryGet(const Handle<T>& handle, T*& ptr) const;
        void ForEach(const std::function<void(const Handle<T>&, T&)>& func);

    private:
        void Carry();
    };
}
#include <Core/System/ObjectManager.tpp>
