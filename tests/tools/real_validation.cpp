// real_validation: owner-approved real-provider validation runs (owner, 2026-12-01: "Qwen + capped Claude", hard total
// Claude spend cap of 10 USD across every run; raised the same day to a hard total of 30 USD including the earlier spend:
// MG-375 "Qwen + raise cap", MG-286 "Build + Qwen + Claude"). Developer tool, never run by CTest: it contacts LM Studio on loopback
// (qwen/qwen3.8-27b) and, when asked, the Claude API (first key-file account only). Every chain comes from the shared
// MG-482 provider factory; directly around the adapter sits a wire guard that
//   - computes each Claude request's worst case before sending (pessimistic input estimate plus 400 tokens, priced at
//     the higher of the input and cache-write rates, plus max_tokens at the output rate; official Anthropic prices),
//   - refuses any request whose worst case would push the durable spend file's total over the cap,
//   - writes a dispatch line before and a result line after every send (request id, usage, timing; never content),
//   - stops every further send of the run after any failure or refusal (no automatic resend, no retry).
// Commands:
//   resume   MG-494: one phase of a durable curated tool loop on a SQLite project, optionally killed with
//            TerminateProcess inside the N-th tool handler (after its acknowledged tool_started record) or while the
//            N-th request is in flight (after its acknowledged turn_dispatched record).
//   resolve  MG-494: the person's decision on an unknown turn (retry with the duplicate-charge acknowledgement, or abandon).
//   fullsong MG-375: one full-song workflow variant against a real provider.
//   bench    MG-286: the real-model arms of the comparative benchmark (matched budgets) against one real provider.
// Checkpoint (--checkpoint FILE): every answer is saved before the run proceeds; a restarted run replays saved answers
// instead of sending again, and a request that was dispatched without a saved answer (outcome unknown) is never resent
// (that request fails and its window or cell is recorded as failed with real.uncertain; the rest of the run continues).
// The cap is clamped to kHardCapUsd whatever --cap says; the spend check and the dispatch line are written under a
// cross-process lock so that concurrent runs cannot both pass the check.
// Exit codes: 0 done, 2 usage, 3 refused/blocked (see output), 4 tool error, 99 deliberate kill.
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <QTemporaryDir>

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <set>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "provider_smoke_lib.h"

using namespace mg;

namespace {

constexpr const char* kQwenModel = "qwen/qwen3.8-27b";
constexpr const char* kLocalEndpoint = "http://127.0.0.1:1234/v1";
constexpr const char* kPriceSource = "https://platform.claude.com/docs/en/about-claude/pricing (read 2026-12-01)";
constexpr const char* kApproval =
    "owner, 2026-12-01: \"Qwen + capped Claude\" (hard total Claude spend cap 10 USD), raised the same day: MG-375 \"Qwen + raise cap\", "
    "MG-286 \"Build + Qwen + Claude\" (hard total Claude spend cap 30 USD including the earlier spend)";
constexpr double kHardCapUsd = 30.0;

struct Price {
    double in = 0, out = 0, cacheWrite = 0, cacheRead = 0;  // USD per million tokens
};
// Official Anthropic model prices (kPriceSource). Only models whose price was confirmed there.
std::optional<Price> claudePrice(const std::string& model) {
    if (model == "claude-opus-5-5") return Price{4.0, 20.0, 5.0, 0.20};
    if (model == "claude-sonnet-5-5") return Price{2.0, 10.0, 2.50, 0.10};
    if (model == "claude-haiku-5-5") return Price{0.10, 0.50, 0.125, 0.01};  // prompts up to 100,000 tokens
    return std::nullopt;
}

std::string nowUtc() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString(); }

void appendLine(const QString& path, const Json& j) {
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::Append | QIODevice::Text)) return;
    const std::string s = j.dump() + "\n";
    f.write(s.data(), static_cast<qint64>(s.size()));
    f.flush();
    f.close();
}

bool writeFile(const QString& path, const std::string& text) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(text.data(), static_cast<qint64>(text.size()));
    return true;
}

// Durable spend total: dispatched requests are charged their worst case until a result line with the actual cost exists.
double spendTotal(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
    std::map<std::string, double> worst, actual;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        if (!j.ok() || !j.value().isObject()) continue;
        const auto& o = j.value();
        const std::string id = o["id"].asString();
        if (o["event"].asString() == "dispatch") worst[id] = o["worst_usd"].asDouble();
        else if (o["event"].asString() == "result") actual[id] = o["charged_usd"].asDouble();
    }
    double t = 0;
    for (const auto& [id, w] : worst) {
        auto it = actual.find(id);
        t += it != actual.end() ? it->second : w;
    }
    return t;
}

// Serializes the spend check and the dispatch line across concurrent real_validation processes.
class SpendLock {
public:
    SpendLock() : h_(::CreateMutexW(nullptr, FALSE, L"Local\\MidiGenesisRealSpendLedger")) {
        if (h_) ::WaitForSingleObject(h_, INFINITE);
    }
    ~SpendLock() {
        if (h_) {
            ::ReleaseMutex(h_);
            ::CloseHandle(h_);
        }
    }
    SpendLock(const SpendLock&) = delete;
    SpendLock& operator=(const SpendLock&) = delete;

private:
    HANDLE h_;
};

// ---------------- the wire guard (innermost decorator, directly around the adapter) ----------------
struct WireState {
    std::mutex m;
    std::string provider;  // claude | local
    std::string target;    // e.g. MG-494/qwen/phase1
    std::string model;
    std::optional<Price> price;  // Claude only
    QString spendFile;           // Claude only (cross-run total)
    QString wireLog;             // every request of this run
    double cap = kHardCapUsd;
    double inflight = 0;
    double chargedThisRun = 0;
    bool halted = false;
    std::string haltReason;
    int sends = 0;
    std::int64_t input = 0, output = 0, cacheWrite = 0, cacheRead = 0, reasoning = 0;
    std::int64_t wallMs = 0;
    std::vector<Json> results;
    std::function<void(int)> beforeSend;  // kill hook (send index, 1-based)
};

class WireGuard : public ai::ModelProvider {
public:
    WireGuard(ai::ModelProvider& inner, std::shared_ptr<WireState> s) : inner_(inner), s_(std::move(s)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        double worst = 0;
        int index = 0;
        std::string id;
        {
            std::lock_guard<std::mutex> lk(s_->m);
            std::optional<SpendLock> spendLock;
            if (s_->provider == "claude") spendLock.emplace();
            if (s_->halted)
                return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.halted",
                                                                 "an earlier failure stopped this run; nothing was sent"));
            if (s_->provider == "claude") {
                if (!s_->price)
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.price_unknown",
                                                                     "no confirmed official price for this model; nothing was sent"));
                const double inRate = std::max(s_->price->in, s_->price->cacheWrite);
                const double inTok = static_cast<double>(ai::estimateInputTokensUpperBound(req) + 400);
                worst = inTok * inRate / 1e6 + static_cast<double>(req.maxTokens) * s_->price->out / 1e6;
                const double committed = spendTotal(s_->spendFile);
                if (committed + s_->inflight + worst > s_->cap) {
                    s_->halted = true;
                    s_->haltReason = "cap";
                    Json r = Json::object();
                    r["event"] = "refused";
                    r["target"] = s_->target;
                    r["worst_usd"] = worst;
                    r["committed_usd"] = committed;
                    r["inflight_usd"] = s_->inflight;
                    r["cap_usd"] = s_->cap;
                    r["utc"] = nowUtc();
                    appendLine(s_->wireLog, r);
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.cap",
                                                                     "the worst case would exceed the total Claude spend cap; nothing was sent"));
                }
                s_->inflight += worst;
            }
            index = ++s_->sends;
            id = s_->target + "#" + std::to_string(index) + "@" + nowUtc();
            Json d = Json::object();
            d["event"] = "dispatch";
            d["id"] = id;
            d["target"] = s_->target;
            d["provider"] = s_->provider;
            d["model"] = s_->model;
            d["max_tokens"] = req.maxTokens;
            d["input_upper_estimate"] = ai::estimateInputTokensUpperBound(req);
            d["tools_offered"] = static_cast<std::int64_t>(req.tools.size());
            d["turns"] = static_cast<std::int64_t>(req.turns.size());
            d["system_chars"] = static_cast<std::int64_t>(req.system.size());
            d["worst_usd"] = worst;
            d["utc"] = nowUtc();
            appendLine(s_->wireLog, d);
            if (s_->provider == "claude") appendLine(s_->spendFile, d);
        }
        if (s_->beforeSend) s_->beforeSend(index);
        const auto t0 = std::chrono::steady_clock::now();
        ai::StructuredResponse r = inner_.send(req);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        std::lock_guard<std::mutex> lk(s_->m);
        double charged = 0;
        if (s_->provider == "claude") {
            s_->inflight -= worst;
            if (r.usage.reported && s_->price) {
                charged = (static_cast<double>(r.usage.inputTokens) * s_->price->in + static_cast<double>(r.usage.outputTokens) * s_->price->out +
                           static_cast<double>(r.usage.cacheCreationInputTokens) * s_->price->cacheWrite +
                           static_cast<double>(r.usage.cacheReadInputTokens) * s_->price->cacheRead) / 1e6;
            } else if (r.ok || !ai::failedBeforeSending(r.failure)) {
                charged = worst;  // sent without reported usage: charged at the worst case
            }
            s_->chargedThisRun += charged;
        }
        s_->input += r.usage.inputTokens;
        s_->output += r.usage.outputTokens;
        s_->cacheWrite += r.usage.cacheCreationInputTokens;
        s_->cacheRead += r.usage.cacheReadInputTokens;
        s_->reasoning += r.usage.reasoningTokens;
        s_->wallMs += ms;
        Json o = Json::object();
        o["event"] = "result";
        o["id"] = id;
        o["target"] = s_->target;
        o["ok"] = r.ok;
        o["request_id"] = r.requestId;
        o["response_model"] = r.model;
        o["stop_reason"] = r.stopReasonRaw;
        o["usage_reported"] = r.usage.reported;
        o["input_tokens"] = r.usage.inputTokens;
        o["output_tokens"] = r.usage.outputTokens;
        o["cache_creation_tokens"] = r.usage.cacheCreationInputTokens;
        o["cache_read_tokens"] = r.usage.cacheReadInputTokens;
        o["reasoning_tokens"] = r.usage.reasoningTokens;
        o["tool_calls"] = static_cast<std::int64_t>(r.toolCalls.size());
        o["wall_ms"] = static_cast<std::int64_t>(ms);
        o["charged_usd"] = charged;
        if (!r.ok) {
            o["failure_code"] = r.failure.code;
            o["failure_kind"] = ai::failureKindName(r.failure.kind);
            o["failure_message"] = ai::redactText(r.failure.message, ai::PrivacyPolicy{}).substr(0, 400);
            o["http_status"] = r.failure.httpStatus;
            o["failed_before_sending"] = ai::failedBeforeSending(r.failure);
        }
        o["utc"] = nowUtc();
        appendLine(s_->wireLog, o);
        if (s_->provider == "claude") appendLine(s_->spendFile, o);
        s_->results.push_back(o);
        // A truncated answer (the output limit was reached: a model outcome on an HTTP 200, already charged above) is not
        // a provider error; every other failure, a refusal or an unknown stop reason stops the run.
        const bool truncated = !r.ok && r.failure.code == "response.truncated";
        if ((!r.ok && !truncated) || r.stopReason == ai::StopReason::Refusal || r.stopReason == ai::StopReason::Unknown) {
            s_->halted = true;
            s_->haltReason = r.ok ? "stop_reason " + r.stopReasonRaw : r.failure.code;
        }
        return r;
    }

private:
    ai::ModelProvider& inner_;
    std::shared_ptr<WireState> s_;
};

Json wireSummary(const WireState& s) {
    Json j = Json::object();
    j["provider"] = s.provider;
    j["model"] = s.model;
    j["sends"] = s.sends;
    j["input_tokens"] = s.input;
    j["output_tokens"] = s.output;
    j["cache_creation_tokens"] = s.cacheWrite;
    j["cache_read_tokens"] = s.cacheRead;
    j["reasoning_tokens"] = s.reasoning;
    j["wall_ms_sum"] = s.wallMs;
    j["charged_usd_this_run"] = s.chargedThisRun;
    j["halted"] = s.halted;
    j["halt_reason"] = s.haltReason;
    Json rs = Json::array();
    for (const auto& r : s.results) rs.push(r);
    j["results"] = rs;
    return j;
}

// Totals over every line of a wire log (all processes of a resumed run; replayed answers are not sends).
Json wireLogTotals(const QString& path) {
    Json j = Json::object();
    QFile f(path);
    std::int64_t dispatched = 0, results = 0, ok = 0, input = 0, output = 0, cacheWrite = 0, cacheRead = 0, reasoning = 0, wallMs = 0, toolCalls = 0,
                 refused = 0, uncertain = 0;
    double charged = 0;
    std::set<std::string> resulted, dispatchedIds;
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!f.atEnd()) {
            const QByteArray line = f.readLine().trimmed();
            if (line.isEmpty()) continue;
            auto p = Json::parse(line.toStdString());
            if (!p.ok() || !p.value().isObject()) continue;
            const auto& o = p.value();
            const std::string ev = o["event"].asString();
            if (ev == "dispatch") {
                ++dispatched;
                dispatchedIds.insert(o["id"].asString());
            } else if (ev == "result") {
                ++results;
                resulted.insert(o["id"].asString());
                if (o["ok"].asBool()) ++ok;
                input += o["input_tokens"].asInt();
                output += o["output_tokens"].asInt();
                cacheWrite += o["cache_creation_tokens"].asInt();
                cacheRead += o["cache_read_tokens"].asInt();
                reasoning += o["reasoning_tokens"].asInt();
                wallMs += o["wall_ms"].asInt();
                toolCalls += o["tool_calls"].asInt();
                charged += o["charged_usd"].asDouble();
            } else if (ev == "refused") {
                ++refused;
            } else if (ev == "uncertain_not_resent") {
                ++uncertain;
            }
        }
    }
    std::int64_t noResult = 0;
    for (const auto& id : dispatchedIds) noResult += resulted.count(id) ? 0 : 1;
    j["dispatched"] = dispatched;
    j["results"] = results;
    j["results_ok"] = ok;
    j["dispatched_without_result"] = noResult;
    j["input_tokens"] = input;
    j["output_tokens"] = output;
    j["cache_creation_tokens"] = cacheWrite;
    j["cache_read_tokens"] = cacheRead;
    j["reasoning_tokens"] = reasoning;
    j["wall_ms_sum"] = wallMs;
    j["tool_calls_in_answers"] = toolCalls;
    j["charged_usd"] = charged;
    j["refused_by_cap"] = refused;
    j["uncertain_not_resent"] = uncertain;
    return j;
}

// ---------------- checkpoint: saved answers are replayed, uncertain requests are never resent ----------------
Json responseToJson(const ai::StructuredResponse& r) {
    Json j = Json::object();
    j["ok"] = r.ok;
    j["text"] = r.text;
    Json calls = Json::array();
    for (const auto& c : r.toolCalls) {
        Json x = Json::object();
        x["id"] = c.id;
        x["name"] = c.name;
        x["input"] = c.input;
        calls.push(x);
    }
    j["tool_calls"] = calls;
    j["stop_reason"] = static_cast<std::int64_t>(r.stopReason);
    j["stop_reason_raw"] = r.stopReasonRaw;
    Json u = Json::object();
    u["input"] = r.usage.inputTokens;
    u["output"] = r.usage.outputTokens;
    u["cache_write"] = r.usage.cacheCreationInputTokens;
    u["cache_read"] = r.usage.cacheReadInputTokens;
    u["reasoning"] = r.usage.reasoningTokens;
    u["reported"] = r.usage.reported;
    j["usage"] = u;
    j["model"] = r.model;
    j["provider_name"] = r.providerName;
    j["provider_kind"] = static_cast<std::int64_t>(r.providerKind);
    j["request_id"] = r.requestId;
    Json fl = Json::object();
    fl["kind"] = static_cast<std::int64_t>(r.failure.kind);
    fl["code"] = r.failure.code;
    fl["message"] = r.failure.message;
    fl["http_status"] = r.failure.httpStatus;
    j["failure"] = fl;
    return j;
}

ai::StructuredResponse responseFromJson(const Json& j) {
    ai::StructuredResponse r;
    r.ok = j["ok"].asBool();
    r.text = j["text"].asString();
    for (const auto& c : j["tool_calls"].asArray()) r.toolCalls.push_back(ai::ToolCall{c["id"].asString(), c["name"].asString(), c["input"]});
    r.stopReason = static_cast<ai::StopReason>(j["stop_reason"].asInt());
    r.stopReasonRaw = j["stop_reason_raw"].asString();
    const auto& u = j["usage"];
    r.usage.inputTokens = u["input"].asInt();
    r.usage.outputTokens = u["output"].asInt();
    r.usage.cacheCreationInputTokens = u["cache_write"].asInt();
    r.usage.cacheReadInputTokens = u["cache_read"].asInt();
    r.usage.reasoningTokens = u["reasoning"].asInt();
    r.usage.reported = u["reported"].asBool();
    r.model = j["model"].asString();
    r.providerName = j["provider_name"].asString();
    r.providerKind = static_cast<ai::ProviderKind>(j["provider_kind"].asInt());
    r.isMock = false;
    r.requestId = j["request_id"].asString();
    const auto& fl = j["failure"];
    r.failure.kind = static_cast<ai::FailureKind>(fl["kind"].asInt());
    r.failure.code = fl["code"].asString();
    r.failure.message = fl["message"].asString();
    r.failure.httpStatus = static_cast<int>(fl["http_status"].asInt());
    return r;
}

struct Checkpoint {
    QString path;
    std::mutex m;
    std::map<std::string, Json> saved;  // key#ordinal -> answer
    std::set<std::string> dispatched;   // key#ordinal dispatched in an earlier process
    std::map<std::string, int> ordinals;
    int replayed = 0, uncertain = 0;
    void load() {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        while (!f.atEnd()) {
            const QByteArray line = f.readLine().trimmed();
            if (line.isEmpty()) continue;
            auto p = Json::parse(line.toStdString());
            if (!p.ok() || !p.value().isObject()) continue;  // a torn last line (crash while writing) is ignored
            const auto& o = p.value();
            const std::string ev = o["event"].asString();
            if (ev == "dispatch") dispatched.insert(o["key"].asString());
            else if (ev == "answer") saved[o["key"].asString()] = o["response"];
            // never sent (refused before sending), or a local request whose failure was received (HTTP status): the
            // outcome is known and nothing was answered, so it is not an uncertain request
            else if (ev == "failed" && (o["before_sending"].asBool() || (o["provider"].asString() == "local" && o["http_status"].asInt() > 0)))
                dispatched.erase(o["key"].asString());
        }
    }
};

// Outermost decorator (outside the chain): replays saved answers, records every new one, refuses to resend an
// uncertain request. keyOf names the logical request (window key or benchmark cell); the n-th send per key is keyed n.
class ReplayProvider : public ai::ModelProvider {
public:
    ReplayProvider(ai::ModelProvider& inner, std::shared_ptr<Checkpoint> cp, std::shared_ptr<WireState> wire,
                   std::function<std::string(const ai::StructuredRequest&)> keyOf)
        : inner_(inner), cp_(std::move(cp)), wire_(std::move(wire)), keyOf_(std::move(keyOf)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::string key;
        {
            std::lock_guard<std::mutex> lk(cp_->m);
            const std::string base = keyOf_(req);
            key = base + "#" + std::to_string(++cp_->ordinals[base]);
            if (auto it = cp_->saved.find(key); it != cp_->saved.end()) {
                ++cp_->replayed;
                return responseFromJson(it->second);
            }
            if (cp_->dispatched.count(key)) {
                // Outcome unknown (the earlier process ended while it was in flight): never resent. This request fails
                // (its window or cell is recorded as failed with real.uncertain); the rest of the run continues.
                ++cp_->uncertain;
                Json n = Json::object();
                n["event"] = "uncertain_not_resent";
                n["key"] = key;
                n["utc"] = nowUtc();
                appendLine(wire_->wireLog, n);
                return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.uncertain",
                                                                 "an earlier process dispatched this request without a saved answer; not resent"));
            }
            Json d = Json::object();
            d["event"] = "dispatch";
            d["key"] = key;
            d["utc"] = nowUtc();
            appendLine(cp_->path, d);
        }
        ai::StructuredResponse r = inner_.send(req);
        std::lock_guard<std::mutex> lk(cp_->m);
        if (r.ok || r.failure.code == "response.truncated") {
            Json a = Json::object();
            a["event"] = "answer";
            a["key"] = key;
            a["response"] = responseToJson(r);
            appendLine(cp_->path, a);
        } else {
            Json f = Json::object();
            f["event"] = "failed";
            f["key"] = key;
            f["provider"] = wire_->provider;
            f["code"] = r.failure.code;
            f["http_status"] = r.failure.httpStatus;
            f["before_sending"] = ai::failedBeforeSending(r.failure);
            f["utc"] = nowUtc();
            appendLine(cp_->path, f);
        }
        return r;
    }

private:
    ai::ModelProvider& inner_;
    std::shared_ptr<Checkpoint> cp_;
    std::shared_ptr<WireState> wire_;
    std::function<std::string(const ai::StructuredRequest&)> keyOf_;
};

class NoCredentialStore : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return Result<bool>::fail("cred.disabled", "not used"); }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none"; }
};

// ---------------- arguments ----------------
struct Args {
    std::map<std::string, QString> v;
    QString get(const std::string& k, const QString& def = {}) const {
        auto it = v.find(k);
        return it == v.end() ? def : it->second;
    }
    int num(const std::string& k, int def) const {
        bool ok = false;
        const int n = get(k).toInt(&ok);
        return ok ? n : def;
    }
    double dbl(const std::string& k, double def) const {
        bool ok = false;
        const double n = get(k).toDouble(&ok);
        return ok ? n : def;
    }
};

std::shared_ptr<Checkpoint> makeCheckpoint(const Args& a) {
    if (a.get("checkpoint").isEmpty()) return nullptr;
    auto cp = std::make_shared<Checkpoint>();
    cp->path = a.get("checkpoint");
    QDir().mkpath(QFileInfo(cp->path).absolutePath());
    cp->load();
    return cp;
}

// ---------------- provider chains ----------------
struct ChainBuilder {
    std::string provider;  // claude | local
    std::string model;
    int maxTokens = 2048;
    QString effort;
    int timeoutSeconds = 600;
    std::shared_ptr<WireState> wire;
    qt::ProviderFactory factory;
    // Claude
    std::shared_ptr<ai::AccountPool> pool;
    qt::CredentialSource credential;
    QTemporaryDir consentDir;
    std::unique_ptr<qt::ConsentStore> consent;
    qt::ConsentRequest consentRequest;
    std::optional<qt::ClaudeConfig> claudeCfg;
    std::optional<qt::LlmEndpointConfig> localCfg;
    std::string error;

    bool init(const QString& keyFile) {
        if (provider == "local") {
            qt::ProviderSettings ps;
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localModel = QString::fromStdString(model);
            ps.localEndpoint = kLocalEndpoint;
            ps.limits.maxOutputTokens = maxTokens;
            ps.limits.timeoutSeconds = std::min(timeoutSeconds, 600);
            ps.local.timeoutSeconds = std::min(timeoutSeconds, qt::kMaxLocalTimeoutSeconds);
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::LocalOnly;
            localCfg = qt::localConfigFrom(ps, net, qt::ConsentCheck{});
            return true;
        }
        if (!claudePrice(model)) {
            error = "no confirmed official price for " + model;
            return false;
        }
        auto kf = qt::loadKeyFile(keyFile);
        if (!kf) {
            error = "key file: " + kf.error().code;
            return false;
        }
        auto accounts = kf.value().accounts;
        for (const auto& a : accounts) {
            ai::registerSessionSecret(a.key);
            ai::registerSessionSecret(a.email);
        }
        if (accounts.empty()) {
            error = "key file has no usable account";
            return false;
        }
        accounts.resize(1);  // the first account only (no failover to other accounts)
        pool = std::make_shared<ai::AccountPool>();
        pool->setAccounts(std::move(accounts));
        pool->selectIndex(0);
        credential = qt::makeAccountCredentialSource(pool, std::make_shared<NoCredentialStore>(), qt::CredentialPolicy{});
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = QString::fromStdString(model);
        ps.claudeEndpoint = mgsmoke::kClaudeApiBase;
        ps.limits.maxOutputTokens = maxTokens;
        ps.limits.timeoutSeconds = std::min(timeoutSeconds, 600);
        consent = std::make_unique<qt::ConsentStore>(consentDir.filePath("consent.ini"));  // never the user's settings
        consentRequest = qt::consentRequestFor(ps);
        consent->grant(consentRequest, qt::ConsentScope::Session);
        auto cc = qt::claudeConfigFrom(ps, mgsmoke::claudeNetworkSettings(), credential, qt::consentCheckFor(*consent, consentRequest));
        cc.baseUrl = mgsmoke::kClaudeApiBase;
        cc.maxTokens = maxTokens;
        cc.effort = effort;
        cc.stream = false;
        claudeCfg = cc;
        return true;
    }

    ai::PriceTable prices() const {
        ai::PriceTable p;
        ai::ModelPrice mp;
        mp.model = model;
        if (provider == "claude") {
            const auto pr = *claudePrice(model);
            mp.inputPerMTok = pr.in;
            mp.outputPerMTok = pr.out;
            mp.cacheWritePerMTok = pr.cacheWrite;
            mp.cacheReadPerMTok = pr.cacheRead;
        } else {
            mp.inputPerMTok = 0.0;
            mp.outputPerMTok = 0.0;
            mp.cacheWritePerMTok = 0.0;
            mp.cacheReadPerMTok = 0.0;
        }
        (void)p.set(mp);
        return p;
    }

    // remainingUsd: the in-memory budget layer's cost limit (second, independent enforcement of the cap).
    Result<std::unique_ptr<qt::ProviderChain>> build(double remainingUsd, ws::WorkspaceStore* store = nullptr, const std::string& budgetLabel = {},
                                                     const std::string& role = {}, bool useConsentStore = true) {
        qt::ProviderChainOptions o;
        o.entry = qt::ProviderEntryPoint::SmokeTool;
        if (provider == "claude") {
            o.claude = claudeCfg;
            if (useConsentStore) {
                o.consentStore = consent.get();
                o.consentRequest = consentRequest;
            }
        } else {
            o.local = localCfg;
        }
        ai::BudgetLimits lim;
        lim.maxRateLimitRetries = 0;
        if (provider == "claude") lim.maxCost = std::max(remainingUsd, 1e-9);
        o.budget = lim;
        o.prices = prices();
        o.privacy = qt::defaultPrivacyPolicy();
        auto w = wire;
        o.innerGuard = [w](ai::ModelProvider& adapter) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<WireGuard>(adapter, w); };
        if (store) {
            o.retryOwner = qt::RetryOwner::DurablePolicy;
            const std::string profile = provider == "claude" ? "pp_c1a0de00c1a0de00" : "pp_0a3e000000000027";
            o.persistentBudget = qt::ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(*store), budgetLabel, role, profile};
            o.persistentAudit = qt::ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(*store), budgetLabel, role, profile};
            o.failoverPolicy = qt::ProviderChainOptions::FailoverPolicy{std::make_shared<ws::DirectPausePort>(*store)};
        }
        return factory.build(std::move(o));
    }
};

[[noreturn]] void killSelf(const char* why) {
    std::fprintf(stdout, "real_validation: deliberate kill (%s)\n", why);
    std::fflush(stdout);
    ::TerminateProcess(::GetCurrentProcess(), 99);
    std::abort();
}

std::shared_ptr<WireState> makeWire(const Args& a, const std::string& provider, const std::string& model, const QString& outDir) {
    auto w = std::make_shared<WireState>();
    w->provider = provider;
    w->model = model;
    w->target = a.get("target", "run").toStdString();
    w->wireLog = QDir(outDir).filePath("wire.jsonl");
    w->spendFile = a.get("spend-file");
    w->cap = std::min(a.dbl("cap", kHardCapUsd), kHardCapUsd);
    if (provider == "claude") w->price = claudePrice(model);
    return w;
}

// ---------------- MG-494 resume ----------------
constexpr const char* kResumeRole = "bass_specialist";
constexpr const char* kResumeLoop = "real-resume";
constexpr const char* kResumeBudget = "real-resume";

ai::StructuredRequest resumeRequest(const std::string& model, int maxTokens) {
    ai::StructuredRequest r;
    r.model = model;
    r.system =
        "You are the bass specialist of MidiGenesis. You work on the song in the project through the offered tools only. "
        "First call song_read to read the song. Then answer in two or three sentences how the bass line of the verse "
        "(bars 5-12) could be tightened. Do not stage a proposal unless it is small; any proposal stays a draft for the person.";
    r.turns = {{"user", "Look at the bass line of the verse and suggest how to tighten it.", {}, {}}};
    r.maxTokens = maxTokens;
    return r;
}

int cmdResume(const Args& a) {
    const QString db = a.get("db"), outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    if (db.isEmpty() || outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    const QString idsFile = db + ".ids.json";
    const bool fresh = !QFileInfo::exists(db);
    auto opened = ws::SqliteWorkspaceStore::open(db.toStdString());
    if (!opened.ok()) {
        std::fprintf(stderr, "open: %s\n", opened.error().code.c_str());
        return 4;
    }
    std::unique_ptr<ws::SqliteWorkspaceStore> store = std::move(opened).take();
    ws::IdGenerator ids;
    ws::TaskId task;
    if (fresh) {
        auto svc = ws::WorkspaceService::create(*store, "real resume", ids);
        if (!svc.ok()) return 4;
        auto person = ws::DocumentBridge::attach(svc.value());
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return 4;
        auto head = svc.value().snapshot("main");
        if (!head.ok()) return 4;
        auto tx = std::move(store->write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = ids.next<ws::IdKind::Task>().value();
        tr.session = s.id;
        tr.role = kResumeRole;
        tr.baseRevision = head->revision.id;
        tr.providerProfile = provider == "claude" ? "pp_c1a0de00c1a0de00" : "pp_0a3e000000000027";
        tr.createdAt = tr.updatedAt = t;
        if (!tx->insertSession(s).ok() || !tx->insertTask(tr).ok() || !tx->commit().ok()) return 4;
        tx.reset();
        task = tr.id;
        ws::BudgetLimitValues lim;
        lim.maxCostMicros = static_cast<std::int64_t>(std::min(a.dbl("cap", kHardCapUsd), kHardCapUsd) * 1e6);
        if (!ws::ProviderBudgetLedger(*store, ids).openSession(kResumeBudget, lim).ok()) return 4;
        Json j = Json::object();
        j["task"] = task.str();
        writeFile(idsFile, j.dump());
    } else {
        QFile f(idsFile);
        if (!f.open(QIODevice::ReadOnly)) return 4;
        auto j = Json::parse(f.readAll().toStdString());
        if (!j.ok()) return 4;
        auto t = ws::TaskId::parse(j.value()["task"].asString());
        if (!t.ok()) return 4;
        task = t.value();
    }
    auto svcR = ws::WorkspaceService::open(*store, ids);
    if (!svcR.ok()) return 4;
    ws::WorkspaceService svc = std::move(svcR).take();

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = a.num("max-tokens", provider == "local" ? 8192 : 1024);
    cb.effort = a.get("effort", provider == "claude" ? "low" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.wire = makeWire(a, provider, model, outDir);
    if (!cb.init(a.get("key-file"))) {
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    auto chain = cb.build(remaining, store.get(), kResumeBudget, kResumeRole);
    if (!chain.ok()) {
        std::fprintf(stderr, "chain: %s\n", chain.error().code.c_str());
        return 3;
    }
    const int killSend = a.num("kill-send", 0), killMs = a.num("kill-ms", 3000), killTool = a.num("kill-tool", 0);
    if (killSend > 0)
        cb.wire->beforeSend = [killSend, killMs](int idx) {
            if (idx != killSend) return;
            std::thread([killMs] {
                std::this_thread::sleep_for(std::chrono::milliseconds(killMs));
                killSelf("request in flight");
            }).detach();
        };

    mcp::ToolRegistry reg = mcp::inAppRegistry();
    mcp::RoleToolRun run;
    auto toolsR = mcp::buildRoleClientTools(reg, kResumeRole, svc, run);
    if (!toolsR.ok()) {
        std::fprintf(stderr, "tools: %s\n", toolsR.error().code.c_str());
        return 4;
    }
    auto tools = toolsR.value();
    auto handlerCalls = std::make_shared<std::atomic<int>>(0);
    auto toolRuns = std::make_shared<std::map<std::string, int>>();
    for (auto& t : tools) {
        auto inner = t.handler;
        const std::string name = t.definition.name;
        t.handler = [inner, name, handlerCalls, toolRuns, killTool](const Json& in) {
            const int n = ++*handlerCalls;
            ++(*toolRuns)[name];
            if (killTool > 0 && n == killTool) killSelf("inside a tool handler after tool_started");
            return inner(in);
        };
    }
    std::vector<std::string> offered;
    for (const auto& t : tools) offered.push_back(t.definition.name);

    ws::DurableLoopOptions lo;
    lo.loop.maxIterations = a.num("max-iterations", 6);
    lo.rerunSafe = [](std::string_view tool) { return tool != "song_propose"; };
    const auto req = resumeRequest(model, cb.maxTokens);
    const auto before = qt::transportCounters();
    auto r = ws::runDurableToolLoop(*store, task, kResumeLoop, *chain.value(), req, tools, lo, ids);
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "resume";
    out["approval"] = kApproval;
    out["phase"] = a.get("target").toStdString();
    out["provider"] = provider;
    out["model"] = model;
    out["max_tokens"] = cb.maxTokens;
    out["effort"] = cb.effort.toStdString();
    out["role"] = kResumeRole;
    Json off = Json::array();
    for (const auto& n : offered) off.push(Json(n));
    out["offered_tools"] = off;
    out["request_digest"] = ws::loopRequestDigest(req, tools);
    if (!r.ok()) {
        out["error"] = r.error().code;
    } else {
        const auto& d = r.value();
        out["status"] = std::string(ws::loopStatusName(d.status));
        out["provider_calls"] = d.providerCalls;
        out["replayed_turns"] = d.replayedTurns;
        out["replayed_tool_results"] = d.replayedToolResults;
        out["lost_tool_results"] = d.lostToolResults;
        out["resent_after_unknown"] = d.resentAfterUnknown;
        out["loop_ok"] = d.result.ok;
        out["loop_failure"] = d.result.failure.code;
        out["loop_iterations"] = d.result.iterations;
        out["tool_calls_executed"] = d.result.toolCallsExecuted;
        out["final_text_bytes"] = static_cast<std::int64_t>(d.result.text.size());
        out["transcript_turns"] = static_cast<std::int64_t>(d.result.transcript.size());
    }
    Json tr = Json::object();
    for (const auto& [k, v] : *toolRuns) tr[k] = v;
    out["handlers_run_this_process"] = tr;
    Json calls = Json::array();
    for (const auto& c : run.calls) calls.push(Json(c));
    out["role_tool_calls"] = calls;
    out["staged_proposals"] = static_cast<std::int64_t>(run.proposals.size());
    if (auto info = ws::loopStatus(*store, task, kResumeLoop); info.ok()) {
        Json i = Json::object();
        i["status"] = std::string(ws::loopStatusName(info.value().status));
        i["turns_answered"] = info.value().turnsAnswered;
        i["tool_results"] = info.value().toolResults;
        i["sends_recorded"] = info.value().sends;
        i["unknown_turn"] = info.value().unknownTurn ? Json(*info.value().unknownTurn) : Json();
        i["finish_code"] = info.value().finishCode;
        out["loop_status_after"] = i;
    }
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["host_lookups_delta"] = static_cast<std::int64_t>(after.hostLookups - before.hostLookups);
    if (const auto* pa = chain.value()->persistentAudit()) {
        out["persistent_audit_failures"] = pa->auditFailures();
        if (auto e = pa->lastAuditError()) out["persistent_audit_error"] = e->code + ": " + e->message;
    }
    out["wire"] = wireSummary(*cb.wire);
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return 0;
}

int cmdResolve(const Args& a) {
    const QString db = a.get("db"), outDir = a.get("out");
    if (db.isEmpty() || outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    auto opened = ws::SqliteWorkspaceStore::open(db.toStdString());
    if (!opened.ok()) return 4;
    auto store = std::move(opened).take();
    QFile f(db + ".ids.json");
    if (!f.open(QIODevice::ReadOnly)) return 4;
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok()) return 4;
    auto task = ws::TaskId::parse(j.value()["task"].asString());
    if (!task.ok()) return 4;
    ws::IdGenerator ids;
    const std::string choice = a.get("choice", "retry").toStdString();
    const bool ack = a.get("ack", "no") == "yes";
    const bool billable = a.get("billable", "yes") == "yes";
    const auto before = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "resolve";
    out["choice"] = choice;
    out["acknowledge_possible_duplicate_charge"] = ack;
    out["billable"] = billable;
    // A decision without the acknowledgement first (must be refused for a billable retry).
    if (choice == "retry" && billable && !ack) {
        auto s = ws::resolveUnknownTurn(*store, task.value(), kResumeLoop, ws::Resolution::Retry, ws::Actor::user(), false, true, ids);
        out["result"] = s.ok() ? std::string("ok") : s.error().code;
    } else {
        auto s = ws::resolveUnknownTurn(*store, task.value(), kResumeLoop, choice == "abandon" ? ws::Resolution::Abandon : ws::Resolution::Retry,
                                        a.get("actor", "user") == "agent" ? ws::Actor::agent("bass_specialist") : ws::Actor::user(), ack, billable, ids);
        out["result"] = s.ok() ? std::string("ok") : s.error().code;
    }
    if (auto info = ws::loopStatus(*store, task.value(), kResumeLoop); info.ok()) {
        out["status_after"] = std::string(ws::loopStatusName(info.value().status));
        out["sends_recorded"] = info.value().sends;
    }
    const auto after = qt::transportCounters();
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return 0;
}

// ---------------- MG-375 full song ----------------
// Adds the role contract the harness supplies for every window (identical in both variants): the study context, the
// window's tick range and the published mg.role.result/1 schema with a one-note example.
class WindowContextProvider : public ai::ModelProvider {
public:
    WindowContextProvider(std::unique_ptr<ai::ModelProvider> owned, ai::ModelProvider* shared, const Composition& reference,
                          const std::vector<orch::StudyWindow>& windows, std::string model)
        : owned_(std::move(owned)), p_(owned_ ? owned_.get() : shared), reference_(reference), windows_(windows), model_(std::move(model)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return p_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    void cancel() override { p_->cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& in) override {
        ai::StructuredRequest req = in;
        req.model = model_;
        auto j = Json::parse(req.turns.front().text);
        const std::string key = j.ok() ? j.value()["task"].asString() : std::string();
        for (const auto& w : windows_)
            if (w.key == key) req.system = systemFor(w) + systemSuffix_;
        return p_->send(req);
    }
    std::string systemSuffix_;  // e.g. " /no_think" (Qwen3 soft switch), identical for every window and variant

private:
    std::string systemFor(const orch::StudyWindow& w) const {
        const auto& tm = reference_.timeMap;
        const Tick barTicks = tm.barToTick(1) - tm.barToTick(0);
        const Tick from = tm.barToTick(w.fromBar - 1), to = tm.barToTick(w.toBar);
        const auto& sec = reference_.sections[static_cast<std::size_t>(w.section)];
        bool drums = false;
        for (const auto& t : reference_.tracks)
            if (t.name == w.track) drums = t.role == TrackRole::Drums;
        orch::NotePatch example;
        example.add.push_back(orch::NoteAdd{w.track, drums ? 36 : 62, from, barTicks / 4, 96});
        std::string s = "You are the " + w.role + " of MidiGenesis. You compose one 8-bar window of an original five-minute, seven-track "
                        "progressive trance study in D minor at 128 BPM, 4/4 time, " + std::to_string(barTicks / 4) +
                        " ticks per quarter note (" + std::to_string(barTicks) + " ticks per bar). Tracks: ";
        for (std::size_t i = 0; i < reference_.tracks.size(); ++i) s += (i ? ", " : "") + reference_.tracks[i].name;
        s += ". This window: track \"" + w.track + "\", section \"" + (sec.label.empty() ? std::string("section") : sec.label) + "\" (bars " +
             std::to_string(sec.startBar + 1) + "-" + std::to_string(sec.startBar + sec.bars) + "), bars " + std::to_string(w.fromBar) + "-" +
             std::to_string(w.toBar) + " = ticks [" + std::to_string(from) + ", " + std::to_string(to) + ").";
        if (drums) s += " This is a drum track: use General MIDI percussion pitches.";
        s += " Add notes for this track only. Every note must start at a tick in [" + std::to_string(from) + ", " + std::to_string(to) +
             ") and end by tick " + std::to_string(to) + "; pitch 0-127, velocity 1-127, duration > 0; do not modify or remove notes. "
             "Answer with exactly one JSON document and nothing else (no prose, no code fences) that matches this JSON schema: " +
             orch::roleResultSchema().dump() + " Example (one note): " + orch::roleResultDocument("one note", {}, example).dump();
        return s;
    }
    std::unique_ptr<ai::ModelProvider> owned_;
    ai::ModelProvider* p_;
    const Composition& reference_;
    const std::vector<orch::StudyWindow>& windows_;
    std::string model_;
};

// Holds a pre-built chain (built on the main thread, used by one worker at a time).
class ForwardProvider : public ai::ModelProvider {
public:
    explicit ForwardProvider(ai::ModelProvider& p) : p_(p) {}
    std::string name() const override { return p_.name(); }
    bool isMock() const override { return p_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override { return p_.send(req); }
    void cancel() override { p_.cancel(); }

private:
    ai::ModelProvider& p_;
};

// A chain (owned) behind the optional checkpoint replay layer.
class ChainWithReplay : public ai::ModelProvider {
public:
    ChainWithReplay(std::unique_ptr<ai::ModelProvider> chain, std::shared_ptr<Checkpoint> cp, std::shared_ptr<WireState> wire,
                    std::function<std::string(const ai::StructuredRequest&)> keyOf)
        : chain_(std::move(chain)) {
        if (cp) replay_ = std::make_unique<ReplayProvider>(*chain_, std::move(cp), std::move(wire), std::move(keyOf));
    }
    std::string name() const override { return chain_->name(); }
    bool isMock() const override { return chain_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return chain_->capabilities(); }
    void cancel() override { chain_->cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override { return replay_ ? replay_->send(req) : chain_->send(req); }

private:
    std::unique_ptr<ai::ModelProvider> chain_;
    std::unique_ptr<ReplayProvider> replay_;
};

std::string windowKeyOf(const ai::StructuredRequest& req) {
    if (req.turns.empty()) return "unknown";
    auto j = Json::parse(req.turns.front().text);
    return j.ok() ? j.value()["task"].asString() : std::string("unknown");
}

Json checkpointSummary(const std::shared_ptr<Checkpoint>& cp) {
    Json j = Json::object();
    j["enabled"] = static_cast<bool>(cp);
    if (cp) {
        j["answers_saved_before_this_process"] = static_cast<std::int64_t>(cp->saved.size());
        j["replayed_this_process"] = cp->replayed;
        j["uncertain_not_resent_this_process"] = cp->uncertain;
    }
    return j;
}

int cmdFullSong(const Args& a) {
    const QString outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    const std::string variantName = a.get("variant", "plan_only").toStdString();
    if (outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    orch::WorkflowVariant variant = orch::WorkflowVariant::PlanOnly;
    if (variantName == "tool_use") variant = orch::WorkflowVariant::ToolUse;
    else if (variantName == "offline") variant = orch::WorkflowVariant::Offline;
    else if (variantName != "plan_only") return 2;

    // The study project is rebuilt by every process (a resumed run replays the saved answers into a fresh project).
    const QString workDir = a.get("work", outDir);
    QDir().mkpath(workDir);
    const QString dbPath = QDir(workDir).filePath("study.sqlite");
    for (const QString& f : {dbPath, dbPath + "-wal", dbPath + "-shm", dbPath + "-journal"})
        if (QFileInfo::exists(f)) QFile::remove(f);
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) return 4;
    const auto checkpoint = makeCheckpoint(a);
    auto store = std::move(opened).take();
    auto svcR = ws::WorkspaceService::create(*store, "real full song");
    if (!svcR.ok()) return 4;
    ws::WorkspaceService svc = std::move(svcR).take();
    auto refR = orch::offlineReference();
    if (!refR.ok()) return 4;
    const Composition reference = refR.value();
    const auto windows = orch::studyWindows(reference);
    const QString selection = a.get("windows", "all");

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = a.num("max-tokens", provider == "local" ? 8192 : 3000);
    cb.effort = a.get("effort", provider == "claude" ? "low" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.wire = makeWire(a, provider, model, outDir);
    if (variant != orch::WorkflowVariant::Offline && !cb.init(a.get("key-file"))) {
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    std::unique_ptr<qt::ProviderChain> sharedChain;
    std::unique_ptr<ReplayProvider> sharedReplay;
    std::mutex buildMutex;
    std::atomic<int> buildFailures{0};
    orch::FullSongOptions o;
    o.variant = variant;
    o.providersAreMocks = false;
    o.workers = a.num("workers", 1);  // LM Studio failed parallel requests (speculative batch error), so one at a time
    const std::string systemSuffix = a.get("no-think") == "yes" ? std::string(" /no_think") : std::string();
    o.maxRepairs = a.num("repairs", 2);
    o.critiqueRounds = a.num("critique", 1);
    o.maxOutputTokens = cb.maxTokens;
    o.inputTokenEstimate = 4000;
    if (selection == "first-window-per-track") o.providerWindows = [](const orch::StudyWindow& w) { return w.section == 0 && w.index == 0; };
    if (variant != orch::WorkflowVariant::Offline) {
        if (provider == "claude") {
            auto c = cb.build(remaining);
            if (!c.ok()) {
                std::fprintf(stderr, "chain: %s\n", c.error().code.c_str());
                return 3;
            }
            sharedChain = std::move(c).take();
            if (checkpoint) sharedReplay = std::make_unique<ReplayProvider>(*sharedChain, checkpoint, cb.wire, windowKeyOf);
            o.workers = 1;  // one pre-built chain (consent store is main-thread only), used by one worker at a time
            o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> {
                ai::ModelProvider* p = sharedReplay ? static_cast<ai::ModelProvider*>(sharedReplay.get()) : sharedChain.get();
                auto w = std::make_unique<WindowContextProvider>(nullptr, p, reference, windows, model);
                w->systemSuffix_ = systemSuffix;
                return w;
            };
        } else {
            o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> {
                std::lock_guard<std::mutex> lk(buildMutex);
                auto c = cb.build(0);
                if (!c.ok()) {
                    ++buildFailures;
                    return nullptr;
                }
                auto owned = std::make_unique<ChainWithReplay>(std::move(c).take(), checkpoint, cb.wire, windowKeyOf);
                auto w = std::make_unique<WindowContextProvider>(std::move(owned), nullptr, reference, windows, model);
                w->systemSuffix_ = systemSuffix;
                return w;
            };
        }
    }
    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    auto r = orch::runFullSongWorkflow(svc, o);
    const auto wall = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "fullsong";
    out["approval"] = kApproval;
    out["provider"] = provider;
    out["model"] = model;
    out["variant"] = variantName;
    out["windows"] = selection.toStdString();
    out["max_tokens"] = cb.maxTokens;
    out["effort"] = cb.effort.toStdString();
    out["workers"] = o.workers;
    out["system_suffix"] = systemSuffix;
    out["repairs"] = o.maxRepairs;
    out["critique_rounds"] = o.critiqueRounds;
    out["wall_ms"] = static_cast<std::int64_t>(wall);
    out["chain_build_failures"] = buildFailures.load();
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    if (!r.ok()) {
        out["error"] = r.error().code;
        out["error_message"] = r.error().message;
    } else {
        orch::FullSongReport rep = r.value();
        rep.realRun = variant == orch::WorkflowVariant::Offline ? std::string("offline (no provider)")
                                                                : std::string("performed: real provider, ") + kApproval;
        Json rj = rep.toJson();
        out["report"] = rj;
    }
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["wire"] = wireSummary(*cb.wire);
    out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
    out["checkpoint"] = checkpointSummary(checkpoint);
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return r.ok() && !cb.wire->halted ? 0 : 3;
}

// ---------------- MG-286 real-model arms ----------------
// One cell as the report serializes it (the merge step in compare_tool reads these lines back).
Json cellJson(const bench::Cell& c) {
    bench::BenchReport one;
    one.cells.push_back(c);
    Json j = bench::reportToJson(one)["cells"].asArray().front();
    j["millis"] = std::round(c.millis);
    return j;
}

std::vector<std::uint64_t> parseSeedList(const QString& s) {
    std::vector<std::uint64_t> v;
    for (const auto& part : s.split(',', Qt::SkipEmptyParts)) v.push_back(part.trimmed().toULongLong());
    return v;
}

int cmdBench(const Args& a) {
    const QString outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    if (outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    QDir().mkpath(QDir(outDir).filePath("mgl"));
    std::vector<std::string> arms;
    for (const auto& s : a.get("arms").split(',', Qt::SkipEmptyParts)) {
        const auto* ra = bench::findRealArm(s.toStdString());
        if (!ra || ra->provider != provider) {
            std::fprintf(stderr, "arm %s is not a real arm of provider %s\n", s.toStdString().c_str(), provider.c_str());
            return 2;
        }
        arms.push_back(ra->id);
    }
    if (arms.empty()) return 2;
    QFile pf(QDir(a.get("repo", ".")).filePath("docs/protocol/prompts/tuning.json"));
    if (!pf.open(QIODevice::ReadOnly)) return 4;
    auto set = bench::loadPromptSet(pf.readAll().toStdString(), "", bench::PromptMode::Development);
    if (!set.ok()) {
        std::fprintf(stderr, "prompts: %s\n", set.error().code.c_str());
        return 4;
    }
    bench::BenchConfig cfg;
    cfg.critiqueBudget = a.num("critique-budget", 24);
    const auto seeds = parseSeedList(a.get("seeds", "2026,7,99"));
    const int maxPrompts = a.num("prompts", 0);
    bench::RealArmBudget budget;
    budget.maxTokens = a.num("max-tokens", 8192);
    budget.maxRepairs = a.num("repairs", 2);
    budget.maxToolIterations = a.num("tool-iterations", 6);
    if (auto st = bench::validateRealBudget(budget); !st) return 2;
    const bool a4 = a.get("a4", "yes") == "yes" && provider == "claude";

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = budget.maxTokens;
    cb.effort = a.get("effort", provider == "claude" ? "low" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.wire = makeWire(a, provider, model, outDir);
    if (!cb.init(a.get("key-file"))) {
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    auto chainR = cb.build(remaining);
    if (!chainR.ok()) {
        std::fprintf(stderr, "chain: %s\n", chainR.error().code.c_str());
        return 3;
    }
    std::unique_ptr<qt::ProviderChain> chain = std::move(chainR).take();
    const auto checkpoint = makeCheckpoint(a);
    std::string currentKey;
    std::unique_ptr<ReplayProvider> replay;
    if (checkpoint) replay = std::make_unique<ReplayProvider>(*chain, checkpoint, cb.wire, [&currentKey](const ai::StructuredRequest&) { return currentKey; });
    ai::ModelProvider& p = replay ? static_cast<ai::ModelProvider&>(*replay) : static_cast<ai::ModelProvider&>(*chain);
    const auto price = claudePrice(model);

    // finished cells (durable): a restarted run skips them
    const QString cellsPath = QDir(outDir).filePath("cells.jsonl");
    std::set<std::string> done;
    {
        QFile f(cellsPath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text))
            while (!f.atEnd()) {
                const QByteArray line = f.readLine().trimmed();
                auto j = Json::parse(line.toStdString());
                if (j.ok() && j.value().isObject())
                    done.insert(j.value()["arm"].asString() + "|" + j.value()["prompt"].asString() + "|" + std::to_string(j.value()["seed"].asInt()));
            }
    }
    const std::size_t n = maxPrompts > 0 ? std::min<std::size_t>(static_cast<std::size_t>(maxPrompts), set.value().prompts.size()) : set.value().prompts.size();
    int ran = 0, skipped = 0;
    std::string stopReason;
    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n && stopReason.empty(); ++i) {
        const auto& prompt = set.value().prompts[i];
        for (auto seed : seeds) {
            if (!stopReason.empty()) break;
            for (const auto& arm : arms) {
                const std::string key = arm + "|" + prompt.id + "|" + std::to_string(seed);
                if (done.count(key)) {
                    ++skipped;
                    continue;
                }
                currentKey = key;
                bench::Cell cell;
                std::string mgl;
                auto comp = bench::generateRealArm(arm, prompt, seed, cfg, budget, p, &cell, &mgl);
                // refused before sending (cap, halted run, uncertain earlier request): not a result, stop here
                // (also a refusal by the chain's own budget layer, e.g. budget.cost: nothing of the cell was answered)
                const bool refusedBeforeAnything = cell.requests == 0 && !cell.error.empty() && cell.error.rfind("bench.", 0) != 0;
                if ((cell.error.rfind("real.", 0) == 0 || refusedBeforeAnything) && cell.error != "real.uncertain") {
                    stopReason = cell.error;
                    break;
                }
                if (price)
                    cell.usd = (static_cast<double>(cell.inputTokens) * price->in + static_cast<double>(cell.outputTokens) * price->out +
                                static_cast<double>(cell.cacheWriteTokens) * price->cacheWrite + static_cast<double>(cell.cacheReadTokens) * price->cacheRead) /
                               1e6;
                if (!mgl.empty()) writeFile(QDir(outDir).filePath("mgl/" + QString::fromStdString(arm + "_" + prompt.id + "_" + std::to_string(seed)) + ".mgl"), mgl);
                appendLine(cellsPath, cellJson(cell));
                done.insert(key);
                ++ran;
                if (a4 && arm == "claude-direct-mgl" && comp.ok()) {
                    bench::Cell c4;
                    bench::refineToA4(comp.value(), prompt, seed, cfg, cell, &c4);
                    appendLine(cellsPath, cellJson(c4));
                }
                std::printf("%s %s %s requests %d tokens %lld/%lld %s\n", key.c_str(), cell.status.c_str(), cell.error.c_str(), cell.requests,
                            static_cast<long long>(cell.inputTokens), static_cast<long long>(cell.outputTokens), cell.model.c_str());
                std::fflush(stdout);
                if (cb.wire->halted) {
                    stopReason = cb.wire->haltReason;
                    break;
                }
            }
        }
    }
    const auto wall = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "bench";
    out["approval"] = kApproval;
    out["provider"] = provider;
    out["model"] = model;
    Json al = Json::array();
    for (const auto& x : arms) al.push(Json(x));
    out["arms"] = al;
    out["a4_from_claude_direct_mgl"] = a4;
    out["prompts"] = static_cast<std::int64_t>(n);
    Json sl = Json::array();
    for (auto s : seeds) sl.push(static_cast<std::int64_t>(s));
    out["seeds"] = sl;
    Json bj = Json::object();
    bj["max_tokens"] = budget.maxTokens;
    bj["repairs"] = budget.maxRepairs;
    bj["tool_iterations"] = budget.maxToolIterations;
    bj["critique_budget_a4"] = cfg.critiqueBudget;
    bj["effort"] = cb.effort.toStdString();
    bj["system_prompt_sha256"] = sha256Hex(bench::realArmSystemPrompt());
    bj["system_prompt_chars"] = static_cast<std::int64_t>(bench::realArmSystemPrompt().size());
    out["budget"] = bj;
    out["cells_run_this_process"] = ran;
    out["cells_already_done"] = skipped;
    out["stopped"] = stopReason;
    out["wall_ms_this_process"] = static_cast<std::int64_t>(wall);
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["wire"] = wireSummary(*cb.wire);
    out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
    out["checkpoint"] = checkpointSummary(checkpoint);
    writeFile(QDir(outDir).filePath("result.json"), out.dump());
    std::printf("done: ran %d, skipped %d, stopped '%s'\n", ran, skipped, stopReason.c_str());
    return stopReason.empty() ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    if (args.size() < 2) {
        std::fprintf(stderr, "usage: real_validation resume|resolve|fullsong --key value ...\n");
        return 2;
    }
    Args a;
    for (int i = 2; i + 1 < args.size(); i += 2) {
        if (!args[i].startsWith("--")) return 2;
        a.v[args[i].mid(2).toStdString()] = args[i + 1];
    }
    const QString cmd = args[1];
    if (cmd == "resume") return cmdResume(a);
    if (cmd == "resolve") return cmdResolve(a);
    if (cmd == "fullsong") return cmdFullSong(a);
    if (cmd == "bench") return cmdBench(a);
    return 2;
}
