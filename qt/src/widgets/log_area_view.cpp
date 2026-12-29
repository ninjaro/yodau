#include "widgets/log_area_view.hpp"
#include <shared_ui/qt/presentation.hpp>

#include "shell/app_settings.hpp"
#include "widgets/log_toolbar_panel.hpp"

#include <QEvent>
#include <QFont>
#include <QPalette>
#include <QScrollBar>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

namespace {

QTextCharFormat format_with_color(
    const QColor& color, const bool bold = false, const bool italic = false
) {
    QTextCharFormat format;
    format.setForeground(color);
    format.setFontWeight(bold ? QFont::DemiBold : QFont::Normal);
    format.setFontItalic(italic);
    return format;
}

QColor severity_color(
    const app_log_severity severity,
    const shared_ui::qt::material_tokens& colors, const QPalette& palette
) {
    switch (severity) {
    case app_log_severity::debug:
        return colors.muted;
    case app_log_severity::warning:
        return colors.warning;
    case app_log_severity::error:
        return colors.negative;
    case app_log_severity::info:
    default:
        return palette.color(QPalette::Text);
    }
}

QColor event_color(
    const QString& event_type, const shared_ui::qt::material_tokens& colors
) {
    const QString normalized = event_type.trimmed().toLower();
    if (normalized == QStringLiteral("tripwire")) {
        return colors.negative;
    }
    if (normalized == QStringLiteral("roi")) {
        return colors.positive;
    }
    if (normalized == QStringLiteral("motion")) {
        return colors.warning;
    }
    return colors.muted;
}

class log_entry_highlighter final : public QSyntaxHighlighter {
public:
    explicit log_entry_highlighter(log_area_view* owner)
        : QSyntaxHighlighter(owner->document())
        , owner_(owner) { }

protected:
    void highlightBlock(const QString& text) override {
        if (owner_ == nullptr) {
            return;
        }

        const int block_index = currentBlock().blockNumber();
        const auto& entries = owner_->visible_entries();
        if (block_index < 0 || block_index >= entries.size()) {
            return;
        }

        const auto colors = shared_ui::qt::material_for(*owner_);
        const auto palette = owner_->palette();
        const auto background = palette.color(QPalette::Base);
        const auto ink = [background](const QColor& color) {
            return shared_ui::qt::readable_on(color, background);
        };
        const app_log_entry& entry = entries.at(block_index);
        const app_log_mode mode = owner_->active_mode();

        const qsizetype timestamp_end = text.indexOf(']');
        if (timestamp_end >= 0) {
            setFormat(
                0, static_cast<int>(timestamp_end + 1),
                format_with_color(ink(colors.muted), false, true)
            );
        }

        const QString severity_token = app_log_severity_name(entry.severity);
        const qsizetype severity_index = text.indexOf(severity_token);
        if (severity_index >= 0) {
            setFormat(
                static_cast<int>(severity_index),
                static_cast<int>(severity_token.size()),
                format_with_color(
                    ink(severity_color(entry.severity, colors, palette)), true
                )
            );
        }

        highlight_token(
            text,
            mode == app_log_mode::debug
                ? QStringLiteral("stream=%1").arg(entry.stream_name)
                : entry.stream_name,
            format_with_color(ink(colors.focus), true)
        );

        const QColor effective_line_color = entry.line_color.isValid()
            ? entry.line_color
            : ink(colors.negative);
        highlight_token(
            text,
            entry.line_name.isEmpty()
                ? QString()
                : QStringLiteral("line=%1").arg(entry.line_name),
            format_with_color(effective_line_color, true)
        );

        highlight_token(
            text,
            mode == app_log_mode::debug
                ? QStringLiteral("event=%1").arg(entry.event_type)
                : entry.event_type,
            format_with_color(ink(event_color(entry.event_type, colors)), true)
        );

        highlight_token(
            text,
            entry.algorithm_id.isEmpty()
                ? QString()
                : QStringLiteral("alg=%1").arg(entry.algorithm_id),
            format_with_color(
                ink(algorithm_badge_color(entry.algorithm_id)), true
            )
        );
    }

private:
    void highlight_token(
        const QString& text, const QString& token, const QTextCharFormat& format
    ) {
        if (token.trimmed().isEmpty()) {
            return;
        }

        qsizetype start = text.indexOf(token);
        while (start >= 0) {
            setFormat(
                static_cast<int>(start), static_cast<int>(token.size()), format
            );
            start = text.indexOf(token, start + token.size());
        }
    }

    log_area_view* owner_ { nullptr };
};

} // namespace

log_area_view::log_area_view(
    const std::optional<app_log_area> area, QWidget* parent
)
    : QPlainTextEdit(parent)
    , log_area(area) {
    setReadOnly(true);
    log_highlighter_ = new log_entry_highlighter(this);
    connect(
        verticalScrollBar(), &QAbstractSlider::actionTriggered, this, [this] {
            if (log_toolbar_widget != nullptr
                && verticalScrollBar()->sliderPosition()
                    < verticalScrollBar()->maximum()) {
                log_toolbar_widget->set_follows_latest(false);
            }
        }
    );
}

void log_area_view::changeEvent(QEvent* event) {
    QPlainTextEdit::changeEvent(event);
    if (log_highlighter_ != nullptr
        && (event->type() == QEvent::PaletteChange
            || event->type() == QEvent::ApplicationPaletteChange)) {
        log_highlighter_->rehighlight();
    }
}

void log_area_view::set_log_toolbar(log_toolbar_panel* toolbar) {
    if (log_toolbar_widget == toolbar) {
        rebuild_from_toolbar();
        return;
    }

    if (log_toolbar_widget != nullptr) {
        disconnect(log_toolbar_widget, nullptr, this, nullptr);
    }

    log_toolbar_widget = toolbar;
    visible_entries_.clear();
    clear();
    refresh_pending_ = false;
    display_mode_ = app_log_mode::release;

    if (log_toolbar_widget != nullptr) {
        connect(
            log_toolbar_widget, &log_toolbar_panel::view_state_changed, this,
            [this]() { rebuild_from_toolbar(); }
        );
        connect(
            log_toolbar_widget, &log_toolbar_panel::entry_available, this,
            [this](const app_log_entry& entry) { append_entry(entry); }
        );
        connect(
            log_toolbar_widget, &log_toolbar_panel::presentation_changed, this,
            [this] {
                if (!log_toolbar_widget || log_toolbar_widget->view_paused()) {
                    return;
                }
                if (refresh_pending_) {
                    rebuild_from_toolbar();
                } else if (log_toolbar_widget->follows_latest()) {
                    apply_scroll(verticalScrollBar()->maximum());
                }
            }
        );
        connect(log_toolbar_widget, &QObject::destroyed, this, [this] {
            set_log_toolbar(nullptr);
        });
    }

    rebuild_from_toolbar();
}

bool log_area_view::append_entry(const app_log_entry& entry) const {
    if (log_toolbar_widget != nullptr && log_toolbar_widget->view_paused()) {
        refresh_pending_ = true;
        return false;
    }
    if (log_area.has_value() && entry.area != *log_area) {
        return false;
    }

    if (log_toolbar_widget != nullptr
        && !log_toolbar_widget->entry_matches(entry)) {
        return false;
    }

    const auto self = const_cast<log_area_view*>(this);
    const int scroll = verticalScrollBar()->value();
    self->visible_entries_.push_back(entry);
    self->appendPlainText(format_app_log_entry(active_mode(), entry));
    apply_scroll(scroll);
    return true;
}

void log_area_view::rebuild_from_toolbar() const {
    if (log_toolbar_widget != nullptr && log_toolbar_widget->view_paused()) {
        refresh_pending_ = true;
        return;
    }
    refresh_pending_ = false;
    display_mode_ = log_toolbar_widget != nullptr
        ? log_toolbar_widget->log_mode()
        : app_log_mode::release;
    const auto self = const_cast<log_area_view*>(this);
    self->visible_entries_.clear();

    if (log_toolbar_widget == nullptr) {
        self->clear();
        return;
    }

    self->set_visible_entries(log_toolbar_widget->filtered_entries(log_area));
}

const QVector<app_log_entry>& log_area_view::visible_entries() const {
    return visible_entries_;
}

app_log_mode log_area_view::active_mode() const { return display_mode_; }

void log_area_view::set_visible_entries(
    const QVector<app_log_entry>& entries
) const {
    visible_entries_ = entries;

    QStringList lines;
    lines.reserve(visible_entries_.size());
    const app_log_mode mode = active_mode();

    for (const app_log_entry& entry : visible_entries_) {
        lines.push_back(format_app_log_entry(mode, entry));
    }

    const auto self = const_cast<log_area_view*>(this);
    const int scroll = verticalScrollBar()->value();
    self->setPlainText(lines.join('\n'));
    apply_scroll(scroll);
}

void log_area_view::apply_scroll(int position) const {
#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
    Q_UNUSED(position);
#else
    if (log_toolbar_widget != nullptr) {
        verticalScrollBar()->setValue(
            log_toolbar_widget->follows_latest()
                ? verticalScrollBar()->maximum()
                : position
        );
    }
#endif
}
