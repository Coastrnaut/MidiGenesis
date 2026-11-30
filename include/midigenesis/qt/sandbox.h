#pragma once
// OS-isolated execution of untrusted experimental generators (MG-096). Windows: AppContainer (no capabilities:
// no network, no loopback, no access to user files) inside a Job Object (memory, CPU time, wall time, single
// process, kill on close). If isolation cannot be established, execution is refused.
#include <QByteArray>
#include <QString>
#include <QStringList>

#include "midigenesis/core/result.h"

namespace mg::qt {

struct SandboxLimits {
    qint64 memoryBytes = 256LL * 1024 * 1024;
    int cpuTimeMs = 5000;
    int wallTimeMs = 15000;
    qint64 maxOutputBytes = 4 * 1024 * 1024;
};
struct SandboxResult {
    int exitCode = -1;
    bool killed = false;
    QString reason;       // "", "wall-time", "cpu-time", "memory", "output-limit"
    QByteArray output;    // stdout
};
bool sandboxAvailable(QString* why = nullptr);
// The executable is staged into the AppContainer's own folder before launch (the only location it can read/write).
Result<SandboxResult> runSandboxed(const QString& exe, const QStringList& args, const QByteArray& stdinData, const SandboxLimits& limits = {});

}  // namespace mg::qt
