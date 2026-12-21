#pragma once

#include <chrono>

namespace wmm
{
/**
 * @brief Converts a calendar date to a decimal year.
 *
 * The decimal year consists of the calendar year plus the fraction
 * of that year elapsed since January 1.
 *
 * Leap years are taken into account.
 *
 * @pre date.ok() == true
 * @param date Calendar date to convert.
 * @return Decimal year representation of the given date.
 */
double toDecimalYear(const std::chrono::year_month_day& date);

} // namespace wmm
