// MG-2322 (extends MG-106) Qt-free check, backlog.r8_049.ac01: the model support record says, per capability, whether
// the value is declared (model metadata), assumed (provider kind default), observed (recorded real calls), a conflict
// or unknown; mock calls never make anything observed; the session audit carries it beside unchanged capability
// fingerprints; the manifest carries it only with a readable recorded call and is otherwise unchanged. Planted records
// only: no provider object, no key, no network; not evidence of any real run.
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/model_support.h"
#include "midigenesis/export/package.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/store.h"

namespace {
using namespace mg;
using namespace mg::ai;
using mg::Json;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const ModelSupportFact* fact(const ModelSupportRecord& r, const std::string& name) {
    for (const auto& f : r.facts)
        if (f.name == name) return &f;
    return nullptr;
}
bool is(const ModelSupportRecord& r, const std::string& name, const std::string& basis, const Json& value) {
    const auto* f = fact(r, name);
    return f && f->basis == basis && f->value.dump() == value.dump();
}

SupportObservation call(bool mock, bool tools, bool toolCall, bool structure, const std::string& served = "m1", const std::string& requested = "m1") {
    SupportObservation o;
    o.mock = mock;
    o.completed = true;
    o.toolsOffered = tools;
    o.endedWithToolCall = toolCall;
    o.structureRequested = structure;
    o.modelReported = true;
    o.servedModel = served;
    o.requestedModel = requested;
    return o;
}

AuditRecord record(int seq, const std::string& provider, const std::string& kind, const std::string& model, bool mock) {
    AuditRecord r;
    r.seq = seq;
    r.provider = provider;
    r.providerKind = kind;
    r.model = model;
    r.mock = mock;
    r.responseHash = "planted-response-hash";
    r.schemaHash = noStructureSchemaHash();
    r.stopReason = "end_turn";
    r.capabilityFingerprint = "mg.capfp/1:planted-" + provider + "-" + model;
    return r;
}

// Build-dependent members of the manifest (version, build, toolchain, catalogue) are left out of the byte comparison.
Json stable(Json m) {
    for (const char* k : {"engineVersion", "build", "environment", "catalog"}) m.mutObject().erase(k);
    return m;
}
// The manifest of an empty song with a recorded plan, as MG-106 and its later additions write it (stored 2026-12-22,
// build-dependent members removed).
const char* const kManifestWithoutSupport =
#include "model_support_manifest.inc"
    ;

bool carriesSupport(const Json& manifest) {
    const Json& s = manifest["modelRequest"]["support"];
    return s.isObject() && s["schema"].asString() == std::string(kModelSupportSchema) && s["facts"].size() == 9;
}

int scenarios() {
    const CapabilityHints none;
    // US1/AC1: local compatible, no metadata, no calls.
    const auto local = localCompatibleCapabilities(false);
    auto r = modelSupportRecord("lmstudio", ProviderKind::LocalCompatible, "qwen", local, none, false, {});
    check(is(r, "tool_use", "assumed", Json(true)) && fact(r, "tool_use")->source == "provider kind default", "AC1: tool use assumed");
    check(is(r, "structured_output", "assumed", Json(true)), "AC1: structured output assumed");
    check(is(r, "max_output_tokens", "unknown", Json()) && is(r, "context_tokens", "unknown", Json()), "AC1: limits unknown");
    check(r.facts.size() == 9 && r.facts.front().name == "tool_use" && r.facts.back().name == "served_model", "nine facts in order");
    // US1/AC2: metadata states the context and tool use.
    CapabilityHints meta;
    meta.contextTokens = 200000;
    meta.toolUse = true;
    r = modelSupportRecord("claude", ProviderKind::Claude, "opus", claudeCapabilities(), meta, true, {});
    check(is(r, "context_tokens", "declared", Json(std::int64_t{200000})) && fact(r, "context_tokens")->source == "model metadata", "AC2: context declared");
    check(is(r, "tool_use", "declared", Json(true)), "AC2: tool use declared");
    check(is(r, "structured_output", "assumed", Json(true)), "AC2: structured output still assumed");
    // US1/AC3: one tool call and one structured answer observed.
    r = modelSupportRecord("lmstudio", ProviderKind::LocalCompatible, "m1", local, none, false,
                           {call(false, true, true, false), call(false, false, false, true)});
    const auto* tu = fact(r, "tool_use");
    check(tu->basis == "observed" && tu->observedCalls == 1 && tu->expectedBasis == "assumed" && tu->expectedValue.asBool(), "AC3: tool use observed, expected shown");
    check(fact(r, "structured_output")->basis == "observed" && fact(r, "structured_output")->observedCalls == 1, "AC3: structured output observed");
    check(r.realCalls == 2 && r.mockCalls == 0, "AC3: two real calls");
    // US1/AC4: the same calls from a mock.
    r = modelSupportRecord("mock:model", ProviderKind::Mock, "m1", adapterCapabilitiesFor(ProviderKind::Mock, false), none, false,
                           {call(true, true, true, false), call(true, false, false, true)});
    bool anyObserved = false;
    for (const auto& f : r.facts) anyObserved = anyObserved || f.basis == "observed" || f.basis == "conflict";
    check(!anyObserved && r.mockCalls == 2 && r.realCalls == 0, "AC4: mock calls observe nothing (SC-002)");
    // US1/AC5: a different served id.
    r = modelSupportRecord("claude", ProviderKind::Claude, "opus-pinned", claudeCapabilities(), none, false, {call(false, false, false, false, "opus-served", "opus-pinned")});
    const auto* sm = fact(r, "served_model");
    check(sm->basis == "observed" && sm->value.asString() == "opus-served" && sm->expectedValue.asString() == "opus-pinned" && sm->expectedBasis == "requested",
          "AC5: served model observed beside the requested id");
    // Conflict: declared no tool use, a call used a tool.
    CapabilityHints noTools;
    noTools.toolUse = false;
    r = modelSupportRecord("lmstudio", ProviderKind::LocalCompatible, "m1", local, noTools, true, {call(false, true, true, false)});
    tu = fact(r, "tool_use");
    check(tu->basis == "conflict" && tu->value.asBool() && !tu->expectedValue.asBool() && tu->expectedBasis == "declared", "conflict shows both");
    // Failed and unreported calls are not observations.
    SupportObservation failed = call(false, true, true, true);
    failed.completed = false;
    SupportObservation unreported = call(false, false, false, false);
    unreported.modelReported = false;
    r = modelSupportRecord("lmstudio", ProviderKind::LocalCompatible, "m1", local, none, false, {failed, unreported});
    check(is(r, "tool_use", "assumed", Json(true)) && is(r, "served_model", "unknown", Json()) && r.realCalls == 1, "failed or unreported calls observe nothing");
    // Offline provider.
    r = modelSupportRecord("offline", ProviderKind::Offline, "", offlineCapabilities(), none, false, {});
    bool allNone = r.facts.size() == 9;
    for (const auto& f : r.facts) allNone = allNone && f.basis == "declared" && f.value.asString() == "none" && f.source == "offline provider";
    check(allNone, "offline: every fact declared none");
    // observationOf: the stored schema hash of a plain call is not a structure request.
    AuditRecord plain = record(1, "lmstudio", "local-compatible", "m1", false);
    check(!observationOf(plain).structureRequested && observationOf(plain).completed, "plain call: completed, no structure");
    StructuredRequest structured;
    structured.outputSchema = Json(JsonObject{{"type", Json("object")}});
    plain.schemaHash = requestSchemaHash(structured);
    check(observationOf(plain).structureRequested, "call with an output schema: structure requested");
    plain.failureCode = "http.500";
    check(!observationOf(plain).completed, "failed record: not completed");
    // The record holds ids and values only.
    // FR-009: the record's members are fixed; nothing else (prompt, answer, header, host, path, credential) can appear.
    const Json rec = modelSupportToJson(modelSupportRecord("claude", ProviderKind::Claude, "opus", claudeCapabilities(), meta, true,
                                                           {call(false, true, true, false)}));
    std::string keys;
    for (const auto& [k, v] : rec.asObject()) keys += k + ",";
    check(keys == "facts,hints,mock_calls,model,provider,provider_kind,real_calls,schema,served_models,", "record members fixed (" + keys + ")");
    for (const auto& f : rec["facts"].asArray())
        for (const auto& [k, v] : f.asObject())
            check(k == "name" || k == "value" || k == "basis" || k == "source" || k == "observed_calls" || k == "expected", "fact member " + k);
    return 0;
}

int auditAndManifest() {
    // The session audit: two models, out of order; fingerprints unchanged.
    SessionAudit a;
    a.toolUse = a.structuredOutput = a.systemPrompt = true;
    a.records = {record(1, "lmstudio", "local-compatible", "zeta", false), record(2, "claude", "claude", "opus", false),
                 record(3, "lmstudio", "local-compatible", "alpha", true)};
    const Json j = auditToJson(a);
    const Json& ms = j["model_support"];
    check(ms.isArray() && ms.size() == 3, "audit: one record per provider and model");
    if (ms.size() == 3) {
        check(ms.asArray()[0]["provider"].asString() == "claude" && ms.asArray()[1]["model"].asString() == "alpha" && ms.asArray()[2]["model"].asString() == "zeta", "audit: sorted by provider then model");
        check(ms.asArray()[1]["mock_calls"].asInt() == 1 && ms.asArray()[0]["hints"].asString() == "not recorded", "audit: mock counted, hints not recorded");
    }
    check(j["capability_fingerprints"].dump() ==
              "[{\"fingerprint\":\"mg.capfp/1:planted-claude-opus\",\"model\":\"opus\",\"provider\":\"claude\"},"
              "{\"fingerprint\":\"mg.capfp/1:planted-lmstudio-alpha\",\"model\":\"alpha\",\"provider\":\"lmstudio\"},"
              "{\"fingerprint\":\"mg.capfp/1:planted-lmstudio-zeta\",\"model\":\"zeta\",\"provider\":\"lmstudio\"}]",
          "audit: capability fingerprints unchanged (" + j["capability_fingerprints"].dump() + ")");
    auto back = auditFromJson(j);
    check(back.ok() && back.value().records.size() == 3, "audit: reads back with the member ignored");

    // The manifest: support only when set; without it the bytes are today's.
    exporter::RecordedPlan plan;
    plan.planSha256 = std::string(64, 'a');
    plan.model = "opus";
    plan.auditId = 7;
    const Json without = exporter::reproducibilityManifest(Composition{}, nullptr, {}, &plan);
    check(stable(without).dump() == kManifestWithoutSupport, "manifest without support: today's bytes (SC-003)");
    if (stable(without).dump() != kManifestWithoutSupport) std::printf("got: %s\n", stable(without).dump().c_str());
    check(!without["modelRequest"].contains("support"), "manifest without support: no member");
    plan.support = modelSupportToJson(modelSupportRecord("claude", ProviderKind::Claude, "opus", claudeCapabilities(), {}, false, {}));
    const Json with = exporter::reproducibilityManifest(Composition{}, nullptr, {}, &plan);
    check(carriesSupport(with), "manifest with support: modelRequest.support");
    Json withoutMember = with;
    withoutMember.mutObject()["modelRequest"].mutObject().erase("support");
    check(withoutMember.dump() == without.dump(), "manifest: only modelRequest.support differs");
    // Planted fault (SC-005): the MG-106 behaviour (support never written) fails the manifest assertion.
    const bool caught = !carriesSupport(withoutMember);
    check(caught, "planted manifest without support is rejected");
    std::printf("planted fault (manifest written without the support record, MG-106 behaviour): %s\n", caught ? "caught" : "MISSED");
    return 0;
}

int workspace() {
    const std::string mgl = "MGL 1\nCOMPOSITION \"Support\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
                            "HARMONY { C | Am | F | G }\nTHEME HOOK { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                            "TRACK LEAD { ROLE lead; REGISTER C4..C7; THEME HOOK }\n";
    auto make = [&](bool withAudit, bool mockRow) -> std::optional<exporter::RecordedPlan> {
        auto store = std::make_shared<ws::MemoryWorkspaceStore>();
        auto svc = ws::WorkspaceService::create(*store, "support").take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        ws::CompileRequest request{mgl, 5, bridge.token(), "compile"};
        if (withAudit) {
            ws::ProviderAuditLog log(*store);
            auto row = [&](bool tools, const std::string& stop) {
                ws::ProviderAuditRecord e;
                e.sessionLabel = "song";
                e.role = "composer";
                e.providerProfile = "prof_planted";
                e.providerName = "lmstudio";
                e.providerKind = "local-compatible";
                e.mock = mockRow;
                e.model = "qwen-planted";
                e.schemaHash = noStructureSchemaHash();
                e.requestHash = std::string(64, 'b');
                e.responseHash = std::string(64, 'c');
                if (tools) e.tools = {"score_summary"};
                e.stopReason = stop;
                e.outcome = ws::AuditOutcome::Completed;
                e.createdAt = ws::utcNow();
                return log.append(e).value();
            };
            row(true, "tool_use");
            request.planAuditId = row(false, "end_turn");
        }
        auto compiled = ws::compilePlan(bridge, request);
        if (!compiled.ok()) {
            std::printf("FAIL plan did not compile: %s\n", compiled.error().message.c_str());
            ++failures;
            return std::nullopt;
        }
        auto s = ws::WorkspaceService::open(*store).value();
        return ws::recordedPlanOf(s, s.snapshot("main").value());
    };
    const auto real = make(true, false);
    check(real && real->support && (*real->support)["hints"].asString() == "not recorded", "workspace: support from the audit rows");
    if (real && real->support) {
        const Json& s = *real->support;
        check(s["real_calls"].asInt() == 2 && s["facts"].asArray()[0]["basis"].asString() == "observed" && s["facts"].asArray()[0]["observed_calls"].asInt() == 1,
              "workspace: the earlier tool call is observed (" + s.dump() + ")");
        check(s["facts"].asArray()[8]["value"].asString() == "qwen-planted" && s["facts"].asArray()[8]["basis"].asString() == "observed", "workspace: served model observed");
    }
    const auto mock = make(true, true);
    check(mock && mock->support && (*mock->support)["mock_calls"].asInt() == 2 && (*mock->support)["facts"].asArray()[0]["basis"].asString() == "assumed",
          "workspace: mock rows observe nothing");
    const auto typed = make(false, false);
    check(typed && !typed->support, "workspace: a typed plan has no support record (old route)");
    return 0;
}

int sourceScan(const std::string& file) {
    std::ifstream in(file);
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string src = ss.str();
    check(!src.empty(), "source readable: " + file);
    for (const char* banned : {"key_ring", "keyring", "keyfile", "credential", "dpapi", "http"})
        check(src.find(banned) == std::string::npos, std::string("model_support.cpp names no ") + banned);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(model_support_check, int argc, char** argv) {
    scenarios();
    auditAndManifest();
    workspace();
    if (argc > 1) sourceScan(argv[1]);
    else check(false, "the source path argument is missing");
    if (failures) return 1;
    std::printf("model_support_check: OK\n");
    return 0;
}
