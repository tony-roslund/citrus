// Portal file picker follows Omacut (MIT, David Heinemeier Hansson).
#include "portalfilepicker.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QUrl>
#include <QUuid>

namespace {
constexpr auto kPortalService = "org.freedesktop.portal.Desktop";
constexpr auto kPortalPath = "/org/freedesktop/portal/desktop";
constexpr auto kFileChooserInterface = "org.freedesktop.portal.FileChooser";
constexpr auto kRequestInterface = "org.freedesktop.portal.Request";
}

PortalFilePicker::PortalFilePicker(QObject *parent) : FilePicker(parent) {}

void PortalFilePicker::openFiles(const QString &title) {
    QVariantMap options;
    options.insert("multiple", true);
    sendRequest(title, options, SLOT(onFilesResponse(uint,QVariantMap)));
}

void PortalFilePicker::chooseDirectory(const QString &title) {
    QVariantMap options;
    options.insert("directory", true);
    options.insert("multiple", false);
    sendRequest(title, options, SLOT(onDirectoryResponse(uint,QVariantMap)));
}

void PortalFilePicker::sendRequest(const QString &title, const QVariantMap &baseOptions, const char *responseSlot) {
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        emit failed(tr("Cannot open file chooser: D-Bus session bus is unavailable."));
        return;
    }

    if (!m_activePath.isEmpty() && m_activeSlot) {
        bus.disconnect(kPortalService, m_activePath, kRequestInterface, "Response", this, m_activeSlot);
        m_activePath.clear();
        m_activeSlot = nullptr;
    }

    const QString token = "citrus_" + QUuid::createUuid().toString(QUuid::Id128);
    QString sender = bus.baseService();
    sender.remove(0, 1);
    sender.replace('.', '_');
    const QString predictedPath = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);

    // Subscribe before invoking OpenFile so fast portal responses cannot race ahead.
    bus.connect(kPortalService, predictedPath, kRequestInterface, "Response", this, responseSlot);
    m_activePath = predictedPath;
    m_activeSlot = responseSlot;

    QVariantMap options = baseOptions;
    options.insert("handle_token", token);

    QDBusMessage message = QDBusMessage::createMethodCall(kPortalService, kPortalPath, kFileChooserInterface, "OpenFile");
    message << QString() << title << options;

    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, responseSlot]() {
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            auto session = QDBusConnection::sessionBus();
            if (!m_activePath.isEmpty() && m_activeSlot)
                session.disconnect(kPortalService, m_activePath, kRequestInterface, "Response", this, m_activeSlot);
            m_activePath.clear();
            m_activeSlot = nullptr;
            emit failed(tr("File chooser unavailable: %1").arg(reply.error().message()));
            return;
        }
        const QString actualPath = reply.value().path();
        if (!actualPath.isEmpty() && actualPath != m_activePath) {
            auto session = QDBusConnection::sessionBus();
            session.disconnect(kPortalService, m_activePath, kRequestInterface, "Response", this, responseSlot);
            session.connect(kPortalService, actualPath, kRequestInterface, "Response", this, responseSlot);
            m_activePath = actualPath;
        }
    });
}

void PortalFilePicker::onFilesResponse(uint response, const QVariantMap &results) {
    if (!m_activePath.isEmpty() && m_activeSlot) {
        QDBusConnection::sessionBus().disconnect(kPortalService, m_activePath, kRequestInterface, "Response",
                                                 this, m_activeSlot);
        m_activePath.clear();
        m_activeSlot = nullptr;
    }
    if (response != 0)
        return;

    QStringList paths;
    for (const QString &uri : results.value("uris").toStringList()) {
        const QUrl url(uri);
        const QString local = url.isLocalFile() ? url.toLocalFile() : uri;
        if (!local.isEmpty())
            paths.append(local);
    }
    if (!paths.isEmpty())
        emit filesSelected(paths);
}

void PortalFilePicker::onDirectoryResponse(uint response, const QVariantMap &results) {
    if (!m_activePath.isEmpty() && m_activeSlot) {
        QDBusConnection::sessionBus().disconnect(kPortalService, m_activePath, kRequestInterface, "Response",
                                                 this, m_activeSlot);
        m_activePath.clear();
        m_activeSlot = nullptr;
    }
    if (response != 0)
        return;

    const QStringList uris = results.value("uris").toStringList();
    if (uris.isEmpty())
        return;
    const QUrl url(uris.first());
    const QString local = url.isLocalFile() ? url.toLocalFile() : uris.first();
    if (!local.isEmpty())
        emit directorySelected(local);
}
