#pragma once
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D::Debug
{
    typedef void(*LogFunc)(const char* msg);

    inline LogFunc g_log = nullptr;
    inline LogFunc g_logWarning = nullptr;
    inline LogFunc g_logError = nullptr;

    void LogNotAlloc(const char* msg);
    void LogWarningNotAlloc(const char* msg);
    void LogErrorNotAlloc(const char* msg);

    template<typename T>
    void Log(const T& msg) = delete;
    template<typename T>
    void LogWarning(const T& msg) = delete;
    template<typename T>
    void LogError(const T& msg) = delete;

    template<ToStringable T>
    void Log(const T& msg);
    template<ToStringable T>
    void LogWarning(const T& msg);
    template<ToStringable T>
    void LogError(const T& msg);

    template<>
    void Log<string>(const string& msg);
    template<>
    void LogWarning<string>(const string& msg);
    template<>
    void LogError<string>(const string& msg);

    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogFormat(const Args&... args);
    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogWarningFormat(const Args&... args);
    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    void LogErrorFormat(const Args&... args);
}
#include <Core/Framework/Debug/Debug.tpp>
