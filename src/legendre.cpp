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

    for (std::size_t index_n_u = 3U;
         index_n_u <= static_cast<std::size_t>(wmm::WmmModel::public_mmaxsh_deg); ++index_n_u)
    {

        const std::uint8_t index_n = static_cast<std::uint8_t>(index_n_u);
        // diagonal case

        const auto sqr_expr_d1 = std::sqrt(((2.0 * index_n) - 1.0) / (2.0 * index_n));

        const auto d1gc_li = legendreIndex(index_n, index_n);

        const auto& P_nprev1_nprev1 = values[legendreIndex(index_n - 1, index_n - 1)].value;
        const auto& D_nprev1_nprev1 = values[legendreIndex(index_n - 1, index_n - 1)].derivative;

        values[d1gc_li].value = sqr_expr_d1 * sin_colatitude * P_nprev1_nprev1;
        values[d1gc_li].derivative =
            sqr_expr_d1 * (cos_colatitude * P_nprev1_nprev1 + sin_colatitude * D_nprev1_nprev1);

        // 2nd diagonal case

        const auto sqr_expr_d2 = std::sqrt((2.0 * index_n) - 1.0);
        const auto d2gc_li = legendreIndex(index_n, index_n - 1);

        values[d2gc_li].value = sqr_expr_d2 * cos_colatitude * P_nprev1_nprev1;
        values[d2gc_li].derivative =
            sqr_expr_d2 * (-sin_colatitude * P_nprev1_nprev1 + cos_colatitude * D_nprev1_nprev1);

        // standard case
        for (std::int8_t index_m_i = (static_cast<std::int8_t>(index_n) - 2); index_m_i >= 0;
             --index_m_i)
        {
            const std::uint8_t index_m = static_cast<std::uint8_t>(index_m_i);

            const auto A_nm = detail::compute_A_n_m(index_n, index_m);
            const auto B_nm = detail::compute_B_n_m(index_n, index_m);

            const auto& P_nprev1 = values[legendreIndex(index_n - 1, index_m)].value;
            const auto& P_nprev2 = values[legendreIndex(index_n - 2, index_m)].value;

            const auto sc_li = legendreIndex(index_n, index_m);

            const auto& D_nprev1 = values[legendreIndex(index_n - 1, index_m)].derivative;
            const auto& D_nprev2 = values[legendreIndex(index_n - 2, index_m)].derivative;

            values[sc_li].value = A_nm * cos_colatitude * P_nprev1 - B_nm * P_nprev2;
            values[sc_li].derivative =
                A_nm * (-sin_colatitude * P_nprev1 + cos_colatitude * D_nprev1) - (B_nm * D_nprev2);
        }
    }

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
    double denominator = std::sqrt(mathutils::square(n) - mathutils::square(m));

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
    double denominator = mathutils::square(n) - mathutils::square(m);

    return std::sqrt((numerator / denominator));
}
