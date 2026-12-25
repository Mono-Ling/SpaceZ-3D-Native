#include <UnityPlugin/Export/ExportInterface.h>
#include <UnityPlugin/Buffer/NativeArray.h>

namespace UnityPlugin::Export
{
    EXPORT_INTERFACE void CreateBuffer(unsigned long long bytes, NativeArray& buffer)
    {
        buffer = {};
        if(!bytes)
            return;
        TRY_CATCH_DEBUG
        (
            {
                buffer = CreateNativeBuffer(bytes);
            },
            "Export Buffer",
            "创建缓冲区异常"
        )
    }
    EXPORT_INTERFACE void DestroyBuffer(NativeArray& buffer)
    {
        if(!buffer)
            return;
        TRY_CATCH_DEBUG
        (
            {
                DestroyNativeBuffer(buffer);
            },
            "Export Buffer",
            "释放缓冲区异常"
        )
    }
    EXPORT_INTERFACE bool ContainsBuffer(const NativeArray& buffer)
    {
        TRY_CATCH_DEBUG
        (
            {
                return ContainsNativeBuffer(buffer);
            },
            "Export Buffer",
            "缓冲区存在判断异常"
        )
        return false;
    }
}
