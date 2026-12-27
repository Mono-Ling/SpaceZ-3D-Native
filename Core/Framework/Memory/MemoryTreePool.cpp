#include <Core/Framework/Memory/MemoryTreePool.h>
using namespace std;

namespace SpaceZ_3D::Memory
{
    MemoryTreePool::Ptr::Ptr(Ptr&& other)
    {
        _ptr = other._ptr;
        _pool = other._pool;
        other.Release();
    }
    MemoryTreePool::Ptr::~Ptr()
    {
        Reset();
    }
    MemoryTreePool::Ptr::operator bool() const
    {
        return _ptr != nullptr && !_pool.expired();
    }
    MemoryTreePool::Ptr& MemoryTreePool::Ptr::operator=(Ptr&& other)
    {
        if(&other == this)
            return *this;
        Reset();
        _ptr = other._ptr;
        _pool = other._pool;
        other.Release();
        return *this;
    }
    MemoryTree* MemoryTreePool::Ptr::operator->() const
    {
        return _ptr;
    }
    MemoryTree* MemoryTreePool::Ptr::Get() const
    {
        return _ptr;
    }
    void MemoryTreePool::Ptr::Reset()
    {
        if(!_ptr)
        {
            Release();
            return;
        }

        auto pool = _pool.lock();
        if(!pool)
        {
            _ptr->~MemoryTree();
            NativeAllocator<MemoryTree>{}.deallocate(_ptr, 1);
            goto exit;
        }
        pool->Put(_ptr);

    exit:
        Release();
    }
    void MemoryTreePool::Ptr::Release()
    {
        _ptr = nullptr;
        _pool.reset();
    }

    MemoryTreePool::~MemoryTreePool()
    {
        lock_guard<mutex> guard(_mutex);
        while(!_pool.empty())
        {
            Destroy(_pool.top());
            _pool.pop();
        }
    }

    MemoryTreePool::Ptr MemoryTreePool::Get()
    {
        MemoryTree* ptr = nullptr;
        std::unique_lock<mutex> lock(_mutex);
        if(!_pool.empty())
        {
            ptr = _pool.top();
            _pool.pop();
        }
        lock.unlock();

        if(!ptr)
            ptr = Create();

        try
        {
            return Ptr(ptr, this->shared_from_this());
        }
        catch(...)
        {
            lock.lock();
            _pool.emplace(ptr);
            throw;
        }
    }

    void MemoryTreePool::Put(MemoryTree* ptr)
    {
        if(!ptr)
            return;
        lock_guard<mutex> guard(_mutex);
        _pool.emplace(ptr);
    }
    MemoryTree* MemoryTreePool::Create()
    {
        MemoryTree* ptr = _allocator.allocate(1);
        ptr = new(ptr) MemoryTree();
        return ptr;
    }
    void MemoryTreePool::Destroy(MemoryTree* ptr)
    {
        if(!ptr)
            return;
        ptr->~MemoryTree();
        _allocator.deallocate(ptr, 1);
    }
}
