// MG-1211: bridge host. See bridge_host.h.
#include "bridge_host.h"

#include <algorithm>
#include <atomic>

#include <QByteArray>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QUuid>

#include "midigenesis/ai/structured.h"

namespace mg::clibridge {

namespace {
// Same rule as toolloop.cpp clipUtf8 (kept byte for byte; the parity test compares the results).
std::string clipUtf8(const std::string& s, std::size_t n) {
    if (s.size() <= n) return s;
    std::size_t cut = n;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    return s.substr(0, cut) + "...";
}
std::string nextBridgeLoopId() {
    static std::atomic<unsigned long long> counter{0};
    return "bridge-" + std::to_string(++counter);
}
// The iteration number of every CLI call until MG-1212 maps calls to stream turns (spec Assumptions).
constexpr int kCliIteration = 1;

Json okResult(const std::string& content, bool isError) {
    Json a = Json::object();
    a["ok"] = true;
    a["content"] = content;
    a["isError"] = isError;
    return a;
}
}  // namespace

Json bridgeError(const std::string& code, const std::string& message) {
    Json a = Json::object();
    a["ok"] = false;
    a["code"] = code;
    a["message"] = message;
    return a;
}

BridgeHost::BridgeHost(std::vector<ai::ClientTool> tools, const ai::ToolLoopOptions& opts) : tools_(std::move(tools)), opts_(opts) {
    for (std::size_t i = 0; i < tools_.size(); ++i) byName_.emplace(tools_[i].definition.name, i);
    correlationId_ = opts_.correlationId.empty() ? nextBridgeLoopId() : opts_.correlationId;
    cap_ = std::clamp(opts_.maxIterations, 1, 32) * std::max(opts_.maxToolCallsPerTurn, 0);
}

Json BridgeHost::stop(ai::FailureKind kind, const std::string& code, const std::string& message) {
    if (!failure_) failure_ = ai::makeFailure(kind, code, message);
    return bridgeError("bridge.stopped", "the tool loop has stopped (" + failure_->code + ")");
}

Json BridgeHost::handle(const Json& message) {
    const Json& m = message;
    if (!m.isObject() || !m.contains("op") || !m["op"].isString()) return bridgeError("bridge.protocol", "not a bridge message");
    const std::string op = m["op"].asString();
    if (op == "list") {
        Json tools = Json::array();
        for (const auto& t : tools_) tools.push(toolDefinitionJson(t.definition));
        Json a = Json::object();
        a["ok"] = true;
        a["tools"] = tools;
        return a;
    }
    if (op == "refused") {
        const std::string name = m.contains("name") && m["name"].isString() ? clipUtf8(m["name"].asString(), 64) : std::string();
        log_.push_back({kCliIteration, correlationId_, "", name, false, true, "unknown tool refused"});
        if (!failure_)
            failure_ = ai::makeFailure(ai::FailureKind::Unsupported, "tool.unknown",
                                       "the model called a tool that was not offered ('" + name + "'); nothing was run");
        Json a = Json::object();
        a["ok"] = true;
        return a;
    }
    if (op == "call") return handleCall(m);
    return bridgeError("bridge.protocol", "unknown op");
}

Json BridgeHost::handleCall(const Json& m) {
    if (!m.contains("name") || !m["name"].isString() || !m.contains("id") || !m["id"].isString())
        return bridgeError("bridge.protocol", "call without id or name");
    if (failure_) return bridgeError("bridge.stopped", "the tool loop has stopped (" + failure_->code + ")");
    ai::ToolCall c{m["id"].asString(), m["name"].asString(), m.contains("input") ? m["input"] : Json::object()};
    ++calls_;
    if (calls_ > cap_)
        return stop(ai::FailureKind::LimitExceeded, "tool.too_many_calls",
                    std::to_string(calls_) + " tool calls exceed the loop cap of " + std::to_string(cap_));
    const auto it = byName_.find(c.name);
    if (it == byName_.end()) {  // the bridge refuses unlisted tools first; this is the host's own guard
        log_.push_back({kCliIteration, correlationId_, c.id, clipUtf8(c.name, 64), false, true, "unknown tool refused"});
        return stop(ai::FailureKind::Unsupported, "tool.unknown",
                    "the model called a tool that was not offered ('" + clipUtf8(c.name, 64) + "'); nothing was run");
    }
    const ai::ClientTool& tool = tools_[it->second];
    called_.push_back(c.name);
    ai::ToolLoopEvent ev{kCliIteration, correlationId_, c.id, c.name, false, false, ""};
    if (auto v = ai::validateJsonSchema(c.input, tool.definition.inputSchema)) {
        ++invalid_;
        ev.isError = true;
        ev.note = "invalid input: " + (v->path.empty() ? std::string("/") : v->path) + ": " + v->message;
        log_.push_back(ev);
        if (invalid_ > opts_.maxInvalidInputs)
            return stop(ai::FailureKind::MalformedResponse, "tool.invalid_input", "too many invalid tool inputs; last: " + ev.note);
        return okResult("Error: " + ev.note + ". Call the tool again with input that matches its schema.", true);
    }
    std::optional<ai::ToolOutcome> savedResult = opts_.journal ? opts_.journal->savedToolResult(kCliIteration, c) : std::nullopt;
    ai::ToolOutcome res;
    if (savedResult) {
        res = std::move(*savedResult);
        ++replayed_;
    } else {
        if (opts_.journal) {
            if (auto f = opts_.journal->beforeTool(kCliIteration, c)) {
                failure_ = *f;
                return bridgeError("bridge.stopped", "the tool loop has stopped (" + f->code + ")");
            }
        }
        res = tool.handler ? tool.handler(c.input) : ai::ToolOutcome{false, "tool failed"};
        if (opts_.journal) {
            if (auto f = opts_.journal->afterTool(kCliIteration, c, res)) {
                failure_ = *f;
                return bridgeError("bridge.stopped", "the tool loop has stopped (" + f->code + ")");
            }
        }
    }
    ev.executed = true;
    ev.isError = !res.ok;
    ev.note = savedResult ? (res.ok ? "ok (saved)" : "error (saved)") : res.ok ? "ok" : "tool reported an error";
    if (!savedResult) ++executed_;
    if (opts_.resultBoundBytes > 0 && res.content.size() > opts_.resultBoundBytes) {
        ev.isError = true;
        ev.note = "result_too_large";
        log_.push_back(ev);
        return okResult("gen.result_too_large: " + std::to_string(res.content.size()) + " bytes > bound " + std::to_string(opts_.resultBoundBytes),
                        true);
    }
    log_.push_back(ev);
    return okResult(clipUtf8(res.content, opts_.maxResultChars), !res.ok);
}

// ---- BridgeHostServer ----
struct BridgeHostServer::Impl {
    BridgeHost& host;
    QLocalServer server;
    QLocalSocket* socket = nullptr;
    std::string name;
    QByteArray buffer;
    bool closed = false;
    int extra = 0;
    std::function<bool(const Json&)> hold;  // MG-4433
    bool firstHeld = false;                  // the line first in the buffer has been held (counted once)
    int held = 0;
    QElapsedTimer refused;  // MG-5342: runs from the refusal of an over-long line; from then on nothing is answered
    explicit Impl(BridgeHost& h) : host(h) {}
    bool holds(const QByteArray& line) {
        if (!hold || static_cast<std::size_t>(line.size()) > kBridgeLineBound) return false;
        const auto parsed = Json::parse(line.toStdString());
        if (!parsed.ok() || !hold(parsed.value())) return false;
        if (!firstHeld) ++held;
        firstHeld = true;
        return true;
    }
    void answer(const QByteArray& line) {
        auto parsed = Json::parse(line.toStdString());
        write(parsed.ok() ? host.handle(parsed.value()) : bridgeError("bridge.protocol", "not JSON"));
    }
    // MG-5342: the last answer. Whatever else has arrived, or arrives later, is dropped.
    void refuseLongLine() {
        write(bridgeError("bridge.protocol", "line too long"));
        buffer.clear();
        refused.start();
    }
    void write(const Json& reply) {
        const std::string out = reply.dump() + "\n";
        socket->write(out.data(), static_cast<qint64>(out.size()));
        socket->flush();
    }
};

namespace {
// The refusal stays readable for this long: on Windows, closing the pipe at once would throw it away unread.
constexpr int kRefusalReadMs = 1000;
}  // namespace

BridgeHostServer::BridgeHostServer(BridgeHost& host) : impl_(std::make_unique<Impl>(host)) {}
BridgeHostServer::~BridgeHostServer() {
    if (impl_->socket) impl_->socket->abort();
    impl_->server.close();
}

bool BridgeHostServer::listen() {
#ifdef Q_OS_WIN
    impl_->name = std::string(kBridgeServerName) + "-" + QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
#else
    // A local socket path may hold at most 103 characters on macOS (104 with the end byte): below the test program's own
    // temporary folder (MG-4426) the full 36-character id made it about 117, so 16 hex characters of the id are used there.
    impl_->name = std::string(kBridgeServerName) + "-" + QUuid::createUuid().toString(QUuid::Id128).left(16).toStdString();
#endif
    impl_->server.setSocketOptions(QLocalServer::UserAccessOption);
    return impl_->server.listen(QString::fromStdString(impl_->name));
}
const std::string& BridgeHostServer::name() const { return impl_->name; }
void BridgeHostServer::setHold(std::function<bool(const Json&)> hold) { impl_->hold = std::move(hold); }
int BridgeHostServer::callsHeld() const { return impl_->held; }
bool BridgeHostServer::connected() const { return impl_->socket && !impl_->closed; }
int BridgeHostServer::extraConnectionsRefused() const { return impl_->extra; }

bool BridgeHostServer::poll(int ms) {
    auto& d = *impl_;
    if (d.closed) return false;
    QElapsedTimer t;
    t.start();
    do {
        if (d.server.hasPendingConnections() || d.server.waitForNewConnection(d.socket ? 0 : std::min(ms, 50))) {
            while (QLocalSocket* s = d.server.nextPendingConnection()) {
                if (!d.socket) {
                    d.socket = s;
                } else {
                    ++d.extra;
                    s->abort();
                    s->deleteLater();
                }
            }
        }
        if (d.socket) {
            if (!d.socket->bytesAvailable()) d.socket->waitForReadyRead(std::clamp(ms - static_cast<int>(t.elapsed()), 0, 50));
            const QByteArray arrived = d.socket->readAll();
            if (d.refused.isValid()) {
                if (d.refused.elapsed() >= kRefusalReadMs) d.socket->abort();
            } else {
                d.buffer += arrived;
                qsizetype nl;
                while ((nl = d.buffer.indexOf('\n')) >= 0 && static_cast<std::size_t>(nl) <= kBridgeLineBound) {
                    const QByteArray line = d.buffer.left(nl);
                    if (d.holds(line)) break;  // MG-4433: stays first in the buffer, unanswered, until the hold lets it go
                    d.buffer.remove(0, nl + 1);
                    d.firstHeld = false;
                    d.answer(line);
                }
                if (static_cast<std::size_t>(nl >= 0 ? nl : d.buffer.size()) > kBridgeLineBound) d.refuseLongLine();
            }
            if (d.socket->state() != QLocalSocket::ConnectedState && !d.socket->bytesAvailable()) {
                d.closed = true;
                return false;
            }
        }
        QCoreApplication::processEvents();
    } while (t.elapsed() < ms);
    return true;
}

}  // namespace mg::clibridge
