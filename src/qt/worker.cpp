// MG-068 worker protocol host and MG-070..MG-074 rights-gated adapters.
#include "midigenesis/qt/worker.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace mg::qt {

WorkerHost::~WorkerHost() { stop(); }

bool WorkerHost::running() const { return proc_ && proc_->state() != QProcess::NotRunning; }

void WorkerHost::stop() {
    if (!proc_) return;
    if (proc_->state() != QProcess::NotRunning) {
        proc_->write("{\"type\":\"shutdown\"}\n");
        if (!proc_->waitForFinished(500)) { proc_->kill(); proc_->waitForFinished(2000); }
    }
    proc_.reset();
}

Result<QJsonObject> WorkerHost::readMessage(int timeoutMs, int expectId) {
    QElapsedTimer t;
    t.start();
    bool cancelSent = false;
    while (true) {
        int nl = buffer_.indexOf('\n');
        if (nl >= 0) {
            QByteArray line = buffer_.left(nl).trimmed();
            buffer_.remove(0, nl + 1);
            if (line.isEmpty()) continue;
            QJsonParseError pe;
            auto doc = QJsonDocument::fromJson(line, &pe);
            if (pe.error != QJsonParseError::NoError || !doc.isObject()) return Result<QJsonObject>::fail("worker.bad_message", "worker sent invalid JSON");
            QJsonObject o = doc.object();
            if (expectId >= 0 && o["id"].toInt(-1) != expectId && o["type"].toString() != "hello") continue;  // stale message
            if (o["type"].toString() == "cancelled") return Result<QJsonObject>::fail("worker.cancelled", "request cancelled");
            return o;
        }
        if (buffer_.size() > limits_.maxOutputBytes) { proc_->kill(); return Result<QJsonObject>::fail("worker.output_limit", "worker output exceeded limit"); }
        if (!proc_ || proc_->state() == QProcess::NotRunning) return Result<QJsonObject>::fail("worker.crashed", "worker process exited unexpectedly");
        qint64 elapsed = t.elapsed();
        if (cancelAfterMs_ >= 0 && !cancelSent && elapsed >= cancelAfterMs_) {
            proc_->write(("{\"type\":\"cancel\",\"id\":" + std::to_string(expectId) + "}\n").c_str());
            cancelSent = true;
        }
        if (cancelSent && elapsed >= cancelAfterMs_ + 1500) {
            proc_->kill();
            proc_->waitForFinished(2000);
            return Result<QJsonObject>::fail("worker.cancelled", "worker did not acknowledge cancellation; terminated");
        }
        if (elapsed >= timeoutMs) {
            proc_->kill();
            proc_->waitForFinished(2000);
            return Result<QJsonObject>::fail("worker.timeout", "worker did not answer within " + std::to_string(timeoutMs) + " ms; terminated");
        }
        if (proc_->waitForReadyRead(50)) buffer_ += proc_->readAllStandardOutput();
        else if (proc_->state() == QProcess::NotRunning) { buffer_ += proc_->readAllStandardOutput(); if (buffer_.indexOf('\n') < 0) return Result<QJsonObject>::fail("worker.crashed", "worker process exited unexpectedly"); }
    }
}

Result<WorkerInfo> WorkerHost::start(const QString& program, const QStringList& args, const WorkerLimits& limits) {
    stop();
    limits_ = limits;
    buffer_.clear();
    proc_ = std::make_unique<QProcess>();
    proc_->setProcessChannelMode(QProcess::SeparateChannels);
    proc_->setStandardErrorFile(QProcess::nullDevice());
    proc_->start(program, args);
    if (!proc_->waitForStarted(limits_.handshakeTimeoutMs)) {
        proc_.reset();
        return Result<WorkerInfo>::fail("worker.start_failed", "could not start worker '" + program.toStdString() + "'");
    }
    proc_->write(("{\"type\":\"hello\",\"protocol\":" + std::to_string(kWorkerProtocolVersion) + "}\n").c_str());
    auto msg = readMessage(limits_.handshakeTimeoutMs, -1);
    if (!msg) { stop(); return msg.error(); }
    const auto& o = msg.value();
    if (o["type"].toString() != "hello" || o["protocol"].toInt() != kWorkerProtocolVersion) {
        stop();
        return Result<WorkerInfo>::fail("worker.protocol_mismatch", "worker protocol " + std::to_string(o["protocol"].toInt()) + " does not match host protocol " +
                                                                        std::to_string(kWorkerProtocolVersion));
    }
    WorkerInfo info;
    info.name = o["name"].toString();
    info.version = o["version"].toString();
    for (const auto& c : o["capabilities"].toArray()) info.capabilities << c.toString();
    info.license = o["license"].toObject();
    info.maxMemoryMb = o["resources"].toObject()["maxMemoryMb"].toInt();
    return info;
}

Result<QJsonObject> WorkerHost::request(const QString& type, const QJsonObject& params) {
    if (!running()) return Result<QJsonObject>::fail("worker.not_running", "worker is not running");
    int id = nextId_++;
    QJsonObject msg{{"type", type}, {"id", id}, {"params", params}, {"deadlineMs", limits_.requestTimeoutMs}};
    proc_->write(QJsonDocument(msg).toJson(QJsonDocument::Compact) + "\n");
    auto r = readMessage(limits_.requestTimeoutMs, id);
    cancelAfterMs_ = -1;
    if (!r) return r;
    if (r.value()["type"].toString() == "error") return Result<QJsonObject>::fail("worker.error", r.value()["message"].toString().toStdString());
    if (r.value()["type"].toString() != "result") return Result<QJsonObject>::fail("worker.bad_message", "unexpected message type");
    return r;
}

// ---------------- adapters ----------------
ManifestDecision checkManifest(const QString& manifestDir, const QString& entryName) {
    QDir d(manifestDir);
    for (const auto& f : d.entryList({"*.json"}, QDir::Files)) {
        QFile file(d.filePath(f));
        if (!file.open(QIODevice::ReadOnly)) continue;
        auto doc = QJsonDocument::fromJson(file.readAll());
        for (const auto& e : doc.object()["entries"].toArray()) {
            auto o = e.toObject();
            if (o["name"].toString() != entryName) continue;
            auto appr = o["approval"].toObject();
            if (appr["status"].toString() == "approved" && !appr["approver"].toString().isEmpty()) return {true, "approved by " + appr["approver"].toString()};
            return {false, "manifest status '" + appr["status"].toString() + "': " + appr["reason"].toString()};
        }
    }
    return {false, "no manifest entry for '" + entryName + "'"};
}

bool isSupportedModelKind(const QString& kind) { return kind == "general-llm-planner" || kind == "local-llm-endpoint"; }

std::vector<ManifestEntry> listManifestEntries(const QString& manifestDir) {
    std::vector<ManifestEntry> out;
    QDir d(manifestDir);
    for (const auto& f : d.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile file(d.filePath(f));
        if (file.size() > 1024 * 1024 || !file.open(QIODevice::ReadOnly)) continue;
        auto doc = QJsonDocument::fromJson(file.readAll());
        for (const auto& e : doc.object()["entries"].toArray()) {
            auto o = e.toObject();
            ManifestEntry m;
            m.name = o["name"].toString();
            m.kind = o["kind"].toString();
            m.file = f;
            auto appr = o["approval"].toObject();
            m.approved = appr["status"].toString() == "approved" && !appr["approver"].toString().isEmpty();
            m.supported = isSupportedModelKind(m.kind);
            m.reason = m.supported ? appr["reason"].toString()
                                   : QString("kind '%1' was removed from scope in round 2 (MG-138); never enabled").arg(m.kind);
            out.push_back(m);
        }
    }
    return out;
}

}  // namespace mg::qt
