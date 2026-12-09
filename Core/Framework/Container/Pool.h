#pragma once
#include <concepts>
#include <memory>

namespace SpaceZ_3D
{
    template<typename T>
    struct PoolPtr;

    template<std::default_initializable T>
    class ObjectPool;

    template<std::default_initializable T>
    PoolPtr<T> CreatePoolPtr(T* ptr, const std::shared_ptr<ObjectPool<T>>& pool);
}
#include <Core/Framework/Container/Pool/ObjectPool.h>
#include <Core/Framework/Container/Pool/PoolPtr.h>
