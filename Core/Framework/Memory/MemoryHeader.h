#pragma once
#include <Core/Framework/Memory/MemoryTree.h>
#include <cstddef>

namespace SpaceZ_3D::Memory
{
    struct MemoryHeader
    {
        std::size_t flag = 0;
        std::size_t size = 0;
        MemoryTree* from = nullptr;

        MemoryHeader(std::size_t flag, std::size_t size, MemoryTree* from)
        : flag(flag), size(size), from(from) {}
    };
}
