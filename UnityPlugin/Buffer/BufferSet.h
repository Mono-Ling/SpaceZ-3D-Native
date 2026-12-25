#pragma once
#include <UnityPlugin/Buffer/Buffer.h>
#include <Core/Framework/Handle.h>
#include <stack>
#include <vector>
#include <utility>
#include <functional>

namespace UnityPlugin
{
    class BufferSet
    {
        std::size_t _size = 0;
        std::stack<NativeArrayHandle> _handleBuffer;
        std::vector<std::pair<NativeArrayHandle, void*>> _set;

    public:
        NativeArrayHandle PeekNextHandle() const;
        std::size_t Size() const;
        bool Contains(const NativeArrayHandle& handle) const;
        bool TryAdd(const NativeArrayHandle& handle, void* ptr);
        bool TryRemove(const NativeArrayHandle& handle);
        void ForEach(const std::function<void(void*)>& func) const;
    };
}
