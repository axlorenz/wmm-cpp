#pragma once

namespace wmm
{

class WmmModel;
struct GeodeticCoordinates;

struct MagneticFieldNed
{
    double north_t;
    double east_t;
    double down_t;
};

[[nodiscard]] MagneticFieldNed computeMagneticField(const WmmModel& model,
                                                    const GeodeticCoordinates& geodetic,
                                                    double decimal_year);

} // namespace wmm
