#include "wmm/coefficient_path.hpp"

#include <cstdlib>
#include <stdexcept>

std::filesystem::path wmm::resolveCoefficientPath(const std::filesystem::path& default_directory,
                                                  const std::filesystem::path& filename)
{

    if (filename.empty() || filename.has_parent_path())
    {
        throw std::invalid_argument(
            "Coefficient filename must be a non-empty filename without directory components");
    }

    std::filesystem::path directory = default_directory;

    if (const char* env = std::getenv("WMM_COEFF_DIR"); env != nullptr && env[0] != '\0')
    {
        directory = env;
    }

    if (!std::filesystem::is_directory(directory))
    {
        throw std::runtime_error("Invalid coefficient directory: " + directory.string());
    }

    const std::filesystem::path wmm_cof_file = directory / filename;

    if (!std::filesystem::is_regular_file(wmm_cof_file))
    {
        throw std::runtime_error("Coefficient file not found: " + wmm_cof_file.string());
    }

    return wmm_cof_file;
}
