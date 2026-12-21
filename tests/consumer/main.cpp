#include <cmath>
#include <iostream>

#include <wmm/coefficient_path.hpp>
#include <wmm/coordinates.hpp>
#include <wmm/magnetic_field.hpp>
#include <wmm/wmm_model.hpp>

int main()
{
    const auto coefficient_file = wmm::resolveCoefficientPath(WMM_DEFAULT_COEFF_DIR, "WMM2025.COF");

    const wmm::WmmModel model{coefficient_file};

    if (model.coefficients().size() != model.config().coeff_count)
    {
        std::cerr << "Unexpected coefficient count\n";
        return 1;
    }

    const wmm::GeodeticCoordinates position{0.0, 21.0, 18000.0};

    const auto field = wmm::computeMagneticField(model, position, 2025.0);

    constexpr double nt_to_t = 1e-9;
    constexpr double tolerance_t = 1e-10;

    constexpr double B_N_expected_nt = 29274.811882;
    constexpr double B_E_expected_nt = 659.800118;
    constexpr double B_D_expected_nt = -14316.722540;

    if (std::abs(field.north_t - B_N_expected_nt * nt_to_t) > tolerance_t ||
        std::abs(field.east_t - B_E_expected_nt * nt_to_t) > tolerance_t ||
        std::abs(field.down_t - B_D_expected_nt * nt_to_t) > tolerance_t)
    {
        std::cerr << "Magnetic field does not match WMM2025 reference values\n";
        return 1;
    }

    std::cout << "WMM2025 integration test passed\n";

    return 0;
}
