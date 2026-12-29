#pragma once

#include "geometry/geometry.hpp"

#include <string>

namespace yodau::core::cli_detail {

std::string bool_text(const bool value);

/// @throws std::runtime_error for an unrecognized command-line direction.
tripwire_dir tripwire_direction(const std::string& text);

/// Resolve command aliases to the registry's normalized algorithm id.
std::string algorithm_id(const std::string& text);

} // namespace yodau::core::cli_detail
