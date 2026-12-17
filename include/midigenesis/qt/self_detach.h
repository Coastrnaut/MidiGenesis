#pragma once
// MG-3669: start this program's own executable once more, detached from the terminal (factory run --detach).
#include <QString>
#include <QStringList>

namespace mg::qt {

// Starts QCoreApplication::applicationFilePath() with `args`, stdin from the null device and stdout/stderr appended to
// `logFile`; no shell, no other program. Returns the new process number, or 0 when it could not start.
long long startSelfDetached(const QStringList& args, const QString& logFile);

}  // namespace mg::qt
