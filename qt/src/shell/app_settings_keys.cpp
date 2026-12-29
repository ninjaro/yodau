#include "shell/app_settings.hpp"

namespace {
QString normalized_key(QString text) {
    text = text.trimmed().toLower();
    text.replace(' ', '_');
    text.replace('-', '_');
    return text;
}
} // namespace

QString normalized_movement_display_mode_id(const QString& mode_id) {
    const QString normalized = normalized_key(mode_id);
    if (normalized.isEmpty() || normalized == QStringLiteral("auto")) {
        return QStringLiteral("auto");
    }
    if (normalized == QStringLiteral("bubble")
        || normalized == QStringLiteral("bubbles")
        || normalized == QStringLiteral("points")) {
        return QStringLiteral("bubbles");
    }
    if (normalized == QStringLiteral("contour")
        || normalized == QStringLiteral("contours")
        || normalized == QStringLiteral("mask")
        || normalized == QStringLiteral("masks")) {
        return QStringLiteral("contours");
    }
    if (normalized == QStringLiteral("vector")
        || normalized == QStringLiteral("vectors")
        || normalized == QStringLiteral("arrows")
        || normalized == QStringLiteral("arrow_vectors")) {
        return QStringLiteral("vectors");
    }
    if (normalized == QStringLiteral("track")
        || normalized == QStringLiteral("tracks")
        || normalized == QStringLiteral("trails")) {
        return QStringLiteral("tracks");
    }
    if (normalized == QStringLiteral("waves")
        || normalized == QStringLiteral("tripwire_wave")
        || normalized == QStringLiteral("tripwire_waves")) {
        return QStringLiteral("tripwire_waves");
    }
    if (normalized == QStringLiteral("none")
        || normalized == QStringLiteral("hidden")
        || normalized == QStringLiteral("off")) {
        return QStringLiteral("off");
    }
    return default_movement_display_mode_id();
}

QString normalized_operator_profile_id(const QString& profile_id) {
    const QString normalized = normalized_key(profile_id);

    if (normalized.isEmpty() || normalized == QStringLiteral("default")
        || normalized == QStringLiteral("balanced")) {
        return QStringLiteral("balanced");
    }

    if (normalized == QStringLiteral("simple")
        || normalized == QStringLiteral("basic")) {
        return QStringLiteral("simple");
    }

    if (normalized == QStringLiteral("debug")
        || normalized == QStringLiteral("debug_heavy")
        || normalized == QStringLiteral("debugheavy")) {
        return QStringLiteral("debug_heavy");
    }

    if (normalized == QStringLiteral("custom")
        || normalized == QStringLiteral("manual")
        || normalized == QStringLiteral("mixed")) {
        return QStringLiteral("custom");
    }

    return default_operator_profile_id();
}

QString normalized_line_color_mode_id(const QString& mode_id) {
    const QString normalized = normalized_key(mode_id);

    if (normalized == QStringLiteral("manual")
        || normalized == QStringLiteral("fixed")
        || normalized == QStringLiteral("random")) {
        return QStringLiteral("manual");
    }
    if (normalized == QStringLiteral("negative_auto")
        || normalized == QStringLiteral("negative")
        || normalized == QStringLiteral("invert")
        || normalized == QStringLiteral("inverse")) {
        return QStringLiteral("negative_auto");
    }

    return QStringLiteral("auto_palette");
}

QString normalized_line_parameter_mode_id(const QString& mode_id) {
    const QString normalized = normalized_key(mode_id);

    if (normalized == QStringLiteral("instrument")
        || normalized == QStringLiteral("string")
        || normalized == QStringLiteral("strings")
        || normalized == QStringLiteral("musical")
        || normalized == QStringLiteral("music")) {
        return QStringLiteral("instrument");
    }

    return QStringLiteral("direct");
}

QString normalized_line_width_text(const QString& width_text) {
    const QString normalized = normalized_key(width_text);

    if (normalized.isEmpty() || normalized == QStringLiteral("default")
        || normalized == QStringLiteral("normal")
        || normalized == QStringLiteral("medium")) {
        return QStringLiteral("medium");
    }

    if (normalized == QStringLiteral("thin")
        || normalized == QStringLiteral("narrow")) {
        return QStringLiteral("thin");
    }

    if (normalized == QStringLiteral("thick")
        || normalized == QStringLiteral("wide")) {
        return QStringLiteral("thick");
    }

    if (normalized == QStringLiteral("string_light")
        || normalized == QStringLiteral("light")) {
        return QStringLiteral("string_light");
    }

    if (normalized == QStringLiteral("string_heavy")
        || normalized == QStringLiteral("heavy")) {
        return QStringLiteral("string_heavy");
    }

    bool ok = false;
    const double numeric_width = normalized.toDouble(&ok);
    if (ok && numeric_width > 0.0) {
        return QString::number(numeric_width, 'f', 1);
    }

    return QStringLiteral("medium");
}

QString normalized_line_length_text(const QString& length_text) {
    const QString normalized = normalized_key(length_text);

    if (normalized.isEmpty() || normalized == QStringLiteral("default")
        || normalized == QStringLiteral("normal")
        || normalized == QStringLiteral("medium")
        || normalized == QStringLiteral("balanced")) {
        return QStringLiteral("medium");
    }

    if (normalized == QStringLiteral("short")
        || normalized == QStringLiteral("compact")
        || normalized == QStringLiteral("tight")) {
        return QStringLiteral("short");
    }

    if (normalized == QStringLiteral("long")
        || normalized == QStringLiteral("extended")
        || normalized == QStringLiteral("drone")) {
        return QStringLiteral("long");
    }

    bool ok = false;
    const double numeric_length = normalized.toDouble(&ok);
    if (ok && numeric_length > 0.0) {
        return QString::number(numeric_length, 'f', 1);
    }

    return QStringLiteral("medium");
}

QString normalized_line_response_text(const QString& response_text) {
    const QString normalized = normalized_key(response_text);

    if (normalized.isEmpty() || normalized == QStringLiteral("default")
        || normalized == QStringLiteral("normal")
        || normalized == QStringLiteral("balanced")) {
        return QStringLiteral("balanced");
    }

    if (normalized == QStringLiteral("dry")
        || normalized == QStringLiteral("muted")
        || normalized == QStringLiteral("tight")) {
        return QStringLiteral("dry");
    }

    if (normalized == QStringLiteral("resonant")
        || normalized == QStringLiteral("ringing")
        || normalized == QStringLiteral("sustain")
        || normalized == QStringLiteral("sustained")) {
        return QStringLiteral("resonant");
    }

    bool ok = false;
    const double numeric_response = normalized.toDouble(&ok);
    if (ok && numeric_response > 0.0) {
        return QString::number(numeric_response, 'f', 1);
    }

    return QStringLiteral("balanced");
}
