#include "converter.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>

namespace {

const QSet<QString> &imageExtensions() {
    static const QSet<QString> set{
        "jpg", "jpeg", "png", "webp", "heic", "heif", "avif",
        "tif", "tiff", "bmp", "gif", "svg", "ico",
    };
    return set;
}

const QSet<QString> &videoExtensions() {
    static const QSet<QString> set{
        "mp4", "mov", "mkv", "webm", "avi", "wmv", "m4v", "flv", "ts", "mts",
    };
    return set;
}

const QSet<QString> &audioExtensions() {
    static const QSet<QString> set{
        "mp3", "m4a", "wav", "flac", "ogg", "opus", "aif", "aiff", "aac", "wma",
    };
    return set;
}

const QSet<QString> &documentExtensions() {
    static const QSet<QString> set{
        "docx", "doc", "odt", "rtf", "txt", "md", "html", "htm",
        "xlsx", "xls", "ods", "csv", "pptx", "ppt", "odp",
    };
    return set;
}

const QSet<QString> &subtitleExtensions() {
    static const QSet<QString> set{"srt", "vtt", "ass", "ssa"};
    return set;
}

const QSet<QString> &archiveExtensions() {
    static const QSet<QString> set{
        "zip", "tar", "tar.gz", "tgz", "tar.xz", "txz", "tar.zst", "tzst", "tar.bz2", "tbz2",
    };
    return set;
}

QString trCtx(const char *text) {
    return QCoreApplication::translate("Converter", text);
}

QString stripCompoundSuffix(const QString &fileName) {
    const QString lower = fileName.toLower();
    static const QStringList compounds{".tar.gz", ".tar.xz", ".tar.zst", ".tar.bz2"};
    for (const QString &ext : compounds) {
        if (lower.endsWith(ext))
            return fileName.left(fileName.size() - ext.size());
    }
    const int dot = fileName.lastIndexOf('.');
    return dot > 0 ? fileName.left(dot) : fileName;
}

QString tempFileIn(const QString &dir, const QString &extension) {
    const QString id = QUuid::createUuid().toString(QUuid::Id128).left(12);
    return QDir(dir).filePath(QString(".citrus-tmp-%1.%2").arg(id, extension));
}

QString firstNonEmptyLine(const QByteArray &data) {
    const QString text = QString::fromUtf8(data).trimmed();
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    return lines.isEmpty() ? QString() : lines.last().trimmed();
}

bool removePathRecursively(const QString &path) {
    QFileInfo info(path);
    if (!info.exists())
        return true;
    if (info.isDir())
        return QDir(path).removeRecursively();
    return QFile::remove(path);
}

QString resolveTargetDirectory(const QString &inputPath, const QString &outputDirectory) {
    if (!outputDirectory.isEmpty()) {
        QDir().mkpath(outputDirectory);
        return outputDirectory;
    }
    return QFileInfo(inputPath).absolutePath();
}

}  // namespace

QString Converter::normalizedExtension(const QString &filePath) {
    const QString name = QFileInfo(filePath).fileName().toLower();
    static const QStringList compounds{"tar.gz", "tar.xz", "tar.zst", "tar.bz2"};
    for (const QString &ext : compounds) {
        if (name.endsWith("." + ext))
            return ext;
    }
    const QString ext = QFileInfo(filePath).suffix().toLower();
    if (ext == "jpeg")
        return "jpg";
    if (ext == "tiff")
        return "tif";
    if (ext == "aiff")
        return "aif";
    if (ext == "tgz")
        return "tar.gz";
    if (ext == "txz")
        return "tar.xz";
    if (ext == "tzst")
        return "tar.zst";
    if (ext == "tbz2")
        return "tar.bz2";
    return ext;
}

FileCategory Converter::detectCategory(const QString &filePath) {
    const QString ext = normalizedExtension(filePath);
    if (ext.isEmpty())
        return FileCategory::Unknown;
    if (ext == "pdf")
        return FileCategory::Pdf;
    if (imageExtensions().contains(ext))
        return FileCategory::Image;
    if (videoExtensions().contains(ext))
        return FileCategory::Video;
    if (audioExtensions().contains(ext))
        return FileCategory::Audio;
    if (documentExtensions().contains(ext))
        return FileCategory::Document;
    if (subtitleExtensions().contains(ext))
        return FileCategory::Subtitle;
    if (archiveExtensions().contains(ext))
        return FileCategory::Archive;
    return FileCategory::Unknown;
}

FileCategory Converter::detectBatchCategory(const QStringList &filePaths) {
    if (filePaths.isEmpty())
        return FileCategory::Unknown;
    FileCategory first = detectCategory(filePaths.first());
    for (int i = 1; i < filePaths.size(); ++i) {
        if (detectCategory(filePaths[i]) != first)
            return FileCategory::Mixed;
    }
    return first;
}

QString Converter::categoryId(FileCategory category) {
    switch (category) {
    case FileCategory::Image: return "image";
    case FileCategory::Video: return "video";
    case FileCategory::Audio: return "audio";
    case FileCategory::Pdf: return "pdf";
    case FileCategory::Document: return "document";
    case FileCategory::Subtitle: return "subtitle";
    case FileCategory::Archive: return "archive";
    case FileCategory::Mixed: return "mixed";
    case FileCategory::Unknown: return "unknown";
    }
    return "unknown";
}

QString Converter::categoryLabel(FileCategory category) {
    switch (category) {
    case FileCategory::Image: return trCtx("Image");
    case FileCategory::Video: return trCtx("Video");
    case FileCategory::Audio: return trCtx("Audio");
    case FileCategory::Pdf: return trCtx("PDF");
    case FileCategory::Document: return trCtx("Document");
    case FileCategory::Subtitle: return trCtx("Subtitle");
    case FileCategory::Archive: return trCtx("Archive");
    case FileCategory::Mixed: return trCtx("Mixed files");
    case FileCategory::Unknown: return trCtx("Files");
    }
    return trCtx("Files");
}

bool Converter::toolAvailable(const QString &toolName) {
    if (toolName.isEmpty())
        return true;
    return !QStandardPaths::findExecutable(toolName).isEmpty();
}

QList<ActionSpec> Converter::actionsFor(const QStringList &filePaths, const QString &mode) {
    if (filePaths.isEmpty())
        return {};

    const FileCategory category = detectBatchCategory(filePaths);
    QSet<QString> inputExts;
    for (const QString &p : filePaths)
        inputExts.insert(normalizedExtension(p));
    const QString singleExt = inputExts.size() == 1 ? *inputExts.begin() : QString();

    QList<ActionSpec> actions;
    auto add = [&](const QString &id, const QString &label, const QString &subtitle,
                   const QString &tool, bool batchCombined = false, int minFiles = 1) {
        ActionSpec spec;
        spec.id = id;
        spec.mode = mode;
        spec.label = label;
        spec.subtitle = subtitle;
        spec.requiredTool = tool;
        spec.available = toolAvailable(tool);
        spec.batchCombined = batchCombined;
        spec.minFiles = minFiles;
        actions.append(spec);
    };

    if (mode == "convert") {
        switch (category) {
        case FileCategory::Image: {
            struct Fmt { const char *id; const char *ext; const char *label; const char *sub; };
            const QList<Fmt> fmts{
                {"png", "png", "PNG", "Lossless"},
                {"jpg", "jpg", "JPEG", "Compact photo"},
                {"webp", "webp", "WebP", "Modern web"},
                {"avif", "avif", "AVIF", "Ultra compact"},
                {"heic", "heic", "HEIC", "Apple HEIF"},
                {"tif", "tif", "TIFF", "Print quality"},
                {"gif", "gif", "GIF", "Indexed color"},
                {"pdf", "pdf", "PDF", "Document"},
                {"ico", "ico", "ICO", "App icon"},
            };
            for (const auto &f : fmts) {
                if (singleExt == QLatin1String(f.ext))
                    continue;
                add(f.id, f.label, trCtx(f.sub), "magick");
                if (actions.size() == 8)
                    break;
            }
            break;
        }
        case FileCategory::Video: {
            struct Fmt { const char *id; const char *ext; const char *label; const char *sub; };
            const QList<Fmt> fmts{
                {"mp4", "mp4", "MP4", "H.264 + AAC"},
                {"mov", "mov", "MOV", "QuickTime"},
                {"mkv", "mkv", "MKV", "Matroska"},
                {"webm", "webm", "WebM", "VP9 + Opus"},
                {"avi", "avi", "AVI", "Legacy video"},
                {"gif", "gif", "GIF", "Animated loop"},
                {"mp3", "mp3", "MP3", "Audio track"},
                {"wav", "wav", "WAV", "Uncompressed audio"},
            };
            for (const auto &f : fmts) {
                if (singleExt == QLatin1String(f.ext))
                    continue;
                add(f.id, f.label, trCtx(f.sub), "ffmpeg");
                if (actions.size() == 8)
                    break;
            }
            break;
        }
        case FileCategory::Audio: {
            struct Fmt { const char *id; const char *ext; const char *label; const char *sub; };
            const QList<Fmt> fmts{
                {"mp3", "mp3", "MP3", "Universal"},
                {"m4a", "m4a", "M4A", "AAC audio"},
                {"wav", "wav", "WAV", "Lossless PCM"},
                {"flac", "flac", "FLAC", "Lossless archive"},
                {"ogg", "ogg", "OGG", "Vorbis"},
                {"opus", "opus", "Opus", "Compact speech"},
                {"aif", "aif", "AIFF", "Studio PCM"},
            };
            for (const auto &f : fmts) {
                if (singleExt == QLatin1String(f.ext))
                    continue;
                add(f.id, f.label, trCtx(f.sub), "ffmpeg");
            }
            break;
        }
        case FileCategory::Pdf: {
            add("png", "PNG", trCtx("Pages as PNG"), "pdftoppm");
            add("jpg", "JPEG", trCtx("Pages as JPEG"), "pdftoppm");
            add("tif", "TIFF", trCtx("Pages as TIFF"), "pdftoppm");
            add("txt", "TXT", trCtx("Plain text"), "pdftotext");
            break;
        }
        case FileCategory::Document: {
            struct Fmt { const char *id; const char *ext; const char *label; const char *sub; };
            const QList<Fmt> fmts{
                {"pdf", "pdf", "PDF", "Portable doc"},
                {"docx", "docx", "DOCX", "Word document"},
                {"odt", "odt", "ODT", "OpenDocument"},
                {"txt", "txt", "TXT", "Plain text"},
                {"html", "html", "HTML", "Web page"},
                {"rtf", "rtf", "RTF", "Rich text"},
            };
            for (const auto &f : fmts) {
                if (singleExt == QLatin1String(f.ext))
                    continue;
                add(f.id, f.label, trCtx(f.sub), "libreoffice");
            }
            break;
        }
        case FileCategory::Subtitle: {
            if (singleExt != "srt") add("srt", "SRT", trCtx("SubRip"), "ffmpeg");
            if (singleExt != "vtt") add("vtt", "VTT", trCtx("WebVTT"), "ffmpeg");
            if (singleExt != "ass") add("ass", "ASS", trCtx("SubStation"), "ffmpeg");
            add("txt", "TXT", trCtx("Plain text"), "");
            break;
        }
        case FileCategory::Archive: {
            if (singleExt != "zip") add("zip", "ZIP", trCtx("Universal archive"), "zip");
            if (singleExt != "tar.gz") add("tar.gz", "TAR.GZ", trCtx("Gzip tarball"), "tar");
            if (singleExt != "tar.zst") add("tar.zst", "TAR.ZST", trCtx("Zstandard tarball"), "tar");
            if (singleExt != "tar.xz") add("tar.xz", "TAR.XZ", trCtx("High compression"), "tar");
            if (singleExt != "tar") add("tar", "TAR", trCtx("Uncompressed"), "tar");
            break;
        }
        case FileCategory::Mixed:
        case FileCategory::Unknown: {
            add("zip", "ZIP", trCtx("Bundle as ZIP"), "zip", true);
            add("tar.gz", "TAR.GZ", trCtx("Bundle as TAR.GZ"), "tar", true);
            add("tar.zst", "TAR.ZST", trCtx("Bundle as TAR.ZST"), "tar", true);
            break;
        }
        }
    } else {
        // Quick Tools wheel
        switch (category) {
        case FileCategory::Image:
            add("compress", trCtx("Compress"), trCtx("Smaller web file"), "magick");
            add("strip-metadata", trCtx("Strip EXIF"), trCtx("Remove metadata"), "magick");
            add("resize-half", trCtx("Resize 50%"), trCtx("Half dimensions"), "magick");
            add("resize-1920", trCtx("Fit 1920px"), trCtx("Max HD edge"), "magick");
            add("grayscale", trCtx("Grayscale"), trCtx("Black and white"), "magick");
            add("square-crop", trCtx("Square"), trCtx("Center square crop"), "magick");
            add("read-qr", trCtx("Read QR"), trCtx("Decode QR code"), "zbarimg");
            add("images-to-pdf", trCtx("To PDF"), trCtx("Combine into PDF"), "magick", true);
            break;
        case FileCategory::Video:
            add("compress", trCtx("Compress"), trCtx("Smaller H.264"), "ffmpeg");
            add("video-to-gif", trCtx("Make GIF"), trCtx("Palette 15fps GIF"), "ffmpeg");
            add("extract-audio", trCtx("Audio"), trCtx("Extract M4A track"), "ffmpeg");
            add("mute", trCtx("Mute"), trCtx("Remove audio track"), "ffmpeg");
            add("snapshot", trCtx("Snapshot"), trCtx("Save frame as PNG"), "ffmpeg");
            add("speed-2x", trCtx("2x Speed"), trCtx("Double playback"), "ffmpeg");
            add("resize-720p", trCtx("720p"), trCtx("Scale to 720p"), "ffmpeg");
            add("strip-metadata", trCtx("Strip Meta"), trCtx("Clear tags"), "ffmpeg");
            break;
        case FileCategory::Audio:
            add("compress", trCtx("Compress"), trCtx("Compact MP3 128k"), "ffmpeg");
            add("normalize", trCtx("Normalize"), trCtx("Balance loudness"), "ffmpeg");
            add("mono", trCtx("Mono"), trCtx("Single channel"), "ffmpeg");
            add("speed-1.5x", trCtx("1.5x Speed"), trCtx("Faster playback"), "ffmpeg");
            add("trim-silence", trCtx("Trim Quiet"), trCtx("Remove silence"), "ffmpeg");
            add("strip-metadata", trCtx("Strip Meta"), trCtx("Clear tags"), "ffmpeg");
            break;
        case FileCategory::Pdf:
            add("compress", trCtx("Compress"), trCtx("Optimize size"), "gs");
            add("merge-pdf", trCtx("Merge PDF"), trCtx("Join all PDFs"), "pdfunite", true, 2);
            add("split-pdf", trCtx("Split Pages"), trCtx("One PDF per page"), "pdfseparate");
            add("linearize-pdf", trCtx("Web Fast"), trCtx("Linearize PDF"), "qpdf");
            add("extract-text", trCtx("Extract Text"), trCtx("Export to TXT"), "pdftotext");
            add("pdf-to-png", trCtx("Page PNGs"), trCtx("Render images"), "pdftoppm");
            break;
        case FileCategory::Document:
            add("doc-to-pdf", trCtx("Export PDF"), trCtx("Clean PDF copy"), "libreoffice");
            add("doc-to-txt", trCtx("Plain Text"), trCtx("Strip formatting"), "libreoffice");
            add("archive-zip", trCtx("Zip Files"), trCtx("Bundle as ZIP"), "zip", true);
            break;
        case FileCategory::Subtitle:
            add("strip-timestamps", trCtx("Plain Text"), trCtx("Remove timecodes"), "");
            add("archive-zip", trCtx("Zip Files"), trCtx("Bundle as ZIP"), "zip", true);
            break;
        case FileCategory::Archive:
            add("extract-archive", trCtx("Extract"), trCtx("Unpack to folder"), "tar");
            add("repack-zst", trCtx("To TAR.ZST"), trCtx("Modern zstd"), "tar");
            add("repack-zip", trCtx("To ZIP"), trCtx("Universal zip"), "zip");
            break;
        case FileCategory::Mixed:
        case FileCategory::Unknown:
            add("archive-zip", trCtx("Zip Files"), trCtx("Bundle as ZIP"), "zip", true);
            add("archive-targz", trCtx("TAR.GZ"), trCtx("Gzip archive"), "tar", true);
            add("archive-tarzst", trCtx("TAR.ZST"), trCtx("Zstandard archive"), "tar", true);
            break;
        }
    }

    return actions;
}

bool Converter::findAction(const QStringList &filePaths, const QString &mode,
                           const QString &actionId, ActionSpec *out) {
    const auto list = actionsFor(filePaths, mode);
    for (const auto &a : list) {
        if (a.id == actionId) {
            if (out)
                *out = a;
            return true;
        }
    }
    return false;
}

QString Converter::uniqueOutputPath(const QString &directory, const QString &baseName,
                                    const QString &extension, const QString &suffix) {
    const QDir dir(directory);
    const QString ext = extension.startsWith('.') ? extension.mid(1) : extension;
    QString candidate = dir.filePath(QString("%1%2.%3").arg(baseName, suffix, ext));
    if (!QFileInfo::exists(candidate))
        return candidate;

    for (int n = 2; n < 10000; ++n) {
        candidate = dir.filePath(QString("%1%2-%3.%4").arg(baseName, suffix, QString::number(n), ext));
        if (!QFileInfo::exists(candidate))
            return candidate;
    }
    return dir.filePath(QString("%1%2-%3.%4")
                            .arg(baseName, suffix, QUuid::createUuid().toString(QUuid::Id128).left(6), ext));
}

QString Converter::uniqueDirectoryPath(const QString &parentDirectory, const QString &folderName) {
    const QDir dir(parentDirectory);
    QString candidate = dir.filePath(folderName);
    if (!QFileInfo::exists(candidate))
        return candidate;
    for (int n = 2; n < 10000; ++n) {
        candidate = dir.filePath(QString("%1-%2").arg(folderName, QString::number(n)));
        if (!QFileInfo::exists(candidate))
            return candidate;
    }
    return dir.filePath(folderName + "-" + QUuid::createUuid().toString(QUuid::Id128).left(6));
}

qint64 Converter::pathSizeBytes(const QString &path) {
    QFileInfo info(path);
    if (!info.exists())
        return 0;
    if (!info.isDir())
        return info.size();
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

bool Converter::runProcess(const QString &program,
                           const QStringList &arguments,
                           const std::atomic<bool> *cancelled,
                           QByteArray *stdOut,
                           QString *errorMessage,
                           const QString &workingDir) {
    QProcess proc;
    if (!workingDir.isEmpty())
        proc.setWorkingDirectory(workingDir);
    proc.start(program, arguments);
    if (!proc.waitForStarted(5000)) {
        if (errorMessage)
            *errorMessage = trCtx("Could not start %1: %2").arg(program, proc.errorString());
        return false;
    }

    while (!proc.waitForFinished(100)) {
        if (cancelled && cancelled->load()) {
            proc.kill();
            proc.waitForFinished(2000);
            if (errorMessage)
                *errorMessage = trCtx("Cancelled.");
            return false;
        }
    }

    if (stdOut)
        *stdOut = proc.readAllStandardOutput();

    if (proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0) {
        const QString err = firstNonEmptyLine(proc.readAllStandardError());
        if (errorMessage) {
            *errorMessage = err.isEmpty()
                ? trCtx("%1 exited with code %2.").arg(program).arg(proc.exitCode())
                : err;
        }
        return false;
    }
    return true;
}

JobResult Converter::stripSubtitlesToText(const QString &inputPath, const QString &outputDir) {
    JobResult res;
    res.inputPath = inputPath;
    res.inputBytes = QFileInfo(inputPath).size();

    QFile in(inputPath);
    if (!in.open(QIODevice::ReadOnly | QIODevice::Text)) {
        res.error = trCtx("Cannot open %1.").arg(QFileInfo(inputPath).fileName());
        return res;
    }

    const QString content = QString::fromUtf8(in.readAll());
    static const QRegularExpression indexLine(R"(^\d+\s*$)");
    static const QRegularExpression timeLine(R"(^\d{1,2}:\d{2}[:.]\d{2}.*-->)");
    static const QRegularExpression htmlTags(R"(<[^>]+>)");
    static const QRegularExpression assTags(R"(\{[^}]*\})");

    QStringList outLines;
    const QString ext = normalizedExtension(inputPath);
    for (const QString &raw : content.split('\n')) {
        QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith("WEBVTT") || line.startsWith("NOTE "))
            continue;
        if (ext == "ass" || ext == "ssa") {
            if (!line.startsWith("Dialogue:"))
                continue;
            // Dialogue fields have 9 commas before the text payload.
            int pos = 0;
            for (int c = 0; c < 9 && pos != -1; ++c)
                pos = line.indexOf(',', pos + 1);
            if (pos == -1)
                continue;
            line = line.mid(pos + 1);
            line.replace("\\N", " ");
            line.replace("\\n", " ");
            line.remove(assTags);
        } else {
            if (indexLine.match(line).hasMatch() || timeLine.match(line).hasMatch())
                continue;
            line.remove(htmlTags);
        }
        line = line.trimmed();
        if (!line.isEmpty())
            outLines.append(line);
    }

    const QString base = stripCompoundSuffix(QFileInfo(inputPath).fileName());
    const QString target = uniqueOutputPath(outputDir, base, "txt");
    QSaveFile out(target);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        res.error = trCtx("Cannot write %1.").arg(QFileInfo(target).fileName());
        return res;
    }
    out.write((outLines.join('\n') + "\n").toUtf8());
    if (!out.commit()) {
        res.error = trCtx("Failed to save %1.").arg(QFileInfo(target).fileName());
        return res;
    }

    res.ok = true;
    res.outputPath = target;
    res.generatedPaths = {target};
    res.outputBytes = QFileInfo(target).size();
    return res;
}

JobResult Converter::convertViaLibreOffice(const QString &inputPath, const QString &targetExt,
                                           const QString &outputDir, const std::atomic<bool> *cancelled) {
    JobResult res;
    res.inputPath = inputPath;
    res.inputBytes = QFileInfo(inputPath).size();

    QTemporaryDir profileDir;
    QTemporaryDir stagingDir;
    if (!profileDir.isValid() || !stagingDir.isValid()) {
        res.error = trCtx("Could not create temporary directory.");
        return res;
    }

    const QStringList args{
        "-env:UserInstallation=file://" + profileDir.path(),
        "--headless",
        "--convert-to", targetExt,
        "--outdir", stagingDir.path(),
        inputPath,
    };

    QString err;
    if (!runProcess("libreoffice", args, cancelled, nullptr, &err)) {
        res.error = err;
        return res;
    }

    const QFileInfoList produced = QDir(stagingDir.path()).entryInfoList(QDir::Files);
    if (produced.isEmpty()) {
        res.error = trCtx("LibreOffice produced no output file.");
        return res;
    }

    const QString base = stripCompoundSuffix(QFileInfo(inputPath).fileName());
    const QString finalPath = uniqueOutputPath(outputDir, base, targetExt);
    const QString tempBeside = tempFileIn(outputDir, targetExt);
    if (!QFile::copy(produced.first().absoluteFilePath(), tempBeside) || !QFile::rename(tempBeside, finalPath)) {
        QFile::remove(tempBeside);
        res.error = trCtx("Could not move converted document into place.");
        return res;
    }

    res.ok = true;
    res.outputPath = finalPath;
    res.generatedPaths = {finalPath};
    res.outputBytes = QFileInfo(finalPath).size();
    return res;
}

JobResult Converter::extractArchive(const QString &inputPath, const QString &outputDir,
                                    const std::atomic<bool> *cancelled) {
    JobResult res;
    res.inputPath = inputPath;
    res.inputBytes = QFileInfo(inputPath).size();

    const QString ext = normalizedExtension(inputPath);
    const QString base = stripCompoundSuffix(QFileInfo(inputPath).fileName());
    const QString tempDir = QDir(outputDir).filePath(".citrus-extract-" + QUuid::createUuid().toString(QUuid::Id128).left(10));
    if (!QDir().mkpath(tempDir)) {
        res.error = trCtx("Cannot create output folder.");
        return res;
    }

    QString err;
    bool ok = false;
    if (ext == "zip") {
        if (!toolAvailable("unzip")) {
            removePathRecursively(tempDir);
            res.error = trCtx("Requires %1.").arg("unzip");
            return res;
        }
        ok = runProcess("unzip", {"-q", inputPath, "-d", tempDir}, cancelled, nullptr, &err);
    } else {
        ok = runProcess("tar", {"-xf", inputPath, "-C", tempDir}, cancelled, nullptr, &err);
    }

    if (!ok) {
        removePathRecursively(tempDir);
        res.error = err;
        return res;
    }

    const QString finalDir = uniqueDirectoryPath(outputDir, base);
    if (!QDir().rename(tempDir, finalDir)) {
        removePathRecursively(tempDir);
        res.error = trCtx("Could not finalize extracted folder.");
        return res;
    }

    res.ok = true;
    res.outputPath = finalDir;
    res.generatedPaths = {finalDir};
    res.outputBytes = pathSizeBytes(finalDir);
    return res;
}

JobResult Converter::convertArchive(const QString &inputPath, const QString &targetId,
                                    const QString &outputDir, const std::atomic<bool> *cancelled) {
    JobResult res;
    res.inputPath = inputPath;
    res.inputBytes = QFileInfo(inputPath).size();

    QTemporaryDir staging;
    if (!staging.isValid()) {
        res.error = trCtx("Could not create temporary directory.");
        return res;
    }

    const QString ext = normalizedExtension(inputPath);
    QString err;
    bool unpacked = false;
    if (ext == "zip") {
        if (!toolAvailable("unzip")) {
            res.error = trCtx("Requires %1.").arg("unzip");
            return res;
        }
        unpacked = runProcess("unzip", {"-q", inputPath, "-d", staging.path()}, cancelled, nullptr, &err);
    } else {
        unpacked = runProcess("tar", {"-xf", inputPath, "-C", staging.path()}, cancelled, nullptr, &err);
    }
    if (!unpacked) {
        res.error = err;
        return res;
    }

    const QString targetExt = (targetId == "repack-zst") ? "tar.zst"
                            : (targetId == "repack-zip") ? "zip"
                            : targetId;
    const QString base = stripCompoundSuffix(QFileInfo(inputPath).fileName());
    const QString finalPath = uniqueOutputPath(outputDir, base, targetExt);
    const QString tempOut = tempFileIn(outputDir, targetExt);

    bool packed = false;
    if (targetExt == "zip") {
        packed = runProcess("zip", {"-rq", tempOut, "."}, cancelled, nullptr, &err, staging.path());
    } else if (targetExt == "tar.gz") {
        packed = runProcess("tar", {"-czf", tempOut, "-C", staging.path(), "."}, cancelled, nullptr, &err);
    } else if (targetExt == "tar.xz") {
        packed = runProcess("tar", {"-cJf", tempOut, "-C", staging.path(), "."}, cancelled, nullptr, &err);
    } else if (targetExt == "tar.zst") {
        packed = runProcess("tar", {"--zstd", "-cf", tempOut, "-C", staging.path(), "."}, cancelled, nullptr, &err);
    } else {
        packed = runProcess("tar", {"-cf", tempOut, "-C", staging.path(), "."}, cancelled, nullptr, &err);
    }

    if (!packed || !QFile::rename(tempOut, finalPath)) {
        QFile::remove(tempOut);
        res.error = err.isEmpty() ? trCtx("Failed to pack archive.") : err;
        return res;
    }

    res.ok = true;
    res.outputPath = finalPath;
    res.generatedPaths = {finalPath};
    res.outputBytes = QFileInfo(finalPath).size();
    return res;
}

JobResult Converter::runCombined(const QStringList &inputPaths,
                                 const ActionSpec &action,
                                 const QString &outputDirectory,
                                 const std::atomic<bool> *cancelled) {
    JobResult res;
    res.inputPath = inputPaths.first();
    for (const QString &p : inputPaths)
        res.inputBytes += pathSizeBytes(p);

    const QString outDir = resolveTargetDirectory(inputPaths.first(), outputDirectory);
    const QString base = inputPaths.size() == 1
        ? stripCompoundSuffix(QFileInfo(inputPaths.first()).fileName())
        : stripCompoundSuffix(QFileInfo(inputPaths.first()).fileName()) + "-batch";

    if (action.id == "images-to-pdf") {
        const QString finalPath = uniqueOutputPath(outDir, base, "pdf");
        const QString tempOut = tempFileIn(outDir, "pdf");
        QStringList args = inputPaths;
        args << tempOut;
        QString err;
        if (!runProcess("magick", args, cancelled, nullptr, &err) || !QFile::rename(tempOut, finalPath)) {
            QFile::remove(tempOut);
            res.error = err.isEmpty() ? trCtx("Could not build PDF.") : err;
            return res;
        }
        res.ok = true;
        res.outputPath = finalPath;
        res.generatedPaths = {finalPath};
        res.outputBytes = QFileInfo(finalPath).size();
        return res;
    }

    if (action.id == "merge-pdf") {
        const QString finalPath = uniqueOutputPath(outDir, base, "pdf", "-merged");
        const QString tempOut = tempFileIn(outDir, "pdf");
        QStringList args = inputPaths;
        args << tempOut;
        QString err;
        if (!runProcess("pdfunite", args, cancelled, nullptr, &err) || !QFile::rename(tempOut, finalPath)) {
            QFile::remove(tempOut);
            res.error = err.isEmpty() ? trCtx("Could not merge PDFs.") : err;
            return res;
        }
        res.ok = true;
        res.outputPath = finalPath;
        res.generatedPaths = {finalPath};
        res.outputBytes = QFileInfo(finalPath).size();
        return res;
    }

    // Archive bundling (zip / tar.gz / tar.zst)
    const QString targetExt = (action.id == "zip" || action.id == "archive-zip") ? "zip"
                            : (action.id == "tar.gz" || action.id == "archive-targz") ? "tar.gz"
                            : "tar.zst";
    const QString finalPath = uniqueOutputPath(outDir, base, targetExt);
    const QString tempOut = tempFileIn(outDir, targetExt);

    // Stage symlinks in a temp dir so files from different directories land cleanly at archive root.
    QTemporaryDir staging;
    if (!staging.isValid()) {
        res.error = trCtx("Could not create temporary directory.");
        return res;
    }
    QStringList names;
    for (const QString &p : inputPaths) {
        QString name = QFileInfo(p).fileName();
        int n = 2;
        while (QFileInfo::exists(QDir(staging.path()).filePath(name))) {
            const QFileInfo fi(p);
            name = QString("%1-%2.%3").arg(fi.completeBaseName(), QString::number(n++), fi.suffix());
        }
        QFile::link(QFileInfo(p).absoluteFilePath(), QDir(staging.path()).filePath(name));
        names.append(name);
    }

    QString err;
    bool ok = false;
    if (targetExt == "zip") {
        QStringList args{"-rq", tempOut};
        args << names;
        ok = runProcess("zip", args, cancelled, nullptr, &err, staging.path());
    } else if (targetExt == "tar.gz") {
        QStringList args{"-chzf", tempOut, "-C", staging.path()};
        args << names;
        ok = runProcess("tar", args, cancelled, nullptr, &err);
    } else {
        QStringList args{"--zstd", "-chf", tempOut, "-C", staging.path()};
        args << names;
        ok = runProcess("tar", args, cancelled, nullptr, &err);
    }

    if (!ok || !QFile::rename(tempOut, finalPath)) {
        QFile::remove(tempOut);
        res.error = err.isEmpty() ? trCtx("Could not create archive.") : err;
        return res;
    }

    res.ok = true;
    res.outputPath = finalPath;
    res.generatedPaths = {finalPath};
    res.outputBytes = QFileInfo(finalPath).size();
    return res;
}

JobResult Converter::runSingle(const QString &inputPath,
                               const QString &mode,
                               const ActionSpec &action,
                               const QString &outputDirectory,
                               const std::atomic<bool> *cancelled) {
    JobResult res;
    res.inputPath = inputPath;
    res.inputBytes = QFileInfo(inputPath).size();

    const FileCategory cat = detectCategory(inputPath);
    const QString outDir = resolveTargetDirectory(inputPath, outputDirectory);
    const QString base = stripCompoundSuffix(QFileInfo(inputPath).fileName());
    const QString srcExt = normalizedExtension(inputPath);

    // Special handlers first
    if (action.id == "read-qr") {
        QByteArray out;
        QString err;
        QProcess proc;
        proc.start("zbarimg", {"--quiet", "--raw", inputPath});
        if (!proc.waitForStarted(5000)) {
            res.error = trCtx("Could not start %1.").arg("zbarimg");
            return res;
        }
        while (!proc.waitForFinished(100)) {
            if (cancelled && cancelled->load()) {
                proc.kill();
                proc.waitForFinished(2000);
                res.error = trCtx("Cancelled.");
                return res;
            }
        }
        const QString decoded = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        if (proc.exitCode() == 4 || decoded.isEmpty()) {
            res.error = trCtx("No QR code or barcode found in %1.").arg(QFileInfo(inputPath).fileName());
            return res;
        }
        if (proc.exitCode() != 0) {
            res.error = firstNonEmptyLine(proc.readAllStandardError());
            return res;
        }
        res.ok = true;
        res.textOutput = decoded;
        return res;
    }

    if (cat == FileCategory::Subtitle && (action.id == "txt" || action.id == "strip-timestamps"))
        return stripSubtitlesToText(inputPath, outDir);

    if (cat == FileCategory::Document) {
        const QString targetExt = (action.id == "doc-to-pdf") ? "pdf"
                                : (action.id == "doc-to-txt") ? "txt"
                                : action.id;
        return convertViaLibreOffice(inputPath, targetExt, outDir, cancelled);
    }

    if (cat == FileCategory::Archive) {
        if (action.id == "extract-archive")
            return extractArchive(inputPath, outDir, cancelled);
        return convertArchive(inputPath, action.id, outDir, cancelled);
    }

    // Multi-file PDF page outputs (pdftoppm / pdfseparate)
    if (cat == FileCategory::Pdf &&
        (action.id == "png" || action.id == "jpg" || action.id == "tif" ||
         action.id == "pdf-to-png" || action.id == "split-pdf")) {
        const QString tempDir = QDir(outDir).filePath(".citrus-pdf-" + QUuid::createUuid().toString(QUuid::Id128).left(10));
        if (!QDir().mkpath(tempDir)) {
            res.error = trCtx("Cannot create output folder.");
            return res;
        }

        QString err;
        bool ok = false;
        if (action.id == "split-pdf") {
            ok = runProcess("pdfseparate", {inputPath, QDir(tempDir).filePath(base + "-page-%d.pdf")},
                            cancelled, nullptr, &err);
        } else {
            const QString flag = (action.id == "jpg") ? "-jpeg"
                               : (action.id == "tif") ? "-tiff"
                               : "-png";
            ok = runProcess("pdftoppm", {flag, "-r", "150", inputPath, QDir(tempDir).filePath("page")},
                            cancelled, nullptr, &err);
        }
        if (!ok) {
            removePathRecursively(tempDir);
            res.error = err;
            return res;
        }

        const QFileInfoList generated = QDir(tempDir).entryInfoList(QDir::Files, QDir::Name);
        if (generated.isEmpty()) {
            removePathRecursively(tempDir);
            res.error = trCtx("PDF tool produced no pages.");
            return res;
        }

        // Single-page PDF converted to image saves directly beside the PDF; multi-page saves in a folder.
        if (generated.size() == 1 && action.id != "split-pdf") {
            const QString ext = generated.first().suffix().toLower();
            const QString finalFile = uniqueOutputPath(outDir, base, ext);
            const bool moved = QFile::rename(generated.first().absoluteFilePath(), finalFile);
            removePathRecursively(tempDir);
            if (!moved) {
                res.error = trCtx("Could not move output image into place.");
                return res;
            }
            res.ok = true;
            res.outputPath = finalFile;
            res.generatedPaths = {finalFile};
            res.outputBytes = QFileInfo(finalFile).size();
            return res;
        }

        const QString suffix = (action.id == "split-pdf") ? "-split" : "-pages";
        const QString finalDir = uniqueDirectoryPath(outDir, base + suffix);
        if (!QDir().rename(tempDir, finalDir)) {
            removePathRecursively(tempDir);
            res.error = trCtx("Could not finalize output folder.");
            return res;
        }
        res.ok = true;
        res.outputPath = finalDir;
        res.generatedPaths = {finalDir};
        res.outputBytes = pathSizeBytes(finalDir);
        return res;
    }

    // Standard single-file output via temp file + atomic rename
    QString program;
    QStringList args;
    QString outExt = srcExt;
    QString suffix;

    if (cat == FileCategory::Image) {
        program = "magick";
        if (mode == "convert") {
            outExt = action.id;
            const QString tempOut = tempFileIn(outDir, outExt);
            args << inputPath;
            if (outExt == "jpg")
                args << "-background" << "white" << "-flatten" << "-quality" << "90";
            else if (outExt == "webp")
                args << "-quality" << "86";
            else if (outExt == "avif")
                args << "-quality" << "75";
            else if (outExt == "ico")
                args << "-resize" << "256x256>";
            args << tempOut;

            QString err;
            const QString finalPath = uniqueOutputPath(outDir, base, outExt);
            if (!runProcess(program, args, cancelled, nullptr, &err) || !QFile::rename(tempOut, finalPath)) {
                QFile::remove(tempOut);
                res.error = err.isEmpty() ? trCtx("Image conversion failed.") : err;
                return res;
            }
            res.ok = true;
            res.outputPath = finalPath;
            res.generatedPaths = {finalPath};
            res.outputBytes = QFileInfo(finalPath).size();
            return res;
        }

        // Image tools
        outExt = (srcExt == "svg") ? "png" : srcExt;
        if (action.id == "compress") {
            suffix = "-compressed";
            args << inputPath << "-strip";
            if (outExt == "png")
                args << "-quality" << "85" << "-define" << "png:compression-level=9";
            else
                args << "-quality" << "76";
        } else if (action.id == "strip-metadata") {
            suffix = "-clean";
            args << inputPath << "-strip";
        } else if (action.id == "resize-half") {
            suffix = "-50pct";
            args << inputPath << "-resize" << "50%";
        } else if (action.id == "resize-1920") {
            suffix = "-1920px";
            args << inputPath << "-resize" << "1920x1920>";
        } else if (action.id == "grayscale") {
            suffix = "-gray";
            args << inputPath << "-colorspace" << "Gray";
        } else if (action.id == "square-crop") {
            suffix = "-square";
            args << inputPath << "-gravity" << "center" << "-extent" << "%[fx:min(w,h)]x%[fx:min(w,h)]";
        }
    } else if (cat == FileCategory::Video) {
        program = "ffmpeg";
        args << "-y" << "-hide_banner" << "-loglevel" << "error" << "-i" << inputPath;
        if (mode == "convert") {
            outExt = action.id;
            if (outExt == "mp4" || outExt == "mov") {
                args << "-c:v" << "libx264" << "-crf" << "22" << "-preset" << "fast"
                     << "-pix_fmt" << "yuv420p" << "-c:a" << "aac" << "-b:a" << "160k"
                     << "-movflags" << "+faststart";
            } else if (outExt == "webm") {
                args << "-c:v" << "libvpx-vp9" << "-crf" << "32" << "-b:v" << "0"
                     << "-c:a" << "libopus" << "-b:a" << "128k";
            } else if (outExt == "gif") {
                args << "-vf" << "fps=15,scale=720:-1:flags=lanczos,split[s0][s1];[s0]palettegen[p];[s1][p]paletteuse";
            } else if (outExt == "mp3") {
                args << "-vn" << "-c:a" << "libmp3lame" << "-q:a" << "2";
            } else if (outExt == "wav") {
                args << "-vn" << "-c:a" << "pcm_s16le";
            }
        } else if (action.id == "compress") {
            outExt = "mp4";
            suffix = "-compressed";
            args << "-c:v" << "libx264" << "-crf" << "28" << "-preset" << "fast"
                 << "-pix_fmt" << "yuv420p" << "-c:a" << "aac" << "-b:a" << "128k"
                 << "-movflags" << "+faststart";
        } else if (action.id == "video-to-gif") {
            outExt = "gif";
            args << "-vf" << "fps=15,scale=720:-1:flags=lanczos,split[s0][s1];[s0]palettegen[p];[s1][p]paletteuse";
        } else if (action.id == "extract-audio") {
            outExt = "m4a";
            args << "-vn" << "-c:a" << "aac" << "-b:a" << "192k";
        } else if (action.id == "mute") {
            outExt = srcExt;
            suffix = "-muted";
            args << "-c:v" << "copy" << "-an";
        } else if (action.id == "snapshot") {
            outExt = "png";
            suffix = "-frame";
            args << "-frames:v" << "1";
        } else if (action.id == "speed-2x") {
            outExt = "mp4";
            suffix = "-2x";
            args << "-filter:v" << "setpts=0.5*PTS" << "-filter:a" << "atempo=2.0"
                 << "-c:v" << "libx264" << "-crf" << "22" << "-preset" << "fast" << "-pix_fmt" << "yuv420p";
        } else if (action.id == "resize-720p") {
            outExt = "mp4";
            suffix = "-720p";
            args << "-vf" << "scale=-2:720" << "-c:v" << "libx264" << "-crf" << "23"
                 << "-preset" << "fast" << "-pix_fmt" << "yuv420p" << "-c:a" << "copy";
        } else if (action.id == "strip-metadata") {
            outExt = srcExt;
            suffix = "-clean";
            args << "-map_metadata" << "-1" << "-c" << "copy";
        }
    } else if (cat == FileCategory::Audio) {
        program = "ffmpeg";
        args << "-y" << "-hide_banner" << "-loglevel" << "error" << "-i" << inputPath;
        if (mode == "convert") {
            outExt = action.id;
            if (outExt == "mp3") args << "-c:a" << "libmp3lame" << "-q:a" << "2";
            else if (outExt == "m4a") args << "-c:a" << "aac" << "-b:a" << "192k";
            else if (outExt == "wav") args << "-c:a" << "pcm_s16le";
            else if (outExt == "flac") args << "-c:a" << "flac";
            else if (outExt == "ogg") args << "-c:a" << "libvorbis" << "-q:a" << "5";
            else if (outExt == "opus") args << "-c:a" << "libopus" << "-b:a" << "128k";
            else if (outExt == "aif") args << "-c:a" << "pcm_s16be";
        } else if (action.id == "compress") {
            outExt = "mp3";
            suffix = "-compressed";
            args << "-c:a" << "libmp3lame" << "-b:a" << "128k";
        } else if (action.id == "normalize") {
            outExt = srcExt;
            suffix = "-normalized";
            args << "-af" << "loudnorm";
        } else if (action.id == "mono") {
            outExt = srcExt;
            suffix = "-mono";
            args << "-ac" << "1";
        } else if (action.id == "speed-1.5x") {
            outExt = srcExt;
            suffix = "-1.5x";
            args << "-filter:a" << "atempo=1.5";
        } else if (action.id == "trim-silence") {
            outExt = srcExt;
            suffix = "-trimmed";
            args << "-af" << "silenceremove=start_periods=1:start_threshold=-45dB:detection=peak";
        } else if (action.id == "strip-metadata") {
            outExt = srcExt;
            suffix = "-clean";
            args << "-map_metadata" << "-1" << "-c" << "copy";
        }
    } else if (cat == FileCategory::Pdf) {
        if (action.id == "txt" || action.id == "extract-text") {
            program = "pdftotext";
            outExt = "txt";
            const QString finalPath = uniqueOutputPath(outDir, base, outExt);
            const QString tempOut = tempFileIn(outDir, outExt);
            QString err;
            if (!runProcess(program, {inputPath, tempOut}, cancelled, nullptr, &err) ||
                !QFile::rename(tempOut, finalPath)) {
                QFile::remove(tempOut);
                res.error = err.isEmpty() ? trCtx("Could not extract text.") : err;
                return res;
            }
            res.ok = true;
            res.outputPath = finalPath;
            res.generatedPaths = {finalPath};
            res.outputBytes = QFileInfo(finalPath).size();
            return res;
        } else if (action.id == "compress") {
            program = "gs";
            outExt = "pdf";
            suffix = "-compressed";
            const QString finalPath = uniqueOutputPath(outDir, base, outExt, suffix);
            const QString tempOut = tempFileIn(outDir, outExt);
            const QStringList gsArgs{
                "-sDEVICE=pdfwrite", "-dCompatibilityLevel=1.4",
                "-dPDFSETTINGS=/ebook", "-dNOPAUSE", "-dQUIET", "-dBATCH",
                "-sOutputFile=" + tempOut, inputPath,
            };
            QString err;
            if (!runProcess(program, gsArgs, cancelled, nullptr, &err) || !QFile::rename(tempOut, finalPath)) {
                QFile::remove(tempOut);
                res.error = err.isEmpty() ? trCtx("PDF compression failed.") : err;
                return res;
            }
            res.ok = true;
            res.outputPath = finalPath;
            res.generatedPaths = {finalPath};
            res.outputBytes = QFileInfo(finalPath).size();
            return res;
        } else if (action.id == "linearize-pdf") {
            program = "qpdf";
            outExt = "pdf";
            suffix = "-web";
            args << "--linearize" << inputPath;
        }
    } else if (cat == FileCategory::Subtitle) {
        program = "ffmpeg";
        outExt = action.id;
        args << "-y" << "-hide_banner" << "-loglevel" << "error" << "-i" << inputPath;
    }

    if (program.isEmpty()) {
        res.error = trCtx("Unsupported action for %1.").arg(QFileInfo(inputPath).fileName());
        return res;
    }

    const QString finalPath = uniqueOutputPath(outDir, base, outExt, suffix);
    const QString tempOut = tempFileIn(outDir, outExt);
    args << tempOut;

    QString err;
    if (!runProcess(program, args, cancelled, nullptr, &err) || !QFile::rename(tempOut, finalPath)) {
        QFile::remove(tempOut);
        res.error = err.isEmpty() ? trCtx("Conversion failed.") : err;
        return res;
    }

    res.ok = true;
    res.outputPath = finalPath;
    res.generatedPaths = {finalPath};
    res.outputBytes = QFileInfo(finalPath).size();
    return res;
}

BatchResult Converter::runBatch(const QStringList &filePaths,
                                const QString &mode,
                                const QString &actionId,
                                const QString &outputDirectory,
                                const std::atomic<bool> *cancelled,
                                const ProgressCallback &onProgress) {
    BatchResult batch;
    batch.actionId = actionId;
    batch.mode = mode;

    if (filePaths.isEmpty()) {
        batch.error = trCtx("No files to convert.");
        return batch;
    }

    for (const QString &p : filePaths) {
        if (!QFileInfo::exists(p)) {
            batch.error = trCtx("File not found: %1").arg(p);
            return batch;
        }
    }

    ActionSpec action;
    if (!findAction(filePaths, mode, actionId, &action)) {
        batch.error = trCtx("Action '%1' is not available for these files.").arg(actionId);
        return batch;
    }

    if (!action.available) {
        batch.error = trCtx("Missing required tool: %1").arg(action.requiredTool);
        return batch;
    }

    if (filePaths.size() < action.minFiles) {
        batch.error = trCtx("%1 needs at least %2 files.").arg(action.label).arg(action.minFiles);
        return batch;
    }

    if (action.batchCombined) {
        if (onProgress)
            onProgress(1, 1, QFileInfo(filePaths.first()).fileName());
        JobResult item = runCombined(filePaths, action, outputDirectory, cancelled);
        batch.items.append(item);
        batch.totalInputBytes = item.inputBytes;
        batch.totalOutputBytes = item.outputBytes;
        batch.generatedPaths = item.generatedPaths;
        batch.ok = item.ok;
        batch.error = item.error;
        batch.cancelled = cancelled && cancelled->load();
        return batch;
    }

    int succeeded = 0;
    QStringList qrLines;
    for (int i = 0; i < filePaths.size(); ++i) {
        if (cancelled && cancelled->load()) {
            batch.cancelled = true;
            batch.error = trCtx("Cancelled.");
            break;
        }
        const QString &path = filePaths[i];
        if (onProgress)
            onProgress(i + 1, filePaths.size(), QFileInfo(path).fileName());

        JobResult item = runSingle(path, mode, action, outputDirectory, cancelled);
        batch.items.append(item);
        batch.totalInputBytes += item.inputBytes;
        if (item.ok) {
            ++succeeded;
            batch.totalOutputBytes += item.outputBytes;
            batch.generatedPaths.append(item.generatedPaths);
            if (!item.textOutput.isEmpty())
                qrLines.append(item.textOutput);
        } else if (batch.error.isEmpty()) {
            batch.error = item.error;
        }
    }

    batch.textOutput = qrLines.join('\n');
    batch.ok = !batch.cancelled && succeeded == filePaths.size();
    return batch;
}
