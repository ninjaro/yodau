#ifdef YODAU_FEATURE_APPEARANCE
#include <appearance/presets.hpp>
#endif
#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <memory>
#include <shared_ui/qt/localization.hpp>

#include "shell/main_window.hpp"
#include "shell/str_label.hpp"

#include <shared_ui/qt/touch_kit.hpp>

#include "monitor/client.hpp"
#include "monitor/qt/gui_heartbeat.hpp"

#ifdef KC_KDE
#include <KAboutData>
#include <KLocalizedString>
#endif

#ifndef ECOSYSTEM_PROJECT_VERSION
#define ECOSYSTEM_PROJECT_VERSION "1.0.0"
#endif

int main(int argc, char* argv[]) {
#ifdef Q_OS_ANDROID
    // Analysis consumes CPU-readable images. MediaCodec surface frames from
    // the Android FFmpeg backend cannot be read back on the supported targets.
    if (!qEnvironmentVariableIsSet("QT_FFMPEG_DECODING_HW_DEVICE_TYPES"))
        qputenv("QT_FFMPEG_DECODING_HW_DEVICE_TYPES", ",");
#endif
    QApplication app(argc, argv);
#ifdef Q_OS_ANDROID
    shared_ui::qt::prepare_touch_application(shared_ui::qt::material::system);
#endif
    QCoreApplication::setApplicationName(QStringLiteral("yodau"));
    QCoreApplication::setOrganizationName(QStringLiteral("yodau"));
    QCoreApplication::setApplicationVersion(
        QString::fromLatin1(ECOSYSTEM_PROJECT_VERSION)
    );
    QGuiApplication::setApplicationDisplayName(QStringLiteral("yodau"));
    QGuiApplication::setWindowIcon(
        QIcon::fromTheme(
            QStringLiteral("org.ninjaro.yodau"),
            QIcon(QStringLiteral(":/yodau/brand/bug.svg"))
        )
    );
    QCommandLineParser parser;

#ifdef KC_KDE
    KLocalizedString::setApplicationDomain("yodau");
    QGuiApplication::setDesktopFileName(QStringLiteral("org.ninjaro.yodau"));

    const auto about = [] {
        KAboutData about_data(
            QStringLiteral("yodau"), QStringLiteral("yodau"),
            QString::fromLatin1(ECOSYSTEM_PROJECT_VERSION),
            yodau_ui::tr("YEAR OF THE DEPEND ADULT UNDERGARMENT"),
            KAboutLicense::MIT, QStringLiteral("(c) 2025, Yaroslav Riabtsev"),
            QString(), QStringLiteral("https://github.com/ninjaro/yodau"),
            QStringLiteral("yaroslav.riabtsev@rwth-aachen.de")
        );

        about_data.addAuthor(
            QStringLiteral("Yaroslav Riabtsev"),
            yodau_ui::tr("Original author"),
            QStringLiteral("yaroslav.riabtsev@rwth-aachen.de"),
            QStringLiteral("https://github.com/ninjaro"),
            QStringLiteral("ninjaro")
        );

        return about_data;
    };
    auto about_data = about();
    KAboutData::setApplicationData(about_data);

    about_data.setupCommandLine(&parser);
    parser.process(app);
    about_data.processCommandLine(&parser);
#else
    parser.setApplicationDescription(
        QStringLiteral("YEAR OF THE DEPEND ADULT UNDERGARMENT")
    );
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);
#endif

#ifdef YODAU_FEATURE_APPEARANCE
    appearance::install();
#endif
    shared_ui::qt::localization languages(QStringLiteral("yodau"));
#ifdef KC_KDE
    const auto localize_desktop = [&] {
        KLocalizedString::setLanguages({ languages.language() });
        KAboutData::setApplicationData(about());
    };
    localize_desktop();
#endif
    static_cast<void>(monitor::start_process("yodau"));
    monitor::qt::gui_heartbeat gui_watchdog(&app);

    auto window = std::make_unique<main_window>();
    QObject::connect(
        &languages, &shared_ui::qt::localization::change_requested, &app, [&] {
            if (!window->can_change_language()) {
                languages.defer(window.get());
                return;
            }
            const auto geometry = window->saveGeometry();
            window.reset();
            languages.apply();
#ifdef KC_KDE
            localize_desktop();
#endif
            window = std::make_unique<main_window>();
            window->setAttribute(Qt::WA_DeleteOnClose, false);
            window->restoreGeometry(geometry);
            window->show();
        }
    );
    // main() owns cleanup in both profiles; KMainWindow otherwise deletes
    // itself on close while this unique_ptr still owns it.
    window->setAttribute(Qt::WA_DeleteOnClose, false);
#ifdef KC_KDE
    // KMainWindow holds a quit lock until destruction. End the event loop on
    // last-window close so the entrypoint can destroy its owned window once.
    QObject::connect(
        &app, &QGuiApplication::lastWindowClosed, &app, &QCoreApplication::quit
    );
#endif
    window->show();

    const int result = QApplication::exec();
    window.reset();
    return result;
}
