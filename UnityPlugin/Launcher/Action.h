#pragma once
#include <Core/Framework/Memory/NativeAllocator.h>
#include <vector>
#include <functional>
#include <utility>
#include <algorithm>

namespace UnityPlugin
{
    template<typename... Args>
    class Action
    {
        using _Item = std::pair<int, std::function<void(Args...)>>;
        std::vector<_Item, SpaceZ_3D::Memory::NativeAllocator<_Item>> _funcs;

    public:
        void Add(const std::function<void(Args...)>& func, int priority = 0)
        {
            if(!func)
                return;
            _funcs.emplace_back(priority, func);
        }

        void Clear()
        {
            _funcs.clear();
        }

        void Invoke(Args... args)
        {
            if(_funcs.empty())
                return;

            static auto compare = [](const _Item& a, const _Item& b)
            {
                return a.first < b.first;
            };

            std::stable_sort(_funcs.begin(), _funcs.end(), compare);

            for(_Item& p : _funcs)
                if(p.second)
                    p.second(args...);
        }
    };
}
