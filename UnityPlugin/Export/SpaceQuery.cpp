#include <UnityPlugin/Export/ExportInterface.h>
#include <UnityPlugin/Profiler/ProfilerMarkerCreator.h>
#include <UnityPlugin/Buffer/NativeArray.h>
#include <UnityPlugin/Export/Data/HandlePair.h>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;
using namespace SpaceZ_3D;
using namespace std;

namespace UnityPlugin::Export
{
    #define TITLE "Export SpaceQuery"

    static ProfilerMarkerCreator s_raycast("SpaceZ-3D-Native Raycast");
    static ProfilerMarkerCreator s_rayAll("SpaceZ-3D-Native RayAll");
    static ProfilerMarkerCreator s_linecast("SpaceZ-3D-Native Linecast");
    static ProfilerMarkerCreator s_overlapBox("SpaceZ-3D-Native OverlapBox");
    static ProfilerMarkerCreator s_overlapSphere("SpaceZ-3D-Native OverlapSphere");
    static ProfilerMarkerCreator s_overlapCapsule("SpaceZ-3D-Native OverlapCapsule");

    using RayHitData = HandlePair<Collider, RayHit>;

    EXPORT_INTERFACE bool Raycast(Vector3 origin, Vector3 dir, float maxDis, RayHitData& hit, LayerMask layer)
    {
        hit = {};
        if(!g_phySystem)
            return false;
        TempProfilerMarker marker(s_raycast.marker);
        TRY_CATCH_DEBUG
        (
            {
                auto ans = g_phySystem->Raycast(origin, dir, maxDis, layer);
                if(!ans.first)
                    return false;
                hit.handle = ans.first;
                hit .data = ans.second;
                return true;
            },
            TITLE,
            "Raycast异常"
        )
        return false;
    }

    /// @param arr RayHitData[]
    EXPORT_INTERFACE void RayAll(Vector3 origin, Vector3 dir, float maxDis, LayerMask layer, NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_rayAll.marker);
        TRY_CATCH_DEBUG
        (
            {
                auto ans = g_phySystem->RayAll(origin, dir, maxDis, layer);
                if(ans.empty())
                    return;

                arr = CreateNativeArray<RayHitData>(ans.size());
                for(unsigned long long i = 0; i < ans.size(); i++)
                {
                    auto& curr = arr.At<RayHitData>(i);
                    curr.handle = ans[i].first;
                    curr.data = ans[i].second;
                }
            },
            TITLE,
            "RayAll异常"
        )
    }

    EXPORT_INTERFACE bool Linecast(Vector3 start, Vector3 end, LayerMask layer)
    {
        if(!g_phySystem)
            return false;
        TempProfilerMarker marker(s_linecast.marker);
        TRY_CATCH_DEBUG
        (
            {
                return g_phySystem->Linecast(start, end, layer);
            },
            TITLE,
            "Linecast异常"
        )
        return false;
    }

    /// @param arr ColliderHandle[]
    EXPORT_INTERFACE void OverlapBox(Vector3 center, Vector3 halfSize, Quaternion rot, LayerMask layer, NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_overlapBox.marker);
        TRY_CATCH_DEBUG
        (
            {
                auto ans = g_phySystem->OverlapBox(center, halfSize, rot, layer);
                if(ans.empty())
                    return;
                arr = CreateNativeArray<ColliderHandle>(ans.size());
                for(unsigned long long i = 0; i < ans.size(); i++)
                    arr.At<ColliderHandle>(i) = ans[i];
            },
            TITLE,
            "OverlapBox异常"
        )
    }

    /// @param arr ColliderHandle[]
    EXPORT_INTERFACE void OverlapSphere(Vector3 center, float radius, LayerMask layer, NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_overlapSphere.marker);
        TRY_CATCH_DEBUG
        (
            {
                auto ans = g_phySystem->OverlapSphere(center, radius, layer);
                if(ans.empty())
                    return;
                arr = CreateNativeArray<ColliderHandle>(ans.size());
                for(unsigned long long i = 0; i < ans.size(); i++)
                    arr.At<ColliderHandle>(i) = ans[i];
            },
            TITLE,
            "OverlapSphere异常"
        )
    }

    /// @param arr ColliderHandle[]
    EXPORT_INTERFACE void OverlapCapsule(Vector3 center, float radius, float height, Quaternion rot, LayerMask layer, NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_overlapCapsule.marker);
        TRY_CATCH_DEBUG
        (
            {
                auto ans = g_phySystem->OverlapCapsule(center, radius, height, rot, layer);
                if(ans.empty())
                    return;
                arr = CreateNativeArray<ColliderHandle>(ans.size());
                for(unsigned long long i = 0; i < ans.size(); i++)
                    arr.At<ColliderHandle>(i) = ans[i];
            },
            TITLE,
            "OverlapCapsule异常"
        )
    }
}
