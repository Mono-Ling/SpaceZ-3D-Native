#pragma once
#include <cstdlib>
#include <cstdint>
#include <stdexcept>

namespace SpaceZ_3D::Memory
{
    typedef void*(*AllocFunc)(std::size_t size);
    typedef void(*FreeFunc)(void* ptr);

    inline void* NativeAlloc(std::size_t size)
    {
        return std::malloc(size);
    }
    inline void NativeFree(void* ptr)
    {
        std::free(ptr);
    }

    inline AllocFunc g_allocFuncPtr = NativeAlloc;
    inline FreeFunc g_freeFuncPtr = NativeFree;

    inline void* Alloc(std::size_t size)
    {
        if(!g_allocFuncPtr)
            throw std::bad_alloc();
        return g_allocFuncPtr(size);
    }
    inline void Free(void* ptr)
    {
        if(g_freeFuncPtr)
            g_freeFuncPtr(ptr);
    }

    void EnableDynamicHeap();
    void DisableDynamicHeap();
}
