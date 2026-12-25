#pragma once
#include <UnityPlugin/IUnityInterface.h>
#include <Core/System/PhySystem.h>
#include <Core/Framework/Debug/Debug.h>
#include <stdexcept>

namespace UnityPlugin::Export
{
    inline SpaceZ_3D::PhySystem* g_phySystem = nullptr;
}

#define TRY_CATCH_DEBUG(code, title, info)    \
    do  \
    {   \
        try code   \
        catch(const std::exception& e)  \
        {   \
            SpaceZ_3D::Debug::LogErrorFormat("[", title, "]", info, e.what());  \
        }   \
        catch(...)  \
        {   \
            SpaceZ_3D::Debug::LogErrorFormat("[", title, "]", info, "Unknown Error");   \
        }   \
    }   \
    while(0);

#define EXPORT_INTERFACE extern "C" UNITY_INTERFACE_EXPORT
