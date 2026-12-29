#ifndef YODAU_CORE_TRIPWIRE_GRID_STREAM_INDEX_HPP
#define YODAU_CORE_TRIPWIRE_GRID_STREAM_INDEX_HPP

#include "analysis/tripwire_grid_index.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace yodau::core {

/// Axis-aligned extrema in frame percentages. No clipping is applied.
struct pct_bbox {
    float min_x {};
    float min_y {};
    float max_x {};
    float max_y {};
};

/// Set @p ok to false for an empty point list, for which the bounds are zero.
pct_bbox compute_pct_bbox(const std::vector<point>& pts, bool& ok);

/// A line snapshot with direction and spatial lookup data. Use bbox only
/// when bbox_ok is true.
struct grid_compiled_line {
    std::string name;
    tripwire_dir dir { tripwire_dir::any };
    pct_bbox bbox;
    bool bbox_ok { false };
    grid_line_index index;
};

/// Maps a stream-wide segment ID to one compiled line and a local edge.
struct grid_segment_ref {
    size_t id {};
    size_t line_index {};
    size_t seg_index {};
};

/// Cell buckets hold indices into segments, valid only for this compilation.
struct grid_stream_index {
    grid_dims dims;
    std::vector<grid_compiled_line> lines;
    std::vector<grid_segment_ref> segments;
    std::vector<std::vector<size_t>> cell_to_segment_ids;
};

/// Reusable scratch space for one query at a time. Generation stamps avoid
/// clearing the whole array except on resize or counter wrap.
struct grid_candidate_tracker {
    std::vector<std::uint32_t> seen;
    std::uint32_t stamp { 1 };

    void ensure_size(size_t n);

    void next_stamp();
};

/// Skip null lines and assign IDs in line order, then segment order.
/// Invalid grid dimensions produce an empty index.
grid_stream_index build_grid_stream_index(
    const std::vector<line_ptr>& input_lines, const grid_dims& g
);

grid_dims recommend_grid_dims(
    const std::vector<line_ptr>& input_lines, const line* focus_line = nullptr
);

/// Replace @p out_segment_ids with unique IDs in first-encounter order.
/// Ignore out-of-range cells. Use separate trackers for concurrent queries.
void collect_grid_candidates(
    const grid_stream_index& idx, const std::vector<int>& active_cell_indices,
    grid_candidate_tracker& tracker, std::vector<size_t>& out_segment_ids
);

/// Combine active cells, the closed contour and the path between centers
/// so a fast object can cross a line between two observations.
std::vector<int> tripwire_candidate_grid_cells(
    const std::vector<int>& active_cell_indices,
    const std::vector<point>& contour_pct, const point& previous_center,
    const point& current_center, const grid_dims& dims
);
}

#endif // YODAU_CORE_TRIPWIRE_GRID_STREAM_INDEX_HPP
