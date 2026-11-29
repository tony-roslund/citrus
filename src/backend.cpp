#include "backend.h"

#include <QClipboard>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QVariantMap>

Backend::Backend(FilePicker *picker, QObject *parent)
    : QObject(parent), m_picker(picker) {
    if (m_picker) {
        connect(m_picker, &FilePicker::filesSelected, this, &Backend::addPaths);
        connect(m_picker, &FilePicker::directorySelected, this, [this](const QString &path) {
            if (path.isEmpty() || !QFileInfo(path).isDir())
                return;
            m_outputDirectory = path;
            emit outputDirectoryChanged();
        });
        connect(m_picker, &FilePicker::failed, this, [this](const QString &message) {
            setStatus("error", tr("File picker error"), message);
        });
    }
}

Backend::~Backend() {
    if (m_workerThread) {
        m_cancelled.store(true);
        m_workerThread->quit();
        m_workerThread->wait(3000);
        delete m_workerThread;
        m_workerThread = nullptr;
    }
}

QVariantList Backend::files() const {
    QVariantList list;
    list.reserve(m_files.size());
    for (const QString &path : m_files) {
        const QFileInfo info(path);
        QVariantMap item;
        item.insert("path", path);
        item.insert("name", info.fileName());
        item.insert("extension", Converter::normalizedExtension(path).toUpper());
        item.insert("sizeBytes", static_cast<double>(Converter::pathSizeBytes(path)));
        item.insert("category", Converter::categoryId(Converter::detectCategory(path)));
        list.append(item);
    }
    return list;
}

qint64 Backend::totalInputBytes() const {
    qint64 total = 0;
    for (const QString &path : m_files)
        total += Converter::pathSizeBytes(path);
    return total;
}

QString Backend::categoryId() const {
    return Converter::categoryId(Converter::detectBatchCategory(m_files));
}

QString Backend::categoryLabel() const {
    return Converter::categoryLabel(Converter::detectBatchCategory(m_files));
}

QVariantList Backend::wheelActions() const {
    QVariantList list;
    list.reserve(m_actions.size());
    for (const auto &action : m_actions) {
        QVariantMap item;
        item.insert("id", action.id);
        item.insert("mode", action.mode);
        item.insert("label", action.label);
        item.insert("subtitle", action.subtitle);
        item.insert("requiredTool", action.requiredTool);
        const bool enoughFiles = m_files.size() >= action.minFiles;
        const bool enabled = action.available && enoughFiles;
        item.insert("available", enabled);
        QString reason;
        if (!action.available)
            reason = tr("Requires %1").arg(action.requiredTool);
        else if (!enoughFiles)
            reason = tr("Add at least %1 files").arg(action.minFiles);
        item.insert("disabledReason", reason);
        list.append(item);
    }
    return list;
}

QString Backend::outputDirectoryLabel() const {
    if (m_outputDirectory.isEmpty())
        return tr("Beside originals");
    const QString name = QFileInfo(m_outputDirectory).fileName();
    return name.isEmpty() ? m_outputDirectory : name;
}

double Backend::progressFraction() const {
    if (m_progressTotal <= 0)
        return 0.0;
    return static_cast<double>(m_progressCurrent) / static_cast<double>(m_progressTotal);
}

void Backend::addUrls(const QList<QUrl> &urls) {
    QStringList paths;
    for (const QUrl &url : urls) {
        const QString local = url.isLocalFile() ? url.toLocalFile() : url.toString();
        if (!local.isEmpty())
            paths.append(local);
    }
    addPaths(paths);
}

void Backend::addPaths(const QStringList &paths) {
    if (m_busy)
        return;

    bool changed = false;
    int skipped = 0;
    for (const QString &raw : paths) {
        const QString trimmed = raw.trimmed();
        if (trimmed.isEmpty())
            continue;
        const QFileInfo info(trimmed);
        if (!info.exists()) {
            ++skipped;
            continue;
        }
        const QString canonical = info.absoluteFilePath();
        if (!m_files.contains(canonical)) {
            m_files.append(canonical);
            changed = true;
        }
    }

    if (changed) {
        dismissStatus();
        rebuildActions();
        emit filesChanged();
    } else if (skipped > 0) {
        setStatus("error", tr("File not found"), tr("Some dropped items do not exist on disk."));
    }
}

void Backend::pasteFromClipboard() {
    if (m_busy)
        return;
    const QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard || !clipboard->mimeData())
        return;

    const QMimeData *mime = clipboard->mimeData();
    if (mime->hasUrls()) {
        addUrls(mime->urls());
        return;
    }

    if (mime->hasText()) {
        QStringList paths;
        const QStringList lines = mime->text().split('\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QString clean = line.trimmed();
            if (clean.startsWith("file://")) {
                paths.append(QUrl(clean).toLocalFile());
            } else if (QFileInfo::exists(clean)) {
                paths.append(clean);
            }
        }
        if (!paths.isEmpty()) {
            addPaths(paths);
        } else {
            setStatus("info", tr("Clipboard has no file paths"),
                      tr("Copy files in your file manager or press O to browse."));
        }
    }
}

void Backend::removeFile(int index) {
    if (m_busy || index < 0 || index >= m_files.size())
        return;
    m_files.removeAt(index);
    rebuildActions();
    emit filesChanged();
}

void Backend::clearFiles() {
    if (m_busy || m_files.isEmpty())
        return;
    m_files.clear();
    dismissStatus();
    rebuildActions();
    emit filesChanged();
}

void Backend::openFileDialog() {
    if (m_busy)
        return;
    if (!m_picker) {
        setStatus("error", tr("File picker unavailable"),
                  tr("No xdg-desktop-portal file chooser is configured."));
        return;
    }
    m_picker->openFiles(tr("Open files to convert"));
}

void Backend::chooseOutputDirectory() {
    if (m_busy)
        return;
    if (!m_picker) {
        setStatus("error", tr("Folder picker unavailable"),
                  tr("No xdg-desktop-portal file chooser is configured."));
        return;
    }
    m_picker->chooseDirectory(tr("Choose output folder"));
}

void Backend::resetOutputDirectory() {
    if (m_outputDirectory.isEmpty())
        return;
    m_outputDirectory.clear();
    emit outputDirectoryChanged();
}

void Backend::setMode(const QString &mode) {
    if (m_busy)
        return;
    const QString normalized = (mode == "tool") ? "tool" : "convert";
    if (normalized == m_mode)
        return;
    m_mode = normalized;
    rebuildActions();
    emit modeChanged();
}

void Backend::toggleMode() {
    setMode(m_mode == "convert" ? "tool" : "convert");
}

void Backend::selectSlice(int index) {
    if (m_actions.isEmpty()) {
        if (m_selectedIndex != -1) {
            m_selectedIndex = -1;
            emit selectedIndexChanged();
        }
        return;
    }
    const int wrapped = ((index % m_actions.size()) + m_actions.size()) % m_actions.size();
    if (wrapped != m_selectedIndex) {
        m_selectedIndex = wrapped;
        emit selectedIndexChanged();
    }
}

void Backend::stepSelection(int delta) {
    if (m_actions.isEmpty())
        return;
    const int base = m_selectedIndex < 0 ? 0 : m_selectedIndex;
    selectSlice(base + delta);
}

void Backend::runSelectedAction() {
    if (m_files.isEmpty()) {
        openFileDialog();
        return;
    }
    if (m_selectedIndex >= 0 && m_selectedIndex < m_actions.size())
        runActionByIndex(m_selectedIndex);
}

void Backend::runActionByIndex(int index) {
    if (m_busy || index < 0 || index >= m_actions.size())
        return;
    selectSlice(index);
    startBatch(m_actions[index].id);
}

void Backend::runActionById(const QString &actionId) {
    if (m_busy)
        return;
    for (int i = 0; i < m_actions.size(); ++i) {
        if (m_actions[i].id == actionId) {
            selectSlice(i);
            startBatch(actionId);
            return;
        }
    }
}

void Backend::cancel() {
    if (!m_busy)
        return;
    m_cancelled.store(true);
}

void Backend::undo() {
    if (m_busy || m_undoStack.isEmpty())
        return;

    const UndoEntry entry = m_undoStack.takeLast();
    int removed = 0;
    for (const QString &path : entry.generatedPaths) {
        const QFileInfo info(path);
        if (!info.exists())
            continue;
        const bool ok = info.isDir() ? QDir(path).removeRecursively() : QFile::remove(path);
        if (ok)
            ++removed;
    }
    m_redoStack.append(entry);
    emit historyChanged();

    setStatus("info",
              tr("Undid last export"),
              tr("Removed %n generated item", "", removed));
}

void Backend::redo() {
    if (m_busy || m_redoStack.isEmpty())
        return;

    const UndoEntry entry = m_redoStack.takeLast();
    emit historyChanged();

    // Restore the batch inputs and re-run the action cleanly.
    m_files = entry.inputFiles;
    m_mode = entry.mode;
    m_outputDirectory = entry.outputDirectory;
    rebuildActions();
    emit filesChanged();
    emit modeChanged();
    emit outputDirectoryChanged();
    startBatch(entry.actionId);
}

void Backend::revealLastOutput() {
    if (m_lastOutputPath.isEmpty())
        return;

    // Ask the desktop file manager to highlight the generated file via D-Bus.
    QDBusMessage msg = QDBusMessage::createMethodCall(
        "org.freedesktop.FileManager1",
        "/org/freedesktop/FileManager1",
        "org.freedesktop.FileManager1",
        "ShowItems");
    const QStringList uris{QUrl::fromLocalFile(m_lastOutputPath).toString()};
    msg << uris << QString("citrus");
    if (QDBusConnection::sessionBus().isConnected()) {
        const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 1000);
        if (reply.type() != QDBusMessage::ErrorMessage)
            return;
    }

    const QFileInfo info(m_lastOutputPath);
    const QString folder = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void Backend::copyQrResult() {
    if (m_qrResult.isEmpty())
        return;
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(m_qrResult);
    setStatus("success", tr("Copied to clipboard"), m_qrResult, m_qrResult);
}

void Backend::dismissStatus() {
    if (m_statusKind.isEmpty())
        return;
    setStatus({}, {});
}

void Backend::refreshTranslations() {
    rebuildActions();
    if (m_statusKind == "success" && m_lastSavedCount > 0) {
        m_statusTitle = tr("Done");
        if (m_lastSavedCount > 1)
            m_statusDetail = tr("%n files saved", "", m_lastSavedCount);
        emit statusChanged();
    } else if (m_statusKind == "success" && !m_qrResult.isEmpty()) {
        m_statusTitle = tr("QR code decoded");
        m_statusDetail = tr("Copied to clipboard");
        emit statusChanged();
    }
    emit filesChanged();
    emit outputDirectoryChanged();
}

void Backend::rebuildActions() {
    m_actions = Converter::actionsFor(m_files, m_mode);
    if (m_actions.isEmpty()) {
        m_selectedIndex = -1;
    } else if (m_selectedIndex < 0 || m_selectedIndex >= m_actions.size()) {
        m_selectedIndex = 0;
    }
    emit actionsChanged();
    emit selectedIndexChanged();
}

void Backend::startBatch(const QString &actionId) {
    if (m_busy || m_files.isEmpty())
        return;

    ActionSpec spec;
    if (!Converter::findAction(m_files, m_mode, actionId, &spec))
        return;

    if (!spec.available) {
        setStatus("error", tr("Missing tool"), tr("Install %1 to run %2.").arg(spec.requiredTool, spec.label));
        return;
    }
    if (m_files.size() < spec.minFiles) {
        setStatus("error", tr("More files needed"),
                  tr("%1 requires at least %2 files.").arg(spec.label).arg(spec.minFiles));
        return;
    }

    dismissStatus();
    m_cancelled.store(false);
    m_busy = true;
    m_progressCurrent = 0;
    m_progressTotal = spec.batchCombined ? 1 : m_files.size();
    m_progressFile = QFileInfo(m_files.first()).fileName();
    emit busyChanged();
    emit progressChanged();

    const QStringList filesCopy = m_files;
    const QString modeCopy = m_mode;
    const QString outDirCopy = m_outputDirectory;

    if (m_workerThread) {
        m_workerThread->wait();
        delete m_workerThread;
        m_workerThread = nullptr;
    }

    m_workerThread = QThread::create([this, filesCopy, modeCopy, actionId, outDirCopy]() {
        const BatchResult result = Converter::runBatch(
            filesCopy, modeCopy, actionId, outDirCopy, &m_cancelled,
            [this](int current, int total, const QString &fileName) {
                QMetaObject::invokeMethod(this, [this, current, total, fileName]() {
                    m_progressCurrent = current;
                    m_progressTotal = total;
                    m_progressFile = fileName;
                    emit progressChanged();
                }, Qt::QueuedConnection);
            });
        QMetaObject::invokeMethod(this, [this, result]() {
            finishBatch(result);
        }, Qt::QueuedConnection);
    });
    m_workerThread->start();
}

void Backend::finishBatch(const BatchResult &result) {
    if (m_workerThread) {
        m_workerThread->wait();
        delete m_workerThread;
        m_workerThread = nullptr;
    }

    m_busy = false;
    emit busyChanged();

    if (result.cancelled) {
        setStatus("info", tr("Cancelled"), tr("Original files were left untouched."));
        return;
    }

    if (!result.ok) {
        setStatus("error", tr("Conversion failed"), result.error);
        return;
    }

    if (!result.textOutput.isEmpty()) {
        if (QClipboard *clipboard = QGuiApplication::clipboard())
            clipboard->setText(result.textOutput);
        setStatus("success", tr("QR code decoded"), tr("Copied to clipboard"), result.textOutput);
        return;
    }

    if (!result.generatedPaths.isEmpty()) {
        UndoEntry entry;
        entry.inputFiles = m_files;
        entry.mode = result.mode;
        entry.actionId = result.actionId;
        entry.outputDirectory = m_outputDirectory;
        entry.generatedPaths = result.generatedPaths;
        m_undoStack.append(entry);
        m_redoStack.clear();
        emit historyChanged();
    }

    m_lastSavedCount = result.generatedPaths.size();
    const QString firstOutput = result.generatedPaths.isEmpty() ? QString() : result.generatedPaths.first();
    const QString detail = result.generatedPaths.size() == 1
        ? QFileInfo(firstOutput).fileName()
        : tr("%n files saved", "", result.generatedPaths.size());

    setStatus("success",
              tr("Done"),
              detail,
              {},
              firstOutput,
              result.totalInputBytes,
              result.totalOutputBytes);
}

void Backend::setStatus(const QString &kind, const QString &title, const QString &detail,
                        const QString &qr, const QString &outputPath,
                        qint64 inBytes, qint64 outBytes) {
    if (kind != "success" || outputPath.isEmpty())
        m_lastSavedCount = 0;
    m_statusKind = kind;
    m_statusTitle = title;
    m_statusDetail = detail;
    m_qrResult = qr;
    m_lastOutputPath = outputPath;
    m_lastInputBytes = inBytes;
    m_lastOutputBytes = outBytes;
    emit statusChanged();
}
