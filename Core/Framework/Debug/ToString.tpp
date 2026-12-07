#pragma once
#include <Core/Framework/Debug/ToString.h>
#include <charconv>

namespace SpaceZ_3D
{
    template<NumericToChar T>
    string ToString(const T& value)
    {
        constexpr std::size_t size = 4 * sizeof(T);
        char arr[size];
        auto [ptr, es] = std::to_chars(arr, arr + size, value);
        return string(arr, ptr);
    }

    template<typename T>
    requires (!NumericToChar<T>) && requires(const T& type)
    {
        {string{type}} -> std::same_as<string>;
    }
    string ToString(const T& value)
    {
        return string{value};
    }

    template<>
    inline string ToString<bool>(const bool& value)
    {
        return string{ value ? "true" : "false" };
    }

    template<ToStringable... Args>
    requires (sizeof...(Args) >= 1)
    string StringFormat(const Args&... args)
    {
        string ans;
        (ans.append(ToString(args)), ...);
        return ans;
    }
}
