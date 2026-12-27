#pragma once
#include <Core/Framework/Memory/MemoryHeader.h>
#include <Core/Framework/Memory/MemoryPage.h>
#include <Core/Framework/Memory/NativeAllocator.h>
#include <Core/Framework/Memory/MemoryTreePool.h>
#include <vector>
#include <mutex>
#include <memory>

namespace SpaceZ_3D::Memory
{
    constexpr std::size_t ALLOC_PAGE_SIZE = 1024;
    constexpr std::size_t ALIGNMENT = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
    constexpr std::size_t HEADER_SIZE = (sizeof(MemoryHeader) + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    constexpr std::size_t ALLOC_FLAG = 0xABCCBA;

    class MemoryManager
    {
        std::mutex _allocatorMutex;
        std::vector<void*, NativeAllocator<void*>> _pages;
        std::shared_ptr<MemoryTreePool> _allocatorPool;

    public:
        MemoryManager();
        ~MemoryManager();

        void* Alloc(std::size_t size);
        void Free(void* ptr);
        void* Alloc(std::size_t size, std::align_val_t al);
        void Free(void* ptr, std::align_val_t al);

    private:
        MemoryPage AllocPage(std::size_t size);
    };
}
