// MG-3669 (spec specs/3669-mg-3669-factory-watch, FR-001): starts this program's own executable once more with the
// person's own `factory run|rerun` arguments (without --detach), detached from the terminal. No shell and no other
// program; the runner's output goes to runner.log in the run folder. Threat register: surface_allowlist entry.
#include "factory_detach.h"

#include <QCoreApplication>
#include <QProcess>
#include <QString>
#include <QStringList>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mg::wscli {

mg::cli::Detacher factoryDetacher() {
    return [](const std::vector<std::string>& args) -> Result<long long> {
        QStringList list;
        QString runDir;
        for (std::size_t i = 0; i < args.size(); ++i) {
            list << QString::fromStdString(args[i]);
            if (args[i] == "--run" && i + 1 < args.size()) runDir = QString::fromStdString(args[i + 1]);
        }
        if (runDir.isEmpty()) return Result<long long>::fail("cli.usage", "--run DIR is required");
        QProcess p;
        p.setProgram(QCoreApplication::applicationFilePath());
        p.setArguments(list);
        p.setStandardInputFile(QProcess::nullDevice());
        p.setStandardOutputFile(runDir + "/runner.log", QIODevice::Append);
        p.setStandardErrorFile(runDir + "/runner.log", QIODevice::Append);
#ifdef _WIN32
        p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
#endif
        qint64 pid = 0;
        if (!p.startDetached(&pid) || pid <= 0)
            return Result<long long>::fail("factory.detach_failed", "the runner could not be started");
        return static_cast<long long>(pid);
    };
}

}  // namespace mg::wscli
