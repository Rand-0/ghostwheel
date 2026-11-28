#pragma once
#include <algorithm>
#include <array>
#include <type_traits>
#include <cstddef>

template <typename T>
constexpr auto asBytes(T x)
{
    static_assert(std::is_integral_v<T>, "T must be an integral type");

    if constexpr (std::is_signed_v<T>)
    {
        return asBytes(std::make_unsigned_t<T>(x));
    }
    else
    {
        std::array<std::byte, sizeof x> bytes = {std::byte(x)};

        if constexpr (sizeof x > 1)
        {
            for (std::size_t i = 1; i < sizeof x; ++i)
            {
                x >>= 8;
                bytes[i] = std::byte(x);
            }
        }

        return bytes;
    }
}

template <>
constexpr auto asBytes(bool x)
{
    std::array<std::byte, sizeof x> bytes = {x ? std::byte(-1) : std::byte(0)};
    return bytes;
}

namespace detail
{

template <std::size_t N, std::size_t M>
constexpr auto concatenate(const std::array<std::byte, N>& a, const std::array<std::byte, M>& b)
{
    std::array<std::byte, N + M> result = {};
    std::copy(a.cbegin(), a.cend(), result.begin());
    std::copy(b.cbegin(), b.cend(), result.begin() + N);
    return result;
}

} // namespace detail

template <typename T, typename... Ts>
constexpr auto asBytes(T x, Ts... args)
{
    return detail::concatenate(asBytes(x), asBytes(args...));
}
