#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

// Abstract file picker behind xdg-desktop-portal so tests can inject a fake
// picker without opening a system dialog.
class FilePicker : public QObject {
    Q_OBJECT

public:
    explicit FilePicker(QObject *parent = nullptr) : QObject(parent) {}
    ~FilePicker() override = default;

    virtual void openFiles(const QString &title) = 0;
    virtual void chooseDirectory(const QString &title) = 0;

signals:
    void filesSelected(const QStringList &paths);
    void directorySelected(const QString &path);
    void failed(const QString &message);
};
