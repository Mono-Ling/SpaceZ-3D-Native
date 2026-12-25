#pragma once
#include <Core/Framework/Handle.h>

namespace UnityPlugin
{
    struct NativeArray;

    using NativeArrayHandle = SpaceZ_3D::Handle<NativeArray>;

    NativeArray CreateNativeBuffer(unsigned long long size);
    void DestroyNativeBuffer(const NativeArray& array);
    bool ContainsNativeBuffer(const NativeArray& array);

    template<typename T, typename... Args>
    NativeArray CreateNativeArray(unsigned long long size, Args... args);

    template<typename T>
    void DestroyNativeArray(const NativeArray& array);
}
