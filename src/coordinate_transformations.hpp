#pragma once

#include "wmm/coordinates.hpp"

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

[[nodiscard]] EcefCoordinates geodeticToEcef(const GeodeticCoordinates& geodetic);
[[nodiscard]] GeodeticCoordinates ecefToGeodetic(const EcefCoordinates& ecef);
[[nodiscard]] SphericalCoordinates geodeticToSpherical(const GeodeticCoordinates& geodetic);

} // namespace wmm
