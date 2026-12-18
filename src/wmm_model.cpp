#include "wmm/wmm_model.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace wmm
{

namespace
{

constexpr detail::Range<double> epoch_range{1900.0, 2100.0};
constexpr auto prefix_model_name = "WMM-";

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

template <typename T>
T parseCoefficient(std::string_view text, T min, T max, std::string_view name = "Coefficient")
{
    if (min > max)
    {
        throw std::invalid_argument("min must not exceed max");
    }

    T value{};

    auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);

    // check parse error
    if (ec != std::errc() || ptr != (text.data() + text.size()))
    {
        throw ParseError(std::format("{}: Invalid number format: '{}'", name, text));
    }

    if (!(min <= value && value <= max))
    {
        throw RangeError(std::format("{}: value {} out of range [{}, {}]", name, value, min, max));
    }

    return value;
}

} // namespace

WmmModelCfg WmmModel::parseheader(const std::string& header_line)
{
    WmmModelCfg wmm_cfg{};

    std::string epoch_str;
    std::string model_name;
    std::string publication_date;

    std::istringstream iss{header_line};

    if (!(iss >> epoch_str >> model_name))
    {
        throw std::runtime_error("Invalid WMM header: " + header_line);
    }

    wmm_cfg.epoch = parseCoefficient(epoch_str, epoch_range.min, epoch_range.max, "Epoch");

    if (std::trunc(wmm_cfg.epoch) != wmm_cfg.epoch)
    {
        throw ParseError(std::format("WMM epoch must be an integer year: {:.1f}", wmm_cfg.epoch));
    }

    const std::string expected_model_name =
        prefix_model_name + std::to_string(static_cast<unsigned int>(wmm_cfg.epoch));

    if (model_name != expected_model_name)
    {
        throw std::runtime_error{std::format(
            "WMM Model Name from header line= '{}' is not equal to expected string '{}'.",
            model_name, expected_model_name)};
    }

    wmm_cfg.model_name = model_name;

    if (iss >> publication_date)
    {
        wmm_cfg.publication_date = publication_date;
    }

    return wmm_cfg;
}

WmmModel::WmmModel(const std::filesystem::path& coefficient_file)
    : mwmm_coeffs(loadCoefficients(coefficient_file))
{
}

bool WmmModel::str_matches_double(std::string_view sv, double expected) noexcept
{
    double val{};
    auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), val);

    return ec == std::errc() && ptr == sv.data() + sv.size() && val == expected;
}

std::array<WmmCoefficients, WmmModel::mcoeff_count>
WmmModel::loadCoefficients(const std::filesystem::path& coefficient_file)
{
    std::ifstream input{coefficient_file};

    if (!input.is_open())
    {
        throw std::runtime_error("Can't open WMM coefficient file: " + coefficient_file.string());
    }

    std::string line{};

    if (!std::getline(input, line))
    {

        throw std::runtime_error("Missing WMM coefficient file header");
    }

    mconfig = parseheader(line);

    std::array<WmmCoefficients, mcoeff_count> coefficients{};
    std::string n, m, g, h, g_dot, h_dot, extra;

    int expected_n = 1;
    int expected_m = 0;

    for (auto& coefficient : coefficients)
    {
        if (expected_m > expected_n)
        {
            ++expected_n;
            expected_m = 0;
        }

        if (!std::getline(input, line))
        {
            throw ParseError("Missing WMM coefficient record.");
        }

        // Create istringstream
        std::istringstream iss{line};

        // Extract six tokens
        if (!(iss >> n >> m >> g >> h >> g_dot >> h_dot))
        {
            throw ParseError("Invalid coefficient record.");
        }

        if (iss >> extra)
        {
            throw ParseError("Unexpected extra field in coefficient record.");
        }

        // Parse and validate n and m
        int n_parsed_int = parseCoefficient(n, expected_n, expected_n, "Degree");
        int m_parsed_int = parseCoefficient(m, expected_m, expected_m, "Order");

        // Parse and validate g, h, g_dot, h_dot
        double g_parsed = parseCoefficient(g, std::numeric_limits<double>::lowest(),
                                           std::numeric_limits<double>::max());
        double h_parsed = parseCoefficient(h, std::numeric_limits<double>::lowest(),
                                           std::numeric_limits<double>::max());
        double g_dot_parsed = parseCoefficient(g_dot, std::numeric_limits<double>::lowest(),
                                               std::numeric_limits<double>::max());
        double h_dot_parsed = parseCoefficient(h_dot, std::numeric_limits<double>::lowest(),
                                               std::numeric_limits<double>::max());

        // Assign values to coefficient
        coefficient.mdegree = static_cast<std::uint8_t>(n_parsed_int);
        coefficient.morder = static_cast<std::uint8_t>(m_parsed_int);

        coefficient.mg_nt = g_parsed;
        coefficient.mh_nt = h_parsed;

        coefficient.mg_dot_nt_y = g_dot_parsed;
        coefficient.mh_dot_nt_y = h_dot_parsed;

        ++expected_m;
    }

    // Validate next two termination lines contianing '999...9'

    for (int i = 0; i < 2; i++)
    {
        if (!std::getline(input, line) || line.empty() ||
            line.find_first_not_of('9') != std::string::npos)
        {
            throw ParseError("Invalid WMM termination line.");
        }
    }

    return coefficients;
}

const std::array<WmmCoefficients, WmmModel::mcoeff_count>& WmmModel::coefficients() const noexcept
{
    return mwmm_coeffs;
}

const WmmModelCfg& WmmModel::config() const noexcept
{
    return mconfig;
}

} // namespace wmm
