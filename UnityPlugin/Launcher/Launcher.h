#pragma once
#include <UnityPlugin/IUnityInterface.h>
#include <UnityPlugin/Launcher/Action.h>

namespace UnityPlugin
{
    Action<IUnityInterfaces*>& OnLoad();
    Action<>& OnUnload();

#ifdef _DEBUG
    constexpr bool DEBUG = true;
#else
    constexpr bool DEBUG = false;
#endif

#define NDEBUG_RETURN(value) if constexpr (!DEBUG) return value

}
