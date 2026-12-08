#pragma once
#include <functional>
#include <concepts>

namespace SpaceZ_3D
{
    template<typename T>
    std::size_t GetHashCode(const T& value) = delete;

    template<typename T>
    concept StdHashable = requires(const T& value)
    {
        { std::hash<T>{}(value) } -> std::same_as<std::size_t>;
    };

    template<typename T>
    concept CustomHashable = requires(const T& value)
    {
        { value.GetHashCode() } -> std::same_as<std::size_t>;
    };

    template<StdHashable T>
    constexpr std::size_t GetHashCode(const T& value)
    {
        return std::hash<T>{}(value);
    }

    template<typename T>
    requires (!StdHashable<T>) && CustomHashable<T>
    constexpr std::size_t GetHashCode(const T& value)
    {
        return value.GetHashCode();
    }

    template<typename T>
    concept Hashable = requires(const T& value)
    {
        { GetHashCode<T>(value) } -> std::same_as<std::size_t>;
    };
}
