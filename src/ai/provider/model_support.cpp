// MG-2322: declared, assumed and observed model support. See include/midigenesis/ai/model_support.h and
// specs/2322-mg-2322-extends-mg-106-reproducibility-manifest-privacy-provider-con/research.md R1-R3.
#include "midigenesis/ai/model_support.h"

#include <algorithm>
#include <set>

#include "midigenesis/ai/audit.h"

namespace mg::ai {

namespace {

constexpr const char* kMetadata = "model metadata";
constexpr const char* kKindDefault = "provider kind default";
constexpr const char* kRecorded = "recorded calls";

ModelSupportFact declared(const char* name, Json value) { return {name, std::move(value), "declared", kMetadata, 0, Json(), ""}; }
ModelSupportFact assumed(const char* name, Json value) { return {name, std::move(value), "assumed", kKindDefault, 0, Json(), ""}; }
ModelSupportFact unknown(const char* name) { return {name, Json(), "unknown", "", 0, Json(), ""}; }

ModelSupportFact boolFact(const char* name, const std::optional<bool>& hint, bool hintsRecorded, bool adapterValue) {
    if (hintsRecorded && hint) return declared(name, Json(*hint));
    return assumed(name, Json(adapterValue));
}

// Positive-only observation over a declared or assumed boolean (R3).
void observe(ModelSupportFact& f, int count) {
    if (count <= 0) return;
    const bool expectedTrue = f.value.isBool() && f.value.asBool();
    f.expectedValue = f.value;
    f.expectedBasis = f.basis;
    f.value = Json(true);
    f.basis = expectedTrue ? "observed" : "conflict";
    f.source = kRecorded;
    f.observedCalls = count;
}

Json textArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

}  // namespace

ModelSupportRecord modelSupportRecord(const std::string& providerName, ProviderKind kind, const std::string& modelId,
                                      const ProviderCapabilities& adapter, const CapabilityHints& hints, bool hintsRecorded,
                                      const std::vector<SupportObservation>& observations) {
    ModelSupportRecord r;
    r.provider = providerName;
    r.providerKind = providerKindName(kind);
    r.model = modelId;
    r.hints = hintsRecorded ? "recorded" : "not recorded";
    int toolCalls = 0, structured = 0, served = 0;
    std::set<std::string> servedIds;
    for (const auto& o : observations) {
        if (o.mock) {
            ++r.mockCalls;  // FR-004: never an observation
            continue;
        }
        if (!o.completed) continue;  // a failed or refused call is never an observation
        ++r.realCalls;
        if (o.toolsOffered && o.endedWithToolCall) ++toolCalls;
        if (o.structureRequested) ++structured;
        if (o.modelReported && !o.servedModel.empty()) {
            ++served;
            servedIds.insert(o.servedModel);
        }
    }
    static const char* const kNames[] = {"tool_use", "structured_output", "system_prompt", "streaming", "max_output_tokens",
                                         "context_tokens", "reasoning", "effort_levels", "served_model"};
    if (kind == ProviderKind::Offline) {
        for (const char* n : kNames) r.facts.push_back({n, Json("none"), "declared", "offline provider", 0, Json(), ""});
        return r;
    }
    r.servedModels.assign(servedIds.begin(), servedIds.end());

    auto toolUse = boolFact("tool_use", hints.toolUse, hintsRecorded, adapter.toolUse);
    observe(toolUse, toolCalls);
    auto structuredOutput = boolFact("structured_output", hints.structuredOutput, hintsRecorded, adapter.structuredOutput);
    observe(structuredOutput, structured);
    r.facts.push_back(std::move(toolUse));
    r.facts.push_back(std::move(structuredOutput));
    r.facts.push_back(assumed("system_prompt", Json(adapter.systemPrompt)));
    r.facts.push_back(assumed("streaming", Json(adapter.streaming)));
    if (hintsRecorded && hints.maxOutputTokens) r.facts.push_back(declared("max_output_tokens", Json(*hints.maxOutputTokens)));
    else if (adapter.maxOutputTokens > 0) r.facts.push_back(assumed("max_output_tokens", Json(static_cast<std::int64_t>(adapter.maxOutputTokens))));
    else r.facts.push_back(unknown("max_output_tokens"));  // R1: 0 in the adapter means unknown, not 0
    if (hintsRecorded && hints.contextTokens) r.facts.push_back(declared("context_tokens", Json(*hints.contextTokens)));
    else r.facts.push_back(unknown("context_tokens"));
    if (hintsRecorded && hints.reasoning) r.facts.push_back(declared("reasoning", Json(*hints.reasoning)));
    else r.facts.push_back(unknown("reasoning"));
    if (hintsRecorded && hints.effortLevels) r.facts.push_back(declared("effort_levels", textArray(*hints.effortLevels)));
    else r.facts.push_back(unknown("effort_levels"));
    ModelSupportFact servedModel = unknown("served_model");
    if (served > 0) {
        servedModel.value = r.servedModels.size() == 1 ? Json(r.servedModels.front()) : textArray(r.servedModels);
        servedModel.basis = "observed";
        servedModel.source = kRecorded;
        servedModel.observedCalls = served;
        servedModel.expectedValue = Json(modelId);  // a different served id is shown beside the requested one, not a conflict
        servedModel.expectedBasis = "requested";
    }
    r.facts.push_back(std::move(servedModel));
    return r;
}

const std::string& noStructureSchemaHash() {
    static const std::string h = requestSchemaHash(StructuredRequest{});
    return h;
}

SupportObservation observationOf(const AuditRecord& rec) {
    SupportObservation o;
    o.mock = rec.mock;
    o.completed = !rec.responseHash.empty() && rec.failureCode.empty();
    o.toolsOffered = !rec.tools.empty();
    o.endedWithToolCall = rec.stopReason == "tool_use";
    o.structureRequested = rec.tools.empty() && !rec.schemaHash.empty() && rec.schemaHash != noStructureSchemaHash();
    o.modelReported = rec.modelReported;
    o.servedModel = rec.model;
    o.requestedModel = rec.requestedModel.empty() ? rec.model : rec.requestedModel;
    return o;
}

std::optional<ProviderKind> providerKindFromName(std::string_view name) {
    if (name == "offline") return ProviderKind::Offline;
    if (name == "local-compatible") return ProviderKind::LocalCompatible;
    if (name == "claude") return ProviderKind::Claude;
    if (name == "mock") return ProviderKind::Mock;
    return std::nullopt;
}

ProviderCapabilities adapterCapabilitiesFor(ProviderKind kind, bool remote) {
    switch (kind) {
        case ProviderKind::LocalCompatible: return localCompatibleCapabilities(remote);
        case ProviderKind::Claude: return claudeCapabilities();
        case ProviderKind::Mock: {
            ProviderCapabilities c = localCompatibleCapabilities(false);  // scripted providers answer like a local server
            c.kind = ProviderKind::Mock;
            return c;
        }
        default: return offlineCapabilities();
    }
}

Json modelSupportToJson(const ModelSupportRecord& r) {
    Json facts = Json::array();
    for (const auto& f : r.facts) {
        Json o = Json::object();
        o["name"] = Json(f.name);
        o["value"] = f.value;
        o["basis"] = Json(f.basis);
        o["source"] = Json(f.source);
        if (f.basis == "observed" || f.basis == "conflict") {
            o["observed_calls"] = Json(static_cast<std::int64_t>(f.observedCalls));
            o["expected"] = Json(JsonObject{{"value", f.expectedValue}, {"basis", Json(f.expectedBasis)}});
        }
        facts.push(o);
    }
    return Json(JsonObject{{"schema", Json(std::string(kModelSupportSchema))},
                           {"provider", Json(r.provider)},
                           {"provider_kind", Json(r.providerKind)},
                           {"model", Json(r.model)},
                           {"served_models", textArray(r.servedModels)},
                           {"real_calls", Json(static_cast<std::int64_t>(r.realCalls))},
                           {"mock_calls", Json(static_cast<std::int64_t>(r.mockCalls))},
                           {"hints", Json(r.hints)},
                           {"facts", facts}});
}

}  // namespace mg::ai
