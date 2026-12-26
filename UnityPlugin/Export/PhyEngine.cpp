#include <UnityPlugin/Export/ExportInterface.h>
#include <UnityPlugin/Debug/Debug.h>
#include <UnityPlugin/Profiler/ProfilerMarkerCreator.h>
#include <UnityPlugin/Buffer/NativeArray.h>
#include <UnityPlugin/Export/Data/HandlePair.h>
#include <UnityPlugin/Export/Data/BodyState.h>
#include <utility>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;
using namespace SpaceZ_3D;
using namespace std;

namespace UnityPlugin::Export
{
    #define TITLE "Export PhyEngine"

    static ProfilerMarkerCreator s_step("SpaceZ-3D-Native Step");
    static ProfilerMarkerCreator s_syncTransform("SpaceZ-3D-Native SyncTransform");

    EXPORT_INTERFACE void Start(int subStep, int iteration)
    {
        if(g_phySystem)
        {
            Debug::LogWarning("[Export PhyEngine] 重复启动物理系统");
            return;
        }
        TRY_CATCH_DEBUG
        (
            {
                g_phySystem = new PhySystem(subStep, iteration);
            },
            TITLE,
            "物理系统启动失败"
        )
    }
    EXPORT_INTERFACE void Stop()
    {
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                delete g_phySystem;
                g_phySystem = nullptr;
            },
            TITLE,
            "物理系统关闭失败"
        )
    }
    EXPORT_INTERFACE void Step(float dt)
    {
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_step.marker);
        TRY_CATCH_DEBUG
        (
            {
                g_phySystem->Step(dt);
            },
            TITLE,
            "步进异常"
        )
    }
    EXPORT_INTERFACE void SyncTransform()
    {
        if(!g_phySystem)
            return;
        TempProfilerMarker marker(s_syncTransform.marker);
        TRY_CATCH_DEBUG
        (
            {
                g_phySystem->SyncTransform();
            },
            TITLE,
            "同步物理对象变换异常"
        )
    }

    // Item -> HandlePair<Rigidbody, BodyState>
    using DirtyBodyState = HandlePair<Rigidbody, BodyState>;
    EXPORT_INTERFACE void DirtyBodies(NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;

        TRY_CATCH_DEBUG
        (
            {
                int count = g_phySystem->DirtyBodyCount();
                if(count <= 0)
                    return;
                arr = CreateNativeArray<DirtyBodyState>(count);
                if(!arr)
                    return;

                int curr = 0;
                g_phySystem->ForeachDirtyBodies([&](const RigidbodyHandle& h, const Vector3& pos, const Quaternion& rot, const Vector3& lv, const Vector3& av)
                {
                    if(curr >= count)
                        return;
                    auto& state = arr.At<DirtyBodyState>(curr++);
                    state.handle = h;
                    state.data.position = pos;
                    state.data.rotation = rot;
                    state.data.linearVelocity = lv;
                    state.data.angularVelocity = av;
                });
            },
            TITLE,
            "变更刚体获取异常"
        )
    }

    using CollisionData = pair<CollisionObj, NativeArray>;

    EXPORT_INTERFACE void EnterCollisions(NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                unsigned long long count = g_phySystem->CollisionBuffer().EnterPairsCount();
                if(!count)
                    return;
                arr = CreateNativeArray<CollisionData>(count);
                unsigned long long curr = 0;
                g_phySystem->CollisionBuffer().ForeachEnterPairs([&](const CollisionObj& obj, const vector<CollisionInfo>& infos)
                {
                    if(curr >= count)
                        return;
                    auto& data = arr.At<CollisionData>(curr++);
                    data.first = obj;
                    data.second = CreateNativeArray<CollisionInfo>(infos.size());
                    for(int i = 0; i < infos.size(); i++)
                        data.second.At<CollisionInfo>(i) = infos[i];
                });
            },
            TITLE,
            "开始碰撞对获取异常"
        );
    }
    EXPORT_INTERFACE void StayCollisions(NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                unsigned long long count = g_phySystem->CollisionBuffer().StayPairsCount();
                if(!count)
                    return;
                arr = CreateNativeArray<CollisionData>(count);
                unsigned long long curr = 0;
                g_phySystem->CollisionBuffer().ForeachStayPairs([&](const CollisionObj& obj, const vector<CollisionInfo>& infos)
                {
                    if(curr >= count)
                        return;
                    auto& data = arr.At<CollisionData>(curr++);
                    data.first = obj;
                    data.second = CreateNativeArray<CollisionInfo>(infos.size());
                    for(int i = 0; i < infos.size(); i++)
                        data.second.At<CollisionInfo>(i) = infos[i];
                });
            },
            TITLE,
            "持续碰撞对获取异常"
        );
    }
    EXPORT_INTERFACE void ExitCollisions(NativeArray& arr)
    {
        arr = {};
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                unsigned long long count = g_phySystem->CollisionBuffer().ExitPairsCount();
                if(!count)
                    return;
                arr = CreateNativeArray<CollisionObj>(count);
                unsigned long long curr = 0;
                g_phySystem->CollisionBuffer().ForeachExitPairs([&](const CollisionObj& obj)
                {
                    if(curr >= count)
                        return;
                    auto& data = arr.At<CollisionObj>(curr++);
                    data = obj;
                });
            },
            TITLE,
            "退出碰撞对获取异常"
        );
    }
}
