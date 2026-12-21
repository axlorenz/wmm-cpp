#pragma once

#include <concepts>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace wmm::detail
{

/**
 * @brief Checks whether a floating-point value is finite.
 *
 * Rejects NaN and positive or negative infinity.
 *
 * @tparam T Floating-point type.
 * @param val Value to check.
 * @return true if the value is finite; false otherwise.
 */
template <std::floating_point T> constexpr bool isvaluevalid(T val) noexcept
{
    return (val == val) && val != std::numeric_limits<T>::infinity() &&
           val != -std::numeric_limits<T>::infinity();
}

/**
 * @brief Represents an inclusive numeric range.
 *
 * Supports arithmetic types, including integral and floating-point types.
 * Both boundaries are included in the range.
 *
 * @tparam T Arithmetic type used for the range boundaries.
 */
template <typename T>
    requires std::is_arithmetic_v<T>
struct Range
{
    T min{}; ///< Inclusive lower boundary.
    T max{}; ///< Inclusive upper boundary.

    /**
     * @brief Checks whether a value lies within the range.
     *
     * @param value Value to check.
     * @return true if min <= value <= max; false otherwise.
     */
    [[nodiscard]]
    constexpr bool contains(T value) const noexcept
    {
        return value >= min && value <= max;
    }

    /**
     * @brief Checks whether the range boundaries are valid.
     *
     * For floating-point types, both boundaries must be finite.
     * For all types, the minimum must not exceed the maximum.
     *
     * @return true if the range is valid; false otherwise.
     */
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

    /**
     * @brief Validates the range boundaries.
     *
     * @throws std::out_of_range If the range boundaries are invalid.
     */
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
