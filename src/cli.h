#pragma once

#include <QStringList>

namespace Cli {

// Returns true if the invocation is a headless CLI subcommand (convert, tool,
// formats, skill, help, version) that should run without a display.
bool isHeadlessCommand(int argc, char *argv[]);

// Runs a headless subcommand and returns exit code 0 on success or 1 on error.
int run(const QStringList &args);

// Extracts initial file paths for GUI mode (handles both `citrus open ...`
// and direct file arguments from the desktop entry).
QStringList guiInitialFiles(const QStringList &args);

}  // namespace Cli
