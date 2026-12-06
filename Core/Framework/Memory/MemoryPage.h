#pragma once
#include <cstddef>
#include <cstdint>

namespace SpaceZ_3D::Memory
{
    struct MemoryPage
    {
        std::uintptr_t address;
        std::size_t size;

        constexpr MemoryPage() : address(0), size(0) {}
        constexpr MemoryPage(std::uintptr_t addr, std::size_t len)
        : address(addr), size(len) {}

        constexpr explicit operator bool() const
        {
            return address && size > 0;
        }
        constexpr void* Cut(std::size_t len)
        {
            if(!address || !len || len > size)
                return nullptr;
            size -= len;
            return (void*)(address + size);
        }
        constexpr bool TryMerge(const MemoryPage& other)
        {
            if(!other)
                return false;
            if(address + size != other.address)
                return false;
            size += other.size;
            return true;
        }
    };
    constexpr bool operator==(const MemoryPage& a, const MemoryPage& b)
    {
        return a.address == b.address;
    }
    constexpr bool operator<(const MemoryPage& a, const MemoryPage& b)
    {
        return a.address < b.address;
    }
}
