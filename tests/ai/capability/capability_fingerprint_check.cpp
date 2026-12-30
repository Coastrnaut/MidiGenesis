// MG-1155: provider capability fingerprint (CTest ai.capability_fingerprint). Contract:
// specs/1155-mg-1155-provider-capability-fingerprint/contracts/capability-fingerprint.md.
//
//   mg_core_tests capability_fingerprint_check <fixtures dir>
//
// US1: equal facts give byte-equal fingerprints, each single-fact variant a different one, a reordered and re-spaced copy
// of the base the same one. US2: through RecordingProvider (the outermost layer), an asked setting the facts mark
// unsupported or unknown is refused before the provider sees the request (spy sends 0), an unasked unknown fact refuses
// nothing, a supported request is sent once, and a change of the facts within one run stops that run's later sends
// (capability.changed, both fingerprints recorded, nothing resent). FR-005: the MG-1031 scanner finds nothing in the
// canonical bytes. Mock providers only; no key read; 0 USD. Spy: this test's own counting adapter, kept for
// good (amendment 001); MG-1078's counters are in another program.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/capability_fingerprint.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/core/json.h"

namespace fs = std::filesystem;
using mg::Json;
using namespace mg::ai;

namespace {

int g_failures = 0;
int g_cases = 0;
void check(bool ok, const std::string& what) {
    ++g_cases;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) ++g_failures;
}

std::string readText(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::optional<CapabilityFacts> factsFromFile(const fs::path& p) {
    auto j = Json::parse(readText(p));
    if (!j.ok()) return std::nullopt;
    const Json& v = j.value();
    CapabilityFacts f;
    f.provider = v["provider"];
    f.providerKind = v["provider_kind"];
    f.modelId = v["model_id"];
    f.contextTokens = v["context_tokens"];
    f.modelMaxOutputTokens = v["model_max_output_tokens"];
    f.toolUse = v["tool_use"];
    f.structuredOutput = v["structured_output"];
    f.reasoning = v["reasoning"];
    f.effortLevels = v["effort_levels"];
    f.streaming = v["streaming"];
    f.systemPrompt = v["system_prompt"];
    f.remote = v["remote"];
    for (const auto& t : v["tool_schemas"].asArray()) f.toolSchemas.push_back({t["name"].asString(), t["schema_sha256"].asString()});
    return f;
}

// The test's own spy: the mock adapter counts every request that reached it (would have reached the transport).
class SpyMock final : public ModelProvider {
public:
    explicit SpyMock(ProviderCapabilities caps) : caps_(caps) {}
    std::string name() const override { return "spy-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    StructuredResponse send(const StructuredRequest& req) override {
        ++sends;
        StructuredResponse r;
        r.ok = true;
        r.text = "ok";
        r.model = req.model;
        r.providerName = name();
        r.providerKind = caps_.kind;
        r.isMock = true;
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    int sends = 0;

private:
    ProviderCapabilities caps_;
};

ProviderCapabilities mockCaps(bool toolUse) {
    ProviderCapabilities c;
    c.kind = ProviderKind::Mock;
    c.toolUse = toolUse;
    c.structuredOutput = true;
    c.systemPrompt = true;
    return c;
}

StructuredRequest request() {
    StructuredRequest r;
    r.model = "mock-model-1";
    r.maxTokens = 1000;
    r.turns.push_back({"user", "Write a calm bridge.", {}, {}});
    return r;
}

ToolDefinition tool() {
    auto schema = Json::parse(R"({"type":"object","properties":{},"required":[],"additionalProperties":false})").value();
    return {"song_summary", "Song summary.", schema, true};
}

struct Sent {
    StructuredResponse r;
    int spy = 0;
    AuditRecord rec;
};

Sent sendThrough(ProviderCapabilities caps, const CapabilityHints& hints, const StructuredRequest& req) {
    SpyMock spy(caps);
    SessionAudit audit;
    audit.capabilityHints = hints;
    RecordingProvider rec(spy, audit, false, PrivacyPolicy{});
    Sent s;
    s.r = rec.send(req);
    s.spy = spy.sends;
    if (!audit.records.empty()) s.rec = audit.records.back();
    return s;
}

bool refused(const Sent& s, const std::string& code, const std::string& setting) {
    return !s.r.ok && s.r.failure.code == code && s.r.failure.message.rfind(setting + ":", 0) == 0 && s.spy == 0 &&
           s.rec.failureCode == code && !s.r.failure.retryable;
}

}  // namespace

MG_TEST_MAIN_ARGS(capability_fingerprint_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: capability_fingerprint_check <fixtures dir>\n");
        return 2;
    }
    const fs::path dir = argv[1];

    // ---- US1: one fingerprint per provider and model ----
    const auto base = factsFromFile(dir / "base.json");
    check(base.has_value(), "base.json reads");
    if (!base) return 1;
    const std::string fp = capabilityFingerprint(*base);
    check(fp.rfind(kCapabilityFingerprintPrefix, 0) == 0 && fp.size() == std::string(kCapabilityFingerprintPrefix).size() + 64,
          "form mg.capfp/1:<64 hex> " + fp);
    check(capabilityFingerprint(*factsFromFile(dir / "base.json")) == fp, "equal facts twice give an equal fingerprint");
    check(capabilityFingerprint(*factsFromFile(dir / "base-reordered.json")) == fp, "reordered keys and whitespace give the same fingerprint");
    check(capabilityFactsToJson(*base).asObject().size() == 13, "exactly the 13 version-1 facts");
    int variants = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string n = e.path().filename().string();
        if (n.rfind("variant-", 0) != 0) continue;
        ++variants;
        const auto v = factsFromFile(e.path());
        check(v && capabilityFingerprint(*v) != fp, "one changed fact changes the fingerprint: " + n);
    }
    check(variants == 13, "one variant per fact (" + std::to_string(variants) + ")");

    // ---- FR-005: the MG-1031 scanner finds nothing in the canonical bytes ----
    for (const auto& e : fs::directory_iterator(dir)) {
        const auto v = factsFromFile(e.path());
        if (!v) continue;
        const std::string bytes = capabilityFactsCanonical(*v);
        RedactionReport rep;
        const std::string scanned = secretscan::redactPatterns(bytes, rep);
        check(scanned == bytes, "scanner: 0 findings in " + e.path().filename().string());
    }

    // ---- US2: refused before send (spy 0), never altered, never another provider ----
    {
        StructuredRequest req = request();
        req.tools.push_back(tool());
        const auto s = sendThrough(mockCaps(false), {}, req);
        check(refused(s, "capability.unsupported", "tools"), "tools on tool_use=false: capability.unsupported tools, spy " + std::to_string(s.spy));
        check(s.r.providerName == "spy-mock", "no other provider tried");
    }
    {
        CapabilityHints h;
        h.maxOutputTokens = 800;
        const auto s = sendThrough(mockCaps(true), h, request());
        check(refused(s, "capability.unsupported", "max_tokens"), "max_tokens above model_max_output_tokens: capability.unsupported max_tokens, spy " + std::to_string(s.spy));
    }
    {
        CapabilityHints h;
        h.effortLevels = std::vector<std::string>{"high", "low", "medium"};
        StructuredRequest req = request();
        req.reasoning = "xhigh";
        const auto s = sendThrough(mockCaps(true), h, req);
        check(refused(s, "capability.unsupported", "effort"), "effort xhigh not among the levels: capability.unsupported effort, spy " + std::to_string(s.spy));
        check(req.reasoning == "xhigh", "the request is not altered");
    }
    {
        // effort asked while the levels are unknown (facts from metadata that did not report them); the mock adapter
        // declares its levels, so this case reads the facts directly (an earlier gate fix-forward)
        auto f = *factsFromFile(dir / "variant-structured-output.json");
        f.effortLevels = Json(std::string(kCapabilityUnknown));
        StructuredRequest req = request();
        req.reasoning = "high";
        const auto r = checkRequestAgainstFacts(f, req);
        check(r && r->code == "capability.unknown" && r->setting == "effort", "effort asked with unknown levels: capability.unknown effort");
    }
    {
        // structured output asked while the fact is unknown (facts from metadata that did not report it)
        auto f = *factsFromFile(dir / "variant-structured-output.json");
        StructuredRequest req = request();
        req.outputSchema = Json::parse(R"({"type":"object"})").value();
        const auto r = checkRequestAgainstFacts(f, req);
        check(r && r->code == "capability.unknown" && r->setting == "structured_output", "structured output with structured_output=unknown: capability.unknown structured_output");
    }
    {
        const auto s = sendThrough(mockCaps(true), {}, request());  // effort levels unknown, not asked
        check(s.r.ok && s.spy == 1, "an unasked unknown fact refuses nothing (1 mock send)");
        check(s.rec.capabilityFingerprint.rfind(kCapabilityFingerprintPrefix, 0) == 0, "the audit record carries capability_fingerprint");
    }
    {
        StructuredRequest req = request();
        req.tools.push_back(tool());
        CapabilityHints h;
        h.maxOutputTokens = 4096;
        const auto s = sendThrough(mockCaps(true), h, req);
        check(s.r.ok && s.spy == 1, "a supported request is sent once");
    }
    {
        // the offline provider records "none"
        OfflineProvider off;
        SessionAudit audit;
        RecordingProvider rec(off, audit, false, PrivacyPolicy{});
        rec.send(request());
        check(!audit.records.empty() && audit.records.back().capabilityFingerprint == kCapabilityNone, "offline provider: capability_fingerprint none");
    }

    // ---- US2: a change within the run stops its later sends ----
    {
        SpyMock spy(mockCaps(true));
        SessionAudit audit;
        audit.capabilityHints.contextTokens = 200000;
        RecordingProvider rec(spy, audit, false, PrivacyPolicy{});
        const auto first = rec.send(request());
        audit.capabilityHints.contextTokens = 100000;  // the metadata changed mid-run
        const auto second = rec.send(request());
        audit.capabilityHints.contextTokens = 200000;  // even back to the first facts, the run stays stopped
        const auto third = rec.send(request());
        check(first.ok && spy.sends == 1, "first send of the run goes out");
        check(!second.ok && second.failure.code == "capability.changed" && !third.ok && third.failure.code == "capability.changed" && spy.sends == 1,
              "capability.changed stops the run's later sends; nothing resent (spy " + std::to_string(spy.sends) + ")");
        const auto& r2 = audit.records.at(1);
        check(!r2.previousCapabilityFingerprint.empty() && r2.previousCapabilityFingerprint != r2.capabilityFingerprint,
              "both fingerprints recorded");
        const Json j = auditToJson(audit);
        check(j["records"].asArray().at(1)["previous_capability_fingerprint"].isString() && j["capability_fingerprints"].isArray(),
              "audit JSON: previous_capability_fingerprint and the run's capability_fingerprints");
        auto back = auditFromJson(j);
        check(back.ok() && back.value().records.at(1).capabilityFingerprint == r2.capabilityFingerprint, "the field reads back");
    }

    if (g_failures) {
        std::printf("capability_fingerprint: FAIL %d of %d\n", g_failures, g_cases);
        return 1;
    }
    std::printf("capability_fingerprint: OK cases=%d\n", g_cases);
    return 0;
}
