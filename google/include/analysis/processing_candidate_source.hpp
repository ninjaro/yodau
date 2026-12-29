#ifndef YODAU_CORE_ANALYSIS_PROCESSING_CANDIDATE_SOURCE_HPP
#define YODAU_CORE_ANALYSIS_PROCESSING_CANDIDATE_SOURCE_HPP

#include "geometry/geometry.hpp"
#include "streams/frame.hpp"
#include "streams/stream.hpp"

#include <optional>
#include <string>
#include <vector>

namespace yodau::core {

/// Axis-aligned image bounds expressed in percentages, independent of resolution.
struct processing_candidate_box_pct {
    point top_left_pct;
    point bottom_right_pct;
};

/// One detection. Coordinates use image percentages while area is in square pixels.
struct processing_candidate {
    point center_pct;
    std::optional<processing_candidate_box_pct> box_pct;
    std::vector<point> mask_pct;
    double confidence { 1.0 };
    std::optional<std::string> class_id;
    double area_px2 { 0.0 };
};

/// Detections from one named source for one frame.
struct processing_candidate_set {
    std::string source_id;
    std::vector<processing_candidate> candidates;
};

/// Produces candidate geometry for subsequent filtering and tracking.
class processing_candidate_source {
public:
    virtual ~processing_candidate_source() = default;

    [[nodiscard]] virtual std::string source_id() const = 0;
    virtual processing_candidate_set
    candidates_for_frame(const stream& stream_value, const frame& frame_value)
        = 0;
};

processing_candidate_box_pct candidate_center_box_pct(const point center_pct);

std::optional<processing_candidate_box_pct>
candidate_box_from_mask_pct(const std::vector<point>& mask_pct);

/// Uses mask bounds when available and a point box otherwise. Clamps confidence
/// to [0, 1] and negative areas to zero.
processing_candidate make_processing_candidate(
    const point center_pct, const double area_px2,
    std::vector<point> mask_pct = {}, const double confidence = 1.0,
    std::optional<std::string> class_id = std::nullopt
);

} // namespace yodau::core

#endif // YODAU_CORE_ANALYSIS_PROCESSING_CANDIDATE_SOURCE_HPP
