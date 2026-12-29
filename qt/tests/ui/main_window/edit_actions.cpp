#include "shell/active_edit_actions.hpp"
#include "shell/active_edit_controller.hpp"
#include "shell/active_edit_session.hpp"
#include "shell/app_settings.hpp"
#include "shell/stream_widget_bridge.hpp"
#include "streams/stream_manager.hpp"
#include "ui/main_window_tests.hpp"
#include "widgets/settings_panel.hpp"
#include "widgets/stream_board.hpp"

#include <QtTest/QtTest>

// QtTest discovers these private slots through the meta-object.
// NOLINTBEGIN(readability-convert-member-functions-to-static)

void main_window_tests::actions_apply_lines_and_templates() {
    settings_panel panel;
    stream_board board;
    stream_widget_bridge bridge(&board, &panel);
    active_edit_session session;
    active_edit_controller controller(session, bridge);
    yodau::core::stream_manager manager;
    active_edit_actions actions(&manager, session, bridge, controller);

    manager.add_stream("/tmp/cam-1.mp4", "cam-1", "file", true);

    const stream_settings active_settings {
        .stream_name = QStringLiteral("cam-1"),
        .labels_enabled = true,
        .algorithm_id = QStringLiteral("motion_baseline"),
        .algorithm_preset = QStringLiteral("balanced"),
        .algorithm_overlay_enabled = false,
    };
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
    active_cell->set_draft_points_pct(
        {
            QPointF(10.0, 10.0),
            QPointF(80.0, 20.0),
            QPointF(60.0, 75.0),
        }
    );

    const auto line_result = actions.save_active_line(
        QStringLiteral("cam-1"),
        line_profile {
            .name = QStringLiteral(" north "),
            .color = QColor(Qt::cyan),
            .closed = true,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        },
        *active_cell
    );

    QCOMPARE(line_result.status, active_edit_actions::line_save_status::saved);
    QCOMPARE(line_result.profile.name, QStringLiteral("north"));
    QCOMPARE(line_result.final_name, QStringLiteral("north"));
    QCOMPARE(line_result.point_count, 3);
    QVERIFY(
        line_result.points_text.contains(QStringLiteral("(10.000,10.000)"))
    );
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-1").size()), 1);
    QCOMPARE(
        QString::fromStdString(manager.stream_lines("cam-1").front()),
        QStringLiteral("north")
    );
    QCOMPARE(
        static_cast<int>(session.stream_lines(QStringLiteral("cam-1")).size()),
        1
    );
    QCOMPARE(
        session.stream_lines(QStringLiteral("cam-1")).front().template_name,
        QStringLiteral("north")
    );
    const auto stored_profile = manager.find_line_profile("north");
    QVERIFY(stored_profile.has_value());
    QVERIFY(std::fabs(stored_profile->visual_width - 6.5f) < 0.01f);
    QVERIFY(std::fabs(stored_profile->interaction_width - 8.45f) < 0.01f);
    QVERIFY(std::fabs(stored_profile->effective_length - 1.35f) < 0.01f);
    QVERIFY(std::fabs(stored_profile->damping - 0.8f) < 0.01f);

    const auto attached_profile
        = manager.find_stream_line_profile("cam-1", "north");
    QVERIFY(attached_profile.has_value());
    QVERIFY(
        std::fabs(attached_profile->visual_width - stored_profile->visual_width)
        < 0.01f
    );
    QCOMPARE(static_cast<int>(active_cell->draft_points_pct().size()), 0);
    QCOMPARE(panel.current_active_line_profile().name, QString());

    const auto missing_template = actions.apply_active_template(
        QStringLiteral("cam-1"),
        template_apply_settings {
            .template_name = QStringLiteral(" missing "),
            .color = QColor(Qt::yellow),
            .width_text = QStringLiteral("thin"),
            .length_text = QStringLiteral("short"),
            .response_text = QStringLiteral("dry"),
        },
        *active_cell
    );

    QCOMPARE(
        missing_template.status,
        active_edit_actions::template_apply_status::unknown_template
    );
    QCOMPARE(
        missing_template.settings.template_name, QStringLiteral("missing")
    );

    const auto template_result = actions.apply_active_template(
        QStringLiteral("cam-1"),
        template_apply_settings {
            .template_name = QStringLiteral(" north "),
            .color = QColor(Qt::yellow),
            .width_text = QStringLiteral("thin"),
            .length_text = QStringLiteral("short"),
            .response_text = QStringLiteral("dry"),
        },
        *active_cell
    );

    QCOMPARE(
        template_result.status,
        active_edit_actions::template_apply_status::applied
    );
    QCOMPARE(template_result.settings.template_name, QStringLiteral("north"));
    QCOMPARE(template_result.line.template_name, QStringLiteral("north"));
    QCOMPARE(template_result.line.color, QColor(Qt::yellow));
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-1").size()), 1);
    QCOMPARE(
        static_cast<int>(session.stream_lines(QStringLiteral("cam-1")).size()),
        2
    );
    QCOMPARE(panel.current_active_template_settings().template_name, QString());
    const auto updated_global = manager.find_line_profile("north");
    QVERIFY(updated_global.has_value());
    QVERIFY(
        std::fabs(updated_global->visual_width - stored_profile->visual_width)
        < 0.01f
    );
    const auto updated_stream
        = manager.find_stream_line_profile("cam-1", "north");
    QVERIFY(updated_stream.has_value());
    QVERIFY(std::fabs(updated_stream->visual_width - 2.0f) < 0.01f);
    QVERIFY(std::fabs(updated_stream->interaction_width - 2.0f) < 0.01f);
    QVERIFY(std::fabs(updated_stream->effective_length - 0.75f) < 0.01f);
    QVERIFY(std::fabs(updated_stream->damping - 0.25f) < 0.01f);

    active_cell->set_draft_points_pct(
        {
            QPointF(11.0, 12.0),
            QPointF(40.0, 42.0),
        }
    );
    const auto previous_count = static_cast<int>(
        session.stream_lines(QStringLiteral("cam-1")).size()
    );
    const auto failed_save = actions.save_active_line(
        QStringLiteral("missing-stream"),
        line_profile {
            .name = QStringLiteral("orphan"),
            .color = QColor(Qt::red),
            .closed = false,
            .width_text = QStringLiteral("medium"),
            .length_text = QStringLiteral("medium"),
            .response_text = QStringLiteral("balanced"),
        },
        *active_cell
    );

    QCOMPARE(
        failed_save.status, active_edit_actions::line_save_status::core_error
    );
    QCOMPARE(
        static_cast<int>(session.stream_lines(QStringLiteral("cam-1")).size()),
        previous_count
    );
    QCOMPARE(
        static_cast<int>(
            session.stream_lines(QStringLiteral("missing-stream")).size()
        ),
        0
    );
    QCOMPARE(static_cast<int>(active_cell->draft_points_pct().size()), 2);
}

void main_window_tests::actions_save_variant_detaches_source() {
    settings_panel panel;
    stream_board board;
    stream_widget_bridge bridge(&board, &panel);
    active_edit_session session;
    active_edit_controller controller(session, bridge);
    yodau::core::stream_manager manager;
    active_edit_actions actions(&manager, session, bridge, controller);

    manager.add_stream("/tmp/cam-edit.mp4", "cam-edit", "file", true);

    const stream_settings active_settings {
        .stream_name = QStringLiteral("cam-edit"),
        .labels_enabled = true,
        .algorithm_id = QStringLiteral("motion_baseline"),
        .algorithm_preset = QStringLiteral("balanced"),
        .algorithm_overlay_enabled = false,
    };
    auto* grid_tile = bridge.show_stream_in_grid(
        QStringLiteral("cam-edit"), active_settings, session,
        stream_widget_bridge::grid_stream_binding {
            .path = QStringLiteral("/tmp/cam-edit.mp4"),
            .type = QStringLiteral("file"),
            .loop = true,
        }
    );
    QVERIFY(grid_tile != nullptr);
    bridge.apply_active_stream(
        QStringLiteral("cam-edit"), active_settings, session
    );
    bridge.sync_active_persistent(QStringLiteral("cam-edit"), session);

    auto* active_cell = board.active_cell();
    QVERIFY(active_cell != nullptr);
    active_cell->set_draft_points_pct(
        {
            QPointF(10.0, 10.0),
            QPointF(55.0, 20.0),
            QPointF(80.0, 70.0),
        }
    );

    const auto initial_line = actions.save_active_line(
        QStringLiteral("cam-edit"),
        line_profile {
            .name = QStringLiteral("north"),
            .color = QColor(Qt::green),
            .closed = true,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        },
        *active_cell
    );
    QCOMPARE(initial_line.status, active_edit_actions::line_save_status::saved);
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-edit").size()), 1);
    QCOMPARE(
        QString::fromStdString(manager.stream_lines("cam-edit").front()),
        QStringLiteral("north")
    );

    const line_edit_request preview_request {
        .stream_name = QStringLiteral("cam-edit"),
        .source_line_name = QStringLiteral("north"),
        .profile = line_profile {
            .name = QStringLiteral("north_alt"),
            .color = QColor(Qt::green),
            .closed = true,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        },
        .points_pct = {
            QPointF(10.0, 10.0),
            QPointF(45.0, 30.0),
            QPointF(80.0, 70.0),
        },
    };
    const line_edit_request applied_preview
        = controller.apply_line_edit_preview(preview_request);
    QCOMPARE(applied_preview.source_line_name, QStringLiteral("north"));
    QVERIFY(active_cell->has_line_edit_preview());
    QCOMPARE(
        active_cell->line_edit_preview_name(), QStringLiteral("north_alt")
    );
    QVERIFY(!active_cell->is_drawing_enabled());

    const auto edit_result = actions.save_active_line_edit(
        QStringLiteral("cam-edit"), preview_request
    );

    QCOMPARE(
        edit_result.status, active_edit_actions::line_edit_save_status::saved
    );
    QCOMPARE(edit_result.request.source_line_name, QStringLiteral("north"));
    QCOMPARE(edit_result.final_name, QStringLiteral("north_alt"));
    QCOMPARE(edit_result.point_count, 3);
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-edit").size()), 1);
    QCOMPARE(
        QString::fromStdString(manager.stream_lines("cam-edit").front()),
        QStringLiteral("north_alt")
    );
    QCOMPARE(
        static_cast<int>(
            session.stream_lines(QStringLiteral("cam-edit")).size()
        ),
        1
    );
    QCOMPARE(
        session.stream_lines(QStringLiteral("cam-edit")).front().template_name,
        QStringLiteral("north_alt")
    );
    QVERIFY(session.has_template(QStringLiteral("north")));
    QVERIFY(session.has_template(QStringLiteral("north_alt")));
    QVERIFY(!active_cell->has_line_edit_preview());
}

void main_window_tests::actions_detach_preserves_template() {
    settings_panel panel;
    stream_board board;
    stream_widget_bridge bridge(&board, &panel);
    active_edit_session session;
    active_edit_controller controller(session, bridge);
    yodau::core::stream_manager manager;
    active_edit_actions actions(&manager, session, bridge, controller);

    manager.add_stream("/tmp/cam-detach.mp4", "cam-detach", "file", true);

    const stream_settings active_settings {
        .stream_name = QStringLiteral("cam-detach"),
        .labels_enabled = true,
        .algorithm_id = QStringLiteral("motion_baseline"),
        .algorithm_preset = QStringLiteral("balanced"),
        .algorithm_overlay_enabled = false,
    };
    auto* grid_tile = bridge.show_stream_in_grid(
        QStringLiteral("cam-detach"), active_settings, session,
        stream_widget_bridge::grid_stream_binding {
            .path = QStringLiteral("/tmp/cam-detach.mp4"),
            .type = QStringLiteral("file"),
            .loop = true,
        }
    );
    QVERIFY(grid_tile != nullptr);
    bridge.apply_active_stream(
        QStringLiteral("cam-detach"), active_settings, session
    );
    bridge.sync_active_persistent(QStringLiteral("cam-detach"), session);

    auto* active_cell = board.active_cell();
    QVERIFY(active_cell != nullptr);
    active_cell->set_draft_points_pct(
        {
            QPointF(15.0, 20.0),
            QPointF(70.0, 35.0),
        }
    );

    const auto initial_line = actions.save_active_line(
        QStringLiteral("cam-detach"),
        line_profile {
            .name = QStringLiteral("north"),
            .color = QColor(Qt::green),
            .closed = false,
            .width_text = QStringLiteral("string_heavy"),
            .length_text = QStringLiteral("long"),
            .response_text = QStringLiteral("resonant"),
        },
        *active_cell
    );
    QCOMPARE(initial_line.status, active_edit_actions::line_save_status::saved);
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-detach").size()), 1);
    QCOMPARE(
        static_cast<int>(
            session.stream_lines(QStringLiteral("cam-detach")).size()
        ),
        1
    );
    QVERIFY(session.has_template(QStringLiteral("north")));

    const auto detach_result = actions.detach_stream_line(
        QStringLiteral("cam-detach"), QStringLiteral("north")
    );

    QCOMPARE(
        detach_result.status, active_edit_actions::line_detach_status::detached
    );
    QCOMPARE(detach_result.line_name, QStringLiteral("north"));
    QCOMPARE(static_cast<int>(manager.stream_lines("cam-detach").size()), 0);
    QCOMPARE(
        static_cast<int>(
            session.stream_lines(QStringLiteral("cam-detach")).size()
        ),
        0
    );
    QVERIFY(session.has_template(QStringLiteral("north")));
}

// NOLINTEND(readability-convert-member-functions-to-static)
