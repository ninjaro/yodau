#include "widgets/active_editor_panel/line_lookup.hpp"

#include <algorithm>

namespace active_editor_panel_support {

QString variant_name(const QString& source_name) {
    const QString trimmed_name = source_name.trimmed();
    return trimmed_name.isEmpty() ? QString()
                                  : trimmed_name + QStringLiteral("_edit");
}

std::optional<stream_cell::line_instance> find_line(
    const std::vector<stream_cell::line_instance>& lines,
    const QString& line_name
) {
    const QString trimmed_name = line_name.trimmed();
    const auto it = std::find_if(
        lines.cbegin(), lines.cend(),
        [&trimmed_name](const stream_cell::line_instance& line_value) {
            return line_value.template_name.trimmed() == trimmed_name;
        }
    );
    if (it == lines.cend()) {
        return std::nullopt;
    }
    return *it;
}

} // namespace active_editor_panel_support
