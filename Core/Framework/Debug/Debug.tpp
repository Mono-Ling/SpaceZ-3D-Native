#pragma once
#include <Core/Framework/Debug/Debug.h>

namespace SpaceZ_3D::Debug
{
    inline void LogNotAlloc(const char* msg)
    {
        if(g_log)
            g_log(msg);
    }
    inline void LogWarningNotAlloc(const char* msg)
    {
        if(g_logWarning)
            g_logWarning(msg);
    }
    inline void LogErrorNotAlloc(const char* msg)
    {
        if(g_logError)
            g_logError(msg);
    }

    template<ToStringable T>
    void Log(const T& msg)
    {
        LogNotAlloc(ToString(msg).data());
    }
    template<ToStringable T>
    void LogWarning(const T& msg)
    {
        LogWarningNotAlloc(ToString(msg).data());
    }
    template<ToStringable T>
    void LogError(const T& msg)
    {
        LogErrorNotAlloc(ToString(msg).data());
    }

    template<>
    inline void Log<string>(const string& msg)
    {
        if(!msg.empty())
            LogNotAlloc(msg.data());
    }
    template<>
    inline void LogWarning<string>(const string& msg)
    {
        if(!msg.empty())
            LogWarningNotAlloc(msg.data());
    }
    template<>
    inline void LogError<string>(const string& msg)
    {
        if(!msg.empty())
            LogErrorNotAlloc(msg.data());
    }

    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogFormat(const Args&... args)
    {
        Log(StringFormat(args...));
    }
    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogWarningFormat(const Args&... args)
    {
        LogWarning(StringFormat(args...));
    }
    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogErrorFormat(const Args&... args)
    {
        LogError(StringFormat(args...));
    }
}
