#include "shell/main_window.hpp"
#include <shared_ui/qt/action_group.hpp>
#include <shared_ui/qt/presentation.hpp>
#include <shared_ui/qt/readout_group.hpp>
#include <shared_ui/qt/settings_section.hpp>
#include <shared_ui/qt/touch_kit.hpp>
#include <shared_ui/qt/touch_layouts.hpp>
#include <shared_ui/qt/visual_style.hpp>

#include "shell/desktop_shell.hpp"
#include "shell/mobile_session_store.hpp"
#include "shell/str_label.hpp"
#include "widgets/log_area_view.hpp"
#include "widgets/log_toolbar_panel.hpp"
#include "widgets/settings_panel.hpp"
#include "widgets/stream_board.hpp"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QDockWidget>
#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPoint>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStyle>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

#include <array>
#include <functional>

namespace {

#if !defined(KC_ANDROID) && !defined(Q_OS_ANDROID)
// Keeps a vertically scrolling dock as wide as its content's current minimum,
// including after a style sheet changes control metrics.
class scroll_width_follower final : public QObject {
public:
    explicit scroll_width_follower(QScrollArea* scroll)
        : QObject(scroll)
        , scroll_(scroll) { }

    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::LayoutRequest
            || event->type() == QEvent::Show) {
            auto* content = scroll_->widget();
            if (watched == content && content != nullptr) {
                scroll_->setMinimumWidth(
                    content->minimumSizeHint().width()
                    + scroll_->verticalScrollBar()->sizeHint().width()
                );
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QScrollArea* scroll_;
};
#endif

#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
// Calls @p follow whenever the watched widget is resized.
class resize_follower final : public QObject {
public:
    resize_follower(QWidget* watched, std::function<void()> follow)
        : QObject(watched)
        , follow_(std::move(follow)) {
        watched->installEventFilter(this);
    }

    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::Resize)
            follow_();
        return false;
    }

private:
    std::function<void()> follow_;
};
#endif

} // namespace

void main_window::setup_platform_layout() {
#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
    // The phone shell: Appearance's touch kit in Slate around the existing
    // stream board, stream forms, line editor and log. The forms keep their
    // own widgets; the Slate scope gives them dark touch geometry.
    using shared_ui::qt::touch_icon;
    auto* mobile_shell = new shared_ui::qt::touch_panel(
        shared_ui::qt::touch_surface::ground, this
    );
    mobile_shell->setObjectName(QStringLiteral("mobile_shell"));
    auto* mobile_layout = new QVBoxLayout(mobile_shell);
    mobile_layout->setContentsMargins(0, 0, 0, 0);
    mobile_layout->setSpacing(0);

    const QStringList page_titles { tr("Monitor"), tr("Streams"), tr("Lines"),
                                    tr("Logs") };
    mobile_top_bar
        = new shared_ui::qt::touch_top_bar(page_titles.front(), mobile_shell);
    mobile_top_bar->setObjectName(QStringLiteral("mobile_top_bar"));
    mobile_top_bar->set_back_visible(false);
    auto* more = new shared_ui::qt::touch_button(
        {}, shared_ui::qt::touch_button_style::bare_icon
    );
    more->set_icon(touch_icon::more);
    more->setFixedSize(48, 48);
    more->setObjectName(QStringLiteral("mobile_document_button"));
    more->setAccessibleName(tr("Line configuration"));
    // Phone overflow: a sheet of the document actions (setup_desktop_shell),
    // not a desktop popup menu.
    mobile_more_button_ = more;
    mobile_top_bar->set_trailing(more);
    mobile_layout->addWidget(mobile_top_bar);

    mobile_status_label = new shared_ui::qt::touch_label(
        {}, shared_ui::qt::touch_type::small, shared_ui::qt::touch_ink::muted,
        mobile_shell
    );
    mobile_status_label->setObjectName(QStringLiteral("mobile_status_label"));
    mobile_status_label->setWordWrap(true);
    mobile_status_label->setContentsMargins(16, 8, 16, 8);
    mobile_status_label->setAccessibleName(tr("Session status"));
    mobile_status_label->hide();
    mobile_layout->addWidget(mobile_status_label);

    zones_stack = new QStackedWidget(mobile_shell);
    zones_stack->setObjectName(QStringLiteral("mobile_page_stack"));

    // Monitor: the stream board, or, before any stream exists, an empty state
    // that sends the user to Streams instead of a blank canvas.
    auto* monitor_page = new QStackedWidget(zones_stack);
    monitor_page->setObjectName(QStringLiteral("mobile_monitor_page"));
    auto* monitor_empty = new shared_ui::qt::touch_empty_state(monitor_page);
    monitor_empty->setObjectName(QStringLiteral("mobile_monitor_empty"));
    monitor_empty->set_message(
        touch_icon::monitor, tr("No streams showing"),
        tr(
            "Show a saved stream or add a camera, video file or network stream."
        ),
        tr("Open Streams")
    );
    monitor_page->addWidget(monitor_empty);
    monitor_page->addWidget(main_zone);
    const auto refresh_monitor = [monitor_page, monitor_empty, this] {
        const bool empty = main_zone->is_empty();
        if (!empty && showing_paused_restore_notice_) {
            showing_paused_restore_notice_ = false;
            mobile_status_label->hide();
        }
        monitor_page->setCurrentWidget(
            empty ? static_cast<QWidget*>(monitor_empty)
                  : static_cast<QWidget*>(main_zone)
        );
    };
    connect(
        main_zone, &stream_board::content_changed, monitor_page, refresh_monitor
    );
    refresh_monitor();
    connect(
        monitor_empty, &shared_ui::qt::touch_empty_state::action_requested,
        this, [this] {
            show_mobile_page(
                static_cast<int>(yodau::shell::mobile_page::streams)
            );
        }
    );
    zones_stack->addWidget(monitor_page);

    auto* streams_scroll
        = new shared_ui::qt::touch_scroll(settings, zones_stack);
    streams_scroll->setObjectName(QStringLiteral("mobile_streams_scroll"));
    zones_stack->addWidget(streams_scroll);

    if (auto* line_editor = settings->take_active_editor_widget()) {
        line_editor->setObjectName(QStringLiteral("mobile_line_editor_page"));
        auto* lines_scroll
            = new shared_ui::qt::touch_scroll(line_editor, zones_stack);
        lines_scroll->setObjectName(QStringLiteral("mobile_lines_scroll"));
        zones_stack->addWidget(lines_scroll);
    } else {
        zones_stack->addWidget(new QWidget(zones_stack));
    }

    auto* log_page = new QWidget(zones_stack);
    log_page->setObjectName(QStringLiteral("mobile_log_page"));
    auto* log_layout = new QVBoxLayout(log_page);
    log_layout->setContentsMargins(12, 8, 12, 8);
    if (auto* log_toolbar = settings->take_log_toolbar_widget()) {
        log_toolbar->setParent(log_page);
        log_layout->addWidget(log_toolbar);
        auto* log_view = new log_area_view(std::nullopt, log_page);
        log_view->setObjectName(QStringLiteral("mobile_log_view"));
        log_view->set_log_toolbar(log_toolbar);
        log_layout->addWidget(log_view, 1);
    }
    zones_stack->addWidget(log_page);
    zones_stack->setCurrentWidget(monitor_page);
    auto* mobile_body = new QHBoxLayout;
    mobile_body->setContentsMargins(0, 0, 0, 0);
    mobile_body->setSpacing(0);
    mobile_body->addWidget(zones_stack, 1);
    mobile_layout->addLayout(mobile_body, 1);

    mobile_navigation = new shared_ui::qt::touch_nav_bar(mobile_shell);
    mobile_navigation->setObjectName(QStringLiteral("mobile_navigation_bar"));
    const std::array<touch_icon, 4> page_icons { touch_icon::monitor,
                                                 touch_icon::grid,
                                                 touch_icon::lines,
                                                 touch_icon::list };
    for (std::size_t page = 0; page < page_icons.size(); ++page)
        mobile_navigation
            ->add_item(page_icons.at(page), page_titles.at(qsizetype(page)))
            ->setObjectName(QStringLiteral("mobile_navigation_%1").arg(page));
    mobile_layout->addWidget(mobile_navigation);
    // On its side the phone's height is short: the navigation becomes a
    // rail beside the page instead of a bar under it.
    new resize_follower(
        mobile_shell, [this, mobile_shell, mobile_layout, mobile_body] {
            const bool rail = mobile_shell->width() > mobile_shell->height();
            if (rail == mobile_navigation->is_rail())
                return;
            mobile_navigation->set_rail(rail);
            mobile_layout->removeWidget(mobile_navigation);
            mobile_body->removeWidget(mobile_navigation);
            if (rail)
                mobile_body->insertWidget(0, mobile_navigation);
            else
                mobile_layout->addWidget(mobile_navigation);
        }
    );

    connect(
        mobile_navigation, &shared_ui::qt::touch_nav_bar::current_changed, this,
        [this](const int page) { show_mobile_page(page); }
    );
    connect(
        zones_stack, &QStackedWidget::currentChanged, this,
        [this, page_titles](const int index) {
            mobile_navigation->set_current(index);
            mobile_top_bar->set_title(page_titles.value(index));
            QSettings mobile_settings(
                QStringLiteral("ninjaro"), QStringLiteral("yodau")
            );
            static_cast<void>(yodau::shell::save_mobile_navigation(
                mobile_settings, yodau::shell::normalized_mobile_page(index)
            ));
        }
    );

    shared_ui::qt::follow_style(*mobile_shell);
    setCentralWidget(mobile_shell);
#else
    settings_dock = new QDockWidget(yodau_ui::tr("streams"), this);
    line_dock = new QDockWidget(yodau_ui::tr("lines"), this);
    log_dock = new QDockWidget(yodau_ui::tr("logs"), this);
    setCentralWidget(main_zone);

    settings_dock->setObjectName(QStringLiteral("main_window_streams_dock"));
    // A short window must scroll the source/grid/inventory forms instead of
    // squeezing their group boxes below their minimum height.
    auto* settings_scroll = new QScrollArea(settings_dock);
    settings_scroll->setObjectName(
        QStringLiteral("main_window_streams_scroll")
    );
    settings_scroll->setWidgetResizable(true);
    settings_scroll->setFrameShape(QFrame::NoFrame);
    settings_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    settings_scroll->setWidget(settings);
    settings->installEventFilter(new scroll_width_follower(settings_scroll));
    settings_dock->setWidget(settings_scroll);
    settings_dock->setAllowedAreas(
        Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea
    );
    settings_dock->setFeatures(
        QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable
    );
    addDockWidget(Qt::RightDockWidgetArea, settings_dock);
    auto* settings_action = settings_dock->toggleViewAction();
    settings_action->setText(yodau_ui::tr("streams"));

    if (auto* line_editor = settings->take_active_editor_widget()) {
        line_dock->setObjectName(QStringLiteral("main_window_line_dock"));
        line_dock->setWidget(line_editor);
        line_dock->setAllowedAreas(
            Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea
        );
        line_dock->setFeatures(
            QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable
        );
        addDockWidget(Qt::LeftDockWidgetArea, line_dock);
    }
    auto* line_action = line_dock->toggleViewAction();
    line_action->setText(yodau_ui::tr("lines"));

    auto* log_dock_content = new QWidget(log_dock);
    log_dock_content->setObjectName(
        QStringLiteral("main_window_log_dock_content")
    );
    auto* log_dock_layout = new QVBoxLayout(log_dock_content);
    log_dock_layout->setContentsMargins(8, 8, 8, 8);

    if (auto* log_toolbar = settings->take_log_toolbar_widget()) {
        log_toolbar->setParent(log_dock_content);
        log_dock_layout->addWidget(log_toolbar);

        auto* dock_log_view = new log_area_view(std::nullopt, log_dock_content);
        dock_log_view->setObjectName(QStringLiteral("main_window_log_view"));
        dock_log_view->set_log_toolbar(log_toolbar);
        log_dock_layout->addWidget(dock_log_view, 1);
    }

    log_dock->setObjectName(QStringLiteral("main_window_log_dock"));
    log_dock->setWidget(log_dock_content);
    log_dock->setAllowedAreas(
        Qt::BottomDockWidgetArea | Qt::RightDockWidgetArea
        | Qt::LeftDockWidgetArea
    );
    log_dock->setFeatures(
        QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable
    );
    addDockWidget(Qt::BottomDockWidgetArea, log_dock);
    auto* log_action = log_dock->toggleViewAction();
    log_action->setText(yodau_ui::tr("logs"));
#endif
}

// The Android implementation uses window state.
// NOLINTNEXTLINE(readability-convert-member-functions-to-static)
void main_window::show_mobile_page(const int page_index) {
#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
    if (zones_stack != nullptr) {
        zones_stack->setCurrentIndex(
            static_cast<int>(yodau::shell::normalized_mobile_page(page_index))
        );
    }
#else
    Q_UNUSED(page_index);
#endif
}

void main_window::show_settings_panel() {
#if !defined(KC_ANDROID) && !defined(Q_OS_ANDROID)
    if (settings_dock != nullptr) {
        settings_dock->show();
        settings_dock->raise();
        settings_dock->setFocus(Qt::ShortcutFocusReason);
    }
#else
    if (zones_stack != nullptr) {
        show_mobile_page(static_cast<int>(yodau::shell::mobile_page::streams));
    }
#endif
}

void main_window::setup_desktop_shell() {
#if !defined(KC_ANDROID) && !defined(Q_OS_ANDROID)
    setup_canvas_tools();
    setup_context_inspector();
    setup_processing_readout();
    auto* presentation_menu = setup_desktop_presentation_menu();
#endif
#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
    import_line_configuration_action->setText(tr("Import lines…"));
    export_line_configuration_action->setText(tr("Export lines…"));
    import_line_configuration_action->setShortcut(QKeySequence());
    export_line_configuration_action->setShortcut(QKeySequence());
    if (mobile_more_button_ != nullptr) {
        auto* sheet = shared_ui::qt::make_touch_action_sheet(
            *centralWidget(), tr("Line configuration"),
            { { import_line_configuration_action,
                shared_ui::qt::touch_icon::folder },
              { export_line_configuration_action,
                shared_ui::qt::touch_icon::save } }
        );
        sheet->setObjectName(QStringLiteral("mobile_document_sheet"));
        connect(
            mobile_more_button_, &QAbstractButton::clicked, sheet,
            &shared_ui::qt::touch_sheet::open
        );
    }
    return;
#else
    yodau::shell::setup_desktop_shell(
        *this,
        { import_line_configuration_action,
          export_line_configuration_action,
          presentation_menu,
          { settings_dock, line_dock, log_dock, processing_dock_ } },
        [this] { show_settings_panel(); }
    );
#endif
}

QMenu* main_window::setup_desktop_presentation_menu() {
    auto* menu = new QMenu(tr("Desktop &presentation"), this);
    menu->setObjectName(QStringLiteral("desktop_presentation_menu"));
    menu->addSection(tr("Preset (panel toggles override it)"));
    desktop_preset_actions_ = new QActionGroup(menu);
    const auto add_preset
        = [this, menu](
              const QString& label, yodau::shell::desktop_preset preset,
              const QString& name
          ) {
              auto* action = menu->addAction(label);
              action->setObjectName(name);
              action->setCheckable(true);
              action->setData(static_cast<int>(preset));
              desktop_preset_actions_->addAction(action);
              connect(action, &QAction::triggered, this, [this, preset] {
                  yodau::shell::desktop_presentation value;
                  value.preset = preset;
                  choose_desktop_presentation(value);
              });
          };
    add_preset(
        tr("Classic"), yodau::shell::desktop_preset::classic,
        QStringLiteral("desktop_preset_classic")
    );
    add_preset(
        tr("Canvas"), yodau::shell::desktop_preset::canvas,
        QStringLiteral("desktop_preset_canvas")
    );
    auto* reset = menu->addAction(tr("Reset panels to preset"));
    reset->setObjectName(QStringLiteral("desktop_preset_reset"));
    connect(reset, &QAction::triggered, this, [this] {
        auto value = desktop_presentation_.value_or(
            yodau::shell::desktop_presentation {}
        );
        value.reset_overrides();
        choose_desktop_presentation(value);
    });
    if (canvas_tools_action_ != nullptr) {
        menu->addAction(canvas_tools_action_);
    }
    if (inspector_action_ != nullptr) {
        menu->addAction(inspector_action_);
    }
    auto* pool_menu = menu->addMenu(tr("Pool &position"));
    pool_menu->setObjectName(QStringLiteral("desktop_pool_menu"));
    pool_side_actions_ = new QActionGroup(pool_menu);
    const auto add_side =
        [this,
         pool_menu](const QString& label, pool_side side, const QString& name) {
            auto* action = pool_menu->addAction(label);
            action->setObjectName(name);
            action->setCheckable(true);
            action->setData(static_cast<int>(side));
            pool_side_actions_->addAction(action);
            connect(action, &QAction::triggered, this, [this, side] {
                choose_pool_side(side);
            });
        };
    add_side(
        tr("&Bottom"), pool_side::bottom, QStringLiteral("desktop_pool_bottom")
    );
    add_side(
        tr("&Right"), pool_side::right, QStringLiteral("desktop_pool_right")
    );
    add_side(tr("&Left"), pool_side::left, QStringLiteral("desktop_pool_left"));
    refresh_pool_actions();
    if (shared_ui::qt::installed_decorations())
        menu->addMenu(shared_ui::qt::visual_style::menu(menu));
    menu->addSeparator();
    for (auto* dock : { settings_dock, line_dock, log_dock }) {
        if (dock != nullptr) {
            menu->addAction(dock->toggleViewAction());
            connect(
                dock->toggleViewAction(), &QAction::triggered, this,
                [this] { persist_desktop_presentation(); }
            );
        }
    }
    return menu;
}

void main_window::refresh_pool_actions() {
    if (pool_side_actions_ == nullptr) {
        return;
    }
    for (auto* action : pool_side_actions_->actions()) {
        action->setChecked(
            action->data().toInt()
            == static_cast<int>(main_zone->current_pool_side())
        );
    }
}

void main_window::choose_pool_side(const pool_side side) {
    QSettings app_preferences;
    if (!yodau::shell::save_pool_side(app_preferences, side)) {
        refresh_pool_actions();
        QMessageBox::warning(
            this, tr("Pool position"),
            tr("Could not save the pool position settings.")
        );
        return;
    }
    main_zone->set_pool_side(side);
    refresh_pool_actions();
}

void main_window::refresh_desktop_preset_actions() {
    if (desktop_preset_actions_ == nullptr) {
        return;
    }
    const auto preset
        = desktop_presentation_.value_or(yodau::shell::desktop_presentation {})
              .preset;
    for (auto* action : desktop_preset_actions_->actions()) {
        action->setChecked(action->data().toInt() == static_cast<int>(preset));
    }
}

void main_window::choose_desktop_presentation(
    yodau::shell::desktop_presentation value
) {
    QSettings app_preferences;
    if (!yodau::shell::save_desktop_presentation(app_preferences, value)) {
        QMessageBox::warning(
            this, tr("Desktop presentation"),
            tr("Could not save the desktop presentation settings.")
        );
        refresh_desktop_preset_actions();
        return;
    }
    desktop_presentation_ = value;
    yodau::shell::apply_desktop_presentation(
        value, { settings_dock, line_dock, log_dock }
    );
    refresh_desktop_preset_actions();
}

void main_window::persist_desktop_presentation() {
    // Do not opt existing users into a new preset simply by restoring/closing
    // their window. Their named Qt docks remain the authority until opt-in.
    if (!desktop_presentation_) {
        return;
    }
    yodau::shell::capture_desktop_panel_overrides(
        *desktop_presentation_, { settings_dock, line_dock, log_dock }
    );
    QSettings app_preferences;
    if (!yodau::shell::save_desktop_presentation(
            app_preferences, *desktop_presentation_
        )) {
        qWarning("Could not save desktop presentation overrides");
    }
}
