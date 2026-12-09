#pragma once
#include <Core/Framework/Container/Pool.h>
#include <Core/Framework/Container/Pool/ObjectPool.h>

namespace SpaceZ_3D
{
    template<typename T>
    struct PoolPtr
    {
        private:
        T* _ptr = nullptr;
        std::weak_ptr<ObjectPool<T>> _pool;

        PoolPtr(T* ptr, const std::shared_ptr<ObjectPool<T>>& pool) : _ptr(ptr), _pool(pool) {}

    public:
        PoolPtr() = default;
        PoolPtr(const PoolPtr<T>& other) = delete;
        PoolPtr(PoolPtr<T>&& other) noexcept;
        ~PoolPtr();

        friend PoolPtr<T> CreatePoolPtr<T>(T* ptr, const std::shared_ptr<ObjectPool<T>>& pool);

        PoolPtr<T>& operator=(const PoolPtr<T>& other) = delete;
        PoolPtr<T>& operator=(PoolPtr<T>&& other) noexcept;

        explicit operator bool() const;
        T& operator*() const;
        T* operator->() const;
        T* GetPtr() const;
        void ReleaseOwn();
        void Reset();

        template<typename U>
        friend bool operator==(const PoolPtr<U>& a, const PoolPtr<U>& b);
        template<typename U>
        friend bool operator!=(const PoolPtr<U>& a, const PoolPtr<U>& b);

        template<typename U>
        friend bool operator==(const PoolPtr<U>& ptr, decltype(nullptr));
        template<typename U>
        friend bool operator!=(const PoolPtr<U>& ptr, decltype(nullptr));

        template<typename U>
        friend bool operator==(decltype(nullptr), const PoolPtr<U>& ptr);
        template<typename U>
        friend bool operator!=(decltype(nullptr), const PoolPtr<U>& ptr);
    };

    template<typename T>
    struct PoolPtrGetter
    {
        T* operator()(const PoolPtr<T>& ptr);
    };
}
#include <Core/Framework/Container/Pool/PoolPtr.tpp>
