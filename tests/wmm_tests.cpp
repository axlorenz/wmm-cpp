#include "coordinate_transformations.hpp"
#include "date_utils.hpp"
#include "legendre.hpp"
#include "legendre_reference_pi_over_4.hpp"
#include "wgs84.hpp"
#include "wmm_model.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <gtest/gtest.h>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace
{
constexpr auto near_error = 1e-10;
constexpr auto near_error2 = 1e-12;
const std::filesystem::path wmm_coeff_2025_path{"../data/WMM2025.COF"};
} // namespace

TEST(WmmModelTest, CoeffLoadedWithoutError)
{

    wmm::WmmModel wmm_model{wmm_coeff_2025_path};
}

TEST(WmmModelTest, CoefficientsLoadedCorrectly)
{
    const auto coeffs = wmm::WmmModel::loadCoefficients(wmm_coeff_2025_path);

    EXPECT_EQ(coeffs.at(11).mdegree, 4U);
    EXPECT_EQ(coeffs.at(16).morder, 2U);

    EXPECT_DOUBLE_EQ(coeffs.at(30).mg_nt, 59.3);
    EXPECT_DOUBLE_EQ(coeffs.at(30).mh_nt, -1.0);
    EXPECT_DOUBLE_EQ(coeffs.at(30).mg_dot_nt_y, 0.5);
    EXPECT_DOUBLE_EQ(coeffs.at(30).mh_dot_nt_y, -0.8);
}

TEST(CoordinateTransformationsTest, GeodeticToEcefAtEquator)
{
    const wmm::GeodeticCoordinates geodetic{0.0, 0.0, 0.0};

    const auto ecef = wmm::geodeticToEcef(geodetic);

    EXPECT_NEAR(ecef.X_m, 6378137.0, 1e-6);
    EXPECT_NEAR(ecef.Y_m, 0.0, 1e-6);
    EXPECT_NEAR(ecef.Z_m, 0.0, 1e-6);
}

TEST(CoordinateTransformationsTest, GeodeticToEcefAt45Degrees)
{
    const wmm::GeodeticCoordinates geodetic{45.0, 45.0, 0.0};

    const auto ecef = wmm::geodeticToEcef(geodetic);

    EXPECT_NEAR(ecef.X_m, 3194419.145, 1e-4);
    EXPECT_NEAR(ecef.Y_m, 3194419.145, 1e-4);
    EXPECT_NEAR(ecef.Z_m, 4487348.409, 1e-3);
}

TEST(CoordinateTransformationsTest, GeodeticToEcefAtNorthPole)
{
    const wmm::GeodeticCoordinates geodetic{90.0, 0.0, 0.0};

    const auto ecef = wmm::geodeticToEcef(geodetic);

    EXPECT_NEAR(ecef.X_m, 0.0, 1e-6);
    EXPECT_NEAR(ecef.Y_m, 0.0, 1e-6);
    EXPECT_NEAR(ecef.Z_m, 6356752.314245, 1e-6);
}

TEST(CoordinateTransformationsTest, GeodeticToSphericalAtEquatorNullMeridian)
{
    const wmm::GeodeticCoordinates geodetic{0.0, 0.0, 0.0};

    const auto spherical = wmm::geodeticToSpherical(geodetic);

    EXPECT_NEAR(spherical.radius_m, 6378137.0, near_error);
    EXPECT_NEAR(spherical.colatitude_rad, std::numbers::pi / 2, near_error);
    EXPECT_NEAR(spherical.longitude_rad, 0.0, near_error);
}

TEST(CoordinateTransformationsTest, GeodeticToSphericalAtNortpoleWithHeigth)
{
    const wmm::GeodeticCoordinates geodetic{90.0, 45.0, 1000.0};

    const auto spherical = wmm::geodeticToSpherical(geodetic);

    EXPECT_NEAR(spherical.radius_m, wgs84::b_m + 1000.0, near_error);
    EXPECT_NEAR(spherical.colatitude_rad, 0.0, near_error);
    EXPECT_NEAR(spherical.longitude_rad, std::numbers::pi / 4, near_error);
}

TEST(CoordinateTransformationsTest, GeodeticToSphericalAtSouthHalfNegativeHeight)
{
    const wmm::GeodeticCoordinates geodetic{-33.8688, 151.2093, -50.0};

    const auto spherical = wmm::geodeticToSpherical(geodetic);

    EXPECT_NEAR(spherical.radius_m, 6371483.820683866, near_error);
    EXPECT_NEAR(spherical.colatitude_rad, 2.1588142467066631, near_error);
    EXPECT_NEAR(spherical.longitude_rad, 2.6391001446358620, near_error);
}

TEST(DateUtilstest, ToDecimalYearFirstOfJan2025)
{

    namespace ch = std::chrono;
    const ch::year_month_day date{ch::year{2025}, ch::January, ch::day{1}};

    const double res = wmm::toDecimalYear(date);
    EXPECT_DOUBLE_EQ(res, 2025.0);
}

TEST(DateUtilstest, ToDecimalYearSecondOfJuly2025)
{

    namespace ch = std::chrono;
    const ch::year_month_day date{ch::year{2025}, ch::July, ch::day{2}};
    const double expected{2025.0 + 182.0 / 365};

    const double res = wmm::toDecimalYear(date);
    EXPECT_NEAR(res, expected, near_error);
}

TEST(DateUtilstest, ToDecimalYearFirstOfMarch2024)
{

    namespace ch = std::chrono;
    const ch::year_month_day date{ch::year{2024}, ch::March, ch::day{1}};
    const double expected{2024.0 + 60.0 / 366};

    const double res = wmm::toDecimalYear(date);
    EXPECT_NEAR(res, expected, near_error);
}

TEST(DateUtilstest, ToDecimalYearInvalidDateThrowsException)
{

    namespace ch = std::chrono;
    const ch::year_month_day invalid_date{ch::year{2025}, ch::February, ch::day{29}};

    EXPECT_THROW(wmm::toDecimalYear(invalid_date), std::invalid_argument);
}

TEST(LegendreTest, ComputeANMThrowsOnInvalidInput)
{
    EXPECT_THROW(wmm::detail::compute_A_n_m(1U, 1U), std::invalid_argument);
}

TEST(LegendreTest, ComputeANMReturnsExpectedValueForValidInput)
{
    EXPECT_DOUBLE_EQ(wmm::detail::compute_A_n_m(3U, 0U), 5.0 / 3.0);
}

TEST(LegendreTest, ComputeBNMReturnsExpectedValueForValidInput)
{
    EXPECT_DOUBLE_EQ(wmm::detail::compute_B_n_m(3U, 0U), 2.0 / 3.0);
}

TEST(LegendreTest, ComputeLegendreThetaAsPiOver4RefScipy)
{
    const double colatitude_rad = std::numbers::pi / 4;

    const auto& expected = wmm_test::kLegendrePiOver4;
    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    for (std::size_t i = 0; i < res.size(); ++i)
    {

        EXPECT_NEAR(res[i].value, expected[i].value, near_error2);
        EXPECT_NEAR(res[i].derivative, expected[i].derivative, near_error2);
    }

    std::cout << "Hello breakpoint\n";
}

TEST(LegendreTest, ComputeLegendreThetaAsZeroEqualsNorthpole)
{
    const double colatitude_rad = 0.0;

    // const auto& expected = wmm_test::kLegendrePiOver4;
    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    const auto p00_index = wmm::legendreIndex(0U, 0U);
    const auto p21_index = wmm::legendreIndex(2U, 1U);
    EXPECT_NEAR(res[p21_index].derivative, std::sqrt(3.0), near_error2);

    // for (std::size_t i = 0; i < res.size(); ++i)
    // {

    //     EXPECT_NEAR(res[i].value, expected[i].value, near_error2);
    //     EXPECT_NEAR(res[i].derivative, expected[i].derivative, near_error2);
    // }

    std::cout << "Hello breakpoint\n";
}
