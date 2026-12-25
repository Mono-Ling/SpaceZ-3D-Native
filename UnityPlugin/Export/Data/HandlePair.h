#pragma once
#include <Core/Framework/Handle.h>

namespace UnityPlugin::Export
{
    template<typename T, typename U>
    struct HandlePair
    {
        SpaceZ_3D::Handle<T> handle;
        U data;
    };
}
