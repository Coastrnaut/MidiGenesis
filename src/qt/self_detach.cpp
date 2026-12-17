// MG-3669 (specs/3669-mg-3669-factory-watch FR-001): the one detached start of the song factory. It starts only this
// program's own executable with the person's own `factory run|rerun` arguments (the caller removes --detach); no shell,
// no other program. Threat register: surface_allowlist entry for this file.
#include "midigenesis/qt/self_detach.h"

#include <QCoreApplication>
#include <QIODevice>
#include <QProcess>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mg::qt {

long long startSelfDetached(const QStringList& args, const QString& logFile) {
    QProcess p;
    p.setProgram(QCoreApplication::applicationFilePath());
    p.setArguments(args);
    p.setStandardInputFile(QProcess::nullDevice());
    p.setStandardOutputFile(logFile, QIODevice::Append);
    p.setStandardErrorFile(logFile, QIODevice::Append);
#ifdef _WIN32
    p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
#endif
    qint64 pid = 0;
    if (!p.startDetached(&pid) || pid <= 0) return 0;
    return static_cast<long long>(pid);
}

}  // namespace mg::qt
