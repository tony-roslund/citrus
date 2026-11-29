// citrus — Floating radial file converter and quick tools for Omarchy.

#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QUrl>
#include <unistd.h>

#include "backend.h"
#include "cli.h"
#include "overlay.h"
#include "portalfilepicker.h"
#include "theme.h"
#include "translator.h"

namespace {

QString instanceSocketName() {
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (!runtime.isEmpty())
        return runtime + "/citrus.sock";
    return QString("citrus-overlay-%1").arg(static_cast<unsigned long>(::getuid()));
}

bool notifyRunningInstance(const QStringList &initialFiles) {
    QLocalSocket socket;
    socket.connectToServer(instanceSocketName());
    if (!socket.waitForConnected(120))
        return false;

    QByteArray payload = initialFiles.isEmpty()
        ? QByteArray("TOGGLE\n")
        : QByteArray("FILES\n") + initialFiles.join('\n').toUtf8() + '\n';
    socket.write(payload);
    socket.flush();
    socket.waitForBytesWritten(300);
    socket.disconnectFromServer();
    return true;
}

}  // namespace

int main(int argc, char *argv[]) {
    const bool headless = Cli::isHeadlessCommand(argc, argv);
    if (headless && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    else if (!headless && qEnvironmentVariable("QT_QPA_PLATFORM") != "offscreen")
        qputenv("QT_WAYLAND_SHELL_INTEGRATION", "layer-shell");

    QGuiApplication app(argc, argv);
    app.setApplicationName("citrus");
    app.setApplicationVersion("0.2.0");

    if (headless)
        return Cli::run(app.arguments());

    const QStringList args = app.arguments();
    const bool startDocked = args.contains("--dock");
    const QStringList initialFiles = Cli::guiInitialFiles(args);

    // Single-instance toggle: invoking Citrus again while already floating
    // either dismisses it cleanly (no args) or loads the new files at cursor.
    if (notifyRunningInstance(initialFiles))
        return 0;

    // Matches the window to citrus.desktop, so the compositor and launcher
    // associate the app with its icon.
    app.setDesktopFileName("citrus");
    app.setWindowIcon(QIcon::fromTheme("citrus"));

    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    PortalFilePicker picker;
    Backend backend(&picker);
    OverlayController overlay;

    if (!initialFiles.isEmpty()) {
        backend.addPaths(initialFiles);
    } else {
        // Automatically pick up files copied in Nautilus/Thunar/Dolphin so
        // Ctrl+C + summon pops the radial wheel straight under the cursor.
        backend.tryLoadClipboardFiles();
    }

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::refreshTranslations);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("overlay", &overlay);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!win)
        return 1;

    // Attach Wayland layer-shell BEFORE mapping the window so Hyprland places
    // Citrus on the overlay layer without tiling or chrome.
    overlay.attach(win, startDocked);
    win->show();

    // Listen for second invocations (toggle off or load new files).
    QLocalServer server;
    QLocalServer::removeServer(instanceSocketName());
    if (server.listen(instanceSocketName())) {
        QObject::connect(&server, &QLocalServer::newConnection, &app, [&]() {
            while (QLocalSocket *client = server.nextPendingConnection()) {
                QObject::connect(client, &QLocalSocket::readyRead, &app, [&, client]() {
                    const QString data = QString::fromUtf8(client->readAll()).trimmed();
                    if (data == "TOGGLE") {
                        if (!backend.busy())
                            app.quit();
                    } else if (data.startsWith("FILES\n")) {
                        const QStringList paths = data.mid(6).split('\n', Qt::SkipEmptyParts);
                        if (!paths.isEmpty()) {
                            backend.replacePaths(paths);
                            overlay.positionAtCursor();
                        }
                    }
                    client->deleteLater();
                });
            }
        });
    }

    return app.exec();
}
