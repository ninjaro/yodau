#ifndef YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PATH_HPP
#define YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PATH_HPP

#include <QPointF>

#include <optional>
#include <vector>

namespace line_wave_renderer {

/// A directed portion of a polyline. start_pos is distance from the first point.
struct path_segment {
    int index { -1 };
    QPointF a_pct;
    QPointF b_pct;
    double start_pos { 0.0 };
    double length { 0.0 };
};

/// Ordered nonzero segments with cumulative lengths in image percentage space.
struct path_geometry {
    bool closed { false };
    double total_length { 0.0 };
    std::vector<path_segment> segments;
};

/// Nearest point represented by segment index and cumulative path distance.
struct hit_projection {
    int segment_index { -1 };
    double path_pos { 0.0 };
};

double point_distance_pct(const QPointF& a_pct, const QPointF& b_pct);

path_geometry
build_path_geometry(const std::vector<QPointF>& pts_pct, const bool closed);

std::optional<hit_projection>
project_hit(const path_geometry& geometry, const QPointF& hit_pct);

int segment_hops(
    const path_geometry& geometry, const int lhs_index, const int rhs_index
);

double forward_distance(
    const path_geometry& geometry, const double origin_pos,
    const double sample_pos, const int travel_sign
);

} // namespace line_wave_renderer

#endif
