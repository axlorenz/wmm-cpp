#pragma once

#include "wmm/range.hpp"

#include <numbers>
#include <stdexcept>

namespace wmm
{

template <typename T> constexpr T square(T value)
{
    return value * value;
}

template <typename T> constexpr T cubed(T value)
{
    return value * value * value;
}

inline constexpr double deg_to_rad = std::numbers::pi_v<double> / 180.0;
inline constexpr double rad_to_deg = 180.0 / std::numbers::pi_v<double>;

struct GeodeticCoordinates
{
    double lat_deg{};
    double lon_deg{};
    double height_ell_m{};

    [[nodiscard]]
    constexpr bool isValid() const noexcept
    {
        constexpr detail::Range<double> latitude_deg_range{-90.0, 90.0};
        constexpr detail::Range<double> longitude_deg_range{-180.0, 180.0};

        return latitude_deg_range.contains(lat_deg) && longitude_deg_range.contains(lon_deg) &&
               detail::isvaluevalid<double>(height_ell_m);
    }

    constexpr void validate() const
    {
        if (!isValid())
        {
            throw std::invalid_argument{"Invalid geodetic coordinates"};
        }
    }
};

struct EcefCoordinates
{
    double X_m{};
    double Y_m{};
    double Z_m{};
};

struct SphericalCoordinates
{
    double radius_m{};
    double colatitude_rad{};
    double longitude_rad{};

    [[nodiscard]]
    constexpr bool isValid() const noexcept
    {
        constexpr detail::Range<double> colatitude_range{0.0, std::numbers::pi_v<double>};

        constexpr detail::Range<double> longitude_range{-std::numbers::pi_v<double>,
                                                        std::numbers::pi_v<double>};

        return detail::isvaluevalid(radius_m) && radius_m > 0.0 &&
               colatitude_range.contains(colatitude_rad) && longitude_range.contains(longitude_rad);
    }

    constexpr void validate() const
    {
        if (!isValid())
        {
            throw std::invalid_argument{"Invalid spherical coordinates"};
        }
    }
};

[[nodiscard]] EcefCoordinates geodeticToEcef(const GeodeticCoordinates& geodetic);
[[nodiscard]] GeodeticCoordinates ecefToGeodetic(const EcefCoordinates& ecef);
[[nodiscard]] SphericalCoordinates geodeticToSpherical(const GeodeticCoordinates& geodetic);

} // namespace wmm
