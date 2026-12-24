#pragma once
#include <UnityPlugin/Profiler/Profiler.h>

namespace UnityPlugin
{
    struct ProfilerMarker
    {
    private:
        const UnityProfilerMarkerDesc* _marker = nullptr;

    public:
        ProfilerMarker() = default;
        ProfilerMarker(const char* name);

        explicit operator bool() const;
        void BeginSample() const;
        void EndSample() const;

        friend ProfilerMarker CreateMarker(const char* name);
    };

    struct TempProfilerMarker
    {
    private:
        const ProfilerMarker& _marker;

    public:
        explicit TempProfilerMarker(const ProfilerMarker& m)
        : _marker(m) { _marker.BeginSample(); }
        TempProfilerMarker(const TempProfilerMarker&) = delete;
        TempProfilerMarker(ProfilerMarker&& m) = delete;
        ~TempProfilerMarker() { _marker.EndSample(); }

        TempProfilerMarker& operator=(const TempProfilerMarker&) = delete;
        TempProfilerMarker& operator=(TempProfilerMarker&&) = delete;
    };
}
