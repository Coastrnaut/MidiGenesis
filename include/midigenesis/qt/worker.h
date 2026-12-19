#pragma once
// Isolated optional model/worker protocol (MG-068) and rights-gated neural adapters (MG-070..MG-074).
// Workers are separate processes speaking JSON lines over stdin/stdout. They are never linked into the core
// and never started without a user-configured command.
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
    bool networkIsolated = false;  // MG-2022: started with network access blocked (WorkerLimits::noNetwork)
};

struct WorkerLimits {
    int handshakeTimeoutMs = 5000; int requestTimeoutMs = 30000; qint64 maxOutputBytes = 8 * 1024 * 1024;
    // MG-2022: start with network access blocked (core/net_isolation.h). Where isolation is required (Linux, macOS) and
    // cannot be set up the start is refused (worker.isolation); elsewhere the worker starts as before, not isolated.
    bool noNetwork = false;
};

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

}  // namespace mg::qt
