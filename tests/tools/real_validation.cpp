// real_validation: owner-approved real-provider validation runs (owner, 2026-12-01: "Qwen + capped Claude", hard total
// Claude spend cap of 10 USD across every run; raised the same day to a hard total of 30 USD including the earlier spend:
// MG-375 "Qwen + raise cap", MG-286 "Build + Qwen + Claude"; raised again on 2026-12-02 by another 50 USD for the MG-375
// effort-medium tool-use run, a hard total of 79.231769 USD; set on 2026-12-02 for MG-607 to a hard total of 71.711733 USD =
// 61.711733 spent + the owner's 10 USD for the real provider connect check). Developer tool, never run by CTest: it contacts LM Studio on loopback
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
//   connect  MG-607: the studio's one-step Claude connect (model list, newest Opus, derived parameters, consent) with a
//            test-scoped Credential Manager target that is deleted and verified absent, and the studio's local detect.
//   aisong   MG-607: one AI song end to end (brief, MG-593 plan, approval, MG-218 coordinator with the MG-611 role tool
//            loop, approval of every staged proposal, final song) against one real provider.
// --mock yes (tests only): scripted adapter / model list; the result is labelled mock and is never real evidence.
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
#include <QUrl>

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <set>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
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
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "provider_smoke_lib.h"
#include "real_validation.h"

using namespace mg;

namespace {

constexpr const char* kQwenModel = "qwen/qwen3.8-27b";
constexpr const char* kLocalEndpoint = "http://127.0.0.1:1234/v1";
constexpr const char* kPriceSource = "https://platform.claude.com/docs/en/about-claude/pricing (read 2026-12-01)";
constexpr const char* kApproval =
    "owner, 2026-12-01: \"Qwen + capped Claude\" (hard total Claude spend cap 10 USD), raised the same day: MG-375 \"Qwen + raise cap\", "
    "MG-286 \"Build + Qwen + Claude\" (hard total Claude spend cap 30 USD including the earlier spend); 2026-12-02 MG-375: \"yea run it "
    "again so it uses the tools, tell it to check its draft, offer more useful tools, compare against same effort, spend limit of "
    "another 50\" (hard total cap 79.231769 USD = 29.231769 spent + 50); 2026-12-02 MG-607: spend cap \"$10\" for the real "
    "provider connect check (hard total cap 71.711733 USD = 61.711733 spent + 10)";
constexpr double kHardCapUsd = 71.711733;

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
        if (!r.toolCalls.empty()) {
            Json names = Json::array();
            for (const auto& c : r.toolCalls) names.push(Json(c.name));
            o["tool_names"] = names;
        }
        if (!req.turns.empty())
            if (auto pj = Json::parse(req.turns.front().text); pj.ok() && pj.value().isObject() && pj.value()["task"].isString())
                o["window"] = pj.value()["task"].asString();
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
    QString localEndpoint = kLocalEndpoint;  // MG-607: --local-url (loopback)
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
            ps.localEndpoint = localEndpoint;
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

// ---------------- MG-375 effort-medium run (owner, 2026-12-02): curated per-window read/analyze tools ----------------
// The registry's score.* and evaluate.* tools address an MCP file-workspace session (session_id + project_id of an opened
// .mgl project) and cannot read a workflow draft branch, so the score readers below are harness tools with the same
// meaning, bound to the window job's base snapshot (read only). metrics_catalog is the registry tool itself (no target).
// window_check_draft runs the workflow's own ingestion check (orch::ingestRoleResultJson) on a draft and measures one
// metric family on base + draft. No write, propose, shell, network or file tool.
Json strictObject(std::vector<std::pair<std::string, Json>> props) {
    Json p = Json::object();
    Json req = Json::array();
    for (auto& [k, v] : props) {
        p[k] = v;
        req.push(Json(k));
    }
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = p;
    s["required"] = req;
    s["additionalProperties"] = false;
    return s;
}
Json typed(const char* type, const char* description) {
    Json j = Json::object();
    j["type"] = type;
    j["description"] = description;
    return j;
}
ai::ToolOutcome toolJson(const Json& j) { return ai::ToolOutcome{true, j.dump()}; }
ai::ToolOutcome toolError(const std::string& m) { return ai::ToolOutcome{false, m}; }

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

std::vector<ai::ClientTool> windowTools(const mcp::ToolRegistry& registry, std::shared_ptr<const Composition> base, const orch::StudyWindow& w,
                                        const orch::IngestScope& scope) {
    std::vector<ai::ClientTool> tools;
    tools.push_back({{"score_summary",
                      "Summarize the current song version this window is written against: key, tempo, meter, bars, sections and per "
                      "track name, role, program, note count and pitch range (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         const Composition& c = *base;
                         Json j = Json::object();
                         j["key_tonic_pc"] = c.key.tonic;
                         j["key_scale"] = c.key.scale;
                         j["bpm"] = c.timeMap.bpmAt(0);
                         j["meter"] = std::to_string(c.timeMap.meterAtBar(0).numerator) + "/" + std::to_string(c.timeMap.meterAtBar(0).denominator);
                         j["ppq"] = c.timeMap.ppq();
                         j["bars"] = c.totalBars();
                         j["sections"] = static_cast<std::int64_t>(c.sections.size());
                         Json tr = Json::array();
                         for (const auto& t : c.tracks) {
                             Json x = Json::object();
                             x["name"] = t.name;
                             x["role"] = roleName(t.role);
                             x["program"] = t.program;
                             x["notes"] = static_cast<std::int64_t>(t.notes.size());
                             int lo = 128, hi = -1;
                             for (const auto& n : t.notes) {
                                 lo = std::min(lo, n.pitch);
                                 hi = std::max(hi, n.pitch);
                             }
                             x["low"] = hi < 0 ? -1 : lo;
                             x["high"] = hi;
                             tr.push(x);
                         }
                         j["tracks"] = tr;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_sections", "List the sections of the current song version: label, type, 1-based start bar, bars, energy, tension (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         Json a = Json::array();
                         for (const auto& s : base->sections) {
                             Json x = Json::object();
                             x["label"] = s.label;
                             x["type"] = s.type;
                             x["start_bar"] = s.startBar + 1;
                             x["bars"] = s.bars;
                             x["energy"] = s.energy;
                             x["tension"] = s.tension;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["sections"] = a;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_notes",
                      "List the notes of one track of the current song version that start in a 1-based inclusive bar range: start tick, "
                      "duration, bar, pitch, velocity; at most 200 notes (read only).",
                      strictObject({{"track", typed("string", "track name as in score_summary")},
                                    {"from_bar", typed("integer", "first bar (1-based)")},
                                    {"to_bar", typed("integer", "last bar (1-based, inclusive)")}}),
                      true},
                     [base](const Json& in) {
                         const Composition& c = *base;
                         const auto fb = in["from_bar"].asInt(), tb = in["to_bar"].asInt();
                         if (fb < 1 || tb < fb || tb > c.totalBars() + 1) return toolError("bar range must satisfy 1 <= from_bar <= to_bar <= bars");
                         const Tick t0 = c.timeMap.barToTick(static_cast<int>(fb) - 1), t1 = c.timeMap.barToTick(static_cast<int>(tb));
                         for (const auto& t : c.tracks) {
                             if (t.name != in["track"].asString()) continue;
                             Json a = Json::array();
                             std::size_t n = 0;
                             bool truncated = false;
                             for (const auto& note : t.notes) {
                                 if (note.start < t0 || note.start >= t1) continue;
                                 if (n++ >= 200) {
                                     truncated = true;
                                     break;
                                 }
                                 Json x = Json::object();
                                 x["start"] = note.start;
                                 x["duration"] = note.duration;
                                 x["bar"] = barOf(c, note.start);
                                 x["pitch"] = note.pitch;
                                 x["velocity"] = note.velocity;
                                 a.push(x);
                             }
                             Json j = Json::object();
                             j["track"] = t.name;
                             j["notes"] = a;
                             j["truncated"] = truncated;
                             return toolJson(j);
                         }
                         return toolError("unknown track; see score_summary");
                     }});
    tools.push_back({{"score_harmony",
                      "List the chords of the current song version in a 1-based inclusive bar range: bar, start tick, duration, symbol, "
                      "roman numeral, pitch classes (read only).",
                      strictObject({{"from_bar", typed("integer", "first bar (1-based)")}, {"to_bar", typed("integer", "last bar (1-based, inclusive)")}}),
                      true},
                     [base](const Json& in) {
                         const Composition& c = *base;
                         const auto fb = in["from_bar"].asInt(), tb = in["to_bar"].asInt();
                         if (fb < 1 || tb < fb) return toolError("bar range must satisfy 1 <= from_bar <= to_bar");
                         const Tick t0 = c.timeMap.barToTick(static_cast<int>(fb) - 1), t1 = c.timeMap.barToTick(static_cast<int>(tb));
                         Json a = Json::array();
                         for (const auto& ch : c.chords) {
                             if (ch.start + ch.duration <= t0 || ch.start >= t1) continue;
                             Json x = Json::object();
                             x["bar"] = barOf(c, ch.start);
                             x["start"] = ch.start;
                             x["duration"] = ch.duration;
                             x["symbol"] = ch.symbol;
                             x["roman"] = ch.roman;
                             Json pcs = Json::array();
                             for (int pc : ch.pitchClasses) pcs.push(Json(pc));
                             x["pitch_classes"] = pcs;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["chords"] = a;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_motifs", "List the motif definitions of the current song version: id, scale degrees, durations in ticks (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         Json a = Json::array();
                         for (const auto& m : base->motifs) {
                             Json x = Json::object();
                             x["id"] = m.id;
                             Json d = Json::array();
                             for (int v : m.degrees) d.push(Json(v));
                             x["degrees"] = d;
                             Json du = Json::array();
                             for (Tick v : m.durations) du.push(Json(static_cast<std::int64_t>(v)));
                             x["durations"] = du;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["motifs"] = a;
                         return toolJson(j);
                     }});
    if (const mcp::ToolSpec* spec = registry.find("metrics.catalog")) {
        auto schema = mcp::strictProjection(spec->inputSchema, {"family", "kind"});
        if (schema.ok())
            tools.push_back({{"metrics_catalog", spec->description, schema.value(), true}, [&registry](const Json& in) {
                                 mcp::ToolContext ctx;
                                 auto out = registry.call("metrics.catalog", in, ctx);
                                 if (!out) return toolError("unknown tool");
                                 return ai::ToolOutcome{!out->isError, out->text.empty() ? out->structured.dump() : out->text};
                             }});
    }
    tools.push_back({{"window_check_draft",
                      "Check a draft answer for this window before giving it: runs the same validation the workflow applies to the final "
                      "answer (schema, track, tick range, pitch, velocity, duration, scope) and, when the draft is accepted, measures one "
                      "metric family on the song with the draft added, next to the song without it (read only; nothing is stored).",
                      strictObject({{"draft", typed("string", "the complete mg.role.result/1 JSON document as text")},
                                    {"family", typed("string", "metric family to measure, e.g. pitch, rhythm, harmony, melody, groove")}}),
                      true},
                     [base, scope](const Json& in) {
                         auto parsed = Json::parse(in["draft"].asString());
                         Json j = Json::object();
                         if (!parsed.ok()) {
                             j["accepted"] = false;
                             j["issues"] = Json(JsonArray{Json("ingest.json: the draft is not valid JSON")});
                             return toolJson(j);
                         }
                         const orch::IngestResult r = orch::ingestRoleResultJson(*base, scope, parsed.value());
                         j["accepted"] = r.ok();
                         j["outcome"] = std::string(orch::ingestOutcomeName(r.outcome));
                         Json is = Json::array();
                         for (std::size_t i = 0; i < r.issues.size() && i < 20; ++i)
                             is.push(Json(r.issues[i].code + " " + r.issues[i].path + ": " + r.issues[i].message));
                         j["issues"] = is;
                         j["notes_added"] = static_cast<std::int64_t>(r.patch.add.size());
                         if (r.candidate) {
                             const std::string family = in["family"].asString();
                             std::map<std::string, double> before;
                             for (const auto& v : analysis::computeSymbolicMetrics(*base)) {
                                 const auto* s = analysis::findMetricSpec(v.id);
                                 if (s && s->family == family && !v.unknown && std::isfinite(v.value)) before[v.id] = v.value;
                             }
                             Json ms = Json::array();
                             for (const auto& v : analysis::computeSymbolicMetrics(*r.candidate)) {
                                 const auto* s = analysis::findMetricSpec(v.id);
                                 if (!s || s->family != family) continue;
                                 Json x = Json::object();
                                 x["id"] = v.id;
                                 if (!v.unknown && std::isfinite(v.value)) x["with_draft"] = v.value;
                                 if (auto it = before.find(v.id); it != before.end()) x["without_draft"] = it->second;
                                 x["unknown"] = v.unknown;
                                 ms.push(x);
                             }
                             j["family"] = family;
                             j["metrics"] = ms;
                             j["aesthetic_judgement"] = false;
                         }
                         return toolJson(j);
                     }});
    (void)w;
    return tools;
}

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
    std::string systemSuffix = a.get("no-think") == "yes" ? std::string(" /no_think") : std::string();
    // Owner, 2026-12-02: tell the model to check its draft; the same instruction in both variants, minus the tools.
    const bool checkDraft = a.get("check-draft") == "yes";
    if (checkDraft && variant == orch::WorkflowVariant::ToolUse)
        systemSuffix += " Before answering: draft the window, check the draft with the tools (window_check_draft runs the same validation "
                        "as the final answer and measures metrics; the evaluation and score tools show the song you are writing against), "
                        "fix the problems the tools report, then give the final answer.";
    else if (checkDraft)
        systemSuffix += " Before answering: draft the window, check your draft against the rules above, fix the problems you find, then "
                        "give the final answer.";
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    const bool richTools = a.get("rich-tools") == "yes" && variant == orch::WorkflowVariant::ToolUse;
    o.maxRepairs = a.num("repairs", 2);
    o.critiqueRounds = a.num("critique", 1);
    o.maxOutputTokens = cb.maxTokens;
    o.inputTokenEstimate = 4000;
    if (selection == "first-window-per-track") o.providerWindows = [](const orch::StudyWindow& w) { return w.section == 0 && w.index == 0; };
    // windows=keys:<comma-separated window keys> (a matched subset: the same windows in both variants)
    if (selection.startsWith("keys:")) {
        auto keys = std::make_shared<std::set<std::string>>();
        for (const auto& k : selection.mid(5).split(',', Qt::SkipEmptyParts)) keys->insert(k.toStdString());
        o.providerWindows = [keys](const orch::StudyWindow& w) { return keys->count(w.key) > 0; };
    }
    if (richTools)
        o.extraWindowTools = [](const ws::Snapshot& b, const orch::StudyWindow& w, const orch::IngestScope& scope) {
            return windowTools(registry, std::make_shared<const Composition>(b.envelope.score), w, scope);
        };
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
    out["check_draft_instruction"] = checkDraft;
    if (richTools) {
        Json names = Json::array();
        for (const char* n : {"evaluate_metrics", "evaluate_diagnose", "evaluate_compare"}) names.push(Json(n));
        for (const auto& t : windowTools(registry, std::make_shared<const Composition>(reference), windows.front(), orch::windowScope(reference, windows.front())))
            names.push(Json(t.definition.name));
        out["offered_tools"] = names;
    }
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

// ---------------- MG-607 real provider connect check ----------------
// Mocks for `--mock yes` (tests only; every result of such a run is labelled mock and never counts as real evidence).
struct MockAdapterState {
    std::string script = "ok";  // ok | plan_fail
    std::atomic<int> calls{0};
    std::mutex m;
    bool planSent = false;
};

std::string mockPlanMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// Scripted tool-capable adapter: the first request without tools gets the MGL plan (plan_fail: every request without
// tools gets text without a plan); a request offering song_summary gets one song_summary call, the follow-up with the
// tool result an end turn.
class MockAdapter : public ai::ModelProvider {
public:
    MockAdapter(ai::ProviderKind kind, std::shared_ptr<MockAdapterState> s) : kind_(kind), s_(std::move(s)) {}
    std::string name() const override { return kind_ == ai::ProviderKind::Claude ? "scripted-claude-mock" : "scripted-local-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = kind_ == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
        c.toolUse = true;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++s_->calls;
        std::lock_guard<std::mutex> lk(s_->m);
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = kind_;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.requestId = "mock-" + std::to_string(s_->calls.load());
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 20;
        out.usage.reported = true;
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        bool offersSummary = false;
        for (const auto& t : r.tools) offersSummary = offersSummary || t.name == "song_summary";
        if (r.tools.empty() && s_->script == "plan_fail") {
            out.text = "No plan from this scripted mock.";
        } else if (r.tools.empty() && !s_->planSent) {
            s_->planSent = true;
            out.text = mockPlanMgl();
        } else if (offersSummary && !followUp) {
            out.toolCalls = {ai::ToolCall{"call-" + std::to_string(s_->calls.load()), "song_summary", Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
        } else {
            out.text = R"({"commentary":"Checked the song with the studio tools (scripted mock)."})";
        }
        return out;
    }

private:
    ai::ProviderKind kind_;
    std::shared_ptr<MockAdapterState> s_;
};

// Scripted model list (mock connect): a newer Sonnet first, then two Opus entries; the newest Opus is mock-8.
qt::GuardedHttpResult mockModelsReply(const qt::GuardedHttpRequest&, const std::atomic<bool>&) {
    auto entry = [](const char* id, const char* name, const char* created, const char* line) {
        return std::string("{\"id\":\"") + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created + "\",\"line\":\"" + line +
               "\",\"lifecycle\":\"active\",\"max_input_tokens\":200000,\"max_tokens\":64000,\"type\":\"model\"}";
    };
    qt::GuardedHttpResult r;
    r.decision.allowed = true;
    r.decision.code = "net.ok_allowlisted";
    r.status = 200;
    r.body = QByteArray::fromStdString("{\"data\":[" + entry("claude-sonnet-mock-9", "Claude Sonnet Mock 9", "2026-11-25T00:00:00Z", "sonnet") + "," +
                                       entry("claude-opus-mock-8", "Claude Opus Mock 8", "2026-11-20T00:00:00Z", "opus") + "," +
                                       entry("claude-opus-mock-7", "Claude Opus Mock 7", "2026-06-01T00:00:00Z", "opus") +
                                       "],\"has_more\":false,\"first_id\":\"claude-sonnet-mock-9\",\"last_id\":\"claude-opus-mock-7\"}");
    return r;
}

const char* kMockNote = "mock run (scripted adapter / model list / loopback mock server): not a real model result, never real evidence";
const char* kRealNote = "real providers (owner-approved run)";

Json listedModelJson(const ai::ListedClaudeModel& m) {
    Json j = Json::object();
    j["id"] = m.id;
    j["display_name"] = m.displayName;
    j["line"] = m.line;
    j["created_at"] = m.createdAt;
    j["lifecycle"] = m.lifecycle;
    j["max_input_tokens"] = m.maxInputTokens;
    j["max_tokens"] = m.maxTokens;
    return j;
}

// The port of a loopback URL such as http://127.0.0.1:1234 (default 1234).
int localPortOf(const QString& url) {
    const QUrl u(url);
    return u.port(qt::kLmStudioDefaultPort);
}

int cmdConnect(const Args& a) {
    const QString outDir = a.get("out");
    if (outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    const bool mock = a.get("mock") == "yes";
    const bool doClaude = a.get("claude", "yes") != "no";
    const bool doLocal = a.get("local", "yes") != "no";
    const auto before = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "connect";
    out["approval"] = kApproval;
    out["mock"] = mock;
    out["note"] = mock ? kMockNote : kRealNote;
    bool failed = false;

    if (doClaude) {
        Json c = Json::object();
        c["requests"] = 0;
        std::string key;
        auto kf = qt::loadKeyFile(a.get("key-file"));
        if (!kf || kf.value().accounts.empty()) {
            c["error_code"] = kf ? std::string("keyfile.no_account") : kf.error().code;
            failed = true;
        } else {
            const auto& acct = kf.value().accounts.front();  // the first account only
            ai::registerSessionSecret(acct.key);
            ai::registerSessionSecret(acct.email);
            key = acct.key;
            Json k = Json::object();
            k["masked"] = acct.masked();
            k["length"] = static_cast<std::int64_t>(acct.key.size());
            k["source"] = "first account of --key-file";
            out["key"] = k;
        }
        if (!key.empty()) {
            QTemporaryDir tmp;
            const QString target = QStringLiteral("MidiGenesis/test/mg-607-connect-%1-%2")
                                       .arg(QCoreApplication::applicationPid())
                                       .arg(QDateTime::currentMSecsSinceEpoch());
            auto store = std::make_shared<qt::WindowsCredentialStore>();
            auto consent = std::make_shared<qt::ConsentStore>(tmp.filePath("consent.ini"));  // never the studio's
            qt::StudioConnectCommitPort commit(store, consent, tmp.filePath("settings.ini"), target);
            qt::ClaudeModelsHttpConfig mc;
            if (mock) {
                mc.transport = mockModelsReply;
                mc.transportIsMock = true;
            }
            qt::HttpClaudeModelsPort models(mc);
            ai::ClaudeConnector connector(models, commit);
            std::atomic<bool> cancel{false};
            const auto t0 = std::chrono::steady_clock::now();
            const auto v = connector.validate(key, true, cancel);
            ai::ConnectResult res;
            if (v.ok) res = connector.commit(key, v);
            c["wall_ms"] = static_cast<std::int64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
            c["requests"] = v.requests;
            c["pages"] = v.pages;
            c["models_listed"] = static_cast<std::int64_t>(v.models.size());
            c["mock_transport"] = v.mockTransport;
            c["connected"] = res.connected;
            if (!v.ok) {
                c["error_code"] = v.error.code;
                c["error_kind"] = ai::connectErrorName(v.error.kind);
                c["error_message"] = ai::redactKey(v.error.message, key);
                c["http_status"] = v.error.httpStatus;
            } else if (!res.connected) {
                c["error_code"] = res.error.code;
                c["error_kind"] = ai::connectErrorName(res.error.kind);
                c["error_message"] = ai::redactKey(res.error.message, key);
            }
            if (v.selection.found) {
                Json s = listedModelJson(v.selection.model);
                s["is_opus"] = v.selection.isOpus;
                s["reason"] = v.selection.reason;
                c["selected"] = s;
                auto d = ai::deriveParameters(ai::metadataFromListedModel(v.selection.model));
                if (d.ok()) c["derived"] = ai::derivedToJson(d.value());
                else c["derived_error"] = d.error().code;
                c["price_confirmed"] = claudePrice(v.selection.model.id).has_value();
            }
            Json notes = Json::array();
            for (const auto& n : res.notices) notes.push(Json(n));
            c["notices"] = notes;
            c["status_text"] = ai::redactKey(res.statusText, key);
            c["consent_recorded"] = res.connected;  // recordConsent is the commit's second step (temporary consent store)
            // Credential: the commit stored the key under the test-scoped target; remove it and verify with a fresh read.
            Json cr = Json::object();
            cr["target_scope"] = "test";
            cr["target"] = target.toStdString();
            const bool stored = store->read(target).has_value();
            cr["stored"] = stored;
            auto removed = store->remove(target);
            cr["deleted"] = removed.ok() && (removed.value() || !stored);
            const bool absent = !qt::WindowsCredentialStore().read(target).has_value();
            cr["verified_absent"] = absent;
            c["credential"] = cr;
            if (!res.connected || !absent) failed = true;
        }
        out["claude"] = c;
    }

    if (doLocal) {
        Json l = Json::object();
        const QString url = a.get("local-url", "http://127.0.0.1:1234");
        const int port = localPortOf(url);
        l["url"] = QStringLiteral("http://127.0.0.1:%1").arg(port).toStdString();
        qt::LocalDetectOptions o;
        o.trigger = qt::ProbeTrigger::AiSettingsOpened;  // the person opened the AI settings (no start-screen gate)
        o.ports = {port};                                // only this loopback port (never another host or port)
        o.configuredEndpoint = qt::detectBaseUrl(port);
        std::atomic<bool> cancel{false};
        const auto r = qt::detectLocalModels(o, cancel);
        l["state"] = qt::detectStateName(r.state).toStdString();
        l["state_text"] = qt::detectStateText(r.state).toStdString();
        l["requests"] = r.requests;
        l["elapsed_ms"] = static_cast<std::int64_t>(r.elapsedMs);
        Json probed = Json::array();
        for (const auto& p : r.probed) probed.push(Json(p.toStdString()));
        l["probed"] = probed;
        Json notOffered = Json::array();
        for (const auto& m : r.models) {
            if (r.offer && m.id == r.offer->model.id) continue;
            Json x = Json::object();
            x["id"] = m.id.toStdString();
            x["type"] = m.type.toStdString();
            x["chat"] = m.chat;
            x["note"] = m.note.toStdString();
            notOffered.push(x);
        }
        l["not_offered"] = notOffered;
        if (r.offer) {
            const auto& m = r.offer->model;
            Json x = Json::object();
            x["id"] = m.id.toStdString();
            x["display_name"] = m.displayName.toStdString();
            x["type"] = m.type.toStdString();
            x["loaded_context"] = m.loadedContextTokens;
            x["max_context"] = m.maxContextTokens;
            if (m.toolUse) x["tool_use"] = *m.toolUse;
            if (m.reasoning) x["reasoning"] = *m.reasoning;
            x["source"] = qt::listSourceName(m.source).toStdString();
            x["label"] = r.offer->label.toStdString();
            l["offer"] = x;
            const auto& p = r.offer->params;
            Json d = Json::object();
            d["context"] = p.contextTokens;
            d["max_output"] = p.maxOutputTokens;
            d["timeout"] = p.timeoutSeconds;
            d["tools"] = p.supportsTools;
            d["structured_output"] = p.supportsStructuredOutput;
            d["origin"] = p.origin.toStdString();
            l["derived_local"] = d;
            auto dp = ai::deriveParameters(ai::metadataFromLocalModel(m.id.toStdString(), m.loadedContextTokens, m.toolUse, std::nullopt, m.reasoning));
            if (dp.ok()) l["derived"] = ai::derivedToJson(dp.value());
        } else {
            failed = true;
        }
        if (!r.detail.isEmpty()) l["detail"] = r.detail.toStdString();
        out["local"] = l;
    }
    const auto after = qt::transportCounters();
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["utc"] = nowUtc();
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return failed ? 3 : 0;
}

// The checkpoint key of an aisong request: "single" (plan and single role requests) or "tools" (tool loop turns); the
// n-th request of a kind is keyed n (the run is deterministic for the same answers).
std::string aisongKeyOf(const ai::StructuredRequest& req) { return req.tools.empty() ? "single" : "tools"; }

Json compositionCounts(const Composition& c) {
    Json j = Json::object();
    j["bars"] = c.totalBars();
    j["tracks"] = static_cast<std::int64_t>(c.tracks.size());
    std::int64_t notes = 0;
    for (const auto& t : c.tracks) notes += static_cast<std::int64_t>(t.notes.size());
    j["notes"] = notes;
    j["sections"] = static_cast<std::int64_t>(c.sections.size());
    j["chords"] = static_cast<std::int64_t>(c.chords.size());
    return j;
}

Json metricsSummary(const Composition& c) {
    std::int64_t known = 0, unknown = 0;
    std::map<std::string, std::int64_t> families;
    Json values = Json::object();
    for (const auto& v : analysis::computeSymbolicMetrics(c)) {
        if (v.unknown || !std::isfinite(v.value)) {
            ++unknown;
            continue;
        }
        ++known;
        if (const auto* s = analysis::findMetricSpec(v.id)) ++families[s->family];
        values[v.id] = v.value;
    }
    Json j = Json::object();
    j["known"] = known;
    j["unknown"] = unknown;
    Json f = Json::object();
    for (const auto& [k, n] : families) f[k] = n;
    j["families"] = f;
    j["values"] = values;
    j["aesthetic_judgement"] = false;
    return j;
}

int cmdAiSong(const Args& a) {
    const QString outDir = a.get("out"), workDir = a.get("work");
    const std::string provider = a.get("provider", "local").toStdString();
    if (outDir.isEmpty() || workDir.isEmpty() || (provider != "claude" && provider != "local")) return 2;
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    const bool mock = a.get("mock") == "yes";
    QDir().mkpath(outDir);
    QDir().mkpath(workDir);
    // A fresh workspace per process (a resumed run replays the saved answers from --checkpoint into it).
    const QString dbPath = QDir(workDir).filePath("aisong.sqlite");
    for (const QString& f : {dbPath, dbPath + "-wal", dbPath + "-shm", dbPath + "-journal"})
        if (QFileInfo::exists(f)) QFile::remove(f);
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) return 4;
    auto store = std::move(opened).take();
    ws::IdGenerator ids;
    auto songR = ws::WorkspaceService::create(*store, "MG-607 AI song", ids);
    if (!songR.ok()) return 4;
    ws::WorkspaceService song = std::move(songR).take();

    Args wa = a;
    if (wa.get("target").isEmpty()) wa.v["target"] = QString::fromStdString("MG-607/aisong/" + provider + (mock ? "/mock" : ""));
    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    // As the studio derives it (MG-588): Claude a modest 8192; a local reasoning model with a large loaded context gets
    // up to 32768, since its hidden reasoning spends most of the output (the first Qwen run was cut off at 4096).
    cb.maxTokens = a.num("max-tokens", provider == "local" ? ai::kLocalMaxRequestOutputTokens : 8192);
    cb.effort = a.get("effort", provider == "claude" ? "medium" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(localPortOf(a.get("local-url", "http://127.0.0.1:1234")));
    cb.wire = makeWire(wa, provider, model, outDir);
    auto mockState = std::make_shared<MockAdapterState>();
    mockState->script = a.get("mock-script", "ok").toStdString();
    if (mock)
        cb.factory.setAdapterBuilder([mockState](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<MockAdapter>(s.kind, mockState);
        });
    Json out = Json::object();
    out["command"] = "aisong";
    out["approval"] = kApproval;
    out["mock"] = mock;
    out["note"] = mock ? kMockNote : kRealNote;
    out["provider"] = provider;
    out["model"] = model;
    out["max_tokens"] = cb.maxTokens;
    out["effort"] = cb.effort.toStdString();
    out["cap_usd"] = cb.wire->cap;
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    auto finish = [&](int code) {
        out["wire"] = wireSummary(*cb.wire);
        out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
        if (mock) out["mock_adapter_calls"] = mockState->calls.load();
        out["utc"] = nowUtc();
        const std::string text = out.dump();
        writeFile(QDir(outDir).filePath("result.json"), text);
        std::printf("%s\n", text.c_str());
        return code;
    };
    if (!cb.init(a.get("key-file"))) {
        out["error"] = "blocked: " + cb.error;
        return finish(3);
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    out["committed_before_usd"] = provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0;
    auto chainR = cb.build(remaining);
    if (!chainR.ok()) {
        out["error"] = "chain: " + chainR.error().code;
        return finish(3);
    }
    std::unique_ptr<qt::ProviderChain> chain = std::move(chainR).take();
    Json layers = Json::array();
    for (const auto& l : chain->layers()) layers.push(Json(l));
    out["chain_layers"] = layers;
    const auto checkpoint = makeCheckpoint(a);
    std::unique_ptr<ReplayProvider> replay;
    if (checkpoint) replay = std::make_unique<ReplayProvider>(*chain, checkpoint, cb.wire, aisongKeyOf);
    ai::ModelProvider& p = replay ? static_cast<ai::ModelProvider&>(*replay) : static_cast<ai::ModelProvider&>(*chain);

    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    auto wallNow = [&] {
        return static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
    };
    auto done = [&](int code) {
        out["wall_ms"] = wallNow();
        out["transport_attempts_delta"] = static_cast<std::int64_t>(qt::transportCounters().attempts - before.attempts);
        out["checkpoint"] = checkpointSummary(checkpoint);
        return finish(code);
    };

    // 1. Brief (saved before any request, as the studio's flow does).
    composer::SongBrief brief;
    brief.prompt = a.get("brief", "A short, bright pop song with a warm bass line, a simple drum groove and a singable melody.").toStdString();
    brief.durationSeconds = a.dbl("duration", 60.0);
    auto ticket = composer::saveForDispatch(song, "main", brief);
    if (!ticket.ok()) {
        out["error"] = "brief: " + ticket.error().code;
        return done(4);
    }
    Json bj = Json::object();
    bj["prompt"] = brief.prompt;
    bj["duration_seconds"] = *brief.durationSeconds;
    bj["hash"] = ticket.value().hash;
    out["brief"] = bj;

    // 2. LLM plan through the MG-593 planner (at most one repair turn; never the offline planner here).
    orch::SongSessionPlanner planner(song, ids);
    const orch::PlanDraft base = composer::planDraftFromBrief(brief);
    auto planned = planner.run(p, base, ticket.value().hash, model, a.num("plan-max-tokens", cb.maxTokens));  // the studio passes its derived limit
    Json pj = Json::object();
    pj["offline_fallback_used"] = false;
    if (!planned.ok()) {
        pj["status"] = "error";
        pj["error"] = planned.error().code;
        pj["real_path"] = "failed";
        out["plan"] = pj;
        return done(3);
    }
    const orch::LlmPlanOutcome& plan = planned.value();
    pj["status"] = std::string(orch::llmPlanStatusName(plan.status));
    pj["attempt"] = plan.attempt;
    pj["provenance"] = plan.provenance.toJson();
    pj["sections"] = static_cast<std::int64_t>(plan.draft.sections.size());
    if (!plan.failureCode.empty()) {
        pj["failure_kind"] = plan.failureKind;
        pj["failure_code"] = plan.failureCode;
    }
    Json reasons = Json::array();
    for (const auto& r : plan.reasons) reasons.push(Json(r.code + (r.where.empty() ? "" : " (" + r.where + ")")));
    pj["reasons"] = reasons;
    if (!plan.refusedMgl.empty()) {
        // MG-624: the refused text is kept in the song workspace (a local-only draft) beside these reasons.
        pj["refused_mgl_hash"] = ws::contentHash(ws::BlobKind::Draft, plan.refusedMgl);
        pj["refused_mgl_bytes"] = static_cast<std::int64_t>(plan.refusedMgl.size());
    }
    const bool planOk = plan.status == orch::LlmPlanStatus::Proposed && plan.provenance.source == orch::kPlanSourceModel;
    pj["real_path"] = planOk ? "ok" : "failed";
    out["plan"] = pj;
    if (!planOk) return done(3);

    // 3. Approval: the generation plan must validate, then adopt and start the durable session (guided, main).
    auto planText = composer::generationPlanText(plan.mgl, plan.draft);
    if (!planText.ok()) {
        out["error"] = "generation plan: " + planText.error().code;
        return done(3);
    }
    orch::SessionService sessions(song.store(), ids);
    orch::DurableSessionConfig dcfg;
    dcfg.mode = ws::SessionMode::Guided;
    dcfg.branch = "main";
    auto adopted = planner.adoptAndStart(plan.attempt, plan.draft, dcfg, sessions, orch::TaskActor::user());
    if (!adopted.ok()) {
        out["error"] = "adopt: " + adopted.error().code;
        return done(3);
    }
    const ws::SessionId sessionId = adopted.value().start.session.record.id;
    Json aj = Json::object();
    aj["session"] = sessionId.str();
    aj["readied"] = static_cast<std::int64_t>(adopted.value().readied.size());
    out["adoption"] = aj;

    // 4. Generation: the coordinator over the compiled plan with the MG-611 role tool loop on.
    auto parsed = mgl::parseText(planText.value());
    if (!parsed.ok()) {
        out["error"] = "generation plan does not parse";
        return done(3);
    }
    mgl::Project project;
    project.plan = *parsed.document;
    auto compiled = mgl::compile(project.plan);
    if (!compiled.ok()) {
        out["error"] = "generation plan does not compile";
        return done(3);
    }
    project.score = *compiled.composition;
    auto created = orch::CompositionState::create(std::move(project));
    if (!created.ok()) {
        out["error"] = "state: " + created.error.code;
        return done(4);
    }
    orch::CompositionState& state = *created.state;
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    auto policy = std::make_shared<orch::RoleToolPolicy>();
    auto resolve = mcp::registryToolResolver(registry);
    policy->registryTool = [resolve](const orch::RoleToolEntry& e) { return resolve(e); };
    policy->loopLabel = "durably on the AI song session's task of the role (in memory when the role has no task)";
    auto toolNames = std::make_shared<std::map<std::string, int>>();
    auto loops = std::make_shared<int>(0);
    auto durableLoops = std::make_shared<int>(0);
    auto loopFailures = std::make_shared<std::vector<std::string>>();
    ws::WorkspaceStore* storePtr = &song.store();
    policy->runner = [storePtr, sessionId, toolNames, loops, durableLoops, loopFailures](std::string_view role, ai::ModelProvider& provider,
                                                                                         const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& offered,
                                                                                         const ai::ToolLoopOptions& opts) {
        ++*loops;
        std::vector<ai::ClientTool> tools = offered;
        for (auto& t : tools) {
            auto inner = t.handler;
            const std::string name = t.definition.name;
            t.handler = [inner, name, toolNames](const Json& in) {
                ++(*toolNames)[name];
                return inner(in);
            };
        }
        auto note = [&](const ai::ToolLoopResult& r) {
            if (!r.ok) loopFailures->push_back(std::string(role) + ": " + r.failure.code);
            return r;
        };
        auto view = orch::SessionService(*storePtr).load(sessionId);
        const orch::SessionTaskView* task = nullptr;
        if (view.ok())
            for (const auto& t : view.value().tasks)
                if (t.assignment.role == role || t.record.role == role) {
                    task = &t;
                    break;
                }
        if (!task) return note(ai::runToolLoop(provider, req, tools, opts));
        ws::DurableLoopOptions o;
        o.loop = opts;
        o.rerunSafe = [](std::string_view tool) { return tool != orch::songToolProviderName(orch::kSessionProposeTool); };
        const std::string loopId = "mg607-" + std::to_string(*loops);
        auto r = ws::runDurableToolLoop(*storePtr, task->record.id, loopId, provider, req, tools, o);
        if (!r.ok()) {
            ai::ToolLoopResult failed;
            failed.ok = false;
            failed.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, r.error().code, r.error().message);
            return note(failed);
        }
        ++*durableLoops;
        return note(r.value().result);
    };
    orch::SessionConfig cfg;
    cfg.seed = 1;
    cfg.budget.maxSteps = 16;
    cfg.budget.providerCallsPerSession = std::clamp(a.num("max-calls", 32), 0, 32);  // the AI song flow default (MG-607 follow-up)
    cfg.provider = &p;
    cfg.model = model;
    cfg.tools = policy;
    if (auto bad = orch::validateSessionConfig(cfg)) {
        out["error"] = "session config: " + *bad;
        return done(4);
    }
    orch::Coordinator coord(state, cfg);
    const auto status = coord.run();
    Json g = Json::object();
    g["status"] = orch::sessionStatusName(status);
    g["error"] = coord.error();
    g["max_calls"] = cfg.budget.providerCallsPerSession;
    g["steps"] = coord.usage().steps;
    g["provider_calls"] = coord.usage().providerCalls;
    Json usage = Json::object();
    usage["reported"] = coord.usage().tokensReported;
    usage["input_tokens"] = coord.usage().inputTokens;
    usage["output_tokens"] = coord.usage().outputTokens;
    g["usage"] = usage;
    Json roles = Json::array();
    for (const auto& r : coord.roleOrder()) roles.push(Json(r));
    g["role_order"] = roles;
    std::map<std::string, std::int64_t> perRole;
    Json toolLog = Json::array();
    for (const auto& e : coord.log().entries()) {
        if (e.event == "provider") perRole[e.role] += std::atoll(e.message.c_str());
        if (e.event == "tools") toolLog.push(Json(e.role + ": " + e.message));
    }
    Json pr = Json::object();
    for (const auto& [k, n] : perRole) pr[k] = n;
    g["per_role_calls"] = pr;
    g["tool_decisions"] = toolLog;
    Json tn = Json::object();
    std::int64_t toolCalls = 0;
    for (const auto& [k, n] : *toolNames) {
        tn[k] = n;
        toolCalls += n;
    }
    g["tool_calls_by_name"] = tn;
    g["tool_calls"] = toolCalls;
    g["tool_loops"] = *loops;
    g["tool_loops_durable"] = *durableLoops;
    Json lf = Json::array();
    for (const auto& f : *loopFailures) lf.push(Json(f));
    g["tool_loop_failures"] = lf;

    // 5. Approval of every staged proposal (the person's decision for this run), refreshed after each approval.
    std::int64_t staged = 0, approved = 0, refused = 0;
    std::map<std::string, std::int64_t> decisions;
    for (const auto& prop : coord.proposals()) {
        ++decisions[orch::mergeDecisionName(prop.decision)];
        staged += prop.decision == orch::MergeDecision::Kept && !prop.pendingId.empty() ? 1 : 0;
    }
    std::set<std::string> tried;
    Json refusals = Json::array();
    for (int guard = 0; guard < 128; ++guard) {
        std::optional<orch::SessionProposal> next;
        for (const auto& prop : coord.proposals())
            if (!prop.pendingId.empty() && !tried.count(prop.pendingId) &&
                (prop.status == orch::ProposalStatus::Staged || prop.status == orch::ProposalStatus::Restaged)) {
                next = prop;
                break;
            }
        if (!next) break;
        tried.insert(next->pendingId);
        std::string baseRev;
        for (const auto& info : state.pending())
            if (info.id == next->pendingId) baseRev = info.baseRevision;
        const auto res = state.approve({next->pendingId, baseRev, orch::kUserAuthor});
        if (res.ok()) ++approved;
        else {
            ++refused;
            refusals.push(Json(next->id + " (" + next->role + "): " + res.error.code));
        }
        coord.refresh();
    }
    Json props = Json::object();
    props["total"] = static_cast<std::int64_t>(coord.proposals().size());
    props["staged"] = staged;
    props["approved"] = approved;
    props["refused"] = refused;
    props["refusals"] = refusals;
    Json dj = Json::object();
    for (const auto& [k, n] : decisions) dj[k] = n;
    props["merge_decisions"] = dj;
    std::map<std::string, std::int64_t> statuses;
    for (const auto& prop : coord.proposals()) ++statuses[orch::proposalStatusName(prop.status)];
    Json sj = Json::object();
    for (const auto& [k, n] : statuses) sj[k] = n;
    props["final_status"] = sj;
    g["proposals"] = props;
    out["generation"] = g;

    // 6. Final song: one version of the durable workspace (the person's approved result).
    const Composition finalScore = state.current()->project.score;
    Json fj = compositionCounts(finalScore);
    auto bridge = ws::DocumentBridge::attach(song, "main");
    if (bridge.ok()) {
        auto committed = bridge.value().edit(finalScore, "MG-607 AI song: approved proposals");
        fj["committed"] = committed.ok();
        if (!committed.ok()) fj["commit_note"] = committed.error().code;
    }
    if (auto head = song.snapshot("main"); head.ok()) {
        fj["revision"] = head.value().revision.id.str();
        fj["score_hash"] = head.value().revision.scoreHash;
    }
    fj["metrics"] = metricsSummary(finalScore);
    out["final"] = fj;
    const bool ok = status != orch::SessionStatus::Failed && !cb.wire->halted;
    return done(ok ? 0 : 3);
}

}  // namespace

namespace mgrv {
int run(const QStringList& args) {
    if (args.size() < 2) {
        std::fprintf(stderr, "usage: real_validation resume|resolve|fullsong|bench|connect|aisong --key value ...\n");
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
    if (cmd == "connect") return cmdConnect(a);
    if (cmd == "aisong") return cmdAiSong(a);
    return 2;
}
}  // namespace mgrv
