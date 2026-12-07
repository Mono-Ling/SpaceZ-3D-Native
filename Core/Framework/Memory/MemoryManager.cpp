#include <Core/Framework/Memory/MemoryManager.h>
#include <Core/Framework/Memory/MemoryInterface.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Memory
{
    MemoryManager::~MemoryManager()
    {
        lock_guard<mutex> guard(_allocatorMutex);
        for(auto& ptr : _pages)
            Memory::Free(ptr);
    }

    void* MemoryManager::Alloc(size_t size)
    {
        if(!size)
            size = 1;
        if(size >= SIZE_MAX - 2 * HEADER_SIZE)
            throw bad_alloc();

        const size_t allocSize = (HEADER_SIZE + size + HEADER_SIZE - 1) & ~(HEADER_SIZE - 1);
        void* allocPtr = nullptr;
        {
            unique_lock<mutex> lock(_freeMemoryMutex);
            allocPtr = _freeMemory.Alloc(allocSize);
            lock.unlock();

            if(!allocPtr)
            {
                auto newPage = AllocPage(allocSize);
                allocPtr = newPage.Cut(allocSize);

                if(newPage)
                {
                    lock.lock();
                    _freeMemory.Free(newPage);
                }
            }
        }
        if(!allocPtr)
            throw bad_alloc();

        constexpr size_t sizeLength = sizeof(size_t);
        size_t* flagPtr = (size_t*)allocPtr;
        size_t* lenPtr = (size_t*)((uintptr_t)allocPtr + sizeLength);
        *flagPtr = ALLOC_FLAG;
        *lenPtr = allocSize;

        return (void*)((uintptr_t)allocPtr + HEADER_SIZE);
    }
    void MemoryManager::Free(void* ptr)
    {
        if(!ptr)
            return;
        void* freePtr = (void*)((uintptr_t)ptr - HEADER_SIZE);
        size_t* flagPtr = (size_t*)freePtr;
        if(*flagPtr != ALLOC_FLAG)
            throw invalid_argument("[MemoryManager] Invalid pointer");
        *flagPtr = 0;

        constexpr size_t sizeLength = sizeof(size_t);
        size_t* lenPtr = (size_t*)((uintptr_t)freePtr + sizeLength);

        MemoryPage page((uintptr_t)freePtr, *lenPtr);
        lock_guard<mutex> lock(_freeMemoryMutex);
        _freeMemory.Free(page);
    }
    void* MemoryManager::Alloc(size_t size, align_val_t al)
    {
        if(!size)
            size = 1;

        if((size_t)al < alignof(void*) || ((size_t)al & ((size_t)al - 1)))
            throw bad_alloc();

        constexpr size_t ptrLength = sizeof(void*);
        size_t align = static_cast<size_t>(al);
        size_t extra = align - 1 + ptrLength;

        if(size > SIZE_MAX - extra)
            throw bad_alloc();
        void* allocPtr = Alloc(size + extra);
        auto allocAddr = (uintptr_t)allocPtr;
        auto userAddr = (allocAddr + ptrLength + align - 1) & ~(align - 1);

        void** originPtr = (void**)(userAddr - ptrLength);
        *originPtr = allocPtr;

        return (void*)(userAddr);
    }
    void MemoryManager::Free(void* ptr, std::align_val_t)
    {
        if(!ptr)
            return;
        constexpr size_t ptrLength = sizeof(void*);
        auto addr = (uintptr_t)(ptr) - ptrLength;
        auto originPtr = (void**)(addr);
        Free(*originPtr);
    }

    MemoryPage MemoryManager::AllocPage(size_t size)
    {
        size = Max(size, ALLOC_PAGE_SIZE);

        lock_guard<mutex> guard(_allocatorMutex);
        void* ptr = Memory::Alloc(size);
        if(!ptr)
            throw bad_alloc();
        _pages.emplace_back(ptr);
        return MemoryPage((uintptr_t)ptr, size);
    }
}
