// MG-3669: `factory run|rerun --detach` in midigenesis_ws (FR-001); the start itself is mg::qt::startSelfDetached.
#include "factory_detach.h"

#include <QString>
#include <QStringList>

#include "midigenesis/qt/self_detach.h"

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
        const long long pid = mg::qt::startSelfDetached(list, runDir + "/runner.log");
        if (pid <= 0) return Result<long long>::fail("factory.detach_failed", "the runner could not be started");
        return pid;
    };
}

}  // namespace mg::wscli
