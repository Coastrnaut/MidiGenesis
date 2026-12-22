#pragma once
// MG-2322: what a model was declared, assumed and observed to support (specs/2322-.../contracts/model-support-record.md).
// Built in memory from the adapter's values, the model metadata hints and recorded calls. Qt-free, no I/O, no provider
// contact and no credential read. The record holds capability values, counts and model ids only.
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "midigenesis/ai/capability_fingerprint.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

struct AuditRecord;

inline constexpr std::string_view kModelSupportSchema = "mg.model_support/1";

// One recorded call, reduced to the facts that can show support. Ids only.
struct SupportObservation {
    bool mock = false;
    bool completed = false;
    bool toolsOffered = false;
    bool endedWithToolCall = false;
    bool structureRequested = false;
    bool modelReported = false;
    std::string servedModel;
    std::string requestedModel;
};

// name: tool_use | structured_output | system_prompt | streaming | max_output_tokens | context_tokens | reasoning |
// effort_levels | served_model (always all nine, in this order). basis: declared | assumed | observed | conflict |
// unknown. observedCalls and expected* are set for observed and conflict entries only; expectedBasis is declared |
// assumed | unknown, or requested for served_model.
struct ModelSupportFact {
    std::string name;
    Json value;
    std::string basis;
    std::string source;
    int observedCalls = 0;
    Json expectedValue;
    std::string expectedBasis;
};

struct ModelSupportRecord {
    std::string provider;
    std::string providerKind;
    std::string model;                      // the requested id
    std::vector<std::string> servedModels;  // observed served ids, sorted
    int realCalls = 0;                      // completed calls of a real provider
    int mockCalls = 0;                      // calls of a mock or replay provider (never observations)
    std::string hints;                      // recorded | not recorded (model metadata)
    std::vector<ModelSupportFact> facts;
};

// adapter: the provider kind's built-in values (assumed); hints: the model metadata (declared, when set and
// hintsRecorded). Offline: every fact declared "none". Only completed, non-mock observations count; they are positive
// only (an observed true over a declared or assumed false is a conflict; nothing is changed or sent).
ModelSupportRecord modelSupportRecord(const std::string& providerName, ProviderKind kind, const std::string& modelId,
                                      const ProviderCapabilities& adapter, const CapabilityHints& hints, bool hintsRecorded,
                                      const std::vector<SupportObservation>& observations);

// completed: a response hash and no failure code; tool call: stop reason tool_use with tools offered; structure: no
// tools offered and a schema hash other than noStructureSchemaHash() (research R2 amendment); reported: modelReported.
SupportObservation observationOf(const AuditRecord& r);
// The stored schema hash of a request with no output schema and no tools.
const std::string& noStructureSchemaHash();

// The adapter values of a provider kind name (offline | local-compatible | claude | mock); nullopt for another name.
std::optional<ProviderKind> providerKindFromName(std::string_view name);
ProviderCapabilities adapterCapabilitiesFor(ProviderKind kind, bool remote);

Json modelSupportToJson(const ModelSupportRecord& r);

}  // namespace mg::ai
