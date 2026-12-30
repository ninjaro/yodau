#ifndef YODAU_CORE_FRAME_HPP
#define YODAU_CORE_FRAME_HPP
#include <chrono>
#include <cstdint>
#include <string_view>
#include <vector>

namespace yodau::core {
/// Byte order within each pixel. Row padding is described independently by
/// frame::stride.
enum class pixel_format { gray8, rgb24, bgr24, rgba32, bgra32 };

/// Owns the pixel buffer and a monotonic timestamp. Width and height are in
/// pixels. Stride counts bytes between consecutive row starts.
struct frame {
    int width { 0 };
    int height { 0 };
    int stride { 0 };
    pixel_format format { pixel_format::bgr24 };
    std::vector<std::uint8_t> data;
    std::chrono::steady_clock::time_point ts;
};

/// First failed geometry, format, arithmetic or buffer check.
enum class frame_layout_error {
    none,
    non_positive_width,
    non_positive_height,
    non_positive_stride,
    unsupported_pixel_format,
    row_size_overflow,
    stride_too_small,
    extent_overflow,
    data_too_small,
};

/// Computed byte extents. Only a successful result certifies all rows
/// accessible.
struct frame_layout_validation {
    frame_layout_error error { frame_layout_error::none };
    std::size_t bytes_per_pixel { 0 };
    std::size_t row_bytes { 0 };
    std::size_t required_bytes { 0 };

    [[nodiscard]] constexpr bool valid() const noexcept {
        return error == frame_layout_error::none;
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept {
        return valid();
    }
};

[[nodiscard]] constexpr std::string_view
frame_layout_error_message(const frame_layout_error error) noexcept {
    switch (error) {
    case frame_layout_error::none:
        return "valid frame layout";
    case frame_layout_error::non_positive_width:
        return "frame width must be positive";
    case frame_layout_error::non_positive_height:
        return "frame height must be positive";
    case frame_layout_error::non_positive_stride:
        return "frame stride must be positive";
    case frame_layout_error::unsupported_pixel_format:
        return "frame pixel format is unsupported";
    case frame_layout_error::row_size_overflow:
        return "frame row size overflows the addressable range";
    case frame_layout_error::stride_too_small:
        return "frame stride is smaller than one pixel row";
    case frame_layout_error::extent_overflow:
        return "frame extent overflows the addressable range";
    case frame_layout_error::data_too_small:
        return "frame data is smaller than the declared layout";
    }

    return "unknown frame layout error";
}

[[nodiscard]] constexpr std::size_t
bytes_per_pixel(const pixel_format format) noexcept {
    switch (format) {
    case pixel_format::gray8:
        return 1;
    case pixel_format::rgb24:
    case pixel_format::bgr24:
        return 3;
    case pixel_format::rgba32:
    case pixel_format::bgra32:
        return 4;
    }

    return 0;
}

/// Extra row padding and trailing bytes are valid. The required extent reaches
/// only through the last declared pixel, not through hypothetical padding after
/// the final row.
[[nodiscard]] frame_layout_validation
validate_frame_layout(const frame& frame_value) noexcept;
}
#endif // YODAU_CORE_FRAME_HPP
