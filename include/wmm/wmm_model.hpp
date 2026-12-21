#pragma once

#include "wmm/range.hpp"
#include "wmm/wmm_coefficients.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wmm
{

/**
 * @brief Config for WmmModel
 *
 * Epoch, model_name and publication_date are set when loading
 * coefficient file
 *
 */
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

/**
 * @brief Represents a loaded World Magnetic Model.
 *
 * Owns the spherical harmonic coefficients and associated model metadata.
 */
class WmmModel
{
  private:
    WmmModelCfg mconfig{};

    static bool str_matches_double(std::string_view sv, double expected) noexcept;

    static constexpr std::uint8_t mmaxsh_deg{WmmModelCfg::max_degree};

    static constexpr std::size_t mcoeff_count{WmmModelCfg::coeff_count};

    static_assert(mcoeff_count == 90, "WMM2025 must contain 90 coefficients");

    std::array<WmmCoefficients, mcoeff_count> mwmm_coeffs{};

    [[nodiscard]] static WmmModelCfg parseheader(const std::string& header_line);

    [[nodiscard]] std::array<WmmCoefficients, mcoeff_count>
    loadCoefficients(const std::filesystem::path& coefficient_file);

  public:
    /**
     * @brief Construct a new Wmm Model object
     *
     * @param coefficient_file File path to coefficient file
     *
     * @throws std::runtime_error If the file cannot be opened
     * @throws std::runtime_error If the header is erroneous, e.g. epoch and modelname differ in
     * numerical part
     * @throws std::runtime_error If spherical harmonic degree and order numerical values are not in
     * sequence as expected
     * @throws std::runtime_error If coefficients are not numerical valid, e.g. contain non-numeric
     * parts or are NaN, Inf, -Inf
     * @throws std::runtime_error If termination of file is inadequate
     */
    explicit WmmModel(const std::filesystem::path& coefficient_file);

    static constexpr std::size_t public_mcoeff_count{mcoeff_count};
    static constexpr std::uint8_t public_mmaxsh_deg{mmaxsh_deg};

    /**
     * @brief Reference spherical radius used by the WMM, in metres (6371.2 km).
     *
     */
    static constexpr double reference_radius_m{6371200.0};

    /**
     * @brief Provides read-only access to the loaded Gauss coefficients.
     *
     * @return Reference to the model's coefficient array.
     */
    [[nodiscard]] const std::array<WmmCoefficients, mcoeff_count>& coefficients() const noexcept;

    /**
     * @brief Returns configuration parameters of wmm model
     *
     * @return Reference to the wmm model configuration
     */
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
