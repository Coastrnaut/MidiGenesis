// MG-1155: provider capability fingerprint and the pre-send capability check. Contract:
// specs/1155-mg-1155-provider-capability-fingerprint/contracts/capability-fingerprint.md.
//
// The capability facts MidiGenesis already holds for a provider and model (ProviderCapabilities, the MG-588 model
// metadata and the offered tool set) in one canonical JSON form (keys sorted bytewise, no whitespace, UTF-8) and its
// fingerprint `mg.capfp/1:<64 lowercase hex>` (sha256 of those bytes). Every fact is its known value or the string
// "unknown". A changed fact list raises the version (mg.capfp/2, ...). No secret, header, host or path is a fact.
//
// checkRequestAgainstFacts refuses a request that asks for a setting the facts mark unsupported or unknown (tools,
// structured output, an effort value, max_tokens above the model limit); settings the request does not ask for never
// refuse. The request is never altered and no other provider is tried. RecordingProvider (audit.h), the outermost
// layer of every provider chain, runs the check before the provider sees the request and records the fingerprint.
// Part of mg_core: no Qt, no I/O.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

inline constexpr const char* kCapabilityFingerprintPrefix = "mg.capfp/1:";
inline constexpr const char* kCapabilityUnknown = "unknown";
inline constexpr const char* kCapabilityNone = "none";  // the audit value for the offline provider

// The model-level facts a host learned from metadata (MG-588); nullopt = not reported (the fact is "unknown").
struct CapabilityHints {
    std::optional<std::int64_t> contextTokens;
    std::optional<std::int64_t> maxOutputTokens;
    std::optional<bool> toolUse;
    std::optional<bool> structuredOutput;
    std::optional<bool> reasoning;
    std::optional<std::vector<std::string>> effortLevels;
};
CapabilityHints hintsFromMetadata(const ModelMetadata& m);

struct ToolSchemaFact {
    std::string name;
    std::string schemaSha256;  // sha256 of the canonical JSON of the input schema
};

// Version 1 fact list (FR-001). Json values: the known value, or Json("unknown").
struct CapabilityFacts {
    Json provider, providerKind, modelId, contextTokens, modelMaxOutputTokens, toolUse, structuredOutput, reasoning,
        effortLevels, streaming, systemPrompt, remote;
    std::vector<ToolSchemaFact> toolSchemas;  // sorted by name, then hash
};

// Facts of one request's provider and model: the adapter's declared capabilities, the host's hints (more specific
// than the declaration when present) and the request's offered tools.
CapabilityFacts capabilityFactsFor(const std::string& providerName, const ProviderCapabilities& caps, const std::string& modelId,
                                   const CapabilityHints& hints, const std::vector<ToolDefinition>& tools);
Json capabilityFactsToJson(const CapabilityFacts& f);       // object with the 13 version-1 keys
std::string capabilityFactsCanonical(const CapabilityFacts& f);  // sorted keys, no whitespace
std::string capabilityFingerprint(const CapabilityFacts& f);     // mg.capfp/1:<hex>
// The fingerprint of the provider and model alone (tool_schemas left out): what must stay the same within one run.
std::string capabilityBaseFingerprint(const CapabilityFacts& f);

struct CapabilityRefusal {
    std::string code;     // capability.unsupported | capability.unknown | capability.changed
    std::string setting;  // tools | structured_output | effort | max_tokens (empty for capability.changed)
    std::string message;
};
std::optional<CapabilityRefusal> checkRequestAgainstFacts(const CapabilityFacts& f, const StructuredRequest& req);
// The provider failure of a refusal (kind PolicyRefused, the refusal's code; nothing was sent).
ProviderFailure capabilityFailure(const CapabilityRefusal& r);

}  // namespace mg::ai
