// MG-656 (R6-032) Qt-free check core.r6_mock_provider: the fault-injection decorator over the scripted mock provider.
// Each fault class on a fixed schedule over authored replies (tests/r6/mock_llm), the provider error, latency and cost
// records, byte-identical record exports, no resend of an uncertain delivery, no real waits, mock labels on every
// response, record and audit record (with planted unlabelled negatives), schedule refusals and the provider factory.
// Authored replies only; no provider, no network.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/fault_injection_provider.h"
#include "midigenesis/orchestration/full_song_workflow.h"

namespace {
using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

Json loadJson(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j.ok()) {
        std::printf("FAIL cannot parse %s\n", p.string().c_str());
        ++failures;
        return Json::object();
    }
    return j.value();
}

ProviderCapabilities scriptedCaps() {
    ProviderCapabilities c;
    c.kind = ProviderKind::Claude;  // deliberately not Mock: the decorator must still report kind mock
    c.remote = true;
    c.requiresConsent = true;
    c.requiresCredential = true;
    c.toolUse = true;
    c.systemPrompt = true;
    c.maxOutputTokens = 4096;
    return c;
}

StructuredRequest request(int i) {
    StructuredRequest r;
    r.model = "dry-run-model";
    r.system = "compose";
    r.turns = {{"user", "request " + std::to_string(i)}};
    r.maxTokens = 512;
    return r;
}

std::unique_ptr<FaultInjectionProvider> build(const std::vector<StructuredResponse>& replies, const FaultSchedule& s) {
    return std::make_unique<FaultInjectionProvider>(std::make_unique<ScriptedModelProvider>("t4-dry-run", scriptedCaps(), replies), s);
}

std::string authoredText(int call) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "authored reply %02d: TEMPO 96; KEY D minor", call);
    return buf;
}

void expectFailure(const StructuredResponse& r, FailureKind k, const std::string& code, int status, const std::string& what) {
    check(!r.ok, what + ": not ok");
    check(r.failure.kind == k, what + ": failure kind " + failureKindName(r.failure.kind));
    check(r.failure.code == code, what + ": failure code " + r.failure.code);
    check(r.failure.httpStatus == status, what + ": http status " + std::to_string(r.failure.httpStatus));
    check(r.text.empty() && r.toolCalls.empty(), what + ": no partial output");
}

void expectLabelled(const StructuredResponse& r, const std::string& what) {
    check(r.isMock, what + ": isMock");
    check(r.providerKind == ProviderKind::Mock, what + ": provider kind mock");
    check(r.providerName == "t4-dry-run", what + ": provider name");
    check(mockLabelViolations(r).empty(), what + ": no label violations");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mock_provider_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mock_provider_check <tests/r6/mock_llm>\n");
        return 2;
    }
    const fs::path dir(argv[1]);
    auto repliesR = authoredRepliesFromJson(loadJson(dir / "replies.json"));
    check(repliesR.ok(), "authored replies load");
    if (!repliesR.ok()) return 1;
    const auto replies = repliesR.value();
    check(replies.size() == 11, "11 authored replies");
    auto schedR = faultScheduleFromJson(loadJson(dir / "schedule_all_classes.json"));
    check(schedR.ok(), "all-classes schedule loads");
    if (!schedR.ok()) {
        std::printf("schedule error %s: %s\n", schedR.error().code.c_str(), schedR.error().message.c_str());
        return 1;
    }
    const auto sched = schedR.value();

    // ---- US1-AS1 / SC-001: each fault class on a fixed schedule; unscheduled calls return their authored reply ----
    std::string firstExport;
    {
        const auto t0 = std::chrono::steady_clock::now();
        auto p = build(replies, sched);
        std::vector<StructuredResponse> out;
        for (int i = 1; i <= 11; ++i) out.push_back(p->send(request(i)));
        const auto wallMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();

        expectFailure(out[0], FailureKind::Refusal, "mock.refusal", 0, "refusal");
        check(out[0].stopReason == StopReason::Refusal, "refusal: stop reason refusal");
        check(out[1].ok && out[1].text == "{\"tempo\": 96, \"key\": " && out[1].toolCalls.empty(), "malformed_output: ok with declared text");
        expectFailure(out[2], FailureKind::MalformedResponse, "stream.incomplete", 0, "truncated_stream");
        expectFailure(out[3], FailureKind::Timeout, "provider.timeout", 0, "timeout");
        expectFailure(out[4], FailureKind::RateLimited, "http.429", 429, "rate_limited");
        check(out[4].failure.retryAfterMs == 2000 && out[4].failure.retryable, "rate_limited: retry-after 2000, retryable");
        check(out[5].ok && out[5].text == authoredText(6) && out[5].toolCalls.size() == 1 && out[5].toolCalls[0].name == "score_summary",
              "call 6 (unscheduled): authored reply with its tool call");
        expectFailure(out[6], FailureKind::ServerError, "http.503", 503, "server_error");
        expectFailure(out[7], FailureKind::Network, "mock.uncertain_delivery", 0, "uncertain_delivery");
        check(!out[7].failure.retryable, "uncertain_delivery: not retryable");
        check(out[8].ok && out[8].text == authoredText(9), "latency: authored reply");
        check(out[9].ok && out[9].text == authoredText(10) && out[9].usage.reported && out[9].usage.inputTokens == 120 &&
                  out[9].usage.outputTokens == 80,
              "usage: authored reply with declared usage");
        check(out[10].ok && out[10].text == authoredText(11), "call 11 (unscheduled): authored reply");
        for (int i = 0; i < 11; ++i) std::printf("call %2d: %s\n", i + 1, out[static_cast<std::size_t>(i)].ok ? "ok" : describeFailure(out[static_cast<std::size_t>(i)].failure).c_str());

        // ---- US2-AS1: every response labelled mock; the provider is a mock with mock capabilities ----
        for (int i = 0; i < 11; ++i) expectLabelled(out[static_cast<std::size_t>(i)], "call " + std::to_string(i + 1));
        check(p->isMock(), "isMock()");
        const auto caps = p->capabilities();
        check(caps.kind == ProviderKind::Mock && !caps.remote && !caps.requiresConsent && !caps.requiresCredential, "capabilities: mock, local, no consent/credential");

        // ---- US1-AS2 / FR-005 / FR-009: records ----
        const auto& recs = p->records();
        check(recs.size() == 11, "11 records");
        const FaultClass expectClass[11] = {FaultClass::Refusal, FaultClass::MalformedOutput, FaultClass::TruncatedStream, FaultClass::Timeout,
                                            FaultClass::RateLimited, FaultClass::None, FaultClass::ServerError, FaultClass::UncertainDelivery,
                                            FaultClass::Latency, FaultClass::Usage, FaultClass::None};
        for (std::size_t i = 0; i < recs.size() && i < 11; ++i) {
            check(recs[i].call == static_cast<int>(i) + 1, "record call number " + std::to_string(i + 1));
            check(recs[i].fault == expectClass[i], "record fault class " + std::to_string(i + 1) + " " + faultClassName(recs[i].fault));
        }
        if (recs.size() == 11) {
            check(recs[3].latencyMs == 30000 && recs[6].latencyMs == 250 && recs[8].latencyMs == 60000 && recs[0].latencyMs == 0, "simulated latencies recorded");
            check(recs[4].httpStatus == 429 && recs[6].httpStatus == 503, "statuses recorded");
            check(recs[9].usage.inputTokens == 120 && recs[9].usage.outputTokens == 80 && recs[9].usage.reported, "usage recorded");
            check(recs[0].delivery == DeliveryOutcome::Failed && recs[1].delivery == DeliveryOutcome::Delivered &&
                      recs[7].delivery == DeliveryOutcome::Uncertain && recs[10].delivery == DeliveryOutcome::Delivered,
                  "delivery outcomes");
            check(recs[0].failureCode == "mock.refusal" && recs[0].failureKind == FailureKind::Refusal && recs[5].failureCode.empty(), "record failure codes");
        }
        check(p->notReached() == std::vector<int>{40}, "call 40 not reached");
        const Json ex = faultRecordsToJson(*p);
        firstExport = ex.dump();
        check(ex["format"].asString() == kFaultRecordsFormat && ex["label"].asString() == "mock" && ex["cost_usd"].asInt(-1) == 0, "export header");
        check(ex["schedule_id"].asString() == "all-classes" && ex["provider"].asString() == "t4-dry-run", "export identity");
        check(ex["records"].size() == 11 && ex["not_reached"].size() == 1 && ex["not_reached"].asArray()[0].asInt() == 40, "export records and not_reached");
        bool allZero = true;
        for (const auto& r : ex["records"].asArray()) allZero = allZero && r["cost_usd"].isNumber() && r["cost_usd"].asDouble(1) == 0.0 && r["label"].asString() == "mock";
        check(allZero, "every record cost 0 USD and label mock");
        check(ex["records"].asArray()[7]["delivery"].asString() == "uncertain", "export: uncertain delivery");
        check(ex["records"].asArray()[4]["failure_kind"].asString() == "rate_limited" && ex["records"].asArray()[5]["fault"].asString() == "none",
              "export: kinds and none");
        check(mockLabelViolations(ex).empty(), "export: no label violations");
        check(firstExport.find("request 1") == std::string::npos && firstExport.find("authored reply") == std::string::npos, "export: no prompt or answer text");

        // ---- US1-AS3 / FR-007: no resend; one inner send per counted call ----
        check(p->inner().calls() == 11 && p->counted() == 11, "one inner send per counted call (no resend)");

        // ---- US1-AS4 / SC-004: no real waits ----
        std::printf("wall time for 90250 ms of simulated latency: %lld ms\n", static_cast<long long>(wallMs));
        check(wallMs < 1000, "no real waits (< 1 s)");
    }

    // ---- US1-AS2 / SC-003 / FR-006: byte-identical on a second run ----
    {
        auto p = build(replies, sched);
        for (int i = 1; i <= 11; ++i) p->send(request(i));
        check(faultRecordsToJson(*p).dump() == firstExport, "second run byte-identical export");
    }

    // ---- edge cases: invalid and cancelled requests are not counted calls ----
    {
        auto p = build(replies, sched);
        StructuredRequest bad = request(0);
        bad.turns.clear();
        auto r = p->send(bad);
        check(!r.ok && r.failure.kind == FailureKind::InvalidRequest, "invalid request refused as invalid");
        expectLabelled(r, "invalid request");
        check(p->counted() == 0 && p->records().empty() && p->inner().calls() == 0, "invalid request: not counted, no record, no reply consumed");
        auto first = p->send(request(1));
        check(!first.ok && first.failure.kind == FailureKind::Refusal, "after an invalid request, call 1 still gets the call-1 fault");
        p->cancel();
        auto c = p->send(request(2));
        check(!c.ok && c.failure.kind == FailureKind::Cancelled, "cancelled request fails as cancelled");
        expectLabelled(c, "cancelled request");
        check(p->counted() == 1 && p->records().size() == 1 && p->inner().calls() == 1, "cancelled: not counted, no fault consumed");
    }

    // ---- server_error status mapping follows the existing HTTP mapping ----
    {
        for (auto [status, kind] : {std::pair{500, FailureKind::ServerError}, std::pair{504, FailureKind::Timeout}, std::pair{529, FailureKind::Overloaded}}) {
            FaultSchedule s;
            s.id = "5xx";
            FaultEntry e;
            e.call = 1;
            e.fault = FaultClass::ServerError;
            e.httpStatus = status;
            s.entries.push_back(e);
            auto p = build(replies, s);
            auto r = p->send(request(1));
            expectFailure(r, kind, "http." + std::to_string(status), status, "server_error " + std::to_string(status));
        }
        auto d = parseFaultSchedule(R"({"format":"mg.fault_schedule","version":1,"id":"d","faults":[{"call":1,"fault":"server_error"},{"call":2,"fault":"rate_limited"}]})");
        check(d.ok() && d.value().entries.size() == 2 && d.value().entries[0].httpStatus == 500 && d.value().entries[1].httpStatus == 429,
              "default statuses 500 and 429");
    }

    // ---- US2-AS2: audit records through the existing RecordingProvider ----
    {
        auto p = build(replies, sched);
        SessionAudit audit;
        RecordingProvider rec(*p, audit, false, PrivacyPolicy{});
        for (int i = 1; i <= 11; ++i) rec.send(request(i));
        check(audit.records.size() == 11, "11 audit records");
        bool all = true;
        for (const auto& a : audit.records) all = all && a.mock && a.providerKind == "mock";
        check(all, "every audit record mock and kind mock");
        check(mockLabelViolations(audit).empty(), "audit: no label violations");

        // ---- US2-AS3: planted unlabelled cases are detected ----
        SessionAudit planted = audit;
        planted.records[3].mock = false;
        check(!mockLabelViolations(planted).empty(), "planted audit record mock=false detected");
        planted = audit;
        planted.records[0].providerKind = "claude";
        check(!mockLabelViolations(planted).empty(), "planted audit provider kind claude detected");
    }
    {
        auto p = build(replies, sched);
        auto r = p->send(request(1));
        StructuredResponse plantedA = r;
        plantedA.isMock = false;
        check(!mockLabelViolations(plantedA).empty(), "planted response isMock=false detected");
        StructuredResponse plantedB = r;
        plantedB.providerKind = ProviderKind::Claude;
        check(!mockLabelViolations(plantedB).empty(), "planted response kind claude detected");
        Json ex = faultRecordsToJson(*p);
        Json badLabel = ex;
        badLabel["records"].mutArray()[0]["label"] = Json("claude");
        check(!mockLabelViolations(badLabel).empty(), "planted record label detected");
        Json badCost = ex;
        badCost["records"].mutArray()[0]["cost_usd"] = Json(1.0);
        check(!mockLabelViolations(badCost).empty(), "planted record cost detected");
        Json badTop = ex;
        badTop["label"] = Json("real");
        check(!mockLabelViolations(badTop).empty(), "planted export label detected");
        Json noLabel = ex;
        noLabel.mutObject().erase("label");
        check(!mockLabelViolations(noLabel).empty(), "planted export without label detected");
    }

    // ---- US3-AS1/AS2 / SC-005: invalid schedules refused with their codes ----
    {
        const Json cases = loadJson(dir / "invalid_schedules.json");
        int n = 0;
        for (const auto& c : cases["cases"].asArray()) {
            auto r = faultScheduleFromJson(c["schedule"]);
            const std::string want = c["expect"].asString();
            check(!r.ok(), "refused: " + c["name"].asString());
            if (!r.ok()) {
                check(r.error().code == want, "code for " + c["name"].asString() + ": got " + r.error().code + " want " + want);
                check(!r.error().message.empty(), "message for " + c["name"].asString());
            }
            ++n;
        }
        check(n == 18, "18 invalid schedule cases");
        auto badText = parseFaultSchedule("{not json");
        check(!badText.ok() && badText.error().code == "fault.schedule_format", "unparsable text refused");
        auto entryNamed = faultScheduleFromJson(cases["cases"].asArray()[4]["schedule"]);
        check(!entryNamed.ok() && entryNamed.error().message.find("entry 0") != std::string::npos, "message names the entry");
    }

    // ---- US3-AS3: empty schedule = no faults, still labelled ----
    {
        auto s = faultScheduleFromJson(loadJson(dir / "schedule_empty.json"));
        check(s.ok() && s.value().entries.empty(), "empty schedule loads");
        if (s.ok()) {
            auto p = build(replies, s.value());
            bool allOk = true;
            for (int i = 1; i <= 11; ++i) {
                auto r = p->send(request(i));
                allOk = allOk && r.ok && r.text == authoredText(i);
                expectLabelled(r, "empty schedule call " + std::to_string(i));
            }
            check(allOk, "empty schedule: every call returns its authored reply");
            for (const auto& rec : p->records()) check(rec.fault == FaultClass::None && rec.delivery == DeliveryOutcome::Delivered, "empty schedule record none");
        }
    }

    // ---- FR-010: provider factory registration ----
    {
        orch::ProviderFactory f = faultInjectionProviderFactory("t4-dry-run", scriptedCaps(), replies, sched);
        auto a = f();
        auto b = f();
        check(a && b && a.get() != b.get(), "factory builds fresh providers");
        if (a && b) {
            check(a->isMock() && a->capabilities().kind == ProviderKind::Mock, "factory provider is a mock");
            auto ra = a->send(request(1));
            auto ra2 = a->send(request(2));
            auto rb = b->send(request(1));
            check(!ra.ok && ra.failure.kind == FailureKind::Refusal && rb.failure.kind == FailureKind::Refusal, "each factory provider starts at call 1");
            check(ra2.ok, "factory provider advances to call 2");
        }
        // the plain scripted provider is unchanged
        ScriptedModelProvider plain("plain", scriptedCaps(), replies);
        auto pr = plain.send(request(1));
        check(pr.ok && pr.text == authoredText(1) && pr.isMock && pr.providerKind == ProviderKind::Claude, "ScriptedModelProvider unchanged");
    }

    for (FaultClass c : {FaultClass::Refusal, FaultClass::MalformedOutput, FaultClass::TruncatedStream, FaultClass::Timeout, FaultClass::RateLimited,
                         FaultClass::ServerError, FaultClass::UncertainDelivery, FaultClass::Latency, FaultClass::Usage, FaultClass::OutputLimit})
        check(parseFaultClass(faultClassName(c)) == c, "class name round trip " + faultClassName(c));
    check(!parseFaultClass("none").has_value(), "none not schedulable");

    if (failures) {
        std::printf("r6_mock_provider_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mock_provider_check: OK\n");
    return 0;
}
