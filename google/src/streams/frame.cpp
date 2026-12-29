#include "streams/frame.hpp"

#include <limits>

namespace yodau::core {

[[nodiscard]] frame_layout_validation
validate_frame_layout(const frame& frame_value) noexcept {
    frame_layout_validation result;

    if (frame_value.width <= 0) {
        result.error = frame_layout_error::non_positive_width;
        return result;
    }
    if (frame_value.height <= 0) {
        result.error = frame_layout_error::non_positive_height;
        return result;
    }
    if (frame_value.stride <= 0) {
        result.error = frame_layout_error::non_positive_stride;
        return result;
    }

    result.bytes_per_pixel = bytes_per_pixel(frame_value.format);
    if (result.bytes_per_pixel == 0) {
        result.error = frame_layout_error::unsupported_pixel_format;
        return result;
    }

    constexpr std::size_t max_size = std::numeric_limits<std::size_t>::max();
    const auto width = static_cast<std::size_t>(frame_value.width);
    if (width > max_size / result.bytes_per_pixel) {
        result.error = frame_layout_error::row_size_overflow;
        return result;
    }
    result.row_bytes = width * result.bytes_per_pixel;

    const auto stride = static_cast<std::size_t>(frame_value.stride);
    if (stride < result.row_bytes) {
        result.error = frame_layout_error::stride_too_small;
        return result;
    }

    const auto preceding_rows
        = static_cast<std::size_t>(frame_value.height - 1);
    if (preceding_rows > (max_size - result.row_bytes) / stride) {
        result.error = frame_layout_error::extent_overflow;
        return result;
    }
    result.required_bytes = preceding_rows * stride + result.row_bytes;

    if (frame_value.data.size() < result.required_bytes) {
        result.error = frame_layout_error::data_too_small;
        return result;
    }

    return result;
}

} // namespace yodau::core
