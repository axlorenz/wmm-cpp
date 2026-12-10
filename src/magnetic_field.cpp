#include "magnetic_field.hpp"
#include "coordinate_transformations.hpp"
#include "legendre.hpp"
#include "wgs84.hpp"
#include "wmm_coefficients.hpp"
#include "wmm_model.hpp"

#include <array>
#include <cmath>

namespace wmm::detail
{

namespace
{
using LonTable = std::array<std::array<double, WmmModel::public_mmaxsh_deg + 1>, 2>;

constexpr std::size_t sin_index{0U};
constexpr std::size_t cos_index{1U};

LonTable buildLonTable(double lon_rad)
{
    LonTable lontable{};

    for (std::size_t m = 0; m <= WmmModel::public_mmaxsh_deg; ++m)
    {
        lontable[sin_index][m] = std::sin(static_cast<double>(m) * lon_rad);
        lontable[cos_index][m] = std::cos(static_cast<double>(m) * lon_rad);
    }

    return lontable;
}

} // namespace

struct SphericalMagneticField
{
    double radial_nt{};
    double colatitudinal_nt{};
    double eastward_nt{};
};

SphericalMagneticField computeSphericalMagneticField(const WmmModel& model,
                                                     const SphericalCoordinates& spherical,
                                                     double decimal_year)
{
    const double radius_m = spherical.radius_m;
    const double colat_rad = spherical.colatitude_rad;
    const double sin_colat = std::sin(colat_rad);
    const double lon_rad = spherical.longitude_rad;
    // const double sin_lon = std::sin(lon_rad);

    const auto& coeffs = model.coefficients();

    const LegendreValues legendre_vals = computeLegendreFunctions(colat_rad);
    const double delta_time = decimal_year - WmmModel::mmodel_epoch;

    const auto precomp_lontable = buildLonTable(lon_rad);

    double magnetic_field_r_sph_nt{};
    double magnetic_field_colatitude_sph_nt{};
    double magnetic_field_longitude_sph_nt{};

    const double ratio = wgs84::a_m / radius_m;
    double radial_power = ratio * ratio;

    for (std::size_t index_n = 1;
         index_n <= static_cast<std::size_t>(wmm::WmmModel::public_mmaxsh_deg); ++index_n)
    {

        radial_power *= ratio;
        const double radial_factor = radial_power;

        for (std::size_t index_m = 0; index_m <= index_n; ++index_m)
        {
            const std::size_t coeff_index = coefficientIndex(index_n, index_m);
            const std::size_t legendre_index = coeff_index + 1;
            const double legendre_value = legendre_vals[legendre_index].value;
            const double legendre_derivative = legendre_vals[legendre_index].derivative;

            const double time_coeff_g =
                coeffs[coeff_index].mg_nt + delta_time * coeffs[coeff_index].mg_dot_nt_y;
            const double time_coeff_h =
                coeffs[coeff_index].mh_nt + delta_time * coeffs[coeff_index].mh_dot_nt_y;

            const double londepfact = time_coeff_g * precomp_lontable[cos_index][index_m] +
                                      time_coeff_h * precomp_lontable[sin_index][index_m];

            // compute B_r
            magnetic_field_r_sph_nt +=
                (static_cast<double>(index_n + 1) * radial_factor) * londepfact * legendre_value;

            // compute B_theta
            magnetic_field_colatitude_sph_nt +=
                (-1.0) * radial_factor * londepfact * legendre_derivative;

            // compute B_lambda
            if ((sin_colat != 0.0) && index_m != 0)
            {
                const double lambda_expr = static_cast<double>(index_m) *
                                           (time_coeff_g * precomp_lontable[sin_index][index_m] -
                                            time_coeff_h * precomp_lontable[cos_index][index_m]);

                magnetic_field_longitude_sph_nt +=
                    radial_factor * lambda_expr * legendre_value / sin_colat;
            }
        }
    }

    return SphericalMagneticField{magnetic_field_r_sph_nt, magnetic_field_colatitude_sph_nt,
                                  magnetic_field_longitude_sph_nt};
}

} // namespace wmm::detail
