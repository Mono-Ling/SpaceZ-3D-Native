#include <UnityPlugin/Profiler/Profiler.h>
#include <UnityPlugin/Launcher/Launcher.h>

namespace UnityPlugin
{
    static void LoadUnityProfiler(IUnityInterfaces* ptr)
    {
        if(!ptr)
            return;
        g_unityProfiler = ptr->Get<IUnityProfiler>();
    }
    static void UnloadUnityProfiler()
    {
        g_unityProfiler = nullptr;
    }

    static bool init = []() -> bool
    {
        NDEBUG_RETURN(false);

        OnLoad().Add(LoadUnityProfiler);
        OnUnload().Add(UnloadUnityProfiler);

        return true;
    }();
}
