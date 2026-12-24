#include <UnityPlugin/Profiler/ProfilerMarkerCreator.h>
#include <UnityPlugin/Launcher/Launcher.h>
#include <Core/Framework/Memory/NativeAllocator.h>
#include <unordered_set>
using namespace SpaceZ_3D::Memory;
using namespace std;

namespace UnityPlugin
{
#ifdef _DEBUG

    using _Item = ProfilerMarkerCreator*;
    using _DelayCreateSet = unordered_set<_Item, hash<_Item>, equal_to<_Item>, NativeAllocator<_Item>>;

    static _DelayCreateSet& DelayCreateSet()
    {
        static _DelayCreateSet set;
        return set;
    }

#endif

    static void DelayCreate(IUnityInterfaces*)
    {
    #ifdef _DEBUG
        if(!g_unityProfiler)
            return;
        for(_Item item : DelayCreateSet())
        {
            if(!item)
                continue;
            auto& creator = *item;
            if(creator.name.empty())
                continue;
            creator.marker = CreateMarker(creator.name.data());
        }
    #endif
    }

    static bool init = []() -> bool
    {
        NDEBUG_RETURN(false);

        OnLoad().Add(DelayCreate, 10);

        return true;
    }();

    ProfilerMarkerCreator::ProfilerMarkerCreator([[maybe_unused]]const char* n)
    {
    #ifdef _DEBUG

        if(!n)
            return;

        marker = ProfilerMarker(n);
        if(marker)
            return;

        name = SpaceZ_3D::string(n);
        DelayCreateSet().insert(this);

    #endif
    }
    ProfilerMarkerCreator::~ProfilerMarkerCreator()
    {
    #ifdef _DEBUG

        auto it = DelayCreateSet().find(this);
        if(it == DelayCreateSet().end())
            return;
        DelayCreateSet().erase(it);

    #endif
    }
}
