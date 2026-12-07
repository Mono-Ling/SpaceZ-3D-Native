#pragma once
#include <Core/Framework/Memory/NativeAllocator.h>
#include <string>
#include <concepts>

namespace SpaceZ_3D
{
    using string = std::basic_string<char, std::char_traits<char>, Memory::NativeAllocator<char>>;

    template<typename T>
    string ToString(const T& value) = delete;

    template<typename T>
    concept NumericToChar = (std::integral<T> && (!std::same_as<T, bool>)) || std::floating_point<T>;

    template<NumericToChar T>
    string ToString(const T& value);

    template<typename T>
    requires (!NumericToChar<T>) && requires(const T& type)
    {
        {string{type}} -> std::same_as<string>;
    }
    string ToString(const T& value);

    template<>
    string ToString<bool>(const bool& value);
    template<>
    string ToString<decltype(nullptr)>(const decltype(nullptr)&) = delete;

    template<typename T>
    concept ToStringable = requires(const T& value)
    {
        { ToString(value) } -> std::same_as<string>;
    };

    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    string StringFormat(const Args&... args);
}
#include <Core/Framework/Debug/ToString.tpp>
