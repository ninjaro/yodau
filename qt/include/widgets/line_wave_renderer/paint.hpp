#ifndef YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PAINT_HPP
#define YODAU_APP_WIDGETS_LINE_WAVE_RENDERER_PAINT_HPP

#include "widgets/line_wave_renderer/pulse.hpp"

#include <QColor>
#include <QSize>

class QPainter;

namespace line_wave_renderer {

QPointF to_px(const QPointF& pos_pct, const QSize& target_size);

/// Draws the wave in device coordinates. Returns false if no wave is visible.
/// The caller owns the painter and must restore its pen if needed. Display
/// gain affects this draw only.
bool draw(
    QPainter& painter, const path_geometry& geometry,
    const QVector<pulse>& pulses, const QSize& target_size,
    const QColor& line_color, const QString& width_text,
    const QString& length_text, const QString& response_text,
    const qint64 now_ms, const double display_gain = 1.0
);

} // namespace line_wave_renderer

#endif
