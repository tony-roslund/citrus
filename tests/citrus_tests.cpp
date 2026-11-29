#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "cli.h"
#include "converter.h"
#include "filepicker.h"
#include "theme.h"
#include "translator.h"

class FakeFilePicker : public FilePicker {
    Q_OBJECT
public:
    explicit FakeFilePicker(QObject *parent = nullptr) : FilePicker(parent) {}

    QStringList nextFiles;
    QString nextDir;

    void openFiles(const QString &) override {
        if (!nextFiles.isEmpty())
            emit filesSelected(nextFiles);
    }

    void chooseDirectory(const QString &) override {
        if (!nextDir.isEmpty())
            emit directorySelected(nextDir);
    }
};

class CitrusTests : public QObject {
    Q_OBJECT

private slots:
    void detectsCategoriesAndCompoundExtensions()
    {
        QCOMPARE(Converter::detectCategory("photo.HEIC"), FileCategory::Image);
        QCOMPARE(Converter::detectCategory("clip.mkv"), FileCategory::Video);
        QCOMPARE(Converter::detectCategory("track.flac"), FileCategory::Audio);
        QCOMPARE(Converter::detectCategory("doc.pdf"), FileCategory::Pdf);
        QCOMPARE(Converter::detectCategory("notes.docx"), FileCategory::Document);
        QCOMPARE(Converter::detectCategory("movie.vtt"), FileCategory::Subtitle);
        QCOMPARE(Converter::detectCategory("backup.tar.gz"), FileCategory::Archive);
        QCOMPARE(Converter::normalizedExtension("backup.tar.zst"), QString("tar.zst"));
        QCOMPARE(Converter::detectBatchCategory({"a.png", "b.jpg"}), FileCategory::Image);
        QCOMPARE(Converter::detectBatchCategory({"a.png", "b.mp4"}), FileCategory::Mixed);
    }

    void actionsOmitSourceFormatInConvertMode()
    {
        const auto pngActions = Converter::actionsFor({"sample.png"}, "convert");
        QVERIFY(!pngActions.isEmpty());
        for (const auto &a : pngActions)
            QVERIFY(a.id != "png");

        const auto mixedImgActions = Converter::actionsFor({"a.png", "b.jpg"}, "convert");
        bool hasPng = false;
        for (const auto &a : mixedImgActions)
            if (a.id == "png") hasPng = true;
        QVERIFY(hasPng);
    }

    void uniqueOutputPathNeverOverwritesExisting()
    {
        QTemporaryDir dir;
        const QString first = Converter::uniqueOutputPath(dir.path(), "photo", "webp");
        QCOMPARE(QFileInfo(first).fileName(), QString("photo.webp"));
        write(first, "existing");

        const QString second = Converter::uniqueOutputPath(dir.path(), "photo", "webp");
        QCOMPARE(QFileInfo(second).fileName(), QString("photo-2.webp"));
    }

    void convertsImageAndRunsToolsWithoutTouchingOriginal()
    {
        if (QStandardPaths::findExecutable("magick").isEmpty())
            QSKIP("ImageMagick not installed");

        QTemporaryDir dir;
        const QString src = dir.filePath("hero.png");
        QImage img(160, 120, QImage::Format_RGBA8888);
        img.fill(QColor("#ff8c24"));
        QVERIFY(img.save(src));
        const QByteArray originalBytes = readAll(src);

        const BatchResult webp = Converter::runBatch({src}, "convert", "webp");
        QVERIFY2(webp.ok, qPrintable(webp.error));
        QCOMPARE(webp.generatedPaths.size(), 1);
        QVERIFY(QFileInfo::exists(webp.generatedPaths.first()));
        QVERIFY(QFileInfo(webp.generatedPaths.first()).fileName().endsWith(".webp"));
        QCOMPARE(readAll(src), originalBytes);

        const BatchResult resized = Converter::runBatch({src}, "tool", "resize-half");
        QVERIFY2(resized.ok, qPrintable(resized.error));
        QImage outImg(resized.generatedPaths.first());
        QCOMPARE(outImg.width(), 80);
        QCOMPARE(outImg.height(), 60);

        const BatchResult pdf = Converter::runBatch({src}, "tool", "images-to-pdf");
        QVERIFY2(pdf.ok, qPrintable(pdf.error));
        QVERIFY(QFileInfo(pdf.generatedPaths.first()).size() > 0);
    }

    void stripsSubtitlesToPlainText()
    {
        QTemporaryDir dir;
        const QString srt = dir.filePath("captions.srt");
        write(srt, "1\n00:00:01,000 --> 00:00:03,000\n<b>Hello</b> Citrus\n\n2\n00:00:04,000 --> 00:00:06,000\nSecond line\n");

        const BatchResult res = Converter::runBatch({srt}, "tool", "strip-timestamps");
        QVERIFY2(res.ok, qPrintable(res.error));
        QCOMPARE(res.generatedPaths.size(), 1);
        QCOMPARE(QString::fromUtf8(readAll(res.generatedPaths.first())), QString("Hello Citrus\nSecond line\n"));
    }

    void convertsAudioAndVideoWithFfmpeg()
    {
        if (QStandardPaths::findExecutable("ffmpeg").isEmpty())
            QSKIP("ffmpeg not installed");

        QTemporaryDir dir;
        const QString wav = dir.filePath("tone.wav");
        QCOMPARE(QProcess::execute("ffmpeg", {"-y", "-loglevel", "error", "-f", "lavfi",
                                              "-i", "sine=frequency=440:duration=0.4", wav}), 0);

        const BatchResult mp3 = Converter::runBatch({wav}, "convert", "mp3");
        QVERIFY2(mp3.ok, qPrintable(mp3.error));
        QVERIFY(QFileInfo(mp3.generatedPaths.first()).size() > 0);

        const BatchResult mono = Converter::runBatch({wav}, "tool", "mono");
        QVERIFY2(mono.ok, qPrintable(mono.error));
        QVERIFY(QFileInfo(mono.generatedPaths.first()).size() > 0);
    }

    void bundlesAndExtractsArchives()
    {
        if (QStandardPaths::findExecutable("zip").isEmpty() || QStandardPaths::findExecutable("unzip").isEmpty())
            QSKIP("zip/unzip not installed");

        QTemporaryDir dir;
        const QString a = dir.filePath("a.txt");
        const QString b = dir.filePath("b.bin");
        write(a, "hello");
        write(b, "world");

        const BatchResult zipped = Converter::runBatch({a, b}, "convert", "zip");
        QVERIFY2(zipped.ok, qPrintable(zipped.error));
        const QString zipPath = zipped.generatedPaths.first();
        QVERIFY(QFileInfo(zipPath).fileName().endsWith(".zip"));

        const BatchResult tarZst = Converter::runBatch({zipPath}, "convert", "tar.zst");
        QVERIFY2(tarZst.ok, qPrintable(tarZst.error));
        QVERIFY(QFileInfo(tarZst.generatedPaths.first()).fileName().endsWith(".tar.zst"));

        const BatchResult extracted = Converter::runBatch({zipPath}, "tool", "extract-archive");
        QVERIFY2(extracted.ok, qPrintable(extracted.error));
        QVERIFY(QFileInfo(extracted.generatedPaths.first()).isDir());
        QVERIFY(QFileInfo::exists(QDir(extracted.generatedPaths.first()).filePath("a.txt")));
    }

    void backendPickerConversionAndUndoRedo()
    {
        if (QStandardPaths::findExecutable("magick").isEmpty())
            QSKIP("ImageMagick not installed");

        QTemporaryDir dir;
        const QString src = dir.filePath("card.png");
        QImage img(64, 64, QImage::Format_RGB32);
        img.fill(Qt::darkCyan);
        QVERIFY(img.save(src));

        FakeFilePicker picker;
        picker.nextFiles = {src};
        Backend backend(&picker);

        backend.openFileDialog();
        QCOMPARE(backend.fileCount(), 1);
        QCOMPARE(backend.categoryId(), QString("image"));
        QVERIFY(!backend.wheelActions().isEmpty());

        backend.runActionById("jpg");
        QTRY_VERIFY_WITH_TIMEOUT(!backend.busy() && backend.statusKind() == "success", 10000);
        const QString outPath = backend.lastOutputPath();
        QVERIFY(QFileInfo::exists(outPath));
        QVERIFY(backend.canUndo());

        backend.undo();
        QVERIFY(!QFileInfo::exists(outPath));
        QVERIFY(QFileInfo::exists(src));
        QVERIFY(backend.canRedo());

        backend.redo();
        QTRY_VERIFY_WITH_TIMEOUT(!backend.busy() && backend.statusKind() == "success", 10000);
        QVERIFY(QFileInfo::exists(backend.lastOutputPath()));
    }

    void dragPreviewAndDropToSliceConvertsImmediately()
    {
        if (QStandardPaths::findExecutable("magick").isEmpty())
            QSKIP("ImageMagick not installed");

        QTemporaryDir dir;
        const QString src = dir.filePath("dragged.png");
        QImage img(48, 48, QImage::Format_RGB32);
        img.fill(Qt::darkMagenta);
        QVERIFY(img.save(src));

        Backend backend;
        const QList<QUrl> urls{QUrl::fromLocalFile(src)};
        backend.previewUrls(urls);
        QVERIFY(backend.previewingDrag());
        QVERIFY(backend.hasActiveFiles());
        QVERIFY(!backend.wheelActions().isEmpty());

        backend.clearPreview();
        QVERIFY(!backend.previewingDrag());
        QVERIFY(!backend.hasActiveFiles());

        // Drop directly onto slice 0 (JPEG for a PNG input)
        backend.dropAndRun(urls, 0);
        QTRY_VERIFY_WITH_TIMEOUT(!backend.busy() && backend.statusKind() == "success", 10000);
        QVERIFY(QFileInfo(backend.lastOutputPath()).fileName().endsWith(".jpg"));
    }

    void cliInstallsSkillAndRunsHeadlessly()
    {
        QCOMPARE(Cli::run({"citrus", "guide"}), 0);

        QTemporaryDir dir;
        const QString skillDir = dir.filePath("skill");
        QCOMPARE(Cli::run({"citrus", "skill", "install", "--dir", skillDir, "--json"}), 0);
        QVERIFY(QFileInfo::exists(QDir(skillDir).filePath("SKILL.md")));

        const QString srt = dir.filePath("clip.srt");
        write(srt, "1\n00:00:00,000 --> 00:00:01,000\nHi\n");
        const QString outDir = dir.filePath("out");
        QCOMPARE(Cli::run({"citrus", "convert", "txt", srt, "--out", outDir, "--json"}), 0);
        QVERIFY(QFileInfo::exists(QDir(outDir).filePath("clip.txt")));
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        write(response, "{\"int\":6}");
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Open").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n files": {"one": "%n file", "other": "%n files"}})");
        write(dir.path() + "/ru.json", R"({"%n files": {"one": "%n файл", "few": "%n файла", "many": "%n файлов", "other": "%n файла"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n файл"));
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 22), QString("%n файла"));
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 25), QString("%n файлов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents), contents.size());
    }

    static QByteArray readAll(const QString &path)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return file.readAll();
    }
};

QTEST_MAIN(CitrusTests)
#include "citrus_tests.moc"
