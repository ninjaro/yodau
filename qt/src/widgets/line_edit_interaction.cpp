#include "widgets/line_edit_interaction.hpp"

void line_edit_interaction::sync_preview_selection(
    const int selected_visible_index, const int point_count
) {
    if (selected_visible_index >= 0 && selected_visible_index < point_count) {
        selected_vertex_ = selected_visible_index;
        return;
    }

    if (selected_visible_index < 0) {
        selected_vertex_.reset();
        return;
    }

    if (selected_vertex_.has_value()
        && (*selected_vertex_ < 0 || *selected_vertex_ >= point_count)) {
        selected_vertex_.reset();
    }
}

void line_edit_interaction::clear_preview() {
    selected_vertex_.reset();
    reset_press();
}

void line_edit_interaction::set_selected_vertex(
    const std::optional<int> vertex_index
) {
    selected_vertex_ = vertex_index;
}

line_edit_interaction::press_result line_edit_interaction::begin_press(
    const std::optional<int> vertex_index, const bool segment_hit,
    const QPointF& origin_pct, const QPoint& origin_px
) {
    pressed_vertex_ = vertex_index;
    press_hit_shape_ = pressed_vertex_.has_value() || segment_hit;
    press_origin_pct_ = origin_pct;
    press_origin_px_ = origin_px;
    press_active_ = true;
    press_moved_ = false;
    drag_mode_ = drag_mode::none;

    press_result result;
    result.hit_shape = press_hit_shape_;
    if (pressed_vertex_.has_value()) {
        selected_vertex_ = pressed_vertex_;
        result.selected_vertex = selected_vertex_;
    } else if (!press_hit_shape_) {
        selected_vertex_.reset();
        result.selection_cleared = true;
    }
    return result;
}

bool line_edit_interaction::start_drag_if_threshold(
    const QPoint& current_px, const int threshold_px
) {
    if (!press_active_ || !press_hit_shape_ || press_moved_) {
        return false;
    }

    if ((current_px - press_origin_px_).manhattanLength() < threshold_px) {
        return false;
    }

    press_moved_ = true;
    drag_mode_
        = pressed_vertex_.has_value() ? drag_mode::point : drag_mode::shape;
    return true;
}

void line_edit_interaction::update_press_origin(
    const QPointF& origin_pct, const QPoint& origin_px
) {
    press_origin_pct_ = origin_pct;
    press_origin_px_ = origin_px;
}

bool line_edit_interaction::release_was_dragging() const {
    return press_active_ && press_moved_;
}

void line_edit_interaction::reset_press() {
    pressed_vertex_.reset();
    press_origin_pct_ = {};
    press_origin_px_ = {};
    press_active_ = false;
    press_moved_ = false;
    press_hit_shape_ = false;
    drag_mode_ = drag_mode::none;
}

Qt::CursorShape line_edit_interaction::cursor_shape(
    const bool vertex_hit, const bool segment_hit
) const {
    if (press_active_ && press_hit_shape_) {
        return Qt::ClosedHandCursor;
    }
    if (vertex_hit) {
        return Qt::SizeAllCursor;
    }
    if (segment_hit) {
        return Qt::OpenHandCursor;
    }
    return Qt::CrossCursor;
}
