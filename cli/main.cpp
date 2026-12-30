#include <wmm/coefficient_path.hpp>
#include <wmm/coordinates.hpp>
#include <wmm/magnetic_field.hpp>
#include <wmm/wmm_model.hpp>

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <system_error>

namespace
{

double parseDouble(std::string_view text)
{
    double value{};

    const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);

    if (ec != std::errc{} || ptr != text.data() + text.size() || !std::isfinite(value))
    {
        throw std::invalid_argument("Invalid numeric argument");
    }

    return value;
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 5)
    {
        std::cerr << "Usage: " << argv[0] << " <latitude> <longitude> <height_m> <decimal_year>\n";

        return EXIT_FAILURE;
    }

    try
    {
        const double latitude = parseDouble(argv[1]);
        const double longitude = parseDouble(argv[2]);
        const double height = parseDouble(argv[3]);
        const double year = parseDouble(argv[4]);

        const auto coefficientFile =
            wmm::resolveCoefficientPath(WMM_DEFAULT_COEFF_DIR, "WMM2025.COF");

        const wmm::WmmModel model{coefficientFile};

        const wmm::GeodeticCoordinates position{latitude, longitude, height};

        const auto field = wmm::computeMagneticField(model, position, year);

        constexpr double teslaToNanotesla = 1e9;

        std::cout << "WMM2025 magnetic field (NED)\n"
                  << "North: " << field.north_t * teslaToNanotesla << " nT\n"
                  << "East:  " << field.east_t * teslaToNanotesla << " nT\n"
                  << "Down:  " << field.down_t * teslaToNanotesla << " nT\n";

        return EXIT_SUCCESS;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
