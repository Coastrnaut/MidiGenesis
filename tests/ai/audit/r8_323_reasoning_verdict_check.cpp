// MG-2596 (extends MG-625) Qt-free check, backlog.r8_323.ac01: the session audit record says whether the local runtime
// followed the reasoning setting it was handed (effort_accepted: honoured | ignored | unknown), from the reply's own
// reasoning report only. Calls without a setting, Claude-kind and mock calls carry no verdict. A planted in-memory local
// provider stands in for the server: no network, no key, no real model; not evidence of any real run.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/audit.h"

namespace {
using namespace mg::ai;
using mg::Json;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// What the planted server reports for the next call.
struct Report {
    bool ok = true;
    bool reasoningReported = false;
    std::int64_t reasoningTokens = 0;
};

struct PlantedServer : ModelProvider {
    ProviderKind kind = ProviderKind::LocalCompatible;
    bool mock = false;
    Report next;
    bool handOver = true;  // false: the transport refused the setting before sending (nothing handed over)
    int sends = 0;
    std::string name() const override { return "planted-local"; }
    bool isMock() const override { return mock; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = kind;
        c.systemPrompt = true;
        c.maxOutputTokens = 256;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        ++sends;
        StructuredResponse r;
        r.ok = next.ok;
        r.providerName = name();
        r.providerKind = kind;
        r.isMock = mock;
        r.model = req.model;
        r.text = next.ok ? "answer" : "";
        r.stopReason = next.ok ? StopReason::EndTurn : StopReason::None;
        if (!next.ok) r.failure = makeFailure(FailureKind::ServerError, "http.500", "planted server error", 500);
        r.usage.reported = next.ok;
        r.usage.inputTokens = 10;
        r.usage.outputTokens = 20;
        r.usage.reasoningReported = next.reasoningReported;
        r.usage.reasoningTokens = next.reasoningTokens;
        r.sentEffort = handOver ? req.reasoning : std::string();  // the planted transport hands the setting over, as the local adapter does (MG-2620)
        return r;
    }
};

struct Call {
    const char* label;
    std::string reasoning;
    Report report;
    std::string expect;  // "" = no field
};

std::string verdictOf(const Json& record) { return record["effort_accepted"].isString() ? record["effort_accepted"].asString() : std::string(); }

}  // namespace

MG_TEST_MAIN(r8_323_reasoning_verdict_check) {
    const std::vector<Call> calls = {
        {"off, 0 reasoning tokens reported", "off", {true, true, 0}, "honoured"},
        {"off, reasoning tokens reported", "off", {true, true, 412}, "ignored"},
        {"off, no breakdown", "off", {true, false, 0}, "unknown"},
        {"high, reasoning tokens reported", "high", {true, true, 900}, "honoured"},
        {"high, 0 reasoning tokens", "high", {true, true, 0}, "unknown"},
        {"low, failed after handover", "low", {false, false, 0}, "unknown"},
        {"no setting", "", {true, true, 50}, ""},
    };
    SessionAudit audit;
    PlantedServer server;
    {
        RecordingProvider rec(server, audit, false, PrivacyPolicy{});
        for (const auto& c : calls) {
            server.next = c.report;
            StructuredRequest q;
            q.model = "planted-local-model";
            q.system = "planted system";
            q.turns.push_back({"user", "planted turn", {}, {}});
            q.maxTokens = 64;
            q.reasoning = c.reasoning;
            (void)rec.send(q);
        }
    }
    const Json written = auditToJson(audit);
    const auto& records = written["records"].asArray();
    check(records.size() == calls.size(), "one record per call");
    int matched = 0;
    for (std::size_t i = 0; i < calls.size() && i < records.size(); ++i) {
        const std::string got = verdictOf(records[i]);
        const bool ok = got == calls[i].expect && (calls[i].expect.empty() ? !records[i].contains("effort_accepted") : true);
        check(ok, std::string(calls[i].label) + ": expected '" + calls[i].expect + "', got '" + got + "'");
        if (ok && !calls[i].expect.empty()) ++matched;
        std::printf("%s: %s\n", calls[i].label, got.empty() ? "(no verdict)" : got.c_str());
    }
    std::printf("verdict records: %d of 6 as expected\n", matched);
    // Round trip: the verdicts read back; an older record without the field reads as no verdict.
    auto back = auditFromJson(written);
    check(back.ok(), "audit reads back");
    if (back.ok())
        for (std::size_t i = 0; i < calls.size() && i < back.value().records.size(); ++i)
            check(back.value().records[i].effortAccepted == calls[i].expect, std::string("round trip: ") + calls[i].label);
    {
        Json old = written;
        Json first = written["records"].asArray()[0];
        first.mutObject().erase("effort_accepted");
        Json arr = Json::array();
        arr.push(first);
        old["records"] = arr;
        auto o = auditFromJson(old);
        check(o.ok() && o.value().records.size() == 1 && o.value().records[0].effortAccepted.empty(), "older record: no verdict");
    }
    // Claude-kind and mock calls carry no verdict, even with a setting and a breakdown.
    for (const auto& [kind, mock, label] : {std::tuple{ProviderKind::Claude, false, "claude"}, std::tuple{ProviderKind::LocalCompatible, true, "mock"}}) {
        SessionAudit a;
        PlantedServer s;
        s.kind = kind;
        s.mock = mock;
        s.next = {true, true, 0};
        RecordingProvider rec(s, a, false, PrivacyPolicy{});
        StructuredRequest q;
        q.model = "planted-model";
        q.system = "planted system";
        q.turns.push_back({"user", "planted turn", {}, {}});
        q.maxTokens = 64;
        q.reasoning = "off";
        (void)rec.send(q);
        const Json j = auditToJson(a);
        check(j["records"].asArray().size() == 1 && !j["records"].asArray()[0].contains("effort_accepted"),
              std::string(label) + " call: no verdict");
    }
    // Refused before sending: the request asks for "off" but the transport hands no setting over, so no verdict.
    {
        SessionAudit a;
        PlantedServer s;
        s.handOver = false;
        s.next = {true, true, 0};
        RecordingProvider rec(s, a, false, PrivacyPolicy{});
        StructuredRequest q;
        q.model = "planted-local-model";
        q.system = "planted system";
        q.turns.push_back({"user", "planted turn", {}, {}});
        q.maxTokens = 64;
        q.reasoning = "off";
        (void)rec.send(q);
        const Json j = auditToJson(a);
        check(j["records"].asArray().size() == 1 && !j["records"].asArray()[0].contains("effort_accepted"),
              "refused before sending: no verdict");
    }
    check(server.sends == static_cast<int>(calls.size()), "exactly one send per call (no extra request)");
    // Planted fault: the MG-625 behaviour reverted, so the record of a call that sent "off" carries no verdict.
    {
        SessionAudit reverted = audit;
        reverted.records[0].effortAccepted.clear();
        const std::string got = verdictOf(auditToJson(reverted)["records"].asArray()[0]);
        const bool caught = got != calls[0].expect;
        check(caught, "planted reverted record differs from the expectation");
        std::printf("planted fault (verdict dropped from a call that sent off): %s\n", caught ? "caught" : "MISSED");
    }
    if (failures) return 1;
    std::printf("r8_323_reasoning_verdict_check: OK\n");
    return 0;
}
