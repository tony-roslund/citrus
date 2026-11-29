#include "cli.h"
#include "converter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QTextStream>

namespace {

void writeOut(const QString &text) {
    QTextStream(stdout) << text << "\n";
}

void writeErr(const QString &text) {
    QTextStream(stderr) << text << "\n";
}

void printHelp() {
    writeOut(R"(citrus — Fast local file converter and quick tools

Usage:
  citrus [open] [files...]                      Launch the floating overlay
  citrus guide                                  Print the full help guide
  citrus formats <files...> [--json]            List valid formats and tools
  citrus convert <format> <files...> [options]  Convert files locally
  citrus tool <tool-id> <files...> [options]    Run a quick tool on files
  citrus skill install [--dir <path>]           Install the bundled agent skill
  citrus --version | --help

Options:
  --out <dir>   Write output files into <dir> instead of beside originals
  --json        Emit machine-readable JSON to stdout)");
}

int runSkillInstall(const QStringList &args) {
    QString baseDir = QDir::homePath() + "/.agents/skills/citrus";
    bool json = false;
    for (int i = 2; i < args.size(); ++i) {
        if (args[i] == "--json") {
            json = true;
        } else if (args[i] == "--dir" && i + 1 < args.size()) {
            baseDir = args[++i];
        } else {
            writeErr("Unknown option for skill install: " + args[i]);
            return 1;
        }
    }

    QFile bundled(":/skill/SKILL.md");
    if (!bundled.open(QIODevice::ReadOnly)) {
        writeErr("Bundled skill resource is missing.");
        return 1;
    }

    if (!QDir().mkpath(baseDir)) {
        writeErr("Cannot create skill directory: " + baseDir);
        return 1;
    }

    const QString target = QDir(baseDir).filePath("SKILL.md");
    QSaveFile out(target);
    if (!out.open(QIODevice::WriteOnly)) {
        writeErr("Cannot write skill file: " + target);
        return 1;
    }
    out.write(bundled.readAll());
    if (!out.commit()) {
        writeErr("Failed to commit skill file: " + target);
        return 1;
    }

    if (json) {
        QJsonObject obj{{"ok", true}, {"path", target}};
        writeOut(QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact)));
    } else {
        writeOut("Installed Citrus skill to " + target);
    }
    return 0;
}

int runFormats(const QStringList &args) {
    bool json = false;
    QStringList files;
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == "--json")
            json = true;
        else
            files.append(QFileInfo(args[i]).absoluteFilePath());
    }
    if (files.isEmpty()) {
        writeErr("Usage: citrus formats <files...> [--json]");
        return 1;
    }

    const FileCategory cat = Converter::detectBatchCategory(files);
    const auto converts = Converter::actionsFor(files, "convert");
    const auto tools = Converter::actionsFor(files, "tool");

    if (json) {
        auto toJsonArray = [](const QList<ActionSpec> &list) {
            QJsonArray arr;
            for (const auto &a : list) {
                arr.append(QJsonObject{
                    {"id", a.id},
                    {"label", a.label},
                    {"subtitle", a.subtitle},
                    {"available", a.available},
                    {"requiredTool", a.requiredTool},
                    {"minFiles", a.minFiles},
                });
            }
            return arr;
        };
        QJsonObject obj{
            {"ok", true},
            {"category", Converter::categoryId(cat)},
            {"convert", toJsonArray(converts)},
            {"tools", toJsonArray(tools)},
        };
        writeOut(QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented)));
    } else {
        writeOut("Category: " + Converter::categoryId(cat));
        QStringList cIds, tIds;
        for (const auto &a : converts)
            cIds.append(a.available ? a.id : a.id + " (missing " + a.requiredTool + ")");
        for (const auto &a : tools)
            tIds.append(a.available ? a.id : a.id + " (missing " + a.requiredTool + ")");
        writeOut("Convert:  " + cIds.join(", "));
        writeOut("Tools:    " + tIds.join(", "));
    }
    return 0;
}

int runAction(const QString &mode, const QStringList &args) {
    bool json = false;
    QString outDir;
    QStringList positional;
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == "--json") {
            json = true;
        } else if (args[i] == "--out" && i + 1 < args.size()) {
            outDir = QFileInfo(args[++i]).absoluteFilePath();
        } else if (args[i].startsWith("--")) {
            writeErr("Unknown option: " + args[i]);
            return 1;
        } else {
            positional.append(args[i]);
        }
    }

    if (positional.size() < 2) {
        writeErr(QString("Usage: citrus %1 <%2> <files...> [--out <dir>] [--json]")
                     .arg(mode, mode == "convert" ? "format" : "tool-id"));
        return 1;
    }

    const QString actionId = positional.first().toLower();
    QStringList files;
    for (int i = 1; i < positional.size(); ++i)
        files.append(QFileInfo(positional[i]).absoluteFilePath());

    const BatchResult batch = Converter::runBatch(files, mode, actionId, outDir);

    if (json) {
        QJsonArray results;
        QJsonArray errors;
        for (const auto &item : batch.items) {
            QJsonObject entry{
                {"ok", item.ok},
                {"input", item.inputPath},
                {"output", item.outputPath},
                {"inputBytes", static_cast<qint64>(item.inputBytes)},
                {"outputBytes", static_cast<qint64>(item.outputBytes)},
            };
            if (!item.textOutput.isEmpty())
                entry.insert("text", item.textOutput);
            if (!item.error.isEmpty()) {
                entry.insert("error", item.error);
                errors.append(item.error);
            }
            results.append(entry);
        }
        if (!batch.error.isEmpty() && errors.isEmpty())
            errors.append(batch.error);

        QJsonObject doc{
            {"ok", batch.ok},
            {"mode", mode},
            {"action", actionId},
            {"totalInputBytes", static_cast<qint64>(batch.totalInputBytes)},
            {"totalOutputBytes", static_cast<qint64>(batch.totalOutputBytes)},
            {"results", results},
            {"errors", errors},
        };
        if (!batch.textOutput.isEmpty())
            doc.insert("text", batch.textOutput);
        writeOut(QString::fromUtf8(QJsonDocument(doc).toJson(QJsonDocument::Indented)));
    } else if (batch.ok) {
        if (!batch.textOutput.isEmpty()) {
            writeOut(batch.textOutput);
        } else {
            for (const QString &path : batch.generatedPaths)
                writeOut(path);
        }
    }

    if (!batch.ok) {
        writeErr(batch.error.isEmpty() ? "Conversion failed." : batch.error);
        return 1;
    }
    return 0;
}

}  // namespace

bool Cli::isHeadlessCommand(int argc, char *argv[]) {
    if (argc < 2)
        return false;
    const QString cmd = QString::fromLocal8Bit(argv[1]);
    static const QSet<QString> headless{
        "convert", "tool", "formats", "skill", "guide",
        "-h", "--help", "help", "-v", "--version", "version",
    };
    return headless.contains(cmd);
}

int Cli::run(const QStringList &args) {
    if (args.size() < 2)
        return 1;

    const QString cmd = args[1];
    if (cmd == "-h" || cmd == "--help" || cmd == "help") {
        printHelp();
        return 0;
    }
    if (cmd == "guide") {
        QFile guide(":/HELP.md");
        if (!guide.open(QIODevice::ReadOnly)) {
            writeErr("Bundled help guide is missing.");
            return 1;
        }
        QTextStream(stdout) << QString::fromUtf8(guide.readAll());
        return 0;
    }
    if (cmd == "-v" || cmd == "--version" || cmd == "version") {
        writeOut("citrus " + QCoreApplication::applicationVersion());
        return 0;
    }
    if (cmd == "formats")
        return runFormats(args.mid(1));
    if (cmd == "convert")
        return runAction("convert", args.mid(1));
    if (cmd == "tool")
        return runAction("tool", args.mid(1));
    if (cmd == "skill") {
        if (args.size() >= 3 && args[2] == "install")
            return runSkillInstall(args.mid(1));
        writeErr("Usage: citrus skill install [--dir <path>] [--json]");
        return 1;
    }

    writeErr("Unknown command: " + cmd);
    return 1;
}

QStringList Cli::guiInitialFiles(const QStringList &args) {
    QStringList files;
    int start = 1;
    if (args.size() >= 2 && args[1] == "open")
        start = 2;
    for (int i = start; i < args.size(); ++i) {
        if (!args[i].startsWith('-'))
            files.append(args[i]);
    }
    return files;
}
