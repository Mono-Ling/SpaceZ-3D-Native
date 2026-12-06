#pragma once
#include <Core/Framework/Memory/MemoryPage.h>
#include <Core/Framework/Memory/NativeAllocator.h>
#include <Core/Framework/Memory/MemoryTree.h>
#include <vector>
#include <mutex>

namespace SpaceZ_3D::Memory
{
    constexpr std::size_t ALLOC_PAGE_SIZE = 1024;
    constexpr std::size_t ALIGNMENT = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
    constexpr std::size_t HEADER_SIZE = ALIGNMENT;
    constexpr std::size_t ALLOC_FLAG = 0xABCCBA;

    class MemoryManager
    {
        std::mutex _allocatorMutex;
        std::mutex _freeMemoryMutex;
        std::vector<void*, NativeAllocator<void*>> _pages;
        MemoryTree _freeMemory;

    public:
        ~MemoryManager();

        void* Alloc(std::size_t size);
        void Free(void* ptr);
        void* Alloc(std::size_t size, std::align_val_t al);
        void Free(void* ptr, std::align_val_t al);

    private:
        MemoryPage AllocPage(std::size_t size);
    };
}
