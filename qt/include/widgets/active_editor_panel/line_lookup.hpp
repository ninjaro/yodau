#ifndef YODAU_APP_WIDGETS_ACTIVE_EDITOR_PANEL_LINE_LOOKUP_HPP
#define YODAU_APP_WIDGETS_ACTIVE_EDITOR_PANEL_LINE_LOOKUP_HPP

#include "widgets/stream_cell.hpp"

#include <optional>

namespace active_editor_panel_support {

QString variant_name(const QString& source_name);

std::optional<stream_cell::line_instance> find_line(
    const std::vector<stream_cell::line_instance>& lines,
    const QString& line_name
);

} // namespace active_editor_panel_support

#endif
