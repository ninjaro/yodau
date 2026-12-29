#ifndef YODAU_APP_SHELL_MAIN_WINDOW_HPP
#define YODAU_APP_SHELL_MAIN_WINDOW_HPP

#ifdef KC_KDE
#include <KMainWindow>
using base_main_window = KMainWindow;
class KActionCollection;
#else
#include <QMainWindow>
using base_main_window = QMainWindow;
#endif

#include "shell/window_state_store.hpp"
#include <QPointer>
#include <QString>
#include <Qt>
#include <memory>

namespace yodau::core {
class stream_manager;
}

namespace shared_ui::qt {
class touch_nav_bar;
class touch_top_bar;
}

class stream_board;
class stream_controller;
class settings_panel;
class QAbstractButton;
class QAction;
class QActionGroup;
class QDialog;
class QDockWidget;
class QKeyEvent;
class QLabel;
class QStackedWidget;
class QToolBar;
class QMenu;

class main_window final : public base_main_window {
    Q_OBJECT
public:
    explicit main_window(QWidget* parent = nullptr);
    ~main_window() override;
    [[nodiscard]] bool can_change_language() const;
#ifdef KC_KDE
    KActionCollection* actionCollection() const;
#endif

private slots:
    void on_import_line_configuration_triggered();
    void on_export_line_configuration_triggered();
    void show_settings_panel();
    void on_application_state_changed(Qt::ApplicationState state);

private:
    void setup_platform_layout();
    void setup_configuration_actions();
    void setup_grid_layout_preferences();
    void setup_desktop_shell();
    QMenu* setup_desktop_presentation_menu();
    void setup_canvas_tools();
    QAction* canvas_tools_action_ = nullptr;
    void setup_context_inspector();
    void setup_processing_readout();
    QAction* inspector_action_ = nullptr;
    void choose_desktop_presentation(yodau::shell::desktop_presentation value);
    void persist_desktop_presentation();
    void refresh_desktop_preset_actions();
    void choose_pool_side(pool_side side);
    void refresh_pool_actions();
    std::optional<yodau::shell::desktop_presentation> desktop_presentation_;
    QActionGroup* desktop_preset_actions_ = nullptr;
    QActionGroup* pool_side_actions_ = nullptr;
    void show_mobile_page(int page_index);
    void restore_mobile_session();
    void persist_mobile_session();
    void import_mobile_configuration(
        const QByteArray& contents, bool activate_stream
    );

protected:
    void keyPressEvent(QKeyEvent* event) override;

    stream_board* main_zone;
    settings_panel* settings;
    std::unique_ptr<yodau::core::stream_manager> core_manager;
    stream_controller* app_stream_controller;
    QAction* import_line_configuration_action;
    QAction* export_line_configuration_action;

    QStackedWidget* zones_stack { nullptr };
    QDockWidget* settings_dock { nullptr };
    QDockWidget* line_dock { nullptr };
    QDockWidget* log_dock { nullptr };
    QDockWidget* processing_dock_ { nullptr };
    shared_ui::qt::touch_top_bar* mobile_top_bar { nullptr };
    shared_ui::qt::touch_nav_bar* mobile_navigation { nullptr };
    QAbstractButton* mobile_more_button_ { nullptr };
    QLabel* mobile_status_label { nullptr };
    bool showing_paused_restore_notice_ { false };
};

#endif // YODAU_APP_SHELL_MAIN_WINDOW_HPP
