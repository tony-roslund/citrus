#pragma once

#include "filepicker.h"

#include <QDBusObjectPath>
#include <QVariantMap>

// Opens native file and folder choosers via xdg-desktop-portal over D-Bus
// instead of QFileDialog (pattern follows Omacut, MIT).
class PortalFilePicker : public FilePicker {
    Q_OBJECT

public:
    explicit PortalFilePicker(QObject *parent = nullptr);

    void openFiles(const QString &title) override;
    void chooseDirectory(const QString &title) override;

private slots:
    void onFilesResponse(uint response, const QVariantMap &results);
    void onDirectoryResponse(uint response, const QVariantMap &results);

private:
    void sendRequest(const QString &title, const QVariantMap &options, const char *responseSlot);
    QString m_activePath;
    const char *m_activeSlot = nullptr;
};
