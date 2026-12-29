#include "analysis/processing_candidate_source.hpp"

#include <algorithm>
#include <utility>

namespace yodau::core {

processing_candidate_box_pct candidate_center_box_pct(const point center_pct) {
    return processing_candidate_box_pct {
        .top_left_pct = center_pct,
        .bottom_right_pct = center_pct,
    };
}

std::optional<processing_candidate_box_pct>
candidate_box_from_mask_pct(const std::vector<point>& mask_pct) {
    if (mask_pct.empty()) {
        return std::nullopt;
    }

    point top_left = mask_pct.front();
    point bottom_right = mask_pct.front();
    for (const point& point_value : mask_pct) {
        top_left.x = std::min(top_left.x, point_value.x);
        top_left.y = std::min(top_left.y, point_value.y);
        bottom_right.x = std::max(bottom_right.x, point_value.x);
        bottom_right.y = std::max(bottom_right.y, point_value.y);
    }

    return processing_candidate_box_pct {
        .top_left_pct = top_left,
        .bottom_right_pct = bottom_right,
    };
}

processing_candidate make_processing_candidate(
    const point center_pct, const double area_px2, std::vector<point> mask_pct,
    const double confidence, std::optional<std::string> class_id
) {
    processing_candidate candidate {
        .center_pct = center_pct,
        .box_pct = candidate_center_box_pct(center_pct),
        .mask_pct = std::move(mask_pct),
        .confidence = std::clamp(confidence, 0.0, 1.0),
        .class_id = std::move(class_id),
        .area_px2 = std::max(0.0, area_px2),
    };

    if (auto box = candidate_box_from_mask_pct(candidate.mask_pct)) {
        candidate.box_pct = *box;
    }

    return candidate;
}

} // namespace yodau::core
