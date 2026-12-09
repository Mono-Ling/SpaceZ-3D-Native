#pragma once
#include <Core/Framework/Container/Pool.h>
#include <stack>
#include <memory>

namespace SpaceZ_3D
{
    template<std::default_initializable T>
    class ObjectPool : public std::enable_shared_from_this<ObjectPool<T>>
    {
        std::stack<std::unique_ptr<T>> _buffer;

    public:
        ObjectPool() = default;
        ObjectPool(const ObjectPool&) = delete;
        ObjectPool(ObjectPool&&) = delete;

        friend struct PoolPtr<T>;
        ObjectPool& operator=(const ObjectPool&) = delete;
        ObjectPool& operator=(ObjectPool&&) = delete;
        PoolPtr<T> Get()
        {
            T* ptr = nullptr;
            if(!_buffer.empty())
            {
                ptr = _buffer.top().release();
                _buffer.pop();
            }
            else
                ptr = new T();

            try
            {
                return CreatePoolPtr<T>(ptr, this->shared_from_this());
            }
            catch(...)
            {
                _buffer.emplace(ptr);
                throw;
            }
        }

    private:
        void Put(T* obj)
        {
            if(!obj)
                return;
            _buffer.emplace(obj);
        }
    };
}
#include <Core/Framework/Container/Pool/PoolPtr.h>
