#pragma once

#include <cstdint>

namespace wmm
{

/**
 * @brief Spherical harmonic Gauss coefficients for one degree/order pair.
 *
 * Contains the coefficients g(n,m) and h(n,m) and their secular
 * variation (annual rate of change).
 *
 * Coefficients are expressed in nanotesla (nT).
 * Secular variation is expressed in nanotesla per year (nT/year).
 *
 * Degree n and order m identify the corresponding spherical harmonic term.
 */
struct WmmCoefficients
{
    std::uint8_t mdegree{0};
    std::uint8_t morder{0};
    double mg_nt{0.0};
    double mh_nt{0.0};
    double mg_dot_nt_y{0.0};
    double mh_dot_nt_y{0.0};
};

} // namespace wmm
