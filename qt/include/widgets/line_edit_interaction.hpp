#ifndef YODAU_APP_WIDGETS_LINE_EDIT_INTERACTION_HPP
#define YODAU_APP_WIDGETS_LINE_EDIT_INTERACTION_HPP

#include <QPoint>
#include <QPointF>
#include <Qt>

#include <optional>

/// Tracks one press and its selection. Origins are stored in image percentages
/// for editing and widget pixels for threshold detection.
class line_edit_interaction final {
public:
    enum class drag_mode {
        none,
        shape,
        point,
    };

    struct press_result {
        bool hit_shape { false };
        std::optional<int> selected_vertex;
        bool selection_cleared { false };
    };

    [[nodiscard]] std::optional<int> selected_vertex() const {
        return selected_vertex_;
    }

    [[nodiscard]] std::optional<int> pressed_vertex() const {
        return pressed_vertex_;
    }

    [[nodiscard]] bool press_active() const { return press_active_; }

    [[nodiscard]] bool press_moved() const { return press_moved_; }

    [[nodiscard]] bool press_hit_shape() const { return press_hit_shape_; }

    [[nodiscard]] drag_mode current_drag_mode() const { return drag_mode_; }

    [[nodiscard]] QPointF press_origin_pct() const { return press_origin_pct_; }

    void sync_preview_selection(
        const int selected_visible_index, const int point_count
    );

    void clear_preview();

    void set_selected_vertex(const std::optional<int> vertex_index);

    press_result begin_press(
        const std::optional<int> vertex_index, const bool segment_hit,
        const QPointF& origin_pct, const QPoint& origin_px
    );

    /// Starts a drag once per shape hit, when Manhattan distance in pixels
    /// reaches the threshold. A pressed vertex takes precedence.
    [[nodiscard]] bool
    start_drag_if_threshold(const QPoint& current_px, const int threshold_px);

    void
    update_press_origin(const QPointF& origin_pct, const QPoint& origin_px);

    [[nodiscard]] bool release_was_dragging() const;

    void reset_press();

    [[nodiscard]] Qt::CursorShape
    cursor_shape(const bool vertex_hit, const bool segment_hit) const;

private:
    std::optional<int> selected_vertex_;
    std::optional<int> pressed_vertex_;
    QPointF press_origin_pct_;
    QPoint press_origin_px_;
    bool press_active_ { false };
    bool press_moved_ { false };
    bool press_hit_shape_ { false };
    drag_mode drag_mode_ { drag_mode::none };
};

#endif // YODAU_APP_WIDGETS_LINE_EDIT_INTERACTION_HPP
