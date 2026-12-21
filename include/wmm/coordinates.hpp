#pragma once

#include "wmm/range.hpp"

#include <numbers>
#include <stdexcept>

namespace wmm
{

/// Conversion factor from degrees to radians.
inline constexpr double deg_to_rad = std::numbers::pi_v<double> / 180.0;

/// Conversion factor from radians to degrees.
inline constexpr double rad_to_deg = 180.0 / std::numbers::pi_v<double>;

/**
 * @brief Geodetic coordinates referenced to the WGS84 ellipsoid.
 *
 * Latitude and longitude are expressed in degrees.
 * Height is expressed in metres relative to the WGS84 reference ellipsoid.
 *
 * Valid latitude range: [-90, 90] degrees.
 * Valid longitude range: [-180, 180] degrees.
 */
struct GeodeticCoordinates
{
    double lat_deg{};      ///< Geodetic latitude in degrees.
    double lon_deg{};      ///< Geodetic longitude in degrees.
    double height_ell_m{}; ///< Ellipsoidal height in metres.

    /**
     * @brief Checks whether the coordinates contain valid values.
     *
     * @return true if latitude and longitude are within their valid
     *         ranges and height is finite; false otherwise.
     */
    [[nodiscard]]
    constexpr bool isValid() const noexcept
    {
        constexpr detail::Range<double> latitude_deg_range{-90.0, 90.0};
        constexpr detail::Range<double> longitude_deg_range{-180.0, 180.0};

        return latitude_deg_range.contains(lat_deg) && longitude_deg_range.contains(lon_deg) &&
               detail::isvaluevalid<double>(height_ell_m);
    }

    /**
     * @brief Validates the geodetic coordinates.
     *
     * @throws std::invalid_argument If the coordinates are invalid.
     */
    constexpr void validate() const
    {
        if (!isValid())
        {
            throw std::invalid_argument{"Invalid geodetic coordinates"};
        }
    }
};

/**
 * @brief Earth-Centered, Earth-Fixed (ECEF) Cartesian coordinates.
 *
 * Coordinates are expressed in metres.
 *
 * The origin is at the Earth's centre of mass.
 * The X-axis points toward the intersection of the equator and
 * the Greenwich meridian.
 * The Y-axis points toward 90 degrees east longitude.
 * The Z-axis points toward the North Pole.
 */
struct EcefCoordinates
{
    double X_m{}; ///< ECEF X-coordinate in metres.
    double Y_m{}; ///< ECEF Y-coordinate in metres.
    double Z_m{}; ///< ECEF Z-coordinate in metres.
};

/**
 * @brief Geocentric spherical coordinates.
 *
 * Radius is measured from the Earth's centre in metres.
 * Colatitude is measured from the positive Z-axis in radians.
 * Longitude is measured eastward from the Greenwich meridian in radians.
 *
 * Valid colatitude range: [0, pi].
 * Valid longitude range: [-pi, pi].
 */
struct SphericalCoordinates
{
    double radius_m{};       ///< Geocentric radius in metres.
    double colatitude_rad{}; ///< Colatitude in radians.
    double longitude_rad{};  ///< Longitude in radians.

    /**
     * @brief Checks whether the spherical coordinates are valid.
     *
     * @return true if the radius is positive and finite and the angles
     *         are within their valid ranges; false otherwise.
     */
    [[nodiscard]]
    constexpr bool isValid() const noexcept
    {
        constexpr detail::Range<double> colatitude_range{0.0, std::numbers::pi_v<double>};

        constexpr detail::Range<double> longitude_range{-std::numbers::pi_v<double>,
                                                        std::numbers::pi_v<double>};

        return detail::isvaluevalid(radius_m) && radius_m > 0.0 &&
               colatitude_range.contains(colatitude_rad) && longitude_range.contains(longitude_rad);
    }
};

} // namespace wmm
