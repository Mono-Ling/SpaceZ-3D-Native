#include <UnityPlugin/Buffer/Buffer.h>
#include <UnityPlugin/Buffer/NativeArray.h>
#include <UnityPlugin/Buffer/BufferSet.h>
#include <UnityPlugin/Launcher/Launcher.h>
#include <Core/Framework/Debug/Debug.h>
using namespace SpaceZ_3D;
using namespace std;

namespace UnityPlugin
{
    static BufferSet* s_bufferSet = nullptr;

    static void InitBuffer(IUnityInterfaces* ptr)
    {
        if(!ptr)
            return;
        s_bufferSet = new BufferSet();
    }
    static void DestroyBuffer()
    {
        if(!s_bufferSet)
            return;

        if(s_bufferSet->Size())
        {
            Debug::LogError("[Buffer] 缓冲区泄露");
            s_bufferSet->ForEach([](void* ptr)
            {
                if(ptr)
                    ::operator delete(ptr);
            });
        }

        delete s_bufferSet;
        s_bufferSet = nullptr;
    }

    static bool init = []() -> bool
    {
        OnLoad().Add(InitBuffer, 10);
        OnUnload().Add(DestroyBuffer, -10);

        return true;
    }();

    NativeArray CreateNativeBuffer(unsigned long long size)
    {
        if(!size)
            return {};
        if(!s_bufferSet)
            throw runtime_error("[Buffer] 缓冲区未初始化");

        void* ptr = ::operator new(size);
        if(!ptr)
        {
            Debug::LogError("[Buffer] 缓冲区创建失败");
            return {};
        }

        NativeArrayHandle handle = s_bufferSet->PeekNextHandle();
        if(!s_bufferSet->TryAdd(handle, ptr))
        {
            ::operator delete(ptr);
            Debug::LogError("[Buffer] 缓冲区创建失败");
            return {};
        }
        return NativeArray(ptr, size, handle);
    }
    void DestroyNativeBuffer(const NativeArray& array)
    {
        if(!array || !ContainsNativeBuffer(array))
            return;
        ::operator delete(array._ptr);
        s_bufferSet->TryRemove(array._handle);
    }
    bool ContainsNativeBuffer(const NativeArray& array)
    {
        if(!array)
            return false;
        if(!s_bufferSet)
            return false;
        return s_bufferSet->Contains(array._handle);
    }
}
