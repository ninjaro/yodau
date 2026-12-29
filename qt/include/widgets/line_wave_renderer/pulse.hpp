#ifndef YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PULSE_HPP
#define YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PULSE_HPP

#include "widgets/line_wave_renderer/path.hpp"

#include <QHash>
#include <QString>
#include <QVector>

namespace line_wave_renderer {

constexpr int animation_interval_ms = 16;
constexpr qint64 pulse_ttl_ms = 2400;
constexpr qint64 merge_window_ms = 120;
constexpr double joint_transfer = 0.72;

/// Travel and displacement signs describe independent directions. Age uses
/// the same millisecond clock as start_ms.
struct pulse {
    int source_segment_index { -1 };
    qint64 start_ms { 0 };
    double origin_path_pos { 0.0 };
    double amplitude { 0.0 };
    double speed { 0.0 };
    double spread { 0.0 };
    double frequency_hz { 0.0 };
    double damping_per_s { 0.0 };
    int travel_sign { 1 };
    int displacement_sign { 1 };
};

/// Dimensionless gain factors derived from the line profile.
struct visual_style {
    double amplitude_k { 1.0 };
    double speed_k { 1.0 };
    double spread_k { 1.0 };
    double frequency_k { 1.0 };
    double damping_k { 1.0 };
    double glow_width_k { 1.0 };
};

double clamp_unit(const double value);

double normalized_numeric_value(const QString& text);

double line_length_scale(const QString& length_text);

double line_response_scale(const QString& response_text);

visual_style style_for_line(
    const QString& width_text, const QString& length_text,
    const QString& response_text
);

/// Signed pixel offset at a path sample, excluding future and expired pulses.
double displacement_px(
    const path_geometry& geometry, const int segment_index,
    const double sample_path_pos, const qint64 now_ms,
    const QVector<pulse>& pulses
);

void add_pulses(
    QVector<pulse>& pulses, const hit_projection& projection,
    const qint64 now_ms, const double strength, const QString& direction,
    const double speed, const QString& width_text, const QString& length_text,
    const QString& response_text
);

/// Retires expired pulses using the same clock as insertion.
void prune(QHash<QString, QVector<pulse>>& waves, const qint64 now_ms);

} // namespace line_wave_renderer

#endif
