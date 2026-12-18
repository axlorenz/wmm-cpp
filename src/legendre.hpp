#pragma once

#include "wmm/wmm_model.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

using uint = unsigned int;
// constexpr uint max_n = 12U;

namespace mathutils
{

template <typename T> T square(T a)
{
    return a * a;
}

} // namespace mathutils

namespace wmm
{

struct LegendreValue
{
    double value;
    double derivative;
};

using LegendreValues = std::array<LegendreValue, wmm::WmmModel::public_mcoeff_count + 1>;

constexpr std::size_t legendreIndex(std::uint8_t n, std::uint8_t m)
{
    assert(n <= wmm::WmmModel::public_mmaxsh_deg && m <= n);
    return (n * (n + 1) / 2 + m);
}

static_assert(legendreIndex(0U, 0U) == 0U);
static_assert(legendreIndex(12U, 12U) == wmm::WmmModel::public_mcoeff_count);
static_assert(legendreIndex(2U, 2U) == 5U);

LegendreValues computeLegendreFunctions(const double colatitude_rad);

namespace detail
{
double compute_A_n_m(uint n, uint m);
double compute_B_n_m(uint n, uint m);
} // namespace detail

} // namespace wmm
