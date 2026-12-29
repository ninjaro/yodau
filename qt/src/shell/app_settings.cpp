#include "shell/app_settings.hpp"
#include "shell/str_label.hpp"

#include "analysis/processing_algorithm_catalog.hpp"

#include <algorithm>

namespace {
int clamp_fps(const int fps, const int fallback) {
    return std::clamp(fps > 0 ? fps : fallback, 1, 120);
}

int clamp_pixels(const int pixels) {
    return std::clamp(
        pixels > 0 ? pixels : default_manual_processing_pixels(), 16 * 16,
        7680 * 4320
    );
}

QString pixel_text(const int pixels) {
    if (pixels >= 1000 * 1000) {
        return yodau_ui::tr("%1M px").arg(
            QString::number(
                static_cast<double>(pixels) / 1000.0 / 1000.0, 'f', 2
            )
        );
    }

    if (pixels >= 1000) {
        return yodau_ui::tr("%1k px").arg(
            QString::number(static_cast<double>(pixels) / 1000.0, 'f', 0)
        );
    }

    return yodau_ui::tr("%1 px").arg(pixels);
}
} // namespace

QString default_movement_display_mode_id() { return QStringLiteral("auto"); }

QStringList movement_display_mode_ids() {
    return {
        QStringLiteral("auto"),     QStringLiteral("bubbles"),
        QStringLiteral("contours"), QStringLiteral("vectors"),
        QStringLiteral("tracks"),   QStringLiteral("tripwire_waves"),
        QStringLiteral("off"),
    };
}

QString movement_display_mode_display_name(const QString& mode_id) {
    const QString normalized = normalized_movement_display_mode_id(mode_id);
    if (normalized == QStringLiteral("bubbles")) {
        return yodau_ui::tr("bubbles");
    }
    if (normalized == QStringLiteral("contours")) {
        return yodau_ui::tr("contours");
    }
    if (normalized == QStringLiteral("vectors")) {
        return yodau_ui::tr("vectors");
    }
    if (normalized == QStringLiteral("tracks")) {
        return yodau_ui::tr("tracks");
    }
    if (normalized == QStringLiteral("tripwire_waves")) {
        return yodau_ui::tr("tripwire waves");
    }
    if (normalized == QStringLiteral("off")) {
        return yodau_ui::tr("off");
    }
    return yodau_ui::tr("auto");
}

bool movement_display_enabled(const QString& mode_id) {
    return normalized_movement_display_mode_id(mode_id)
        != QStringLiteral("off");
}

QString default_operator_profile_id() { return QStringLiteral("balanced"); }

QStringList operator_profile_ids(const bool include_custom) {
    QStringList ids {
        QStringLiteral("simple"),
        QStringLiteral("balanced"),
        QStringLiteral("debug_heavy"),
    };

    if (include_custom) {
        ids.push_back(QStringLiteral("custom"));
    }

    return ids;
}

QString operator_profile_display_name(const QString& profile_id) {
    const QString normalized = normalized_operator_profile_id(profile_id);

    if (normalized == QStringLiteral("simple")) {
        return yodau_ui::tr("simple");
    }
    if (normalized == QStringLiteral("debug_heavy")) {
        return yodau_ui::tr("debug-heavy");
    }
    if (normalized == QStringLiteral("custom")) {
        return yodau_ui::tr("custom");
    }

    return yodau_ui::tr("balanced");
}

stream_settings apply_operator_profile(
    stream_settings settings_value, const QString& profile_id
) {
    const QString profile = normalized_operator_profile_id(profile_id);

    settings_value.algorithm_id
        = normalized_app_algorithm_id(settings_value.algorithm_id);

    if (profile == QStringLiteral("custom")) {
        settings_value.algorithm_preset = normalized_algorithm_preset_id(
            settings_value.algorithm_id, settings_value.algorithm_preset
        );
        settings_value.movement_display_mode
            = normalized_movement_display_mode_id(
                settings_value.movement_display_mode
            );
        settings_value.algorithm_overlay_enabled
            = movement_display_enabled(settings_value.movement_display_mode);
        return settings_value;
    }

    const auto presets = yodau::core::processing_algorithm_preset_ids(
        settings_value.algorithm_id.toStdString()
    );
    if (!presets.empty()) {
        const auto preset = profile == QStringLiteral("simple")
            ? presets.front()
            : profile == QStringLiteral("debug_heavy")
            ? presets.back()
            : yodau::core::processing_algorithm_default_preset_id(
                  settings_value.algorithm_id.toStdString()
              );
        settings_value.algorithm_preset = QString::fromStdString(preset);
    }
    settings_value.movement_display_mode = profile == QStringLiteral("simple")
        ? QStringLiteral("off")
        : default_movement_display_mode_id();
    settings_value.algorithm_overlay_enabled
        = movement_display_enabled(settings_value.movement_display_mode);
    return settings_value;
}

QString inferred_operator_profile_id(const stream_settings& settings_value) {
    stream_settings normalized = settings_value;
    normalized.algorithm_id
        = normalized_app_algorithm_id(normalized.algorithm_id);
    normalized.algorithm_preset = normalized_algorithm_preset_id(
        normalized.algorithm_id, normalized.algorithm_preset
    );
    normalized.movement_display_mode
        = normalized_movement_display_mode_id(normalized.movement_display_mode);
    normalized.algorithm_overlay_enabled
        = movement_display_enabled(normalized.movement_display_mode);

    for (const QString& candidate : operator_profile_ids()) {
        const stream_settings applied
            = apply_operator_profile(normalized, candidate);
        if (applied.algorithm_preset == normalized.algorithm_preset
            && applied.movement_display_mode
                == normalized.movement_display_mode) {
            return candidate;
        }
    }

    return QStringLiteral("custom");
}

QString operator_profile_summary_text(const stream_settings& settings_value) {
    const QString algorithm
        = normalized_app_algorithm_id(settings_value.algorithm_id);
    const QString profile_id = inferred_operator_profile_id(settings_value);

    if (profile_id == QStringLiteral("custom")) {
        return yodau_ui::tr(
                   "custom keeps a manual preset and movement display for %1."
        )
            .arg(app_algorithm_display_name(algorithm));
    }

    stream_settings input;
    input.algorithm_id = algorithm;
    const stream_settings applied = apply_operator_profile(input, profile_id);
    const QString preset_name
        = algorithm_preset_display_name(algorithm, applied.algorithm_preset);
    const QString overlay_text = yodau_ui::tr("movement display %1")
                                     .arg(movement_display_mode_display_name(
                                         applied.movement_display_mode
                                     ));

    return yodau_ui::tr("%1 maps %2 to %3 with %4.")
        .arg(operator_profile_display_name(profile_id))
        .arg(app_algorithm_display_name(algorithm))
        .arg(preset_name)
        .arg(overlay_text);
}

int default_manual_display_fps() { return 24; }

int default_manual_core_fps() { return 12; }

int default_manual_processing_pixels() { return 1280 * 720; }

QString
stream_processing_policy_summary_text(const stream_settings& settings_value) {
    if (!settings_value.manual_processing_policy_enabled) {
        return yodau_ui::tr(
            "auto calibration picks display fps, core fps, and processing "
            "pixels for this stream."
        );
    }

    return yodau_ui::tr(
               "manual caps display to %1 fps, core processing to %2 fps, and "
               "processing input to %3."
    )
        .arg(clamp_fps(
            settings_value.manual_display_fps, default_manual_display_fps()
        ))
        .arg(
            clamp_fps(settings_value.manual_core_fps, default_manual_core_fps())
        )
        .arg(pixel_text(clamp_pixels(settings_value.manual_processing_pixels)));
}

QString stream_runtime_metrics_text(const stream_runtime_metrics& metrics) {
    const QString input_fps = metrics.input_fps > 0.0
        ? QString::number(metrics.input_fps, 'f', 1)
        : QStringLiteral("--");
    const QString core_fps = metrics.core_fps > 0.0
        ? QString::number(metrics.core_fps, 'f', 1)
        : QStringLiteral("--");
    const QString mode = metrics.manual_policy_active ? yodau_ui::tr("manual")
                                                      : yodau_ui::tr("auto");
    const QString display_target = metrics.effective_display_fps > 0
        ? QString::number(metrics.effective_display_fps)
        : QStringLiteral("--");
    const QString core_target = metrics.effective_core_fps > 0
        ? QString::number(metrics.effective_core_fps)
        : QStringLiteral("--");

    QString processed_size = QStringLiteral("--");
    if (metrics.processed_width > 0 && metrics.processed_height > 0) {
        processed_size = QStringLiteral("%1x%2")
                             .arg(metrics.processed_width)
                             .arg(metrics.processed_height);
    } else if (metrics.effective_processing_pixels > 0) {
        processed_size = pixel_text(metrics.effective_processing_pixels);
    }

    QString text = yodau_ui::tr("video %1 fps | core %2 fps\n%3 %4/%5 fps | %6")
                       .arg(input_fps)
                       .arg(core_fps)
                       .arg(mode)
                       .arg(display_target)
                       .arg(core_target)
                       .arg(processed_size);
    if (!metrics.processing_summary.trimmed().isEmpty()) {
        text
            += QStringLiteral("\n%1").arg(metrics.processing_summary.trimmed());
    }
    return text;
}
