#include <UnityPlugin/IUnityInterface.h>
#include <UnityPlugin/IUnityMemoryManager.h>
#include <UnityPlugin/Launcher/Launcher.h>
#include <Core/Framework/Memory/MemoryInterface.h>
#include <stdexcept>
using namespace SpaceZ_3D::Memory;
using namespace std;

namespace UnityPlugin
{
    static IUnityMemoryManager* s_unityMemoryMgr = nullptr;
    static UnityAllocator* s_unityAllocator = nullptr;

    static void LoadUnityMemory(IUnityInterfaces* ptr)
    {
        if(!ptr)
            return;
        s_unityMemoryMgr = ptr->Get<IUnityMemoryManager>();
        if(!s_unityMemoryMgr)
            return;

        s_unityAllocator = s_unityMemoryMgr->CreateAllocator("SpaceZ-3D", "Debug Heap");
        EnableDynamicHeap();
    }
    static void UnloadUnityMemory()
    {
        if(!s_unityMemoryMgr || !s_unityAllocator)
            return;

        DisableDynamicHeap();
        s_unityMemoryMgr->DestroyAllocator(s_unityAllocator);
        s_unityAllocator = nullptr;
        s_unityMemoryMgr = nullptr;
    }

    static void* Alloc(size_t size)
    {
        if(!s_unityMemoryMgr || !s_unityAllocator)
            throw bad_alloc();
        return s_unityMemoryMgr->Allocate(s_unityAllocator, size, __STDCPP_DEFAULT_NEW_ALIGNMENT__, __FILE__, __LINE__);
    }
    static void Free(void* ptr)
    {
        if(!ptr)
            return;
        if(!s_unityMemoryMgr || !s_unityAllocator)
            return;
        s_unityMemoryMgr->Deallocate(s_unityAllocator, ptr, __FILE__, __LINE__);
    }

    static bool init = []() -> bool
    {
        NDEBUG_RETURN(false);

        OnLoad().Add(LoadUnityMemory, -10);
        OnUnload().Add(UnloadUnityMemory, 10);

        g_allocFuncPtr = Alloc;
        g_freeFuncPtr = Free;

        return true;
    }();
}
