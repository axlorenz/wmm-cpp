#pragma once

#include "wmm_coefficients.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>

namespace wmm
{

class WmmModel
{
  private:
    static bool str_matches_double(std::string_view sv, double expected) noexcept;

    static constexpr std::uint8_t mmaxsh_deg{12};

    static constexpr std::size_t mcoeff_count{mmaxsh_deg * (mmaxsh_deg + 3) / 2};

    static_assert(mcoeff_count == 90, "WMM2025 must contain 90 coefficients");

    std::array<WmmCoefficients, mcoeff_count> mwmm_coeffs{};

    // Expected header fields
    static constexpr std::string_view mmodel_name{"WMM-2025"};
    static constexpr std::string_view mmodel_date{"11/13/2024"};

  public:
    static constexpr double mmodel_epoch{2025.0};
    explicit WmmModel(const std::filesystem::path& coefficient_file);

    static std::array<WmmCoefficients, mcoeff_count>
    loadCoefficients(const std::filesystem::path& coefficient_file);

    static constexpr std::size_t public_mcoeff_count{mcoeff_count};
    static constexpr std::uint8_t public_mmaxsh_deg{mmaxsh_deg};
    static constexpr double reference_radius_m{6371200.0};

    [[nodiscard]] const std::array<WmmCoefficients, mcoeff_count>& coefficients() const noexcept;
};

namespace detail
{

constexpr std::size_t coefficientIndex(const std::size_t n, const std::size_t m)
{
    assert(n >= 1 && n <= WmmModel::public_mmaxsh_deg && m <= n);

    return ((n * (n + 1) / 2) + (m - 1));
}

static_assert(coefficientIndex(1, 0) == 0);
static_assert(coefficientIndex(2, 0) == 2);
static_assert(coefficientIndex(12, 12) == 89);

} // namespace detail

} // namespace wmm
