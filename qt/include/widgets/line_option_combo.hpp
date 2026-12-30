#pragma once

#include <QStringList>

class QComboBox;

namespace line_option_combo {

void set(QComboBox* combo, const QString& id);

/// Replaces the options with localized labels and stores stable IDs in item
/// data.
void populate(QComboBox* combo, const QStringList& ids);

/// Returns the ID for a matching label or the literal custom input.
QString value(const QComboBox* combo);

} // namespace line_option_combo
