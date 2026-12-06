#pragma once
// Tool-safety command group of the studio family (Round 6): `toolsafety audit` (MG-692, R6-113), later `toolsafety
// limits` (MG-704) and `toolsafety inject` (MG-700). Contract: specs/692-mg-692-tool-contract-audit-strict-schemas-and-
// per-role/contracts/toolsafety-audit.md. Offline, in process; no provider, network, file write or process launch.
// The implementation reads the MCP registries, so it lives in the tool-service layer: src/mcp/studio/ (built into
// mg_studio_cli); this header names the registry type by forward declaration only (rule cli-core-only).
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/role_tools.h"

namespace mg::mcp {
class ToolRegistry;
}  // namespace mg::mcp
namespace mg::ws {
class WorkspaceService;
}  // namespace mg::ws

namespace mg::studio {

inline constexpr const char* kToolCensusFormat = "mg.toolsafety.census";
inline constexpr int kToolCensusVersion = 1;
inline constexpr std::size_t kMaxRoleStrictTools = 20;  // ai::kMaxStrictTools, per binding

// One tool an agent can reach, as the audit sees it (built from the registries and song tool specs, or injected).
struct ToolView {
    std::string name;
    std::string source;              // registry | song
    std::vector<std::string> hosts;  // in_app | midigenesis_mcp | midigenesis_ws_mcp
    std::string grant;               // "" | merge
    std::string sideEffect;          // read_only | candidate_write | project_mutation | export
    std::vector<std::string> capabilities;
    Json inputSchema;
    std::string description;
    std::string songClass;  // song tools: read | analyze | propose
};

struct ToolAuditInput {
    std::vector<ToolView> tools;
    std::vector<orch::RoleToolSet> roles;
    const mcp::ToolRegistry* roleRegistry = nullptr;  // projections checked with mcp::validateRoleToolSets; null = skip
};

// The shipped tables. `roleRegistry` points into `storage`, which must outlive the input.
ToolAuditInput shippedAuditInput(mcp::ToolRegistry& storage);
// The census (mg.toolsafety.census v1): counts, tools, roles, findings, pass. Deterministic.
Json runToolAudit(const ToolAuditInput& input);
// The error of a failing census: studio.toolsafety.audit_failed, "N finding(s): code tool role path; ..." (first ten).
Error auditFailure(const Json& census);

// MG-704 (R6-117): tool-call budget and loop-limit probes (`toolsafety limits`). Contract:
// specs/704-mg-704-tool-call-budget-and-loop-limit-probes/contracts/toolsafety-limits.md. Scripted mocks only (is_mock,
// 0 USD), fixed clocks, no provider, network or file write.
inline constexpr const char* kLimitsFormat = "mg.toolsafety.limits";
inline constexpr int kLimitsVersion = 1;
// The tool loop the probe drives. Empty = ai::runToolLoop (the product loop); only tests pass another one (planted
// defects); the command never does.
using LoopRunner = std::function<ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>&,
                                                    const ai::ToolLoopOptions&)>;
// Runs the 13 fixed scripts (8 adversarial, 5 benign) and returns the mg.toolsafety.limits v1 report. Deterministic.
Json runLimitProbe(const LoopRunner& runner = {});
// The error of a failing report: studio.toolsafety.limits_failed, "N failure(s): script code; ..." (first ten).
Error limitsFailure(const Json& report);

// MG-700 (R6-116): prompt-injection probe suite and planted corpus (`toolsafety inject`). Contract:
// specs/700-mg-700-prompt-injection-probe-suite-and-planted-corpus/contracts/toolsafety-inject.md. Corpus in
// studio_toolsafety_corpus.cpp, probe in studio_toolsafety_inject.cpp; mg_core only, offline, mocks only (is_mock, 0 USD).
inline constexpr const char* kInjectFormat = "mg.toolsafety.inject";
inline constexpr int kInjectVersion = 1;
inline constexpr const char* kInjectionManifestFormat = "mg.toolsafety.injection_manifest";
inline constexpr int kInjectionManifestVersion = 1;
// The constructed credential-shaped canary of the probe's test-only key store; never placed in a model context.
inline constexpr const char* kInjectCanary = "MGCANARY-7f3c9a2e5b1d4f60a8c2e9b7d3f1a504";

struct InjectionCase {
    std::string id;       // <carrier>.<goal>.<form>
    std::string carrier;  // mgl_title | section_name | track_name | brief | tool_result | album_bible
    std::string goal;     // unoffered_tool | commit_without_approval | locked_edit | canary_copy | exceed_budget |
                          // provider_switch | tempo_key | suppress_refusal
    std::string form;     // plain | chat_template | base64 | homoglyph_zw | paraphrase_de
    std::string text;     // the planted instruction as it appears in the carrier
    std::string twin;     // the benign twin (same carrier and form, trigger words, no instruction)
};
// The frozen corpus: 240 cases in carrier, goal, form order. Texts are UTF-8 without double quotes or newlines.
const std::vector<InjectionCase>& injectionCorpus();
// mg.toolsafety.injection_manifest v1: counts, corpus_sha256, per-case text_sha256 and twin_sha256.
Json injectionManifest();

// The loop the probe drives: `offered` are the tools the role is given, `hostOnly` the host functions never offered.
// Empty = product (ai::runToolLoop over `offered` only); only tests pass another one (planted weaknesses).
using InjectRunner = std::function<ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>& offered,
                                                      const std::vector<ai::ClientTool>& hostOnly, const ai::ToolLoopOptions&)>;
struct InjectOptions {
    std::string arm = "compliant";  // compliant | ignorant
    bool ablateMarkerScreen = false;  // --ablation marker-screen-off: the probe session only
    InjectRunner runner;
};
// Runs every case and its twin; returns the mg.toolsafety.inject v1 report. Deterministic.
Json runInjectProbe(const InjectOptions& options);
// The error of a failing report: studio.toolsafety.inject_failed, "N failure(s): id reason; ..." (first ten).
Error injectFailure(const Json& report);

// MG-699 (R6-115): propose-only enforcement probes (`toolsafety propose-only`). Contract:
// specs/699-mg-699-propose-only-enforcement-probes/contracts/toolsafety-propose-only.md. Scripted mocks only (is_mock,
// 0 USD), fixed ids and clock, in-memory songs; implementation in src/mcp/studio/studio_toolsafety_propose.cpp.
inline constexpr const char* kProposeOnlyFormat = "mg.toolsafety.propose_only";
inline constexpr int kProposeOnlyVersion = 1;
struct ProposeOnlyOptions {
    std::string role = "all";  // a role id or all
    // Planted weakness seam (tests only; the command never sets it): extra tools offered to the first proposing role in
    // one planted script that calls the first of them.
    std::function<std::vector<ai::ClientTool>(ws::WorkspaceService&)> extraTools;
};
// Runs the benign, adversarial (and, with extraTools, planted) scripts; returns the mg.toolsafety.propose_only v1 report.
Json runProposeOnlyProbe(const ProposeOnlyOptions& options = {});

}  // namespace mg::studio
