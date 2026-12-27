#pragma once
#include <Core/Framework/Memory/MemoryTree.h>
#include <Core/Framework/Memory/NativeAllocator.h>
#include <stack>
#include <memory>
#include <mutex>

namespace SpaceZ_3D::Memory
{
    class MemoryTreePool : public std::enable_shared_from_this<MemoryTreePool>
    {
    public:
        struct Ptr
        {
        private:
            MemoryTree* _ptr = nullptr;
            std::weak_ptr<MemoryTreePool> _pool;

            Ptr(MemoryTree* ptr, const std::shared_ptr<MemoryTreePool> pool)
            : _ptr(ptr), _pool(pool) {}

        public:
            Ptr() = default;
            Ptr(const Ptr&) = delete;
            Ptr(Ptr&&);
            ~Ptr();

            friend class MemoryTreePool;

            Ptr& operator=(const Ptr&) = delete;
            explicit operator bool() const;
            Ptr& operator=(Ptr&&);
            MemoryTree* operator->() const;
            MemoryTree* Get() const;
            void Reset();
            void Release();
        };

    private:
        NativeAllocator<MemoryTree> _allocator;
        std::stack<MemoryTree*, std::deque<MemoryTree*, NativeAllocator<MemoryTree*>>> _pool;
        std::mutex _mutex;

    public:
        MemoryTreePool() = default;
        ~MemoryTreePool();

        friend struct Ptr;

        Ptr Get();

    private:
        void Put(MemoryTree*);
        MemoryTree* Create();
        void Destroy(MemoryTree*);
    };
}
