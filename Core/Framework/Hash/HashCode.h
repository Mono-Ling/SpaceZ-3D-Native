#pragma once
#include <Core/Framework/Hash/GetHashCode.h>

namespace SpaceZ_3D
{
    struct HashCode
    {
        std::size_t hashCode = 0;

        constexpr HashCode() = default;
        constexpr explicit HashCode(std::size_t code) : hashCode(code) {}

        constexpr explicit operator std::size_t() const { return hashCode; }

        template<Hashable T>
        inline void Combine(const T& value)
        {
            constexpr std::size_t magic = sizeof(std::size_t) == 8
                                    ? 0x9e3779b97f4a7c15ull
                                    : 0x9e3779b9u;
            hashCode ^= GetHashCode(value) + magic + (hashCode << 6) + (hashCode >> 2);
        }
    };

    template<Hashable... Args>
    requires ( sizeof...(Args) >= 1 )
    constexpr std::size_t HashCombine(const Args&... args)
    {
        HashCode h;
        (h.Combine(args), ...);
        return h.hashCode;
    }
}
