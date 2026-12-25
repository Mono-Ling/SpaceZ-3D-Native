#include <UnityPlugin/Export/ExportInterface.h>
#include <UnityPlugin/Buffer/NativeArray.h>
#include <UnityPlugin/Export/Data/BodyProperty.h>
#include <UnityPlugin/Export/Data/BodyVelocity.h>
#include <UnityPlugin/Export/Data/ColliderProperty.h>
#include <UnityPlugin/Export/Data/ColliderCollision.h>
#include <UnityPlugin/Export/Data/HandlePair.h>
#include <UnityPlugin/Export/Data/Transform.h>
#include <UnityPlugin/Export/Data/Force.h>
#include <utility>
using namespace SpaceZ_3D::Math;
using namespace SpaceZ_3D;
using namespace std;

namespace UnityPlugin::Export
{
    #define TITLE "Export PhyObject"

#pragma region 生命周期
    EXPORT_INTERFACE void CreateBody(RigidbodyHandle& handle)
    {
        handle = RigidbodyHandle::null;
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                handle = g_phySystem->CreateBody();
            },
            TITLE,
            "刚体创建异常"
        )
    }
    EXPORT_INTERFACE void CreateCollider(ColliderType type, ColliderHandle& handle)
    {
        handle = ColliderHandle::null;
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                handle = g_phySystem->CreateCollider(type);
            },
            TITLE,
            "碰撞体创建异常"
        )
    }
    EXPORT_INTERFACE bool DestroyBody(const RigidbodyHandle& handle)
    {
        if(!g_phySystem)
            return false;
        TRY_CATCH_DEBUG
        (
            {
                return g_phySystem->DestroyBody(handle);
            },
            TITLE,
            "刚体销毁异常"
        );
        return false;
    }
    EXPORT_INTERFACE bool DestroyCollider(const ColliderHandle& handle)
    {
        if(!g_phySystem)
            return false;
        TRY_CATCH_DEBUG
        (
            {
                return g_phySystem->DestroyCollider(handle);
            },
            TITLE,
            "碰撞体销毁异常"
        )
        return false;
    }
    EXPORT_INTERFACE void SetColliderBody(const ColliderHandle& handle, const RigidbodyHandle& body)
    {
        if(!g_phySystem)
            return;
        TRY_CATCH_DEBUG
        (
            {
                g_phySystem->SetColliderBody(handle, body);
            },
            TITLE,
            "碰撞体所属刚体设置异常"
        )
    }
#pragma endregion

#pragma region 数据同步
    /// @param arr BodyProperty[]
    EXPORT_INTERFACE void SetBodiesProperty(BodyProperty* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetBodyProperty(curr.handle, curr.mass, curr.inertia, curr.useGravity, curr.linearDrag, curr.angularDrag);
                }
            },
            TITLE,
            "刚体属性设置异常"
        )
    }
    /// @param arr BodyVelocity[]
    EXPORT_INTERFACE void SetBodiesVelocity(BodyVelocity* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetVelocity(curr.handle, curr.linearVelocity, curr.angularVelocity);
                }
            },
            TITLE,
            "刚体速度设置异常"
        )
    }
    /// @param arr ColliderProperty[]
    EXPORT_INTERFACE void SetCollidersProperty(ColliderProperty* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetColliderProperty(curr.handle, curr.staticFriction, curr.dynamicFriction, curr.elasticity);
                }
            },
            TITLE,
            "碰撞体属性设置异常"
        )
    }
    /// @param arr ColliderCollision[]
    EXPORT_INTERFACE void SetCollidersCollision(ColliderCollision* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetColliderCollision(curr.handle, curr.layer, curr.collisionMode);
                }
            },
            TITLE,
            "碰撞体碰撞设置异常"
        )
    }

    template<typename T>
    using TransformData = HandlePair<T, Transform>;

    /// @param arr HandlePair<Rigidbody, Transform>[]
    EXPORT_INTERFACE void SetBodiesTransform(TransformData<Rigidbody>* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetTransform(curr.handle, curr.data.position, curr.data.rotation, curr.data.scale);
                }
            },
            TITLE,
            "刚体变换设置异常"
        )
    }
    /// @param arr HandlePair<Collider, Transform>[]
    EXPORT_INTERFACE void SetCollidersLocalTransform(TransformData<Collider>* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetLocalTransform(curr.handle, curr.data.position, curr.data.rotation, curr.data.scale);
                }
            },
            TITLE,
            "碰撞体本地变换设置异常"
        )
    }

    using BoxData = HandlePair<Collider, Vector3>;
    /// @param arr BoxData[]
    EXPORT_INTERFACE void SetBoxColliders(BoxData* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetBoxCollider(curr.handle, curr.data);
                }
            },
            TITLE,
            "碰撞盒设置异常"
        )
    }

    using SphereData = HandlePair<Collider, float>;
    /// @param arr SphereData[]
    EXPORT_INTERFACE void SetSphereColliders(SphereData* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetSphereCollider(curr.handle, curr.data);
                }
            },
            TITLE,
            "碰撞球体设置异常"
        )
    }

    /// @brief (handle, radius, height)
    using CapsuleData = HandlePair<Collider, pair<float, float>>;
    /// @param arr CapsuleData[]
    EXPORT_INTERFACE void SetCapsuleColliders(CapsuleData* arr, unsigned long long size)
    {
        if(!g_phySystem || !arr || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = arr[i];
                    g_phySystem->SetCapsuleCollider(curr.handle, curr.data.first, curr.data.second);
                }
            },
            TITLE,
            "碰撞胶囊体设置异常"
        )
    }
#pragma endregion

#pragma region 刚体加力
    EXPORT_INTERFACE void AddForces(Force* forces, unsigned long long size)
    {
        if(!g_phySystem || !forces || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = forces[i];
                    g_phySystem->AddForce(curr.handle, curr.force, curr.mode);
                }
            },
            TITLE,
            "刚体加力异常"
        )
    }
    EXPORT_INTERFACE void AddTorques(Force* torques, unsigned long long size)
    {
        if(!g_phySystem || !torques || !size)
            return;
        TRY_CATCH_DEBUG
        (
            {
                for(unsigned long long i = 0; i < size; i++)
                {
                    auto& curr = torques[i];
                    g_phySystem->AddTorque(curr.handle, curr.force, curr.mode);
                }
            },
            TITLE,
            "刚体加力矩异常"
        )
    }
#pragma endregion
}
