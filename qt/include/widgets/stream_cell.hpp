#ifndef YODAU_APP_WIDGETS_STREAM_CELL_HPP
#define YODAU_APP_WIDGETS_STREAM_CELL_HPP

#include "shell/app_log.hpp"
#include "shell/app_settings.hpp"
#include "widgets/line_edit_interaction.hpp"
#include "widgets/line_wave_renderer.hpp"
#include "widgets/processing_overlay.hpp"

#include <QCamera>
#include <QCameraDevice>
#include <QColor>
#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QTimer>
#include <QVector>
#include <QVideoFrame>
#include <QVideoSink>
#include <QWidget>

#include <optional>
#include <vector>

class QLabel;
class QAction;

namespace shared_ui::qt {
class action_group;
}
class QEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QWheelEvent;
class QResizeEvent;
class file_transport;

struct hit_info {
    QPointF pos_pct;
    QDateTime ts;
    double strength { 1.0 };
};

class stream_cell final : public QWidget {
    Q_OBJECT

public:
    struct line_instance {
        QString template_name;
        QColor color { Qt::red };
        QString color_mode_id { default_line_color_mode_id() };
        bool enabled { true };
        bool closed { false };
        QString width_text { default_line_width_text() };
        QString length_text { default_line_length_text() };
        QString response_text { default_line_response_text() };
        int selected_visible_index { -1 };
        std::vector<QPointF> pts_pct;
    };

    explicit stream_cell(const QString& name, QWidget* parent = nullptr);

    [[nodiscard]] const QString& get_name() const;
    [[nodiscard]] bool is_active() const;

    [[nodiscard]] std::vector<QPointF> draft_points_pct() const;
    [[nodiscard]] bool draft_closed() const;
    [[nodiscard]] QString draft_name() const;
    [[nodiscard]] QColor draft_color() const;
    [[nodiscard]] bool is_drawing_enabled() const;
    [[nodiscard]] bool has_line_edit_preview() const;
    [[nodiscard]] bool application_active() const;
    [[nodiscard]] QString source_status() const;
    [[nodiscard]] QString line_edit_preview_name() const;
    [[nodiscard]] double source_frame_aspect() const noexcept;
    [[nodiscard]] double effective_display_aspect() const noexcept;
    [[nodiscard]] int quarter_turns() const noexcept;
    [[nodiscard]] bool keeps_frame_aspect_ratio() const noexcept;
    [[nodiscard]] bool has_manual_short_side() const noexcept;
    [[nodiscard]] double manual_short_side() const noexcept;

    [[nodiscard]] bool is_draft_preview() const;
    [[nodiscard]] stream_settings current_stream_settings() const;
    [[nodiscard]] stream_runtime_metrics current_runtime_metrics() const;
    [[nodiscard]] app_log_mode current_log_mode() const;

    void set_active(bool val);
    void set_drawing_enabled(bool on);
    void set_stream_settings(const stream_settings& settings_value);
    void set_runtime_metrics(const stream_runtime_metrics& metrics);
    void set_log_mode(app_log_mode mode);

    void set_draft_params(
        const QString& name, const QColor& color, bool closed,
        const QString& color_mode_id = default_line_color_mode_id(),
        const QString& width_text = default_line_width_text(),
        const QString& length_text = default_line_length_text(),
        const QString& response_text = default_line_response_text()
    );
    void set_draft_points_pct(const std::vector<QPointF>& pts);
    void clear_draft();

    void set_persistent_lines(const std::vector<line_instance>& lines);
    void add_persistent_line(const line_instance& line);
    void clear_persistent_lines();

    void set_draft_preview(bool on);
    void set_line_edit_preview(const std::optional<line_instance>& line_value);
    void
    set_line_edit_source_line(const std::optional<line_instance>& line_value);
    void set_labels_enabled(bool on);

    void set_source(const QUrl& source);
    void set_loop(bool on);
    void set_camera_id(const QByteArray& id);
    void set_application_active(bool active);
    void set_quarter_turns(int turns);
    void set_keep_frame_aspect_ratio(bool keep);
    void set_fixed_size_controls_visible(bool visible);
    void initialize_manual_short_side(double short_side);

    struct event_instance {
        QPointF pos_pct;
        QColor color;
        QDateTime ts;
    };

    using processing_overlay_kind = ::processing_overlay_kind;
    using processing_overlay_instance = ::processing_overlay_instance;

    void add_event(const QPointF& pos_pct, const QColor& color);
    void
    set_processing_overlays(std::vector<processing_overlay_instance> overlays);
    void set_repaint_interval_ms(int ms);
    void highlight_line(const QString& line_name);

    void highlight_line_at(
        const QString& line_name, const QPointF& pos_pct, double strength = 1.0,
        const QString& direction = QString(), double speed = 1.0
    );

signals:
    void request_close(const QString& name);
    void request_focus(const QString& name);
    void frame_ready(const QString& stream_name, const QImage& image);
    void line_edit_point_selected(int visible_index);
    void line_edit_shape_drag_requested(QPointF delta_pct);
    void line_edit_point_move_requested(int visible_index, QPointF point_pct);
    void line_edit_point_split_requested(int visible_index);
    void line_edit_segment_insert_requested(
        int visible_segment_index, QPointF point_pct
    );
    void line_edit_point_delete_requested(int visible_index);
    void line_edit_shape_rotate_requested(
        double delta_degrees, int visible_pivot_index
    );
    void line_edit_change_started();
    void line_edit_change_finished();
    void line_edit_undo_requested();
    void line_edit_redo_requested();
    void line_edit_revert_requested();
    void source_frame_aspect_changed(double aspect);
    void layout_geometry_changed();

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    /// Canonical frame percentages, before display rotation or fitting.
    [[nodiscard]] static QPointF clamp_pct(QPointF point_pct);
    [[nodiscard]] static QColor color_with_alpha(QColor color, int alpha);
    [[nodiscard]] static QColor
    contrasting_text_color(const QColor& background);
    [[nodiscard]] static QColor line_color_for(
        const line_instance& line_value, int line_index, int line_count,
        const QImage& frame
    );
    [[nodiscard]] static QColor draft_color_for(
        const QString& color_mode_id, const QColor& color,
        const std::vector<QPointF>& pts_pct, const QImage& frame,
        int line_index, int line_count
    );
    [[nodiscard]] static int
    enabled_line_count(const std::vector<line_instance>& lines);

    static constexpr double manual_minimum = 96.0;
    static constexpr double manual_step = 16.0;
    void build_resize_handle();
    void update_resize_handle();
    void place_resize_handle();
    [[nodiscard]] bool resize_enabled() const;
    void begin_resize(const QPointF& global_pos);
    void update_resize(const QPointF& global_pos);
    void end_resize(bool commit);
    void set_manual_size(double short_side);
    void build_ui();
    void update_icon();
    void update_accessible_description();

    void draw_poly_with_points(
        QPainter& p, const std::vector<QPointF>& pts_pct, const QColor& color,
        bool closed, Qt::PenStyle style, qreal width, bool draw_points = true
    ) const;

    void draw_persistent(QPainter& p) const;
    void draw_draft(QPainter& p) const;
    void draw_line_edit_preview(QPainter& p) const;
    void draw_hover_point(QPainter& p) const;
    void draw_hover_coords(QPainter& p) const;
    void draw_preview_segment(QPainter& p) const;
    [[nodiscard]] QRect draw_stream_labels(QPainter& p) const;
    void draw_runtime_metrics(QPainter& p, const QRect& badges) const;
    void update_line_edit_cursor(const QPointF& pos_px);

    [[nodiscard]] QPointF label_pos_px(const line_instance& l) const;

    struct line_edit_segment_hit_info {
        int visible_segment_index { -1 };
        QPointF point_pct;
    };

    [[nodiscard]] QPointF to_pct(const QPointF& pos_px) const;
    [[nodiscard]] QPointF to_px(const QPointF& pos_pct) const;
    [[nodiscard]] std::optional<int>
    line_edit_vertex_at(const QPointF& pos_px) const;
    [[nodiscard]] std::optional<line_edit_segment_hit_info>
    line_edit_segment_hit(const QPointF& pos_px) const;
    void reset_line_edit_drag_state();
    void sync_mouse_tracking();
    void draw_processing_overlays(QPainter& p) const;
    void draw_events(QPainter& p);

    [[nodiscard]] static double segment_impact_k(
        const QPointF& a_pct, const QPointF& b_pct,
        const QVector<hit_info>& hit_points, double falloff_pct, double ktime
    );
    void draw_wave_overlay(
        QPainter& p, const line_instance& line_value, const QColor& line_color
    ) const;
    void add_line_wave(
        const QString& line_name, const QPointF& pos_pct, double strength,
        const QString& direction, double speed
    );
    void prune_line_waves(qint64 now_ms);
    void update_animation_timer();
    void start_camera_if_permitted();
    void start_camera();
    void update_display_controls();
    [[nodiscard]] QRectF display_frame_rect() const noexcept;
    [[nodiscard]] QPointF canonical_to_display(const QPointF& point_pct) const;
    [[nodiscard]] QPointF display_to_canonical(const QPointF& point_px) const;
    [[nodiscard]] std::vector<QPointF>
    display_points_pct(const std::vector<QPointF>& canonical_points) const;
    void draw_frame(QPainter& painter, const QImage& frame) const;

private slots:
    void on_close_clicked();
    void on_focus_clicked();
    void on_frame_changed(const QVideoFrame& frame);
    void on_media_status_changed(QMediaPlayer::MediaStatus status);
    void
    on_player_error(QMediaPlayer::Error error, const QString& error_string);
    void on_camera_error(QCamera::Error error);
    void on_animation_tick();
    void on_rotate_clicked();
    void on_aspect_mode_clicked();
    void on_manual_size_decrease_clicked();
    void on_manual_size_increase_clicked();

private:
    friend class file_transport;
    QString name;

    shared_ui::qt::action_group* display_actions { nullptr };
    QAction* close_action { nullptr };
    QAction* focus_action { nullptr };
    QAction* rotate_action { nullptr };
    QAction* aspect_mode_action { nullptr };
    QAction* manual_size_decrease_action { nullptr };
    QAction* manual_size_increase_action { nullptr };
    QLabel* name_label { nullptr };

    bool active { false };

    bool drawing_enabled { false };
    bool draft_preview { false };
    bool labels_enabled { true };
    stream_settings stream_settings_value;
    stream_runtime_metrics runtime_metrics_value;
    app_log_mode log_mode_value { app_log_mode::release };

    QString draft_line_name;
    QColor draft_line_color { Qt::red };
    QString draft_line_color_mode_id { default_line_color_mode_id() };
    bool draft_line_closed { false };
    QString draft_line_width_text { default_line_width_text() };
    QString draft_line_length_text { default_line_length_text() };
    QString draft_line_response_text { default_line_response_text() };
    std::vector<QPointF> draft_line_points_pct;
    std::optional<QPointF> hover_point_pct;
    std::optional<line_instance> line_edit_source_line_;
    std::optional<line_instance> line_edit_preview_;
    line_edit_interaction line_edit_interaction_;

    std::vector<line_instance> persistent_lines;

    QMediaPlayer* player { nullptr };
    QVideoSink* sink { nullptr };
    QImage last_frame;
    double source_frame_aspect_ { 1.5 };
    int quarter_turns_ { 0 };
    bool keep_frame_aspect_ratio_ { false };
    bool fixed_size_controls_visible_ { false };
    std::optional<double> manual_short_side_;
    QWidget* resize_handle_ { nullptr };
    bool resizing_ { false };
    QPointF resize_origin_;
    std::optional<double> resize_start_;
    double resize_aspect_ { 1.0 };
    bool loop_enabled { true };
    QString last_error;
    QCamera* camera { nullptr };
    QMediaCaptureSession* session { nullptr };
    QByteArray camera_id;
    bool camera_permission_requested_ { false };
    bool application_active_ { true };
    bool resume_player_on_activation_ { false };
    bool resume_camera_on_activation_ { false };
    QVector<event_instance> events;
    std::vector<processing_overlay_instance> processing_overlays;
    QElapsedTimer repaint_timer;
    QElapsedTimer animation_clock;
    QTimer* animation_timer { nullptr };
    int repaint_interval_ms { 66 };
    QHash<QString, QDateTime> line_highlights;
    int line_highlight_ttl_ms { 2500 };
    QHash<QString, QVector<hit_info>> line_hits;
    QHash<QString, QVector<line_wave_renderer::pulse>> line_waves;
};

#endif // YODAU_APP_WIDGETS_STREAM_CELL_HPP
