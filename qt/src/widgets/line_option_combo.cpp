#include "widgets/line_option_combo.hpp"

#include "shell/app_settings.hpp"
#include <QComboBox>
#include <QSignalBlocker>

namespace line_option_combo {

void set(QComboBox* combo, const QString& id) {
    if (!combo) {
        return;
    }
    const QSignalBlocker blocker(combo);
    const int index = combo->findData(id);
    if (index >= 0) {
        combo->setCurrentIndex(index);
    } else {
        combo->setEditText(id);
    }
}

void populate(QComboBox* combo, const QStringList& ids) {
    combo->clear();
    for (const auto& id : ids) {
        combo->addItem(line_option_label(id), id);
    }
}

QString value(const QComboBox* combo) {
    // Editable controls also accept custom numeric values.
    const auto text = combo->currentText();
    const int index = combo->findText(text);
    return index < 0 ? text : combo->itemData(index).toString();
}

} // namespace line_option_combo
