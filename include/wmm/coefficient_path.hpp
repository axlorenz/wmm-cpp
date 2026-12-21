#pragma once

#include <filesystem>

namespace wmm
{

std::filesystem::path resolveCoefficientPath(const std::filesystem::path& default_directory,
                                             const std::filesystem::path& filename);

}
