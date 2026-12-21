#include "coordinate_transformations.hpp"
#include "legendre.hpp"
#include "legendre_reference_pi_over_4.hpp"
#include "wmm/coefficient_path.hpp"
#include "wmm/date_utils.hpp"
#include "wmm/magnetic_field.hpp"
#include "wmm/wgs84.hpp"
#include "wmm/wmm_model.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <gtest/gtest.h>
#include <iostream>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
constexpr auto near_error = 1e-10;
constexpr auto near_error2 = 1e-12;

constexpr double nt_to_t = 1e-9;

constexpr double km_to_m = 1e3;

constexpr size_t dummy_size_testrefvals = 11;

const std::filesystem::path wmm_coeff_2025_path =
    std::filesystem::path{WMM_TEST_DATA_DIR} / "WMM2025.COF";
const std::filesystem::path wmm2025testvalues_path =
    std::filesystem::path{WMM_TEST_DATA_DIR} / "WMM2025_TestValues.txt";

const std::filesystem::path invalid_coefficient_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "invalid_coefficient.COF";

const std::filesystem::path invalid_degree_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "invalid_degree.COF";

const std::filesystem::path invalid_epoch_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "invalid_epoch.COF";

const std::filesystem::path invalid_terminator_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "invalid_terminator.COF";

const std::filesystem::path model_mismatch_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "model_mismatch.COF";

const std::filesystem::path WMM2030_sim_path =
    std::filesystem::path{WMM_INVALID_TEST_DATA_DIR} / "WMM2030_sim.COF";

struct WmmReference
{
    double decimalyear;
    double altitude_km;
    double latitude_deg;
    double longitude_deg;
    double north_nt;
    double east_nt;
    double down_nt;
};

class ParseError : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

class RangeError : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

template <std::size_t N> std::istream& skip(std::istream& is)
{
    std::string dummy;
    for (std::size_t i = 0; i < N; ++i)
    {
        if (!(is >> dummy))
        {
            break;
        }
    }
    return is;
}

std::vector<WmmReference> loadWmmReferences(const std::filesystem::path& file_path)
{

    std::ifstream fileinput{file_path};

    if (!fileinput.is_open())
    {
        throw std::runtime_error("Can't open wmm 2025 reference value file " + file_path.string());
    }

    std::vector<WmmReference> refvalues{};
    std::string line{};

    std::size_t line_number{0};
    std::string extra{};

    while (std::getline(fileinput, line))
    {
        ++line_number;

        const auto first_char = line.find_first_not_of(" \t\r\n");

        if (first_char == std::string::npos || line[first_char] == '#')
        {
            continue;
        }

        std::istringstream iss{line};
        WmmReference sample{};
        if (!(iss >> sample.decimalyear >> sample.altitude_km >> sample.latitude_deg >>
              sample.longitude_deg >> skip<3> >> sample.north_nt >> sample.east_nt >>
              sample.down_nt >> skip<8>))
        {
            std::string msg = std::format(
                "WMM 2025 test reference value parsing from file {} in line {} erroneous.",
                file_path.string(), line_number);
            throw ParseError(msg);
        }

        if (iss >> extra)
        {
            std::string msgextra = std::format(
                "Unexpected extra field in WMM 2025 test reference value in file {} in line {}.",
                file_path.string(), line_number);
            throw ParseError(msgextra);
        }

        refvalues.push_back(sample);
    }

    return refvalues;
}

constexpr double factorial(int n)
{
    double res = 1.0;

    for (int k = n; k > 1; k--)
    {

        res *= k;
    }

    return res;
}

constexpr double doubleFactorial(int n)
{

    double res = 1.0;

    for (int k = n; k > 1; k -= 2)
    {

        res *= k;
    }

    return res;
}

constexpr double schmidtNormFactor(unsigned n, unsigned m)
{

    assert(n <= 12U && m <= n);

    const double kroneckerdelta = (m == 0) ? 1.0 : 0.0;

    const double expr_1 = 2.0 - kroneckerdelta;
    const double numerator = factorial((n - m));
    const double denominator = factorial((n + m));

    return std::sqrt(expr_1 * numerator / denominator);
}

constexpr std::array<wmm_test::LegendreReference, 91> computeLegendrePiOver2Reference()
{
    std::array<wmm_test::LegendreReference, 91> res{};

    for (size_t n = 0; n <= 12; n++)
    {

        for (size_t m = 0; m <= n; m++)
        {

            const std::size_t index = wmm::legendreIndex(n, m);
            const bool isEven = (n + m) % 2 == 0U;
            const double schmidtfactor = schmidtNormFactor(n, m);

            if (isEven)
            {

                const double expr1 = std::pow(-1.0, (n - m) / 2.0);

                const double numerator = doubleFactorial(static_cast<int>(n + m) - 1);
                const double denominator = doubleFactorial(static_cast<int>(n - m));

                res[index].value = schmidtfactor * expr1 * numerator / denominator;
                res[index].derivative = 0.0;
            }
            else
            {
                const double expr1 = std::pow(-1.0, (n - m + 1.0) / 2.0);
                const double numerator = doubleFactorial(static_cast<int>(n + m));
                const double denominator = doubleFactorial(static_cast<int>(n - m) - 1);

                res[index].value = 0.0;
                res[index].derivative = schmidtfactor * expr1 * numerator / denominator;
            }
        }
    }

    return res;
}

int setTestEnvironment(const char* name, const char* value)
{
#ifdef _WIN32
    return _putenv_s(name, value);
#else
    return setenv(name, value, 1);
#endif
}

void unsetTestEnvironment(const char* name)
{
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

} // namespace

TEST(WmmModelTest, CoeffLoadedWithoutError)
{

    wmm::WmmModel wmm_model{wmm_coeff_2025_path};
}

TEST(WmmModelTest, CoefficientsLoadedCorrectly)
{
    wmm::WmmModel wmm_model{wmm_coeff_2025_path};
    const auto coeffs = wmm_model.coefficients();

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
}

TEST(LegendreTest, ComputeLegendreThetaAsZeroEqualsNorthpoleManualFirstItems)
{
    const double colatitude_rad = 0.0;

    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    const auto p00_index = wmm::legendreIndex(0U, 0U);
    const auto p10_index = wmm::legendreIndex(1U, 0U);

    const auto p11_index = wmm::legendreIndex(1U, 1U);
    const auto p20_index = wmm::legendreIndex(2U, 0U);

    const auto p21_index = wmm::legendreIndex(2U, 1U);
    const auto p22_index = wmm::legendreIndex(2U, 2U);

    EXPECT_NEAR(res[p00_index].value, 1.0, near_error2);
    EXPECT_NEAR(res[p00_index].derivative, 0.0, near_error2);

    EXPECT_NEAR(res[p10_index].value, 1.0, near_error2);
    EXPECT_NEAR(res[p10_index].derivative, 0.0, near_error2);

    EXPECT_NEAR(res[p11_index].value, 0.0, near_error2);
    EXPECT_NEAR(res[p11_index].derivative, 1.0, near_error2);

    EXPECT_NEAR(res[p20_index].value, 1.0, near_error2);
    EXPECT_NEAR(res[p20_index].derivative, 0.0, near_error2);

    EXPECT_NEAR(res[p21_index].value, 0.0, near_error2);
    EXPECT_NEAR(res[p21_index].derivative, std::sqrt(3.0), near_error2);

    EXPECT_NEAR(res[p22_index].value, 0.0, near_error2);
    EXPECT_NEAR(res[p22_index].derivative, 0.0, near_error2);
}

TEST(LegendreTest, ComputeLegendreThetaAsZeroEqualsNorthpoleAllItems)
{
    const double colatitude_rad = 0.0;

    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    for (unsigned n = 0U; n <= 12; ++n)
    {
        for (unsigned m = 0U; m <= n; ++m)
        {
            const unsigned index = wmm::legendreIndex(n, m);
            const double expected_value = (m == 0U) ? 1.0 : 0.0;
            const double expected_der = (m == 1U) ? std::sqrt(n * (n + 1) / 2.0) : 0.0;

            // check value
            EXPECT_NEAR(res[index].value, expected_value, near_error2) << "n=" << n << ", m=" << m;
            // check derivative
            EXPECT_NEAR(res[index].derivative, expected_der, near_error2)
                << "n=" << n << ", m=" << m;
            ;
        }
    }
}

TEST(DoubleFactorialTest, DoubleFactorialOfMinusOneReturnsPlusOne)
{
    EXPECT_DOUBLE_EQ(doubleFactorial(static_cast<int>(-1)), 1.0);
}

TEST(LegendreTest, ComputeLegendreThetaAsPiOver2RefAnalyticWithExplicitSchmidtFactor)
{
    const double colatitude_rad = std::numbers::pi / 2.0;

    const auto& expected = computeLegendrePiOver2Reference();
    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    for (std::size_t i = 0; i < res.size(); ++i)
    {

        EXPECT_NEAR(res[i].value, expected[i].value, near_error2) << "i=" << i;

        EXPECT_NEAR(res[i].derivative, expected[i].derivative, near_error2) << "i=" << i;
    }
}

TEST(LegendreTest, ComputeLegendreThetaAsPiEqualsSouthpoleAllItems)
{
    const double colatitude_rad = std::numbers::pi;

    const auto res = wmm::computeLegendreFunctions(colatitude_rad);

    for (unsigned n = 0U; n <= 12; ++n)
    {
        for (unsigned m = 0U; m <= n; ++m)
        {
            const unsigned index = wmm::legendreIndex(n, m);

            const double expr1 = (n % 2U == 0U) ? 1.0 : -1.0;
            const double expected_value = (m == 0U) ? expr1 : 0.0;
            const double expected_der = (m == 1U) ? expr1 * std::sqrt(n * (n + 1) / 2.0) : 0.0;

            // check value
            EXPECT_NEAR(res[index].value, expected_value, near_error2) << "n=" << n << ", m=" << m;
            // check derivative
            EXPECT_NEAR(res[index].derivative, expected_der, near_error2)
                << "n=" << n << ", m=" << m;
        }
    }
}

TEST(LegendreTest, SymmetryAtPiOverThree)
{
    const double colatitude_rad1 = std::numbers::pi / 3.0;
    const double colatitude_rad2 = std::numbers::pi - colatitude_rad1;

    const auto res1 = wmm::computeLegendreFunctions(colatitude_rad1);
    const auto res2 = wmm::computeLegendreFunctions(colatitude_rad2);

    for (unsigned n = 0U; n <= 12; ++n)
    {
        for (unsigned m = 0U; m <= n; ++m)
        {
            const unsigned index = wmm::legendreIndex(n, m);

            const double sign = ((n + m) % 2U == 0U) ? 1.0 : -1.0;

            // check value
            EXPECT_NEAR(res1[index].value, sign * res2[index].value, near_error2)
                << "n=" << n << ", m=" << m;
            // check derivative
            EXPECT_NEAR(res1[index].derivative, -sign * res2[index].derivative, near_error2)
                << "n=" << n << ", m=" << m;
        }
    }
}

TEST(MagneticFieldTest, MatchesWmm2025ReferenceSingleCoord)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{0.0, 21.0, 18000.0};

    const auto field = wmm::computeMagneticField(model, position, 2025.0);

    const double B_N_expected_nt = 29274.811882;
    const double B_E_expected_nt = 659.800118;
    const double B_D_expected_nt = -14316.722540;

    const std::string north_t_text = std::format("B_N_computed: {:.10f}, B_N_ref: {:.10f} \n",
                                                 field.north_t, B_N_expected_nt * nt_to_t);

    EXPECT_NEAR(field.north_t, B_N_expected_nt * nt_to_t, near_error) << north_t_text;

    const std::string east_t_text = std::format("B_E_computed: {:.10f}, B_E_ref: {:.10f} \n",
                                                field.east_t, B_E_expected_nt * nt_to_t);

    EXPECT_NEAR(field.east_t, B_E_expected_nt * nt_to_t, near_error) << east_t_text;

    const std::string down_t_text = std::format("B_D_computed: {:.10f}, B_D_ref: {:.10f} \n",
                                                field.down_t, B_D_expected_nt * nt_to_t);

    EXPECT_NEAR(field.down_t, B_D_expected_nt * nt_to_t, near_error) << down_t_text;
}

TEST(MagneticFieldTest, MatchesWmm2025ReferenceAllItems)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const auto refvalues = loadWmmReferences(wmm2025testvalues_path);

    EXPECT_EQ(refvalues.size(), 100);

    for (std::size_t i = 0; const auto& reference : refvalues)
    {
        ++i;

        SCOPED_TRACE(std::format("ItemNo.={}, DecimalYear={}, RefLat={}, RefLon={}", i,
                                 reference.decimalyear, reference.latitude_deg,
                                 reference.longitude_deg));

        const wmm::GeodeticCoordinates position{reference.latitude_deg, reference.longitude_deg,
                                                (reference.altitude_km * km_to_m)};

        const auto computed_mag_field =
            wmm::computeMagneticField(model, position, reference.decimalyear);

        EXPECT_NEAR(computed_mag_field.north_t, reference.north_nt * nt_to_t, near_error);
        EXPECT_NEAR(computed_mag_field.east_t, reference.east_nt * nt_to_t, near_error);
        EXPECT_NEAR(computed_mag_field.down_t, reference.down_nt * nt_to_t, near_error);
    }
}

TEST(MagneticFieldTest, ThrowsInvalidArgumentLatitudeInvalid)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position_invalid_lat{91.0, 21.0, 500.0};

    EXPECT_THROW(const auto dummy = wmm::computeMagneticField(model, position_invalid_lat, 2025.0),
                 std::invalid_argument);
}

TEST(MagneticFieldTest, ThrowsOutOfRangeHeightIsTooLarge)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const double height_too_large = 850001.0;

    const wmm::GeodeticCoordinates position_invalid_height{14.0, 21.0, height_too_large};

    EXPECT_THROW(const auto dummy =
                     wmm::computeMagneticField(model, position_invalid_height, 2025.0),
                 std::out_of_range);
}

TEST(MagneticFieldTest, ThrowsOutOfRangeHeightIsTooLow)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const double height_too_low = -1001.0;

    const wmm::GeodeticCoordinates position_invalid_height{14.0, 21.0, height_too_low};

    EXPECT_THROW(const auto dummy =
                     wmm::computeMagneticField(model, position_invalid_height, 2025.0),
                 std::out_of_range);
}

TEST(MagneticFieldTest, ThrowsOutOfRangeDateTooLate)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position_valid{14.0, 21.0, 17.5};

    const double time_out_of_model_range = 2030.1;

    EXPECT_THROW(const auto dummy =
                     wmm::computeMagneticField(model, position_valid, time_out_of_model_range),
                 std::out_of_range);
}

TEST(MagneticFieldTest, ThrowsOutOfRangeDateTooEarly)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position_valid{14.0, 21.0, 17.5};

    const double time_out_of_model_range = 2024.999;

    EXPECT_THROW(const auto dummy =
                     wmm::computeMagneticField(model, position_valid, time_out_of_model_range),
                 std::out_of_range);
}

TEST(MagneticFieldTest, NoThrowDateIsMaxModelRange)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{14.0, 21.0, 17.5};

    const double time_max_range = 2030.0;

    const auto mag_field = wmm::computeMagneticField(model, position, time_max_range);

    EXPECT_TRUE(std::isfinite(mag_field.north_t));
    EXPECT_TRUE(std::isfinite(mag_field.east_t));
    EXPECT_TRUE(std::isfinite(mag_field.down_t));
}

TEST(MagneticFieldTest, NoThrowHeightIsMaxModelRange)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{14.0, 21.0, 850000.0};

    const double time = 2025.0;

    const auto mag_field = wmm::computeMagneticField(model, position, time);

    EXPECT_TRUE(std::isfinite(mag_field.north_t));
    EXPECT_TRUE(std::isfinite(mag_field.east_t));
    EXPECT_TRUE(std::isfinite(mag_field.down_t));
}

TEST(MagneticFieldTest, NoThrowHeightIsMinModelRange)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{14.0, 21.0, -1000.0};

    const double time = 2025.0;

    const auto mag_field = wmm::computeMagneticField(model, position, time);

    EXPECT_TRUE(std::isfinite(mag_field.north_t));
    EXPECT_TRUE(std::isfinite(mag_field.east_t));
    EXPECT_TRUE(std::isfinite(mag_field.down_t));
}

TEST(MagneticFieldTest, ThrowsOutOfRangeWhenDateDecimalIsNan)
{
    const double decimal_year_nan = std::numeric_limits<double>::quiet_NaN();

    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{14.0, 21.0, 17.5};

    EXPECT_THROW(const auto dummy = wmm::computeMagneticField(model, position, decimal_year_nan),
                 std::out_of_range);
}

TEST(MagneticFieldTest, ThrowsOutOfRangeWhenHeightIsInfinity)
{
    const wmm::WmmModel model{wmm_coeff_2025_path};

    const wmm::GeodeticCoordinates position{14.0, 26.0, std::numeric_limits<double>::infinity()};

    EXPECT_THROW(const auto dummy = wmm::computeMagneticField(model, position, 2026.0),
                 std::invalid_argument);
}

TEST(MagneticFieldTest, SimulatesWMM2030ReferenceSingleCoordEpochAndModelNameAndPubDate)
{
    const wmm::WmmModel model{WMM2030_sim_path};

    const wmm::GeodeticCoordinates position{0.0, 21.0, 18000.0};

    const auto field = wmm::computeMagneticField(model, position, 2030.0);

    const double B_N_expected_nt = 29274.811882;
    const double B_E_expected_nt = 659.800118;
    const double B_D_expected_nt = -14316.722540;

    const std::string north_t_text = std::format("B_N_computed: {:.10f}, B_N_ref: {:.10f} \n",
                                                 field.north_t, B_N_expected_nt * nt_to_t);

    EXPECT_NEAR(field.north_t, B_N_expected_nt * nt_to_t, near_error) << north_t_text;

    const std::string east_t_text = std::format("B_E_computed: {:.10f}, B_E_ref: {:.10f} \n",
                                                field.east_t, B_E_expected_nt * nt_to_t);

    EXPECT_NEAR(field.east_t, B_E_expected_nt * nt_to_t, near_error) << east_t_text;

    const std::string down_t_text = std::format("B_D_computed: {:.10f}, B_D_ref: {:.10f} \n",
                                                field.down_t, B_D_expected_nt * nt_to_t);

    EXPECT_NEAR(field.down_t, B_D_expected_nt * nt_to_t, near_error) << down_t_text;
}

TEST(MagneticFieldTest, InvalidCoefficientLeadsToParseErrorWhenLoadingCofFile)
{

    EXPECT_THROW(const wmm::WmmModel model{invalid_coefficient_path}, std::runtime_error);
}

TEST(MagneticFieldTest, ModelMismatchLeadsToRunTimeErrorWhenLoadingCofFile)
{

    EXPECT_THROW(const wmm::WmmModel model{model_mismatch_path}, std::runtime_error);
}

TEST(MagneticFieldTest, InvalidDegreeLeadsToRangeErrorWhenLoadingCofFile)
{

    EXPECT_THROW(const wmm::WmmModel model{invalid_degree_path}, std::runtime_error);
}

TEST(MagneticFieldTest, InvalidEpochLeadsToParseErrorWhenLoadingCofFile)
{
    EXPECT_THROW(const wmm::WmmModel model{invalid_epoch_path}, std::runtime_error);
}

TEST(MagneticFieldTest, InvalidTerminatorLeadsToParseErrorWhenLoadingCofFile)
{
    EXPECT_THROW(const wmm::WmmModel model{invalid_terminator_path}, std::runtime_error);
}

TEST(CoefficientPathTest, UsesDefaultDirectory)
{
    // Ensure the environment variable does not override the default.
    // unsetenv("WMM_COEFF_DIR");

    unsetTestEnvironment("WMM_COEFF_DIR");

    const std::filesystem::path default_directory{WMM_TEST_DATA_DIR};
    const std::filesystem::path filename{"WMM2025.COF"};

    const auto result = wmm::resolveCoefficientPath(default_directory, filename);

    EXPECT_EQ(result, default_directory / filename);
}

TEST(CoefficientPathTest, EnvironmentOverridesDefault)
{
    const std::filesystem::path override_directory{WMM_TEST_DATA_DIR};
    const std::filesystem::path default_directory{"/nonexistent/wmm"};
    const std::filesystem::path filename{"WMM2025.COF"};

    // ASSERT_EQ(setenv("WMM_COEFF_DIR", override_directory.c_str(), 1), 0);
    ASSERT_EQ(setTestEnvironment("WMM_COEFF_DIR", override_directory.string().c_str()), 0);

    const auto result = wmm::resolveCoefficientPath(default_directory, filename);

    EXPECT_EQ(result, override_directory / filename);

    // unsetenv("WMM_COEFF_DIR");
    unsetTestEnvironment("WMM_COEFF_DIR");
}

TEST(CoefficientPathTest, InvalidDirectoryThrows)
{

    const std::filesystem::path non_existent_directory{"/nonexistent/wmm"};
    const std::filesystem::path filename{"WMM2025.COF"};

    EXPECT_THROW(const auto result = wmm::resolveCoefficientPath(non_existent_directory, filename),
                 std::runtime_error);
}

TEST(CoefficientPathTest, MissingFileThrows)
{

    const std::filesystem::path override_directory{WMM_TEST_DATA_DIR};
    const std::filesystem::path filename{"WMM1800.COF"};

    EXPECT_THROW(const auto result = wmm::resolveCoefficientPath(override_directory, filename),
                 std::runtime_error);
}

TEST(CoefficientPathTest, EmptyFilenameThrows)
{

    const std::filesystem::path override_directory{WMM_TEST_DATA_DIR};
    const std::filesystem::path filename_empty{""};

    EXPECT_THROW(const auto result =
                     wmm::resolveCoefficientPath(override_directory, filename_empty),
                 std::invalid_argument);
}

TEST(CoefficientPathTest, FilenameWithParentsThrows)
{

    const std::filesystem::path override_directory{WMM_TEST_DATA_DIR};
    const std::filesystem::path filename_parent{"/parent/WMM2025.COF"};

    EXPECT_THROW(const auto result =
                     wmm::resolveCoefficientPath(override_directory, filename_parent),
                 std::invalid_argument);
}
