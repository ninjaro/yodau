#include "shell/app_settings.hpp"
#include "shell/str_label.hpp"

#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

QString default_line_width_text() { return QStringLiteral("medium"); }

QString default_line_color_mode_id() { return QStringLiteral("auto_palette"); }

QStringList line_color_mode_ids() {
    return {
        QStringLiteral("auto_palette"),
        QStringLiteral("negative_auto"),
        QStringLiteral("manual"),
    };
}

QString line_color_mode_display_name(const QString& mode_id) {
    const QString normalized = normalized_line_color_mode_id(mode_id);
    if (normalized == QStringLiteral("manual")) {
        return yodau_ui::tr("manual color");
    }
    if (normalized == QStringLiteral("negative_auto")) {
        return yodau_ui::tr("negative auto");
    }
    return yodau_ui::tr("auto palette");
}

QColor random_manual_line_color() {
    const int hue = QRandomGenerator::global()->bounded(360);
    const int saturation = 165 + QRandomGenerator::global()->bounded(60);
    const int value = 210 + QRandomGenerator::global()->bounded(36);
    return QColor::fromHsv(
        hue, std::clamp(saturation, 0, 255), std::clamp(value, 0, 255)
    );
}

QColor auto_palette_line_color(const int line_index, const int line_count) {
    const int clamped_count = std::max(1, line_count);
    const int clamped_index = std::clamp(line_index, 0, clamped_count - 1);
    const double ratio = static_cast<double>(clamped_index)
        / static_cast<double>(clamped_count);
    const int hue
        = static_cast<int>(std::lround(std::fmod(22.0 + ratio * 330.0, 360.0)));
    const int saturation = clamped_count <= 2 ? 150 : 178;
    const int value = clamped_count >= 7 ? 228 : 238;
    return QColor::fromHsv(hue, saturation, value);
}

QColor softened_negative_line_color(const QColor& sampled_color) {
    const QColor base = sampled_color.isValid()
        ? sampled_color
        : QColor(QStringLiteral("#456b88"));
    QColor inverted(255 - base.red(), 255 - base.green(), 255 - base.blue());
    QColor softened(
        static_cast<int>(std::lround(inverted.red() * 0.72 + 255.0 * 0.28)),
        static_cast<int>(std::lround(inverted.green() * 0.72 + 255.0 * 0.28)),
        static_cast<int>(std::lround(inverted.blue() * 0.72 + 255.0 * 0.28))
    );
    softened.setAlpha(235);
    return softened;
}

QString default_line_parameter_mode_id() { return QStringLiteral("direct"); }

QStringList line_parameter_mode_ids() {
    return {
        QStringLiteral("direct"),
        QStringLiteral("instrument"),
    };
}

QString line_parameter_mode_display_name(const QString& mode_id) {
    const QString normalized = normalized_line_parameter_mode_id(mode_id);
    if (normalized == QStringLiteral("instrument")) {
        return yodau_ui::tr("string vocabulary");
    }

    return yodau_ui::tr("direct terms");
}

QString line_width_label_text(const QString& mode_id) {
    if (normalized_line_parameter_mode_id(mode_id)
        == QStringLiteral("instrument")) {
        return yodau_ui::tr("string gauge");
    }

    return yodau_ui::tr("line thickness");
}

QString line_length_label_text(const QString& mode_id) {
    if (normalized_line_parameter_mode_id(mode_id)
        == QStringLiteral("instrument")) {
        return yodau_ui::tr("resonance span");
    }

    return yodau_ui::tr("effective span");
}

QString line_response_label_text(const QString& mode_id) {
    if (normalized_line_parameter_mode_id(mode_id)
        == QStringLiteral("instrument")) {
        return yodau_ui::tr("tension / damping");
    }

    return yodau_ui::tr("response / damping");
}

QString line_parameter_mode_hint_text(const QString& mode_id) {
    if (normalized_line_parameter_mode_id(mode_id)
        == QStringLiteral("instrument")) {
        return yodau_ui::tr(
            "String vocabulary is a naming layer for now; note, chord, and "
            "pitch physics are still future work."
        );
    }

    return yodau_ui::tr(
        "Effective span is not the literal line length; it shapes how far the "
        "interaction travels."
    );
}

QStringList suggested_line_width_texts() {
    return {
        QStringLiteral("thin"),         QStringLiteral("medium"),
        QStringLiteral("thick"),        QStringLiteral("string_light"),
        QStringLiteral("string_heavy"),
    };
}

qreal line_width_visual_value(const QString& width_text) {
    const QString normalized = normalized_line_width_text(width_text);

    if (normalized == QStringLiteral("thin")) {
        return 2.0;
    }
    if (normalized == QStringLiteral("medium")) {
        return 3.0;
    }
    if (normalized == QStringLiteral("thick")) {
        return 5.0;
    }
    if (normalized == QStringLiteral("string_light")) {
        return 3.5;
    }
    if (normalized == QStringLiteral("string_heavy")) {
        return 6.5;
    }

    bool ok = false;
    const double numeric_width = normalized.toDouble(&ok);
    if (ok && numeric_width > 0.0) {
        return std::clamp(numeric_width, 1.0, 12.0);
    }

    return 3.0;
}

QString default_line_length_text() { return QStringLiteral("medium"); }

QStringList suggested_line_length_texts() {
    return {
        QStringLiteral("short"),
        QStringLiteral("medium"),
        QStringLiteral("long"),
    };
}

QString default_line_response_text() { return QStringLiteral("balanced"); }

QStringList suggested_line_response_texts() {
    return {
        QStringLiteral("dry"),
        QStringLiteral("balanced"),
        QStringLiteral("resonant"),
    };
}

QString line_option_label(const QString& id) {
    // IDs and free-form numeric values remain in the persisted profile.
    return yodau_ui::tr(id.toUtf8().constData());
}

QString line_profile_summary_text(
    const QString& width_text, const QString& length_text,
    const QString& response_text, const QString& parameter_mode_id
) {
    const QString normalized_mode
        = normalized_line_parameter_mode_id(parameter_mode_id);

    if (normalized_mode == QStringLiteral("instrument")) {
        return yodau_ui::tr("gauge=%1 span=%2 tension=%3")
            .arg(line_option_label(normalized_line_width_text(width_text)))
            .arg(line_option_label(normalized_line_length_text(length_text)))
            .arg(
                line_option_label(normalized_line_response_text(response_text))
            );
    }

    return yodau_ui::tr("width=%1 length=%2 response=%3")
        .arg(line_option_label(normalized_line_width_text(width_text)))
        .arg(line_option_label(normalized_line_length_text(length_text)))
        .arg(line_option_label(normalized_line_response_text(response_text)));
}
