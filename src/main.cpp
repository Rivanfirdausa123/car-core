#include "bus_monitor.h"
#include "car_state.h"
#include "core_link.h"
#include "display_settings.h"
#include "local_body.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSurfaceFormat>
#include <QTimer>
#include <QtQml>

int main(int argc, char* argv[])
{
    // Shapes (icons, the car outline) need multisampling for smooth edges.
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("car-core"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Car"));
    QGuiApplication::setApplicationVersion(QStringLiteral(CORE_VERSION));

    QCommandLineParser args;
    args.setApplicationDescription(QStringLiteral("Portrait centre screen for the body functions of a car, on SocketCAN."));
    args.addHelpOption();
    args.addVersionOption();
    const QCommandLineOption interfaceOption({QStringLiteral("i"), QStringLiteral("interface")},
                                             QStringLiteral("CAN interface."), QStringLiteral("name"),
                                             QStringLiteral("vcan0"));
    const QCommandLineOption offlineOption(QStringLiteral("no-can"), QStringLiteral("Run without a CAN interface."));
    const QCommandLineOption fullscreenOption({QStringLiteral("f"), QStringLiteral("fullscreen")},
                                              QStringLiteral("Start full screen."));
    const QCommandLineOption sheetOption(QStringLiteral("sheet"),
                                         QStringLiteral("Open with a panel up: lights, windows or drive."),
                                         QStringLiteral("name"));
    const QCommandLineOption serviceOption(QStringLiteral("service"),
                                           QStringLiteral("Open on the service screen (normally: hold the clock)."));
    const QCommandLineOption screenshotOption(QStringLiteral("screenshot"),
                                              QStringLiteral("Save the window to a PNG after a few seconds and quit."),
                                              QStringLiteral("file"));
    const QCommandLineOption themeOption(QStringLiteral("theme"),
                                         QStringLiteral("light or dark for this run, without saving it."),
                                         QStringLiteral("mode"));
    args.addOptions({interfaceOption, offlineOption, fullscreenOption, sheetOption, serviceOption, themeOption,
                     screenshotOption});
    args.process(app);

    CarState car;
    BusMonitor bus;
    qmlRegisterSingletonInstance("Vehicle", 1, 0, "Car", &car);
    qmlRegisterSingletonInstance("Vehicle", 1, 0, "Bus", &bus);

    DisplaySettings display;
    if (args.isSet(themeOption)) {
        const QString mode = args.value(themeOption);
        if (mode != QLatin1String("light") && mode != QLatin1String("dark")) {
            qWarning("--theme takes light or dark");
            return 2;
        }
        display.force(mode == QLatin1String("light"));
    }
    qmlRegisterSingletonInstance("Vehicle", 1, 0, "Display", &display);
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/style/Theme.qml")), "Style", 1, 0, "Theme");

    LocalBody local(&car);
    CoreLink* link = nullptr;
    if (!args.isSet(offlineOption)) {
        link = new CoreLink(&car, &bus, args.value(interfaceOption), &app);
        link->setLocalBody(&local);
    } else {
        local.takeCommandsItself();
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("startSheet"), args.value(sheetOption)},
        {QStringLiteral("startService"), args.isSet(serviceOption)},
    });
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [](QObject* object, const QUrl&) {
            if (!object) {
                QCoreApplication::exit(1);
            }
        },
        Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    if (args.isSet(fullscreenOption)) {
        if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst())) {
            window->showFullScreen();
        }
    }

    if (link) {
        link->start();
    }

    // For the pictures in docs/
    if (args.isSet(screenshotOption)) {
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
        const QString file = args.value(screenshotOption);
        QTimer::singleShot(3000, &app, [window, file] {
            const QImage shot = window->grabWindow();
            if (!shot.save(file)) {
                qWarning("could not save %s (%dx%d)", qPrintable(file), shot.width(), shot.height());
            }
            QCoreApplication::quit();
        });
    }
    return QGuiApplication::exec();
}
