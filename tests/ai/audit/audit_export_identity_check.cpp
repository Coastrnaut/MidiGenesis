// MG-2646 (backlog.r8_373.ac01, backlog.r8_373.ac03) and MG-2647 part 1 (backlog.r8_374.ac07), extending MG-677.
// Qt-free, offline, no provider: planted audit records go through the content-free audit export (exportAudit, what
// `studio audit export` writes).
//   ac01: each call carries the effort actually sent (null when none) and the served identity; per configuration the
//         summary counts sent effort with a "none" bucket and the served-differs calls (MG-2646 AC-1, AC-2 part).
//   ac03: served versus requested model per call: requested_model always present, served_matches_requested true/false
//         (MG-2646 AC-3).
//   ac07: each call carries its fingerprint, build, selection and pin state, and names every exported field whose value
//         is unknown in `unavailable` (MG-2647 AC-7, AC-1 per call).
// Every part also checks that no planted key, private path, prompt, answer or request/response hash reaches the export,
// and that a planted export fault (effort dropped, match forced true, an unknown left out of `unavailable`) is caught.
// Specs: specs/2646-mg-2646-extends-mg-677-audit-export-sent-effort-served-identity,
//        specs/2647-mg-2647-extends-mg-677-audit-export-per-call-values-or-unavailable.
#include "mg_test_main.h"

#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/capability_fingerprint.h"

using mg::Json;
using namespace mg::ai;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

// Joined at run time so the repository scan finds no key-shaped literal (the planted value is unchanged).
const std::string kKey = std::string("sk-ant-api03-") + "PLANTEDsecretKEY0123456789abcdefghij";
const char* kPath = "C:\\Users\\planted-user\\private\\song.mid";
const char* kPrompt = "PLANTED PROMPT TEXT 2646";
const char* kRequestHash = "feedfacefeedfacefeedfacefeedfacefeedfacefeedfacefeedfacefeedface";
const std::string kFingerprint = "mg.capfp/1:" + std::string(64, 'a');

AuditRecord base(int seq) {
    AuditRecord r;
    r.seq = seq;
    r.provider = "scripted-mock";
    r.providerKind = "mock";
    r.mock = true;
    r.providerClass = "mock";
    r.runtime = kTelemetryNotApplicable;
    r.weightFormat = kTelemetryNotApplicable;
    r.quantisation = kTelemetryNotApplicable;
    r.model = "model-a";
    r.requestHash = kRequestHash;
    r.responseHash = "beefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeefbeef";
    r.stopReason = "end_turn";
    r.stopReasonRaw = "end_turn";
    r.latencyMs = 12;
    r.usage.inputTokens = 100;
    r.usage.outputTokens = 40;
    r.usage.reported = true;
    r.selection = "pinned";
    r.pinnedModel = "model-a";
    r.capabilityFingerprint = kFingerprint;
    AuditTranscript t;
    t.request = kPrompt;  // transcripts are never exported
    r.transcript = t;
    return r;
}

// Four calls in one configuration: effort high (served equal), effort high (served another model, pin not held),
// no effort, and every value unknown (answer named no model, no latency, usage, raw stop, effort, fingerprint).
SessionAudit planted() {
    SessionAudit a;
    a.appVersion = "0.9.0-test";
    a.records.push_back(base(1));
    a.records[0].effortSent = "high";
    a.records.push_back(base(2));
    a.records[1].effortSent = "high";
    a.records[1].model = "model-b";
    a.records[1].requestedModel = "model-a";
    a.records[1].pinHeld = false;
    a.records.push_back(base(3));
    AuditRecord u = base(4);
    u.modelReported = false;
    u.latencyMs.reset();
    u.usage = TokenUsage{};
    u.stopReasonRaw.clear();
    u.capabilityFingerprint = std::string("not a fingerprint ") + kKey + " " + kPath;  // planted: never copied
    u.providerClass = "local";
    u.providerKind = "local-compatible";
    u.mock = false;
    u.runtime = kTelemetryUnknown;
    u.weightFormat = kTelemetryUnknown;
    u.quantisation = kTelemetryUnknown;
    a.records.push_back(u);
    return a;
}

bool leaks(const std::string& s) {
    return s.find("PLANTEDsecret") != std::string::npos || s.find("sk-ant") != std::string::npos ||
           s.find("planted-user") != std::string::npos || s.find(kPrompt) != std::string::npos || s.find(kRequestHash) != std::string::npos ||
           s.find("beefbeefbeef") != std::string::npos;
}

std::vector<std::string> names(const Json& arr) {
    std::vector<std::string> v;
    for (const auto& x : arr.asArray()) v.push_back(x.asString());
    return v;
}

using Exporter = std::function<AuditExport(const SessionAudit&)>;
AuditExport real(const SessionAudit& a) { return exportAudit(a, PriceTable{}); }

int ac01(const Exporter& ex) {
    const AuditExport e = ex(planted());
    CHECK(!leaks(e.jsonl));
    const auto& c = e.calls.asArray();
    CHECK(c.size() == 4);
    CHECK(c[0]["effort_sent"].isString() && c[0]["effort_sent"].asString() == "high");
    CHECK(c[1]["effort_sent"].asString() == "high");
    CHECK(c[2].contains("effort_sent") && c[2]["effort_sent"].isNull());  // none sent: null, never missing or ""
    CHECK(c[1]["model"].asString() == "model-b");                         // served identity, not the label asked for
    // Grouping unchanged (MG-677): mock model-a, mock model-b (the served id) and the local call are 3 configurations.
    CHECK(e.summary.size() == 3);
    std::int64_t high = 0, none = 0, mismatch = 0;
    for (const auto& s : e.summary.asArray()) {
        CHECK(s["effort_sent"].isObject() && s["served_mismatch_calls"].isNumber());
        if (s["configuration"]["class"].asString() != "mock") continue;
        high += s["effort_sent"]["high"].asInt(0);
        none += s["effort_sent"]["none"].asInt(0);
        mismatch += s["served_mismatch_calls"].asInt();
        if (s["configuration"]["model"].asString() == "model-b") CHECK(s["served_mismatch_calls"].asInt() == 1);
    }
    CHECK(high == 2 && none == 1 && mismatch == 1);
    return 0;
}

int ac03(const Exporter& ex) {
    const AuditExport e = ex(planted());
    CHECK(!leaks(e.jsonl));
    const auto& c = e.calls.asArray();
    CHECK(c[0]["requested_model"].asString() == "model-a" && c[0]["served_matches_requested"].asBool(false));
    CHECK(c[1]["requested_model"].asString() == "model-a" && c[1]["model"].asString() == "model-b");
    CHECK(c[1]["served_matches_requested"].isBool() && !c[1]["served_matches_requested"].asBool(true));
    for (const auto& call : c) CHECK(call.contains("requested_model") && !call["requested_model"].asString().empty());
    return 0;
}

int ac07(const Exporter& ex) {
    const AuditExport e = ex(planted());
    CHECK(!leaks(e.jsonl));
    const auto& c = e.calls.asArray();
    CHECK(c[0]["capability_fingerprint"].asString() == kFingerprint);  // the whole 75-character value survives
    CHECK(c[0]["app_version"].asString() == "0.9.0-test");
    CHECK(c[0]["selection"].asString() == "pinned" && c[0]["pin_held"].asBool(false));
    CHECK(c[1]["pin_held"].isBool() && !c[1]["pin_held"].asBool(true));
    CHECK(c[0]["pin_status"].asString() == "held" && c[1]["pin_status"].asString() == "not held");  // MG-1331
    CHECK(c[3]["pin_held"].asBool(false) && c[3]["pin_status"].asString() == "not proven");  // an older record: read as written
    CHECK(names(c[0]["unavailable"]).empty());
    CHECK((names(c[2]["unavailable"]) == std::vector<std::string>{"effort_sent"}));
    CHECK(c[3]["capability_fingerprint"].asString() == "unknown");  // planted malformed value not copied
    CHECK((names(c[3]["unavailable"]) == std::vector<std::string>{"model", "millis", "usd", "tokens", "stop_reason_raw", "effort_sent",
                                                                  "runtime", "weight_format", "quantisation", "capability_fingerprint"}));
    // Every exported field of every call is a value or named unavailable.
    for (const auto& call : c) {
        std::set<std::string> un;
        for (const auto& n : names(call["unavailable"])) un.insert(n);
        for (const auto& [k, v] : call.asObject()) {
            if (k == "unavailable") continue;
            const bool unknownValue = v.isNull() || (v.isString() && v.asString() == kTelemetryUnknown);
            if (unknownValue) CHECK(un.count(k) == 1);
        }
    }
    // An audit without a build: app_version unknown and named.
    SessionAudit nob = planted();
    nob.appVersion.clear();
    const AuditExport e2 = ex(nob);
    CHECK(e2.calls.asArray()[0]["app_version"].asString() == "unknown");
    CHECK((names(e2.calls.asArray()[0]["unavailable"]) == std::vector<std::string>{"app_version"}));
    // A build string with a planted key and private path is redacted.
    SessionAudit leaky = planted();
    leaky.appVersion = std::string("0.9 ") + kKey + " " + kPath;
    CHECK(!leaks(ex(leaky).jsonl));
    // The export stays deterministic.
    CHECK(ex(planted()).jsonl == e.jsonl);
    return 0;
}

// Planted export faults, applied to the real export's call objects.
Exporter fault(const std::function<void(Json&)>& mutate) {
    return [mutate](const SessionAudit& a) {
        AuditExport e = real(a);
        Json calls = Json::array();
        for (const auto& c : e.calls.asArray()) {
            Json m = c;
            mutate(m);
            calls.push(m);
        }
        e.calls = calls;
        return e;
    };
}

// MG-5035: a call that was refused before it was sent costs 0 and is counted as not sent; one that may have gone out stays unknown.
int notSent() {
    const auto failed = [](int seq, const char* kind, const char* code, int status) {
        AuditRecord r = base(seq);
        r.mock = false;
        r.providerKind = r.providerClass = "cloud";
        r.failureKind = kind;
        r.failureCode = code;
        r.failureStatus = status;
        r.usage = TokenUsage{};
        r.responseHash.clear();
        return r;
    };
    const auto exported = [](const AuditRecord& r) {
        SessionAudit a;
        a.records = {r};
        return exportAudit(a, PriceTable{});
    };
    for (const auto& r : {failed(1, "consent_required", "consent.required", 0), failed(1, "limit_exceeded", "budget.tokens", 0), failed(1, "credential_missing", "credential.missing", 0),
                          failed(1, "cancelled", "budget.cancelled", 0), failed(1, "spend_limit", "keyring.all_keys_exhausted", 0), failed(1, "policy_refused", "cli.usage_stop", 0)}) {
        const AuditExport e = exported(r);
        const Json& c = e.calls.asArray().at(0);
        const Json& s = e.summary.asArray().at(0);
        if (c["usd"].dump() != Json(0.0).dump() || !c["not_sent"].asBool(false) || s["usd"].dump() != Json(0.0).dump() || s["usd_unknown_calls"].asInt() != 0 ||
            s["not_sent_calls"].asInt() != 1) {
            std::fprintf(stderr, "not counted as not sent: %s %s\n", r.failureCode.c_str(), c.dump().c_str());
            return 1;
        }
    }
    for (const auto& r : {failed(1, "timeout", "provider.timeout", 0), failed(1, "cancelled", "provider.cancelled", 0), failed(1, "server_error", "provider.http_500", 500),
                          failed(1, "limit_exceeded", "provider.limit", 429), failed(1, "policy_refused", "cli.ended_unknown", 0), failed(1, "a_later_kind", "x.y", 0),
                          failed(1, "", "consent.required", 0)}) {
        const AuditExport e = exported(r);
        const Json& c = e.calls.asArray().at(0);
        const Json& s = e.summary.asArray().at(0);
        if (!c["usd"].isNull() || c.contains("not_sent") || !s["usd"].isNull() || s["usd_unknown_calls"].asInt() != 1 || s.contains("not_sent_calls")) {
            std::fprintf(stderr, "may have been sent, but its cost is not unknown: %s %s\n", r.failureCode.c_str(), c.dump().c_str());
            return 1;
        }
    }
    // One group: an unsent call beside an answered one of the same model leaves the cost of the group known.
    SessionAudit both;
    both.records = {failed(1, "consent_required", "consent.required", 0), failed(2, "", "", 0)};
    both.records[1].usage.inputTokens = 1000000;
    both.records[1].usage.reported = true;
    PriceTable prices;
    ModelPrice price;
    price.model = "model-a";
    price.inputPerMTok = 2.0;
    price.outputPerMTok = 10.0;
    CHECK(prices.set(price).ok());
    const AuditExport e = exportAudit(both, prices);
    CHECK(e.summary.size() == 1);
    const Json& s = e.summary.asArray().at(0);
    CHECK(s["calls"].asInt() == 2 && s["usd"].isNumber() && s["usd"].asDouble() == 2.0 && s["usd_unknown_calls"].asInt() == 0 && s["not_sent_calls"].asInt() == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(audit_export_identity_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    try {
        if (part == "ac01") {
            if (ac01(real)) return 1;
            std::fprintf(stderr, "(planted fault: effort dropped; one CHECK failure is expected)\n");
            CHECK(ac01(fault([](Json& c) { c["effort_sent"] = Json(); })) != 0);
        } else if (part == "ac03") {
            if (ac03(real)) return 1;
            std::fprintf(stderr, "(planted fault: served-equals-requested forced; one CHECK failure is expected)\n");
            CHECK(ac03(fault([](Json& c) {
                      c["served_matches_requested"] = Json(true);
                      c["requested_model"] = c["model"];
                  })) != 0);
        } else if (part == "not_sent") {
            if (notSent()) return 1;
        } else if (part == "ac07") {
            if (ac07(real)) return 1;
            std::fprintf(stderr, "(planted fault: an unknown left out of unavailable; one CHECK failure is expected)\n");
            CHECK(ac07(fault([](Json& c) {
                      Json kept = Json::array();
                      for (const auto& n : c["unavailable"].asArray())
                          if (n.asString() != "millis") kept.push(n);
                      c["unavailable"] = kept;
                  })) != 0);
        } else {
            std::fprintf(stderr, "usage: audit_export_identity_check ac01|ac03|ac07|not_sent\n");
            return 2;
        }
        const AuditExport e = real(planted());
        std::printf("%s", e.jsonl.substr(0, e.jsonl.find('\n') + 1).c_str());
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "unexpected exception: %s\n", ex.what());
        return 1;
    }
    std::printf("audit_export_identity_check: OK\n");
    return 0;
}
