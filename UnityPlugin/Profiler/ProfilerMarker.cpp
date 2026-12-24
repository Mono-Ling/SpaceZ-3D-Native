#include <UnityPlugin/Profiler/ProfilerMarker.h>
#include <UnityPlugin/Launcher/Launcher.h>

namespace UnityPlugin
{
    ProfilerMarker CreateMarker(const char* name)
    {
        ProfilerMarker marker;

        NDEBUG_RETURN(marker);

        if(!g_unityProfiler || !g_unityProfiler->IsAvailable() || !name)
            return marker;
        g_unityProfiler->CreateMarker(
            &marker._marker,
            name,
            kUnityProfilerCategoryPhysics,
            kUnityProfilerMarkerFlagDefault,
            0);
        return marker;
    }

    ProfilerMarker::ProfilerMarker(const char* name)
    {
        *this = CreateMarker(name);
    }

    ProfilerMarker::operator bool() const
    {
        NDEBUG_RETURN(false);

        return _marker;
    }
    void ProfilerMarker::BeginSample() const
    {
        NDEBUG_RETURN();

        if(!g_unityProfiler || !_marker)
            return;
        g_unityProfiler->BeginSample(_marker);
    }
    void ProfilerMarker::EndSample() const
    {
        NDEBUG_RETURN();

        if(!g_unityProfiler || !_marker)
            return;
        g_unityProfiler->EndSample(_marker);
    }
}
