#pragma once
// Extension SDK (MG-120): versioned, isolated worker-based extensions. Discovery only reads manifests; an
// extension process starts only after the user explicitly enables it. Nothing is auto-loaded into the process.
#include <QString>
#include <QStringList>
#include <map>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/qt/worker.h"

namespace mg::qt {

inline constexpr int kExtensionApiVersion = 1;

struct ExtensionManifest {
    QString id, name, version, license, executable, directory;
    int apiVersion = 0;
    QStringList capabilities;
    bool valid = false;
    QString problem;  // why invalid / refused
};

// Reads <dir>/<extension>/extension.json for each subfolder. Never executes anything.
std::vector<ExtensionManifest> discoverExtensions(const QString& dir);

class ExtensionHost {
public:
    Status enable(const ExtensionManifest& m);   // explicit user action; refuses invalid/mismatched manifests
    void disable(const QString& id);
    bool enabled(const QString& id) const;
    // MG-2022: extensions start with network access blocked on Linux and macOS (enable() is refused with
    // worker.isolation when that cannot be set up); true when the enabled extension runs isolated.
    bool networkIsolated(const QString& id) const;
    // MG-1741: true when the extension was enabled but its worker process no longer runs (it stopped or crashed). The
    // studio never restarts it; the person enables it again. generate() then refuses with extension.worker_unavailable.
    bool workerStopped(const QString& id) const;
    // MG-1741: why the last enable of this extension failed ("" when it did not fail or was enabled since).
    QString startProblem(const QString& id) const;
    // MG-1741: ends the extension's worker process but keeps it enabled, the state after a crash (tests, diagnostics).
    void endWorker(const QString& id);
    // Asks an enabled generator extension for notes in [startTick, endTick); results are validated.
    Result<std::vector<Note>> generate(const QString& id, Tick startTick, Tick endTick, int low, int high);

private:
    std::map<QString, std::unique_ptr<WorkerHost>> hosts_;
    std::map<QString, bool> isolated_;
    std::map<QString, QString> startProblems_;
};

}  // namespace mg::qt
