#pragma once
#include <UnityPlugin/Profiler/ProfilerMarker.h>
#include <Core/Framework/Debug/ToString.h>

namespace UnityPlugin
{
    struct ProfilerMarkerCreator
    {
        SpaceZ_3D::string name;
        ProfilerMarker marker;

        ProfilerMarkerCreator(const char* name);
        ~ProfilerMarkerCreator();
    };
}
