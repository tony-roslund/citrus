#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>

enum class FileCategory {
    Unknown,
    Image,
    Video,
    Audio,
    Pdf,
    Document,
    Subtitle,
    Archive,
    Mixed,
};

struct ActionSpec {
    QString id;
    QString mode;          // "convert" or "tool"
    QString label;         // Short label displayed on the wheel slice
    QString subtitle;      // Secondary detail shown in the center hub
    QString requiredTool;  // Executable name, or empty for built-in C++
    bool available = true;
    bool batchCombined = false;
    int minFiles = 1;
};

struct JobResult {
    bool ok = false;
    QString inputPath;
    QString outputPath;
    QStringList generatedPaths;
    qint64 inputBytes = 0;
    qint64 outputBytes = 0;
    QString textOutput;
    QString error;
};

struct BatchResult {
    bool ok = false;
    bool cancelled = false;
    QString actionId;
    QString mode;
    QList<JobResult> items;
    QStringList generatedPaths;
    qint64 totalInputBytes = 0;
    qint64 totalOutputBytes = 0;
    QString textOutput;
    QString error;
};

// Runs local file conversions and quick tools using Omarchy's installed CLI
// engines (ImageMagick, ffmpeg, Ghostscript, poppler, qpdf, LibreOffice, tar,
// zip, zbarimg) without ever modifying source files.
class Converter {
public:
    static QString normalizedExtension(const QString &filePath);
    static FileCategory detectCategory(const QString &filePath);
    static FileCategory detectBatchCategory(const QStringList &filePaths);
    static QString categoryId(FileCategory category);
    static QString categoryLabel(FileCategory category);

    static QList<ActionSpec> actionsFor(const QStringList &filePaths, const QString &mode);
    static bool findAction(const QStringList &filePaths, const QString &mode, const QString &actionId,
                           ActionSpec *out);

    static QString uniqueOutputPath(const QString &directory, const QString &baseName,
                                    const QString &extension, const QString &suffix = {});
    static QString uniqueDirectoryPath(const QString &parentDirectory, const QString &folderName);
    static qint64 pathSizeBytes(const QString &path);

    using ProgressCallback = std::function<void(int current, int total, const QString &currentFile)>;

    static BatchResult runBatch(const QStringList &filePaths,
                                const QString &mode,
                                const QString &actionId,
                                const QString &outputDirectory = {},
                                const std::atomic<bool> *cancelled = nullptr,
                                const ProgressCallback &onProgress = {});

private:
    static bool toolAvailable(const QString &toolName);
    static bool runProcess(const QString &program,
                           const QStringList &arguments,
                           const std::atomic<bool> *cancelled,
                           QByteArray *stdOut,
                           QString *errorMessage,
                           const QString &workingDir = {});
    static JobResult runSingle(const QString &inputPath,
                               const QString &mode,
                               const ActionSpec &action,
                               const QString &outputDirectory,
                               const std::atomic<bool> *cancelled);
    static JobResult runCombined(const QStringList &inputPaths,
                                 const ActionSpec &action,
                                 const QString &outputDirectory,
                                 const std::atomic<bool> *cancelled);
    static JobResult stripSubtitlesToText(const QString &inputPath, const QString &outputDir);
    static JobResult convertViaLibreOffice(const QString &inputPath, const QString &targetExt,
                                           const QString &outputDir, const std::atomic<bool> *cancelled);
    static JobResult convertArchive(const QString &inputPath, const QString &targetId,
                                    const QString &outputDir, const std::atomic<bool> *cancelled);
    static JobResult extractArchive(const QString &inputPath, const QString &outputDir,
                                    const std::atomic<bool> *cancelled);
};
