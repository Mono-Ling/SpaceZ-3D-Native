#include <Core/Framework/Memory/MemoryInterface.h>
#include <Core/Framework/Memory/MemoryManager.h>
#include <Core/Framework/Debug/Debug.tpp>
using namespace SpaceZ_3D::Memory;
using namespace SpaceZ_3D;
using namespace std;

namespace SpaceZ_3D::Memory
{
    #ifndef NDEBUG
    constexpr bool ENABLE_DEBUG_HEAP = true;
    #else
    constexpr bool ENABLE_DEBUG_HEAP = false;
    #endif

    static NativeAllocator<MemoryManager> g_memoryMgrAllocator;
    static MemoryManager* g_memoryManager = nullptr;

    void EnableDynamicHeap()
    {
        if constexpr (!ENABLE_DEBUG_HEAP)
            return;

        if(g_memoryManager)
        {
            Debug::LogWarningNotAlloc("[Dynamic Heap] over enable");
            return;
        }
        g_memoryManager = g_memoryMgrAllocator.allocate(1);
        g_memoryManager = new(g_memoryManager) MemoryManager();
    }
    void DisableDynamicHeap()
    {
        if constexpr (!ENABLE_DEBUG_HEAP)
            return;

        if(!g_memoryManager)
        {
            Debug::LogWarningNotAlloc("[Dynamic Heap] over disable");
            return;
        }
        g_memoryManager->~MemoryManager();
        g_memoryMgrAllocator.deallocate(g_memoryManager, 1);
        g_memoryManager = nullptr;
    }
}

#ifndef NDEBUG

static bool autoEnableHeap = []() -> bool
{
    #ifdef AUTO_ENABLE_DEBUG_HEAP
        EnableDynamicHeap();
        return true;
    #else
        return false;
    #endif
}();

void* ::operator new(size_t size)
{
    if(!g_memoryManager)
        throw bad_alloc();
    return g_memoryManager->Alloc(size);
}
void* ::operator new[](size_t size)
{
    if(!g_memoryManager)
        throw bad_alloc();
    return g_memoryManager->Alloc(size);
}
void* ::operator new(size_t size, align_val_t al)
{
    if(!g_memoryManager)
        throw bad_alloc();
    return g_memoryManager->Alloc(size, al);
}
void* ::operator new[](size_t size, align_val_t al)
{
    if(!g_memoryManager)
        throw bad_alloc();
    return g_memoryManager->Alloc(size, al);
}

static void NoExceptFree(void* ptr) noexcept
{
    if(!g_memoryManager)
        return;
    try
    {
        g_memoryManager->Free(ptr);
    }
    catch(const exception& e)
    {
        Debug::LogErrorFormat("[Dynamic Heap] free error:", e.what());
    }
    catch(...)
    {
        Debug::LogErrorNotAlloc("[Dynamic Heap] free unknown error");
    }
}
static void NoExceptFree(void* ptr, align_val_t al) noexcept
{
    if(!g_memoryManager)
        return;
    try
    {
        g_memoryManager->Free(ptr, al);
    }
    catch(const exception& e)
    {
        Debug::LogErrorFormat("[Dynamic Heap] free error:", e.what());
    }
    catch(...)
    {
        Debug::LogErrorNotAlloc("[Dynamic Heap] free unknown error");
    }
}

void ::operator delete(void* ptr) noexcept
{
    NoExceptFree(ptr);
}
void ::operator delete[](void* ptr) noexcept
{
    NoExceptFree(ptr);
}
void ::operator delete(void* ptr, align_val_t al) noexcept
{
    NoExceptFree(ptr, al);
}
void ::operator delete[](void* ptr, align_val_t al) noexcept
{
    NoExceptFree(ptr, al);
}
#endif
