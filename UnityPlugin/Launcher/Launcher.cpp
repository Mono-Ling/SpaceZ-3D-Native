#include <UnityPlugin/Launcher/Launcher.h>

namespace UnityPlugin
{
    Action<IUnityInterfaces*>& OnLoad()
    {
        static Action<IUnityInterfaces*> action;
        return action;
    }
    Action<>& OnUnload()
    {
        static Action<> action;
        return action;
    }

    extern "C" UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API
    UnityPluginLoad(IUnityInterfaces* ptr)
    {
        OnLoad().Invoke(ptr);
        OnLoad().Clear();
    }

    extern "C" UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API
    UnityPluginUnload()
    {
        OnUnload().Invoke();
        OnUnload().Clear();
    }
}
