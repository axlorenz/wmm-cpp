#pragma once

#include "wmm/coordinates.hpp"

namespace wmm
{

class WmmModel;

struct MagneticFieldNed
{
    double north_t;
    double east_t;
    double down_t;
};

/**
 * @brief Computes the Earth's magnetic field in the local NED frame.
 *
 * @param model Loaded World Magnetic Model coefficients.
 * @param geodetic Geodetic position (latitude, longitude, altitude).
 * @param decimal_year Decimal year, e.g. 2025.5.
 * @return MagneticFieldNed Magnetic field components in tesla (North, East, Down).
 *
 * @throws std::invalid_argument If the position contains invalid values.
 * @throws std::out_of_range If the position or date is outside the model's valid range.
 */
[[nodiscard]] MagneticFieldNed computeMagneticField(const WmmModel& model,
                                                    const GeodeticCoordinates& geodetic,
                                                    double decimal_year);

} // namespace wmm
