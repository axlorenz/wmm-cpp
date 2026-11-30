#include "legendre.hpp"
#include "coordinate_transformations.hpp"

#include <cmath>

wmm::LegendreValues wmm::computeLegendreFunctions(const double colatitude_rad)
{

    const double sin_colatitude{std::sin(colatitude_rad)};
    const double cos_colatitude{std::cos(colatitude_rad)};

    LegendreValues values{};

    // compute initial value for recursion
    values[legendreIndex(0U, 0U)] = {.value = 1.0, .derivative = 0.0};

    values[legendreIndex(1U, 0U)] = {.value = cos_colatitude, .derivative = -sin_colatitude};
    values[legendreIndex(1U, 1U)] = {.value = sin_colatitude, .derivative = cos_colatitude};
    values[legendreIndex(2U, 0U)] = {.value = (3.0 * wmm::square(cos_colatitude) - 1.0) / 2.0,
                                     .derivative = -3.0 * sin_colatitude * cos_colatitude};

    values[legendreIndex(2U, 1U)] = {
        .value = std::sqrt(3.0) * cos_colatitude * sin_colatitude,
        .derivative = std::sqrt(3.0) * (wmm::square(cos_colatitude) - wmm::square(sin_colatitude))};

    values[legendreIndex(2U, 2U)] = {.value = std::sqrt(3.0) * wmm::square(sin_colatitude) / 2.0,
                                     .derivative =
                                         std::sqrt(3.0) * std::sin(2 * colatitude_rad) / 2.0};

    return values;
}
