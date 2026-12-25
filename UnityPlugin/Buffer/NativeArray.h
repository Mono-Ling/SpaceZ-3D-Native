#pragma once
#include <UnityPlugin/Buffer/Buffer.h>
#include <stdexcept>

namespace UnityPlugin
{
    struct NativeArray
    {
    private:
        void* _ptr = nullptr;
        unsigned long long _size = 0;
        NativeArrayHandle _handle;

        NativeArray(void* ptr, unsigned long long size, const NativeArrayHandle& handle)
        : _ptr(ptr), _size(size), _handle(handle) {}

    public:
        NativeArray() = default;

        friend NativeArray CreateNativeBuffer(unsigned long long size);
        friend void DestroyNativeBuffer(const NativeArray& array);
        friend bool ContainsNativeBuffer(const NativeArray& array);

        template<typename T, typename... Args>
        friend NativeArray CreateNativeArray(unsigned long long size, Args... args);

        template<typename T>
        friend void DestroyNativeArray(const NativeArray& array);

        inline explicit operator bool() const
        {
            return _size && _ptr && _handle;
        }

        inline unsigned long long Size() const { return _size; }

        template<typename T>
        T& At(unsigned long long index)
        {
            if(!_ptr || !ContainsNativeBuffer(*this))
                throw std::runtime_error("[NativeArray] 无效NativeArray");
            if(index >= _size)
                throw std::out_of_range("[NativeArray] 索引越界");
            return ((T*)_ptr)[index];
        }

        template<typename T>
        const T& At(unsigned long long index) const
        {
            if(!_ptr || !ContainsNativeBuffer(*this))
                throw std::runtime_error("[NativeArray] 无效NativeArray");
            if(index >= _size)
                throw std::out_of_range("[NativeArray] 索引越界");
            return ((T*)_ptr)[index];
        }
    };

    template<typename T, typename... Args>
    NativeArray CreateNativeArray(unsigned long long size, Args... args)
    {
        if(!size)
            return {};

        NativeArray buffer = CreateNativeBuffer(sizeof(T) * size);
        if(!buffer)
            return {};

        unsigned long long i = 0;
        T* ptr = (T*)buffer._ptr;
        try
        {
            for(; i < size; i++)
                new(ptr + i) T(args...);
        }
        catch(...)
        {
            while(i-- > 0)
                (ptr + i)->~T();
            DestroyNativeBuffer(buffer);
            throw;
        }

        buffer._size = size;
        return buffer;
    }

    template<typename T>
    void DestroyNativeArray(const NativeArray& array)
    {
        if(!array || !ContainsNativeBuffer(array))
            return;
        T* ptr = (T*)array._ptr;
        for(unsigned long long i = 0; i < array._size; i++)
            (ptr + i)->~T();
        DestroyNativeBuffer(array);
    }
}
