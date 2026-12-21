#include <iostream>
#include <wmm/coefficient_path.hpp>
#include <wmm/wmm_model.hpp>

int main()
{
    const auto coefficient_file = wmm::resolveCoefficientPath(WMM_DEFAULT_COEFF_DIR, "WMM2025.COF");

    wmm::WmmModel model{coefficient_file};

    if (model.coefficients().size() != model.config().coeff_count)
    {
        std::cerr << "Unexpected coefficient count\n";
        return 1;
    }

    return 0;
}
