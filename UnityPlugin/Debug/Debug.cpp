#include <UnityPlugin/Debug/Debug.h>
#include <UnityPlugin/IUnityLog.h>
#include <UnityPlugin/Launcher/Launcher.h>
#include <Core/Framework/Debug/Debug.h>

namespace UnityPlugin
{
    static IUnityLog* s_logPtr = nullptr;

    static void LoadUnityLog(IUnityInterfaces* ptr)
    {
        if(!ptr)
            return;
        s_logPtr = ptr->Get<IUnityLog>();
    }
    static void UnloadUnityLog()
    {
        s_logPtr = nullptr;
    }

    static bool init = []() -> bool
    {
        NDEBUG_RETURN(false);

        OnLoad().Add(LoadUnityLog);
        OnUnload().Add(UnloadUnityLog);

        SpaceZ_3D::Debug::g_log = Debug::Log;
        SpaceZ_3D::Debug::g_logWarning = Debug::LogWarning;
        SpaceZ_3D::Debug::g_logError = Debug::LogError;

        return true;
    }();

    namespace Debug
    {
        void Log(const char* message)
        {
            NDEBUG_RETURN();

            if(!s_logPtr || !message)
                return;
            UNITY_LOG(s_logPtr, message);
        }
        void LogWarning(const char* message)
        {
            NDEBUG_RETURN();

            if(!s_logPtr || !message)
                return;
            UNITY_LOG_WARNING(s_logPtr, message);
        }
        void LogError(const char* message)
        {
            NDEBUG_RETURN();

            if(!s_logPtr || !message)
                return;
            UNITY_LOG_ERROR(s_logPtr, message);
        }
    }
}
