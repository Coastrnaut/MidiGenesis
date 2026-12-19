// MG-068 worker protocol host and MG-070..MG-074 rights-gated adapters.
#include "midigenesis/qt/worker.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

#include "midigenesis/core/net_isolation.h"
#ifndef _WIN32
#include <unistd.h>
#endif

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
    bool isolated = false;
    if (limits_.noNetwork) {
        std::vector<std::string> a;
        for (const auto& x : args) a.push_back(x.toStdString());
        const auto launch = platform::noNetworkLaunch(program.toStdString(), a);
        if (!launch.supported && launch.required) {
            proc_.reset();
            return Result<WorkerInfo>::fail("worker.isolation", "refused: network isolation unavailable (" + launch.why + ")");
        }
        if (launch.supported) {
            QStringList qa;
            for (const auto& x : launch.args) qa << QString::fromStdString(x);
#ifndef _WIN32
            if (launch.childHook)  // between fork and exec; a filter that cannot be installed ends the child before exec
                proc_->setChildProcessModifier([] { if (!platform::denyNetworkInThisProcess()) ::_exit(126); });
#endif
            isolated = true;
            proc_->start(QString::fromStdString(launch.program), qa);
        } else {
            proc_->start(program, args);
        }
    } else {
        proc_->start(program, args);
    }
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
    info.networkIsolated = isolated;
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

}  // namespace mg::qt
