#include "legendre.hpp"
#include "coordinate_transformations.hpp"

#include <cmath>
#include <format>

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

double wmm::detail::compute_A_n_m(uint n, uint m)
{
    if (n < 2U || n > wmm::WmmModel::public_mmaxsh_deg || m > (n - 2U))
    {
        throw std::invalid_argument(
            std::format("Arguments out of valid range: n: {}, m: {}", n, m));
    }

    double numerator = static_cast<double>(2.0 * n - 1);
    uint denominator = std::sqrt(mathutils::square(n) - mathutils::square(m));

    return (numerator / denominator);
}

double wmm::detail::compute_B_n_m(uint n, uint m)
{
    if (n < 2U || n > wmm::WmmModel::public_mmaxsh_deg || m > (n - 2U))
    {
        throw std::invalid_argument(
            std::format("Arguments out of valid range: n: {}, m: {}", n, m));
    }

    double numerator = static_cast<double>((mathutils::square(n - 1) - mathutils::square(m)));
    uint denominator = mathutils::square(n) - mathutils::square(m);

    return std::sqrt((numerator / denominator));
}
