#pragma once
#include <UnityPlugin/IUnityProfiler.h>

namespace UnityPlugin
{
    inline IUnityProfiler* g_unityProfiler = nullptr;

    struct ProfilerMarker;
    ProfilerMarker CreateMarker(const char* name);
}
