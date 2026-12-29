#include "shell/active_edit_actions.hpp"
#include "shell/active_edit_controller.hpp"
#include "shell/active_edit_session.hpp"
#include "shell/active_edit_workflow.hpp"
#include "shell/app_settings.hpp"
#include "shell/stream_catalog_state.hpp"
#include "shell/stream_route_state.hpp"
#include "shell/stream_widget_bridge.hpp"
#include "streams/stream_manager.hpp"
#include "ui/main_window_tests.hpp"
#include "widgets/settings_panel.hpp"
#include "widgets/stream_board.hpp"

#include <QtTest/QtTest>

// QtTest discovers these private slots through the meta-object.
// NOLINTBEGIN(readability-convert-member-functions-to-static)

void main_window_tests::edit_workflow_logs_and_follow_up() {
    settings_panel panel;
    stream_board board;
    stream_widget_bridge bridge(&board, &panel);
    active_edit_session session;
    stream_catalog_state catalog;
    stream_route_state routes;
    active_edit_controller controller(session, bridge);
    yodau::core::stream_manager manager;
    active_edit_actions actions(&manager, session, bridge, controller);
    active_edit_workflow workflow(routes, catalog, bridge, controller, actions);

    const auto missing_active = workflow.save_active_line(
        line_profile {
            .name = QStringLiteral("orphan"),
            .color = QColor(Qt::red),
            .closed = false,
            .width_text = QStringLiteral("medium"),
            .length_text = QStringLiteral("medium"),
            .response_text = QStringLiteral("balanced"),
        }
    );

    QCOMPARE(missing_active.entries.size(), 1);
    QCOMPARE(
        missing_active.entries.front().message,
        QStringLiteral("add line failed: no active stream")
    );
    QCOMPARE(
        missing_active.entries.front().subsystem,
        QStringLiteral("active_stream")
    );
    QVERIFY(!missing_active.refresh_fps);

    manager.add_stream("/tmp/cam-1.mp4", "cam-1", "file", true);
    catalog.ensure_stream(QStringLiteral("cam-1"));
    catalog.set_stream_settings(
        stream_settings {
            .stream_name = QStringLiteral("cam-1"),
            .labels_enabled = true,
            .algorithm_id = QStringLiteral("spot grid"),
            .algorithm_preset = QStringLiteral("dense"),
            .algorithm_overlay_enabled = true,
        }
    );
    routes.set_active_stream(QStringLiteral("cam-1"));

    const stream_settings active_settings
        = catalog.settings_for(QStringLiteral("cam-1"));
    auto* grid_tile = bridge.show_stream_in_grid(
        QStringLiteral("cam-1"), active_settings, session,
        stream_widget_bridge::grid_stream_binding {
            .path = QStringLiteral("/tmp/cam-1.mp4"),
            .type = QStringLiteral("file"),
            .loop = true,
        }
    );
    QVERIFY(grid_tile != nullptr);
    bridge.apply_active_stream(
        QStringLiteral("cam-1"), active_settings, session
    );
    bridge.sync_active_persistent(QStringLiteral("cam-1"), session);

    auto* active_cell = board.active_cell();
    QVERIFY(active_cell != nullptr);

    const auto mode_result = workflow.set_drawing_new_mode(false);
    QCOMPARE(mode_result.entries.size(), 1);
    QCOMPARE(
        mode_result.entries.front().message,
        QStringLiteral("edit mode set to use template")
    );
    QCOMPARE(
        mode_result.entries.front().algorithm_id, QStringLiteral("spot_grid")
    );

    const auto profile_result = workflow.apply_line_profile(
        line_profile {
            .name = QStringLiteral(" north "),
            .color = QColor(Qt::cyan),
            .closed = true,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        }
    );

    QCOMPARE(profile_result.entries.size(), 1);
    QCOMPARE(
        profile_result.entries.front().message,
        QStringLiteral("active line draft updated")
    );
    QVERIFY(profile_result.entries.front().detail.contains(
        QStringLiteral("name=north")
    ));
    QCOMPARE(
        profile_result.entries.front().algorithm_id, QStringLiteral("spot_grid")
    );

    active_cell->set_draft_points_pct(
        {
            QPointF(10.0, 10.0),
            QPointF(80.0, 20.0),
            QPointF(60.0, 75.0),
        }
    );
    const auto save_result = workflow.save_active_line(
        line_profile {
            .name = QStringLiteral(" north "),
            .color = QColor(Qt::cyan),
            .closed = true,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        }
    );

    QCOMPARE(save_result.entries.size(), 3);
    QCOMPARE(
        save_result.entries.front().message,
        QStringLiteral("line save requested")
    );
    QCOMPARE(
        save_result.entries.at(1).message,
        QStringLiteral("line draft points prepared")
    );
    QCOMPARE(save_result.entries.back().message, QStringLiteral("line added"));
    QVERIFY(save_result.refresh_fps);
    QVERIFY(save_result.entries.back().detail.contains(
        QStringLiteral("template=north")
    ));
    QCOMPARE(
        save_result.entries.back().algorithm_id, QStringLiteral("spot_grid")
    );

    const auto detach_result
        = workflow.detach_active_line(QStringLiteral("north"));
    QCOMPARE(detach_result.entries.size(), 1);
    QCOMPARE(
        detach_result.entries.front().message,
        QStringLiteral("line detached from stream")
    );
    QVERIFY(detach_result.entries.front().detail.contains(
        QStringLiteral("line=north")
    ));
    QVERIFY(detach_result.refresh_fps);
    QCOMPARE(
        static_cast<int>(session.stream_lines(QStringLiteral("cam-1")).size()),
        0
    );

    const auto settings_result = workflow.apply_template_settings(
        template_apply_settings {
            .template_name = QStringLiteral(" north "),
            .color = QColor(Qt::yellow),
            .width_text = QStringLiteral("thin"),
            .length_text = QStringLiteral("short"),
            .response_text = QStringLiteral("dry"),
        }
    );

    QCOMPARE(settings_result.entries.size(), 1);
    QCOMPARE(
        settings_result.entries.front().message,
        QStringLiteral("template preview updated")
    );
    QVERIFY(settings_result.entries.front().detail.contains(
        QStringLiteral("template=north")
    ));

    const auto apply_result = workflow.apply_active_template(
        template_apply_settings {
            .template_name = QStringLiteral(" north "),
            .color = QColor(Qt::yellow),
            .width_text = QStringLiteral("thin"),
            .length_text = QStringLiteral("short"),
            .response_text = QStringLiteral("dry"),
        }
    );

    QCOMPARE(apply_result.entries.size(), 1);
    QCOMPARE(
        apply_result.entries.front().message,
        QStringLiteral("template added to active stream")
    );
    QVERIFY(apply_result.refresh_fps);
    QCOMPARE(
        apply_result.entries.front().algorithm_id, QStringLiteral("spot_grid")
    );
}

// NOLINTEND(readability-convert-member-functions-to-static)
