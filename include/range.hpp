#pragma once

#include <concepts>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace wmm::detail
{

template <std::floating_point T> constexpr bool isvaluevalid(T val) noexcept
{
    return (val == val) && val != std::numeric_limits<T>::infinity() &&
           val != -std::numeric_limits<T>::infinity();
}

template <typename T>
    requires std::is_arithmetic_v<T>
struct Range
{
    T min{};
    T max{};

    [[nodiscard]]
    constexpr bool contains(T value) const noexcept
    {
        return value >= min && value <= max;
    }

    [[nodiscard]]
    constexpr bool isValidRange() const noexcept
    {
        if constexpr (std::is_floating_point_v<T>)
        {

            return isvaluevalid(min) && isvaluevalid(max) && min <= max;
        }
        else
        {
            return min <= max;
        }
    }

    constexpr void validate() const
    {
        if (!isValidRange())
        {
            throw std::out_of_range{
                "Invalid range: min must be <= max and both bounds must be valid."};
        }
    }
};
} // namespace wmm::detail
