// MG-1155: provider capability fingerprint and the pre-send capability check (see capability_fingerprint.h).
#include "midigenesis/ai/capability_fingerprint.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

Json unknown() { return Json(std::string(kCapabilityUnknown)); }
bool isUnknown(const Json& j) { return j.isString() && j.asString() == kCapabilityUnknown; }

template <class T>
Json opt(const std::optional<T>& v) {
    return v ? Json(*v) : unknown();
}

}  // namespace

CapabilityHints hintsFromMetadata(const ModelMetadata& m) {
    CapabilityHints h;
    if (m.contextTokens > 0) h.contextTokens = m.contextTokens;
    if (m.maxOutputTokens > 0) h.maxOutputTokens = m.maxOutputTokens;
    h.toolUse = m.toolUse;
    h.structuredOutput = m.structuredOutput;
    h.reasoning = m.reasoning;
    if (m.effortKnown) h.effortLevels = m.effortSupported ? m.effortLevels : std::vector<std::string>{};
    return h;
}

CapabilityFacts capabilityFactsFor(const std::string& providerName, const ProviderCapabilities& caps, const std::string& modelId,
                                   const CapabilityHints& hints, const std::vector<ToolDefinition>& tools) {
    CapabilityFacts f;
    f.provider = Json(providerName);
    f.providerKind = Json(providerKindName(caps.kind));
    f.modelId = modelId.empty() ? unknown() : Json(modelId);
    f.contextTokens = opt(hints.contextTokens);
    if (hints.maxOutputTokens) f.modelMaxOutputTokens = Json(*hints.maxOutputTokens);
    else f.modelMaxOutputTokens = caps.maxOutputTokens > 0 ? Json(static_cast<std::int64_t>(caps.maxOutputTokens)) : unknown();
    // the adapter's declaration is a known fact; the host's metadata, when reported, is more specific
    f.toolUse = Json(hints.toolUse.value_or(caps.toolUse));
    f.structuredOutput = Json(hints.structuredOutput.value_or(caps.structuredOutput));
    f.reasoning = opt(hints.reasoning);
    if (hints.effortLevels) {
        std::vector<std::string> v = *hints.effortLevels;
        std::sort(v.begin(), v.end());
        Json a = Json::array();
        for (const auto& x : v) a.push(Json(x));
        f.effortLevels = a;
    } else if (caps.kind == ProviderKind::LocalCompatible || caps.kind == ProviderKind::Claude || caps.kind == ProviderKind::Mock) {
        // MG-625: the local adapter's declared reasoning control. Fix-forward c-r8-2 (lead decision): the Claude and mock
        // adapters accept the same request values (validReasoningSetting); the Claude adapter applies its own effort
        // setting. Without this every plan request (kDefaultPlanReasoning "low") was refused capability.unknown, since
        // nothing in the product sets CapabilityHints.
        Json a = Json::array();
        for (const char* x : {"high", "low", "medium", "off"}) a.push(Json(x));
        f.effortLevels = a;
    } else {
        f.effortLevels = unknown();
    }
    f.streaming = Json(caps.streaming);
    f.systemPrompt = Json(caps.systemPrompt);
    f.remote = Json(caps.remote);
    for (const auto& t : tools) f.toolSchemas.push_back({t.name, sha256Hex(t.inputSchema.dump())});
    std::sort(f.toolSchemas.begin(), f.toolSchemas.end(),
              [](const ToolSchemaFact& a, const ToolSchemaFact& b) { return a.name != b.name ? a.name < b.name : a.schemaSha256 < b.schemaSha256; });
    return f;
}

Json capabilityFactsToJson(const CapabilityFacts& f) {
    Json j = Json::object();
    j["provider"] = f.provider;
    j["provider_kind"] = f.providerKind;
    j["model_id"] = f.modelId;
    j["context_tokens"] = f.contextTokens;
    j["model_max_output_tokens"] = f.modelMaxOutputTokens;
    j["tool_use"] = f.toolUse;
    j["structured_output"] = f.structuredOutput;
    j["reasoning"] = f.reasoning;
    j["effort_levels"] = f.effortLevels;
    j["streaming"] = f.streaming;
    j["system_prompt"] = f.systemPrompt;
    j["remote"] = f.remote;
    Json ts = Json::array();
    for (const auto& t : f.toolSchemas) {
        Json o = Json::object();
        o["name"] = Json(t.name);
        o["schema_sha256"] = Json(t.schemaSha256);
        ts.push(o);
    }
    j["tool_schemas"] = ts;
    return j;
}

std::string capabilityFactsCanonical(const CapabilityFacts& f) { return capabilityFactsToJson(f).dump(); }

std::string capabilityFingerprint(const CapabilityFacts& f) {
    return std::string(kCapabilityFingerprintPrefix) + sha256Hex(capabilityFactsCanonical(f));
}

std::string capabilityBaseFingerprint(const CapabilityFacts& f) {
    CapabilityFacts base = f;
    base.toolSchemas.clear();
    return capabilityFingerprint(base);
}

std::optional<CapabilityRefusal> checkRequestAgainstFacts(const CapabilityFacts& f, const StructuredRequest& req) {
    auto refuse = [](const char* code, const char* setting, const std::string& why) {
        return CapabilityRefusal{code, setting, std::string(setting) + ": " + why};
    };
    auto boolFact = [&](const Json& fact, const char* setting, const char* what) -> std::optional<CapabilityRefusal> {
        if (isUnknown(fact)) return refuse("capability.unknown", setting, std::string("the model's ") + what + " support is unknown");
        if (!fact.asBool()) return refuse("capability.unsupported", setting, std::string("the model does not support ") + what);
        return std::nullopt;
    };
    if (!req.tools.empty())
        if (auto r = boolFact(f.toolUse, "tools", "tool use")) return r;
    if (req.outputSchema)
        if (auto r = boolFact(f.structuredOutput, "structured_output", "structured output")) return r;
    if (!req.reasoning.empty()) {
        if (isUnknown(f.effortLevels)) return refuse("capability.unknown", "effort", "the model's effort levels are unknown");
        bool found = false;
        for (const auto& l : f.effortLevels.asArray()) found = found || l.asString() == req.reasoning;
        if (!found) return refuse("capability.unsupported", "effort", "the model has no effort level '" + req.reasoning + "'");
    }
    // max_tokens is always given; it is refused only above a known model limit (an unknown limit is not "above")
    if (f.modelMaxOutputTokens.isInt() && req.maxTokens > f.modelMaxOutputTokens.asInt())
        return refuse("capability.unsupported", "max_tokens",
                      "max_tokens " + std::to_string(req.maxTokens) + " is above the model limit " +
                          std::to_string(f.modelMaxOutputTokens.asInt()));
    return std::nullopt;
}

ProviderFailure capabilityFailure(const CapabilityRefusal& r) {
    return makeFailure(FailureKind::PolicyRefused, r.code, r.message + "; nothing was sent");
}

}  // namespace mg::ai
