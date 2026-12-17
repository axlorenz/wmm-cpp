#pragma once

#include "range.hpp"
#include "wmm_coefficients.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wmm
{

struct WmmModelCfg
{
    static constexpr unsigned max_degree = 12;

    static constexpr std::size_t coeff_count = max_degree * (max_degree + 3) / 2;

    static constexpr double epoch_length_y = 5.0;

    static constexpr detail::Range<double> height_limits{-1000.0, 850000.0};

    double epoch{};
    std::string model_name{};
    std::string publication_date{};
};

class WmmModel
{
  private:
    WmmModelCfg mconfig{};

    static bool str_matches_double(std::string_view sv, double expected) noexcept;

    static constexpr std::uint8_t mmaxsh_deg{WmmModelCfg::max_degree};

    // static constexpr std::size_t mcoeff_count{mmaxsh_deg * (mmaxsh_deg + 3) / 2};

    static constexpr std::size_t mcoeff_count{WmmModelCfg::coeff_count};

    static_assert(mcoeff_count == 90, "WMM2025 must contain 90 coefficients");

    std::array<WmmCoefficients, mcoeff_count> mwmm_coeffs{};

    [[nodiscard]] static WmmModelCfg parseheader(const std::string& header_line);

    // Expected header fields
    // static constexpr std::string_view mmodel_name{"WMM-2025"};
    // static constexpr std::string_view mmodel_date{"11/13/2024"};

  public:
    // static constexpr double mmodel_epoch{2025.0};
    explicit WmmModel(const std::filesystem::path& coefficient_file);

    [[nodiscard]] std::array<WmmCoefficients, mcoeff_count>
    loadCoefficients(const std::filesystem::path& coefficient_file);

    static constexpr std::size_t public_mcoeff_count{mcoeff_count};
    static constexpr std::uint8_t public_mmaxsh_deg{mmaxsh_deg};

    static constexpr double reference_radius_m{6371200.0};

    [[nodiscard]] const std::array<WmmCoefficients, mcoeff_count>& coefficients() const noexcept;

    [[nodiscard]] const WmmModelCfg& config() const noexcept;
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
