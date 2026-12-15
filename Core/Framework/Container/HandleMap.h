#pragma once
#include <Core/Framework/Handle.h>
#include <vector>
#include <utility>
#include <memory>
#include <concepts>
#include <functional>

namespace SpaceZ_3D
{
    template<typename T>
    struct UniquePtrGetter
    {
        T* operator()(const std::unique_ptr<T>& ptr);
    };

    template<typename T, typename Ptr, typename Getter>
    concept PtrGetter = std::default_initializable<Ptr> && std::movable<Ptr>
        && requires(const Ptr& ptr, Ptr&& movePtr)
        {
            { Getter{}(ptr) } -> std::same_as<T*>;
        };

    template<typename T, typename Ptr = std::unique_ptr<T>, typename Getter = UniquePtrGetter<T>>
    requires PtrGetter<T, Ptr, Getter>
    class HandleMap
    {
        std::vector<std::pair<Handle<T>, Ptr>> _set;

    public:
        HandleMap() = default;
        HandleMap(const HandleMap&) = delete;
        HandleMap(HandleMap&&) = delete;

        HandleMap& operator=(const HandleMap&) = delete;
        HandleMap& operator=(HandleMap&&) = delete;

        std::size_t Capacity() const;
        void Clear();
        bool Contains(const Handle<T>& handle) const;
        bool TryAdd(const Handle<T>& handle , Ptr&& ptr);
        bool TryRemove(const Handle<T>& handle);
        bool TryGet(const Handle<T>& handle, T*& ptr) const;
        T& operator[](const Handle<T>& handle);
        const T& operator[](const Handle<T>& handle) const;
        void ForEach(const std::function<void(const Handle<T>&, T&)>& func);

    private:
        bool IsFree(const Handle<T>& handle) const;
    };
}
#include <Core/Framework/Container/HandleMap.tpp>
