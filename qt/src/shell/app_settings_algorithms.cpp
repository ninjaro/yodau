#include "shell/app_settings.hpp"
#include "shell/str_label.hpp"

#include "analysis/processing_algorithm_catalog.hpp"
#include "analysis/processing_algorithm_ids.hpp"
#include "analysis/processing_runtime.hpp"

#include <string>
#include <vector>

namespace {
QStringList to_string_list(const std::vector<std::string>& values) {
    QStringList list;
    list.reserve(static_cast<qsizetype>(values.size()));

    for (const std::string& value : values) {
        list.push_back(QString::fromStdString(value));
    }

    return list;
}

bool matches_id(const QString& algorithm, const char* algorithm_id) {
    return algorithm == QString::fromLatin1(algorithm_id);
}
} // namespace

namespace algorithm_ids = yodau::core::processing_algorithm_ids;

QString default_app_algorithm_id() {
    return QString::fromStdString(
        yodau::core::normalized_processing_algorithm_id(
            algorithm_ids::motion_baseline
        )
    );
}

QStringList app_algorithm_ids() {
    return to_string_list(
        yodau::core::processing_runtime::available_algorithm_ids()
    );
}

QString app_algorithm_display_name(const QString& algorithm_id) {
    return yodau_ui::tr(
        yodau::core::processing_algorithm_display_name(
            algorithm_id.toStdString()
        )
            .c_str()
    );
}

QString default_algorithm_preset_id(const QString& algorithm_id) {
    return QString::fromStdString(
        yodau::core::processing_algorithm_default_preset_id(
            algorithm_id.toStdString()
        )
    );
}

QStringList algorithm_preset_ids(const QString& algorithm_id) {
    return to_string_list(
        yodau::core::processing_algorithm_preset_ids(algorithm_id.toStdString())
    );
}

QString algorithm_preset_display_name(
    const QString& algorithm_id, const QString& preset_id
) {
    return yodau_ui::tr(
        yodau::core::processing_algorithm_preset_display_name(
            algorithm_id.toStdString(), preset_id.toStdString()
        )
            .c_str()
    );
}

QString normalized_algorithm_preset_id(
    const QString& algorithm_id, const QString& preset_id
) {
    return QString::fromStdString(
        yodau::core::normalized_processing_algorithm_preset_id(
            algorithm_id.toStdString(), preset_id.toStdString()
        )
    );
}

QString algorithm_summary_text(
    const QString& algorithm_id, const QString& preset_id,
    const QString& movement_display_mode
) {
    const QString algorithm = normalized_app_algorithm_id(algorithm_id);
    const QString algorithm_name = app_algorithm_display_name(algorithm_id);
    const QString preset_name
        = algorithm_preset_display_name(algorithm_id, preset_id);
    const QString display_name
        = movement_display_mode_display_name(movement_display_mode);
    const QString overlay_text
        = yodau_ui::tr("movement display=%1").arg(display_name);

    if (matches_id(algorithm, algorithm_ids::spot_grid)) {
        return yodau_ui::tr(
                   "%1 uses point-style motion regions with a %2 preset; %3."
        )
            .arg(algorithm_name)
            .arg(preset_name)
            .arg(overlay_text);
    }

    if (matches_id(algorithm, algorithm_ids::hybrid_auto)) {
        return yodau_ui::tr(
                   "%1 adapts between low-cost, tripwire, tracking, and "
                   "contour-heavy modes with a %2 preset; %3."
        )
            .arg(algorithm_name)
            .arg(preset_name)
            .arg(overlay_text);
    }

    if (matches_id(algorithm, algorithm_ids::contour_mask)) {
        return yodau_ui::tr(
                   "%1 emphasizes contours and masks with a %2 preset; %3."
        )
            .arg(algorithm_name)
            .arg(preset_name)
            .arg(overlay_text);
    }

    if (matches_id(algorithm, algorithm_ids::centroid_track)) {
        return yodau_ui::tr(
                   "%1 follows motion centers into short tracks with a %2 "
                   "preset; %3."
        )
            .arg(algorithm_name)
            .arg(preset_name)
            .arg(overlay_text);
    }

    return yodau_ui::tr(
               "%1 keeps the baseline motion path with a %2 preset; %3."
    )
        .arg(algorithm_name)
        .arg(preset_name)
        .arg(overlay_text);
}

QString algorithm_badge_text(
    const QString& algorithm_id, const QString& preset_id,
    const bool overlay_enabled
) {
    stream_settings settings;
    settings.algorithm_id = algorithm_id;
    settings.algorithm_preset = preset_id;
    settings.movement_display_mode = overlay_enabled
        ? default_movement_display_mode_id()
        : QStringLiteral("off");
    settings.algorithm_overlay_enabled = overlay_enabled;

    const QString algorithm
        = normalized_app_algorithm_id(settings.algorithm_id);
    const QString profile_id = inferred_operator_profile_id(settings);
    QString short_algorithm = QStringLiteral("MB");
    if (matches_id(algorithm, algorithm_ids::spot_grid)) {
        short_algorithm = QStringLiteral("SG");
    } else if (matches_id(algorithm, algorithm_ids::hybrid_auto)) {
        short_algorithm = QStringLiteral("HA");
    } else if (matches_id(algorithm, algorithm_ids::centroid_track)) {
        short_algorithm = QStringLiteral("CT");
    } else if (matches_id(algorithm, algorithm_ids::contour_mask)) {
        short_algorithm = QStringLiteral("CM");
    }

    return QStringLiteral("%1 %2")
        .arg(short_algorithm)
        .arg(operator_profile_display_name(profile_id));
}

QColor algorithm_badge_color(const QString& algorithm_id) {
    const QString normalized = normalized_app_algorithm_id(algorithm_id);

    if (matches_id(normalized, algorithm_ids::spot_grid)) {
        return { QStringLiteral("#2a9d8f") };
    }
    if (matches_id(normalized, algorithm_ids::hybrid_auto)) {
        return { QStringLiteral("#9c6644") };
    }
    if (matches_id(normalized, algorithm_ids::contour_mask)) {
        return { QStringLiteral("#e76f51") };
    }
    if (matches_id(normalized, algorithm_ids::centroid_track)) {
        return { QStringLiteral("#7f5539") };
    }

    return { QStringLiteral("#577590") };
}

QString normalized_app_algorithm_id(const QString& algorithm_id) {
    return QString::fromStdString(
        yodau::core::normalized_processing_algorithm_id(
            algorithm_id.toStdString()
        )
    );
}
