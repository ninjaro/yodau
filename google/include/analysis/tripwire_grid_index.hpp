#ifndef YODAU_CORE_TRIPWIRE_GRID_INDEX_HPP
#define YODAU_CORE_TRIPWIRE_GRID_INDEX_HPP

#include "analysis/tripwire_grid.hpp"

#include <cstddef>
#include <vector>

namespace yodau::core {

/// Per-line spatial index. Each row-major cell lists offsets into segments.
struct grid_line_index {
    grid_dims dims;
    std::vector<grid_tripwire_segment> segments;
    std::vector<std::vector<size_t>> cell_to_segments;
};

grid_line_index build_grid_line_index(const line& l, const grid_dims& g);
}

#endif // YODAU_CORE_TRIPWIRE_GRID_INDEX_HPP
