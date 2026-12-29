#ifndef YODAU_APP_WIDGETS_ACTIVE_EDITOR_PANEL_POINT_ROWS_HPP
#define YODAU_APP_WIDGETS_ACTIVE_EDITOR_PANEL_POINT_ROWS_HPP

#include <QPointF>

#include <optional>
#include <vector>

namespace active_editor_panel_support {

QPointF clamped_pct(QPointF point_pct);

std::vector<int> enabled_row_indices(const std::vector<bool>& enabled_rows);

std::optional<int> row_for_visible_index(
    const std::vector<bool>& enabled_rows, const int visible_index
);

std::optional<int>
visible_index_for_row(const std::vector<bool>& enabled_rows, const int row);

} // namespace active_editor_panel_support

#endif
