#ifndef YODAU_CORE_COORDS_HPP
#define YODAU_CORE_COORDS_HPP

#include "geometry/geometry.hpp"

namespace yodau::core {

struct px_point {
    int x {};
    int y {};
};

/// Zero-based column and row in a frame subdivision.
struct grid_point {
    int x {};
    int y {};
};

/// Cell counts across and down the frame. Both must be positive for tracing.
struct grid_dims {
    int nx {};
    int ny {};
};

/// Cell edges as percentages of frame width and height. The outer edges
/// can reach 100 even though the last pixel has a smaller coordinate.
struct cell_bounds_pct {
    float x0 {};
    float y0 {};
    float x1 {};
    float y1 {};
};

int clamp_int(int v, int lo, int hi);

float clamp_float(float v, float lo, float hi);

/// Clamp to the frame and truncate toward the lower pixel. The 100 percent
/// edge maps to size - 1. A nonpositive size returns zero.
int pct_to_px(float pct, int size);

/// Return the leading edge of the clamped pixel as a percentage of size.
/// A nonpositive size returns zero.
float px_to_pct(int px, int size);

px_point pct_point_to_px(const point& p, int width, int height);

point px_point_to_pct(const px_point& p, int width, int height);

/// Clamp each percentage to the grid. A nonpositive dimension returns (0, 0).
grid_point pct_point_to_grid(const point& p, const grid_dims& g);

grid_point
px_point_to_grid(const px_point& p, int width, int height, const grid_dims& g);

cell_bounds_pct grid_cell_bounds_pct(const grid_point& c, const grid_dims& g);

point grid_cell_center_pct(const grid_point& c, const grid_dims& g);

/// Row-major offset of the clamped cell. An empty grid returns zero.
int grid_index(const grid_point& c, const grid_dims& g);

grid_point clamp_grid_point(const grid_point& c, const grid_dims& g);

/// Trace a Bresenham path in travel order, including both clamped endpoints.
/// An empty grid yields no cells.
std::vector<grid_point>
trace_grid_cells(const grid_point& a, const grid_point& b, const grid_dims& g);

std::vector<grid_point> trace_grid_cells_pct(
    const point& a_pct, const point& b_pct, const grid_dims& g
);

}

#endif // YODAU_CORE_COORDS_HPP
