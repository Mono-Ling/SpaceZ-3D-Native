#include <UnityPlugin/Buffer/BufferSet.h>
using namespace std;

namespace UnityPlugin
{
    size_t BufferSet::Size() const
    {
        return _size;
    }
    NativeArrayHandle BufferSet::PeekNextHandle() const
    {
        return !_handleBuffer.empty()
                ? _handleBuffer.top()
                : NativeArrayHandle((int)_set.size());
    }
    bool BufferSet::Contains(const NativeArrayHandle& handle) const
    {
        if(!handle)
            return false;
        int id = handle.Id();
        if(id < 0 || id >= _set.size())
            return false;
        return _set[id].first == handle;
    }
    bool BufferSet::TryAdd(const NativeArrayHandle& handle, void* ptr)
    {
        if(handle != PeekNextHandle() || !ptr)
            return false;

        int id = handle.Id();
        if(!_handleBuffer.empty())
            _handleBuffer.pop();
        else
            _set.resize(id + 1);

        _set[id] = {handle, ptr};
        ++_size;
        return true;
    }
    bool BufferSet::TryRemove(const NativeArrayHandle& handle)
    {
        if(!Contains(handle))
            return false;
        int id = handle.Id();
        _set[id] = {NativeArrayHandle::null, nullptr};
        _handleBuffer.emplace(handle.Carry());
        --_size;
        return true;
    }
    void BufferSet::ForEach(const function<void(void*)>& func) const
    {
        if(!func)
            return;
        for(auto& p : _set)
            if(p.first)
                func(p.second);
    }
}
