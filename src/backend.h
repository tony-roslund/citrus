#pragma once

#include "converter.h"
#include "filepicker.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QUrl>
#include <QVariantList>
#include <atomic>

// Application state and async conversion coordinator exposed to QML as `backend`.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY filesChanged)
    Q_PROPERTY(bool hasActiveFiles READ hasActiveFiles NOTIFY filesChanged)
    Q_PROPERTY(bool previewingDrag READ previewingDrag NOTIFY filesChanged)
    Q_PROPERTY(qint64 totalInputBytes READ totalInputBytes NOTIFY filesChanged)
    Q_PROPERTY(QString categoryId READ categoryId NOTIFY filesChanged)
    Q_PROPERTY(QString categoryLabel READ categoryLabel NOTIFY filesChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(QVariantList wheelActions READ wheelActions NOTIFY actionsChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex NOTIFY selectedIndexChanged)
    Q_PROPERTY(QString outputDirectory READ outputDirectory NOTIFY outputDirectoryChanged)
    Q_PROPERTY(QString outputDirectoryLabel READ outputDirectoryLabel NOTIFY outputDirectoryChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int progressCurrent READ progressCurrent NOTIFY progressChanged)
    Q_PROPERTY(int progressTotal READ progressTotal NOTIFY progressChanged)
    Q_PROPERTY(double progressFraction READ progressFraction NOTIFY progressChanged)
    Q_PROPERTY(QString progressFile READ progressFile NOTIFY progressChanged)
    Q_PROPERTY(QString statusKind READ statusKind NOTIFY statusChanged)
    Q_PROPERTY(QString statusTitle READ statusTitle NOTIFY statusChanged)
    Q_PROPERTY(QString statusDetail READ statusDetail NOTIFY statusChanged)
    Q_PROPERTY(QString qrResult READ qrResult NOTIFY statusChanged)
    Q_PROPERTY(QString lastOutputPath READ lastOutputPath NOTIFY statusChanged)
    Q_PROPERTY(qint64 lastInputBytes READ lastInputBytes NOTIFY statusChanged)
    Q_PROPERTY(qint64 lastOutputBytes READ lastOutputBytes NOTIFY statusChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)

public:
    explicit Backend(FilePicker *picker = nullptr, QObject *parent = nullptr);
    ~Backend() override;

    QVariantList files() const;
    int fileCount() const { return activeFiles().size(); }
    bool hasActiveFiles() const { return !activeFiles().isEmpty(); }
    bool previewingDrag() const { return !m_previewFiles.isEmpty(); }
    qint64 totalInputBytes() const;
    QString categoryId() const;
    QString categoryLabel() const;
    QString mode() const { return m_mode; }
    QVariantList wheelActions() const;
    int selectedIndex() const { return m_selectedIndex; }
    QString outputDirectory() const { return m_outputDirectory; }
    QString outputDirectoryLabel() const;

    bool busy() const { return m_busy; }
    int progressCurrent() const { return m_progressCurrent; }
    int progressTotal() const { return m_progressTotal; }
    double progressFraction() const;
    QString progressFile() const { return m_progressFile; }

    QString statusKind() const { return m_statusKind; }
    QString statusTitle() const { return m_statusTitle; }
    QString statusDetail() const { return m_statusDetail; }
    QString qrResult() const { return m_qrResult; }
    QString lastOutputPath() const { return m_lastOutputPath; }
    qint64 lastInputBytes() const { return m_lastInputBytes; }
    qint64 lastOutputBytes() const { return m_lastOutputBytes; }

    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }

    Q_INVOKABLE void addUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void addPaths(const QStringList &paths);
    Q_INVOKABLE void replacePaths(const QStringList &paths);
    Q_INVOKABLE bool tryLoadClipboardFiles();
    Q_INVOKABLE void previewUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void clearPreview();
    Q_INVOKABLE void dropAndRun(const QList<QUrl> &urls, int sliceIndex);
    Q_INVOKABLE void pasteFromClipboard();
    Q_INVOKABLE void removeFile(int index);
    Q_INVOKABLE void clearFiles();

    Q_INVOKABLE void openFileDialog();
    Q_INVOKABLE void chooseOutputDirectory();
    Q_INVOKABLE void resetOutputDirectory();

    Q_INVOKABLE void setMode(const QString &mode);
    Q_INVOKABLE void toggleMode();
    Q_INVOKABLE void selectSlice(int index);
    Q_INVOKABLE void stepSelection(int delta);

    Q_INVOKABLE void runSelectedAction();
    Q_INVOKABLE void runActionByIndex(int index);
    Q_INVOKABLE void runActionById(const QString &actionId);
    Q_INVOKABLE void cancel();

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void revealLastOutput();
    Q_INVOKABLE void copyQrResult();
    Q_INVOKABLE void dismissStatus();

    // Rebuilds localized wheel labels after a live Omarchy language switch.
    Q_INVOKABLE void refreshTranslations();

signals:
    void filesChanged();
    void modeChanged();
    void actionsChanged();
    void selectedIndexChanged();
    void outputDirectoryChanged();
    void busyChanged();
    void progressChanged();
    void statusChanged();
    void historyChanged();

private:
    struct UndoEntry {
        QStringList inputFiles;
        QString mode;
        QString actionId;
        QString outputDirectory;
        QStringList generatedPaths;
    };

    const QStringList &activeFiles() const { return m_previewFiles.isEmpty() ? m_files : m_previewFiles; }
    void rebuildActions();
    void startBatch(const QString &actionId);
    void finishBatch(const BatchResult &result);
    void setStatus(const QString &kind, const QString &title, const QString &detail = {},
                   const QString &qr = {}, const QString &outputPath = {},
                   qint64 inBytes = 0, qint64 outBytes = 0);

    FilePicker *m_picker = nullptr;
    QStringList m_files;
    QStringList m_previewFiles;
    QString m_mode = "convert";
    QList<ActionSpec> m_actions;
    int m_selectedIndex = 0;
    QString m_outputDirectory;

    bool m_busy = false;
    int m_progressCurrent = 0;
    int m_progressTotal = 0;
    QString m_progressFile;
    QThread *m_workerThread = nullptr;
    std::atomic<bool> m_cancelled{false};

    QString m_statusKind;
    QString m_statusTitle;
    QString m_statusDetail;
    int m_lastSavedCount = 0;
    QString m_qrResult;
    QString m_lastOutputPath;
    qint64 m_lastInputBytes = 0;
    qint64 m_lastOutputBytes = 0;

    QList<UndoEntry> m_undoStack;
    QList<UndoEntry> m_redoStack;
};
