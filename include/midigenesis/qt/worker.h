#pragma once
// Isolated optional model/worker protocol (MG-068) and rights-gated neural adapters (MG-070..MG-074).
// Workers are separate processes speaking JSON lines over stdin/stdout. They are never linked into the core
// and never started unless an approved manifest entry and a user-configured command exist.
#include <QJsonObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <memory>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::qt {

inline constexpr int kWorkerProtocolVersion = 1;

struct WorkerInfo {
    QString name, version;
    QStringList capabilities;   // e.g. text-to-midi, infill, continuation, audio-preview
    QJsonObject license;        // {"code": "...", "weights": "...", "approved": bool}
    int maxMemoryMb = 0;
};

struct WorkerLimits { int handshakeTimeoutMs = 5000; int requestTimeoutMs = 30000; qint64 maxOutputBytes = 8 * 1024 * 1024; };

class WorkerHost {
public:
    WorkerHost() = default;
    ~WorkerHost();
    WorkerHost(const WorkerHost&) = delete;
    WorkerHost& operator=(const WorkerHost&) = delete;

    // Starts the worker and performs the versioned handshake; refuses protocol mismatches.
    Result<WorkerInfo> start(const QString& program, const QStringList& args, const WorkerLimits& limits = {});
    // Sends a request and waits for its result. Timeouts kill the worker; crashes return typed errors.
    Result<QJsonObject> request(const QString& type, const QJsonObject& params);
    // Cancels the in-flight request id (if any) and stops waiting; the worker is terminated if it does not comply.
    void cancelAfter(int ms) { cancelAfterMs_ = ms; }
    void stop();
    bool running() const;

private:
    std::unique_ptr<QProcess> proc_;
    WorkerLimits limits_;
    QByteArray buffer_;
    int nextId_ = 1;
    int cancelAfterMs_ = -1;
    Result<QJsonObject> readMessage(int timeoutMs, int expectId);
};

// Model manifest access (MG-117, MG-138). Specialized neural music adapters were removed in round 2; only
// general-purpose LLM entries are supported. Manifests are license records only: nothing is downloaded.
struct ManifestDecision { bool approved = false; QString reason; };
ManifestDecision checkManifest(const QString& manifestDir, const QString& entryName);

struct ManifestEntry {
    QString name, kind, file;
    bool approved = false;   // approval.status == "approved" with a named approver
    bool supported = false;  // kind is supported by the current product (general-purpose LLM only)
    QString reason;          // approval reason or why the kind is unsupported
};
std::vector<ManifestEntry> listManifestEntries(const QString& manifestDir);
bool isSupportedModelKind(const QString& kind);

}  // namespace mg::qt
