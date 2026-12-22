// MG-677 (R6-043) Qt-free check core.r6_audit_fields: every session audit record written from mock calls carries the
// local-model telemetry fields (provider_class, runtime, weight_format, quantisation) beside every format 2 field
// (latency_ms, stop_reason_raw, cache-creation and cache-read tokens); declared values reach `local` records only and are
// redacted; undeclared local values are `unknown`; every other class is `not_applicable`; older audits still read; and
// the content-free export (exportAudit) is sorted, deterministic and carries counts, codes and identities only.
// MOCK only: ScriptedModelProvider and an offline test double that reports kind local-compatible (no I/O); 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// Planted strings are assembled at run time so no key-like literal is committed.
std::string plantedKey() { return std::string("sk-") + "ant-" + "api03-" + "plantedAuditKey0123456789"; }
const std::string kPrompt = "PLANTED_PROMPT_TEXT_r6_audit";
const std::string kAnswer = "PLANTED_ANSWER_TEXT_r6_audit";
const std::string kToolArg = "PLANTED_TOOL_ARGUMENT_r6_audit";
const std::string kToolName = "planted_tool_name_r6";

StructuredResponse okResponse(const std::string& model, std::int64_t in, std::int64_t out, std::int64_t cw, std::int64_t cr) {
    StructuredResponse r;
    r.ok = true;
    r.text = kAnswer + " " + plantedKey();
    r.toolCalls.push_back({"call_1", kToolName, Json(JsonObject{{"arg", Json(kToolArg)}})});
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage.inputTokens = in;
    r.usage.outputTokens = out;
    r.usage.cacheCreationInputTokens = cw;
    r.usage.cacheReadInputTokens = cr;
    r.usage.reported = true;
    r.model = model;
    r.requestId = "req_" + plantedKey();
    return r;
}

StructuredRequest request(const std::string& model) {
    StructuredRequest q;
    q.model = model;
    q.maxTokens = 256;
    q.system = "system " + kPrompt;
    q.turns.push_back({"user", kPrompt + " " + plantedKey()});
    ToolDefinition t;
    t.name = kToolName;
    t.description = "planted";
    t.inputSchema = Json(JsonObject{{"type", Json("object")}, {"properties", Json::object()}, {"additionalProperties", Json(false)}});
    q.tools.push_back(t);
    return q;
}

// Offline double reporting a provider kind; isMock as given. It never opens a connection or touches a file.
class KindDouble : public ModelProvider {
public:
    KindDouble(std::string name, ProviderKind kind, bool remote, bool mock) : name_(std::move(name)), kind_(kind), remote_(remote), mock_(mock) {}
    std::string name() const override { return name_; }
    bool isMock() const override { return mock_; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = kind_;
        c.remote = remote_;
        c.toolUse = true;
        c.structuredOutput = true;
        c.systemPrompt = true;
        c.maxOutputTokens = 1024;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        auto r = okResponse(req.model, 10, 5, 0, 0);
        r.providerName = name_;
        r.providerKind = kind_;
        r.isMock = mock_;
        return r;
    }

private:
    std::string name_;
    ProviderKind kind_;
    bool remote_, mock_;
};

ProviderCapabilities mockCaps() {
    ProviderCapabilities c;
    c.kind = ProviderKind::Mock;
    c.toolUse = true;
    c.structuredOutput = true;
    c.systemPrompt = true;
    c.maxOutputTokens = 1024;
    return c;
}

SessionAudit recordMock(bool transcript, int calls) {
    SessionAudit a;
    a.sessionId = "r6-audit-fields";
    a.localModel = {"llama.cpp", "gguf", "Q4_K_M"};  // set, but must not reach mock records
    std::vector<StructuredResponse> script = {okResponse("mock-model", 100, 40, 7, 30)};
    StructuredResponse fail;
    fail.ok = false;
    fail.failure = makeFailure(FailureKind::RateLimited, "provider.rate_limited", "planted failure " + kAnswer, 429);
    fail.model = "mock-model";
    script.push_back(fail);
    ScriptedModelProvider mock("scripted-mock", mockCaps(), script);
    RecordingProvider rec(mock, a, transcript, PrivacyPolicy{});
    for (int i = 0; i < calls; ++i) rec.send(request("mock-model"));
    return a;
}

std::set<std::string> keysOf(const Json& o) {
    std::set<std::string> k;
    if (o.isObject())
        for (const auto& [name, v] : o.asObject()) k.insert(name);
    return k;
}

bool hasPlanted(const std::string& s) {
    return s.find(kPrompt) != std::string::npos || s.find(kAnswer) != std::string::npos || s.find(kToolArg) != std::string::npos ||
           s.find(kToolName) != std::string::npos || s.find("plantedAuditKey") != std::string::npos || s.find("sk-ant") != std::string::npos;
}

void checkUs1() {
    // US1-1: mock records carry provider_class mock, telemetry not_applicable and every format 2 field.
    SessionAudit a = recordMock(false, 2);
    check(a.records.size() == 2, "two mock records");
    const Json j = auditToJson(a);
    std::set<std::string> declared;
    for (const char* f : kAuditRecordFields) declared.insert(f);
    for (const char* f : {"provider_class", "runtime", "weight_format", "quantisation"}) check(declared.count(f) == 1, std::string("kAuditRecordFields has ") + f);
    std::set<std::string> optional;
    for (const char* f : kAuditRecordOptionalFields) optional.insert(f);
    for (const auto& r : j["records"].asArray()) {
        for (const auto& f : declared) check(r.contains(f), "record field present: " + f);
        for (const auto& k : keysOf(r)) check(declared.count(k) || optional.count(k), "no undeclared record field: " + k);
        check(r["provider_class"].asString() == "mock", "mock record class mock");
        for (const char* f : {"runtime", "weight_format", "quantisation"}) check(r[f].asString() == kTelemetryNotApplicable, std::string("mock record ") + f + " not_applicable");
        check(r["latency_ms"].isNumber(), "format 2 latency_ms kept");
        check(r["usage"].contains("cache_creation") && r["usage"].contains("cache_read"), "cache token fields kept");
    }
    check(j["records"].asArray()[0]["stop_reason_raw"].asString() == "end_turn", "raw stop reason kept");
    check(j["records"].asArray()[0]["usage"]["cache_read"].asInt() == 30, "cache_read value kept");
    check(j["version"].asInt() == 2, "audit format version stays 2");

    // Round trip keeps the four fields.
    auto back = auditFromJson(j);
    check(back.ok(), "round trip reads");
    if (back.ok()) check(auditToJson(back.value()) == j, "round trip is identical");

    // US1-2 and US1-3: local double, declared and undeclared.
    {
        SessionAudit d;
        d.localModel = {"llama.cpp", "gguf", "Q4_K_M"};
        KindDouble local("lmstudio-local", ProviderKind::LocalCompatible, false, false);
        RecordingProvider rec(local, d, false, PrivacyPolicy{});
        rec.send(request("qwen/qwen3.8-27b"));
        const auto& r = d.records.at(0);
        check(r.providerClass == "local", "declared local class local");
        check(r.runtime == "llama.cpp" && r.weightFormat == "gguf" && r.quantisation == "Q4_K_M", "declared values stored exactly");
        const Json rj = auditToJson(d)["records"].asArray()[0];
        check(rj["runtime"].asString() == "llama.cpp" && rj["weight_format"].asString() == "gguf" && rj["quantisation"].asString() == "Q4_K_M",
              "declared values written");
    }
    {
        SessionAudit u;
        KindDouble local("lmstudio-local", ProviderKind::LocalCompatible, false, false);
        RecordingProvider rec(local, u, false, PrivacyPolicy{});
        rec.send(request("qwen/qwen3.8-27b"));
        const auto& r = u.records.at(0);
        check(r.runtime == kTelemetryUnknown && r.weightFormat == kTelemetryUnknown && r.quantisation == kTelemetryUnknown, "undeclared local unknown");
        SessionAudit p;
        p.localModel = {"mlx", "", ""};
        RecordingProvider rec2(local, p, false, PrivacyPolicy{});
        rec2.send(request("m"));
        check(p.records.at(0).runtime == "mlx" && p.records.at(0).weightFormat == kTelemetryUnknown, "partly declared: undeclared parts unknown");
    }
    // US1-4: an older audit without the fields.
    {
        Json old = auditToJson(recordMock(false, 1));
        Json rec = old["records"].asArray()[0];
        for (const char* f : {"provider_class", "runtime", "weight_format", "quantisation"}) rec.mutObject().erase(f);
        old["records"] = Json(JsonArray{rec});
        auto r = auditFromJson(old);
        check(r.ok(), "older audit reads");
        if (r.ok()) {
            const auto& x = r.value().records.at(0);
            check(x.providerClass == "mock", "older audit class derived (mock)");
            check(x.runtime == kTelemetryUnknown && x.weightFormat == kTelemetryUnknown && x.quantisation == kTelemetryUnknown, "older audit telemetry unknown");
            check(r.value().version == 2, "older audit version 2");
        }
        Json oldLocal = old;
        Json rl = oldLocal["records"].asArray()[0];
        rl["mock"] = Json(false);
        rl["provider_kind"] = Json("local-compatible");
        rl["provider"] = Json("lmstudio");
        oldLocal["records"] = Json(JsonArray{rl});
        auto r2 = auditFromJson(oldLocal);
        check(r2.ok() && r2.value().records.at(0).providerClass == "local", "older local-compatible reads as local");
    }
    // US1-5: declared values with secrets and paths are redacted and capped.
    {
        SessionAudit d;
        d.localModel = {"runtime " + plantedKey(), "D:/private-models/someone/x.gguf", std::string(200, 'Q')};
        KindDouble local("lmstudio-local", ProviderKind::LocalCompatible, false, false);
        RecordingProvider rec(local, d, false, PrivacyPolicy{});
        rec.send(request("m"));
        const auto& r = d.records.at(0);
        check(r.runtime.find("plantedAuditKey") == std::string::npos && r.runtime.find("[secret]") != std::string::npos, "declared secret redacted");
        check(r.weightFormat.find("someone") == std::string::npos && r.weightFormat.find("[path]") != std::string::npos, "declared path redacted");
        check(r.quantisation.size() <= kTelemetryMaxChars, "declared value capped");
    }
    // US1-6: replay, cloud and offline classes are not_applicable even with a declaration.
    {
        struct Case {
            std::string name;
            ProviderKind kind;
            bool remote, mock;
            std::string cls;
        };
        for (const auto& c : std::vector<Case>{{"replay:scripted-mock", ProviderKind::Mock, false, true, "replay"},
                                               {"claude", ProviderKind::Claude, true, false, "cloud"},
                                               {"compatible-remote", ProviderKind::LocalCompatible, true, false, "cloud"},
                                               {"offline", ProviderKind::Offline, false, false, "offline"}}) {
            SessionAudit d;
            d.localModel = {"llama.cpp", "gguf", "Q4_K_M"};
            KindDouble p(c.name, c.kind, c.remote, c.mock);
            RecordingProvider rec(p, d, false, PrivacyPolicy{});
            rec.send(request("m"));
            const auto& r = d.records.at(0);
            check(r.providerClass == c.cls, c.name + " class " + c.cls);
            check(r.runtime == kTelemetryNotApplicable && r.weightFormat == kTelemetryNotApplicable && r.quantisation == kTelemetryNotApplicable,
                  c.name + " telemetry not_applicable");
        }
        // A real replay of a recorded transcript is classed replay.
        SessionAudit src = recordMock(true, 1);
        ReplayProvider replay(src);
        SessionAudit d;
        RecordingProvider rec(replay, d, false, PrivacyPolicy{});
        rec.send(request("mock-model"));
        check(d.records.at(0).providerClass == "replay", "ReplayProvider records class replay");
    }
}

void checkExport() {
    SessionAudit a = recordMock(true, 3);  // with a transcript holding planted content: never exported
    for (auto& r : a.records) r.latencyMs = 10 * r.seq;
    a.records[2].latencyMs.reset();  // unknown latency
    // a cloud record (unpriced and priced) and a local one
    {
        KindDouble cloud("claude", ProviderKind::Claude, true, false);
        RecordingProvider rec(cloud, a, false, PrivacyPolicy{});
        rec.send(request("claude-model-fixture"));
        a.localModel = {"llama.cpp", "gguf", "Q4_K_M"};
        KindDouble local("lmstudio-local", ProviderKind::LocalCompatible, false, false);
        RecordingProvider rec2(local, a, false, PrivacyPolicy{});
        rec2.send(request("qwen/qwen3.8-27b"));
        // One wrapper per provider numbers its own calls; a merged session audit numbers them once.
        for (std::size_t i = 0; i < a.records.size(); ++i) a.records[i].seq = static_cast<int>(i) + 1;
        a.records[3].latencyMs = 40;
        a.records[4].latencyMs = 50;
    }
    const AuditExport e1 = exportAudit(a, PriceTable{});
    const AuditExport e2 = exportAudit(a, PriceTable{});
    check(e1.jsonl == e2.jsonl && e1.calls == e2.calls && e1.summary == e2.summary, "export deterministic");
    check(!hasPlanted(e1.jsonl), "export jsonl holds no planted content");
    check(!hasPlanted(e1.calls.dump()) && !hasPlanted(e1.summary.dump()), "export objects hold no planted content");
    for (const auto& r : a.records) {
        check(e1.jsonl.find(r.requestHash) == std::string::npos, "no request hash exported");
        if (!r.responseHash.empty()) check(e1.jsonl.find(r.responseHash) == std::string::npos, "no response hash exported");
    }
    const std::set<std::string> callKeys = {"seq", "provider", "class", "model", "pinned_model", "runtime", "weight_format", "quantisation", "stop_reason",
                                            "stop_reason_raw", "failure_code", "failure_kind", "tokens", "usd", "millis", "tool_count",
                                            // MG-2646 and MG-2647 part 1
                                            "effort_sent", "requested_model", "served_matches_requested", "capability_fingerprint",
                                            "app_version", "selection", "pin_held", "unavailable"};
    const std::set<std::string> tokenKeys = {"input", "output", "cache_creation", "cache_read", "reasoning", "reported"};
    const std::set<std::string> sumKeys = {"configuration", "calls", "failures", "tokens", "usd", "usd_unknown_calls", "millis_total",
                                           "millis_known_calls", "stop_reasons", "effort_sent", "served_mismatch_calls"};  // + MG-2646
    check(e1.calls.size() == 5, "five call objects");
    std::int64_t prev = 0;
    for (const auto& c : e1.calls.asArray()) {
        check(keysOf(c) == callKeys, "call keys exact");
        check(keysOf(c["tokens"]) == tokenKeys, "call token keys exact");
        check(c["seq"].asInt() > prev, "calls sorted by seq");
        prev = c["seq"].asInt();
    }
    const auto& calls = e1.calls.asArray();
    check(calls[0]["class"].asString() == "mock" && calls[0]["usd"].isNumber() && calls[0]["usd"].asDouble() == 0.0, "mock usd 0");
    check(calls[0]["millis"].asInt() == 10, "millis from latency");
    check(calls[2]["millis"].isNull(), "unknown latency exported as null");
    check(calls[1]["failure_code"].asString() == "provider.rate_limited", "failure code exported");
    check(calls[0]["tool_count"].asInt() == 1, "tool count exported");
    check(calls[0]["tokens"]["cache_read"].asInt() == 30 && calls[0]["tokens"]["cache_creation"].asInt() == 7, "cache tokens exported");
    check(calls[3]["class"].asString() == "cloud" && calls[3]["usd"].isNull(), "unpriced cloud usd null");
    check(calls[4]["class"].asString() == "local" && calls[4]["quantisation"].asString() == "Q4_K_M", "local quantisation exported");

    // Summary: one per configuration, sorted by the configuration's canonical JSON.
    check(e1.summary.size() == 3, "three configurations");
    std::string prevKey;
    for (const auto& s : e1.summary.asArray()) {
        check(keysOf(s) == sumKeys, "summary keys exact");
        const std::string k = s["configuration"].dump();
        check(prevKey.empty() || prevKey < k, "summary sorted by configuration");
        prevKey = k;
    }
    for (const auto& s : e1.summary.asArray()) {
        if (s["configuration"]["class"].asString() != "mock") continue;
        check(s["calls"].asInt() == 3 && s["failures"].asInt() == 2, "mock summary counts");
        check(s["millis_total"].asInt() == 30 && s["millis_known_calls"].asInt() == 2, "unknown latency excluded from millis total");
        check(s["usd"].isNumber() && s["usd_unknown_calls"].asInt() == 0, "mock summary usd known");
        check(s["stop_reasons"].isObject() && !s["stop_reasons"].asObject().empty(), "stop reason counts");
    }
    for (const auto& s : e1.summary.asArray())
        if (s["configuration"]["class"].asString() == "cloud") check(s["usd"].isNull() && s["usd_unknown_calls"].asInt() == 1, "cloud summary usd unknown");

    // JSON lines: calls then summaries, canonical, newline-terminated.
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos < e1.jsonl.size()) {
        auto nl = e1.jsonl.find('\n', pos);
        check(nl != std::string::npos, "every line ends with a newline");
        if (nl == std::string::npos) break;
        lines.push_back(e1.jsonl.substr(pos, nl - pos));
        pos = nl + 1;
    }
    check(lines.size() == 8, "8 lines (5 calls, 3 summaries)");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        auto j = Json::parse(lines[i]);
        check(j.ok(), "line parses");
        if (!j.ok()) continue;
        check(j.value().dump() == lines[i], "line is canonical JSON");
        check(j.value()["line"].asString() == (i < 5 ? "call" : "summary"), "calls then summaries");
    }

    // Priced: the user-priced estimate.
    PriceTable prices;
    ModelPrice mp;
    mp.model = "claude-model-fixture";
    mp.inputPerMTok = 1.0;
    mp.outputPerMTok = 2.0;
    prices.set(mp);
    const AuditExport ep = exportAudit(a, prices);
    const Json& pc = ep.calls.asArray()[3];
    check(pc["usd"].isNumber() && pc["usd"].asDouble() > 0.0, "priced cloud usd estimate");

    // Empty audit: empty file and lists.
    const AuditExport ee = exportAudit(SessionAudit{}, PriceTable{});
    check(ee.jsonl.empty() && ee.calls.size() == 0 && ee.summary.size() == 0, "empty audit exports nothing");
}

}  // namespace

MG_TEST_MAIN(r6_audit_fields_check) {
    checkUs1();
    checkExport();
    if (failures) {
        std::printf("r6_audit_fields_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_audit_fields_check: OK\n");
    return 0;
}
