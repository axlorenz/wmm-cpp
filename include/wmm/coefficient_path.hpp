#pragma once

#include <filesystem>

namespace wmm
{
/**
 * @brief Resolves the path to a WMM coefficient file.
 *
 * Uses the directory specified by the WMM_COEFF_DIR environment
 * variable if it is set. Otherwise, uses the supplied default directory.
 *
 * The filename must be a basename without directory components.
 * The selected directory and coefficient file must exist.
 *
 * @param default_directory Directory used when WMM_COEFF_DIR is not set.
 * @param filename Name of the coefficient file (e.g. "WMM2025.COF").
 *
 * @return Resolved filesystem path to the coefficient file.
 *
 * @throws std::invalid_argument If the filename contains directory
 *         components or is otherwise invalid.
 * @throws std::runtime_error If the selected directory or coefficient
 *         file cannot be found.
 */
std::filesystem::path resolveCoefficientPath(const std::filesystem::path& default_directory,
                                             const std::filesystem::path& filename);

} // namespace wmm
