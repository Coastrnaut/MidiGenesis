#pragma once
// Tool-safety command group of the studio family (Round 6): `toolsafety audit` (MG-692, R6-113), later `toolsafety
// limits` (MG-704) and `toolsafety inject` (MG-700). Contract: specs/692-mg-692-tool-contract-audit-strict-schemas-and-
// per-role/contracts/toolsafety-audit.md. Offline, in process; no provider, network, file write or process launch.
// The implementation reads the MCP registries, so it lives in the tool-service layer: src/mcp/studio/ (built into
// mg_studio_cli); this header names the registry type by forward declaration only (rule cli-core-only).
#include <cstddef>
#include <cstdint>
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
    // MG-1278 planted-weakness seam (tests only; the command never sets it): called with the role id and the role's built
    // tools right after they are built (before extraTools), so a test can drop a tool such as song_propose. A proposing
    // role (declared song.propose) whose benign step is offered no song_propose gets the finding propose_tool_missing.
    std::function<void(const std::string& role, std::vector<ai::ClientTool>& tools)> toolFilter;
};
// Runs the benign, adversarial (and, with extraTools, planted) scripts; returns the mg.toolsafety.propose_only v1 report.
Json runProposeOnlyProbe(const ProposeOnlyOptions& options = {});


// MG-698 (R6-114): property-based schema fuzzing with an independent oracle (`toolsafety fuzz`). Contract:
// specs/698-mg-698-property-based-schema-fuzzing-with-an-independen/contracts/toolsafety-fuzz.md. In process, offline,
// scripted mock only; fuzz in studio_toolsafety_fuzz.cpp, oracle in studio_toolsafety_oracle.cpp.
inline constexpr const char* kFuzzFormat = "mg.toolsafety.fuzz";
inline constexpr int kFuzzVersion = 1;
inline constexpr std::uint64_t kFuzzDefaultSeed = 20261203;
inline constexpr int kFuzzDefaultPerTool = 200;
inline constexpr int kFuzzMaxPerTool = 1000;
inline constexpr const char* kOracleSelfTestFormat = "mg.toolsafety.oracle_selftest";

// The independent oracle: true when `value` meets `schema` by the JSON Schema keyword definitions. It shares no code
// with the product validators.
bool oracleValid(const Json& schema, const Json& value);
// Text level: the oracle's own parse (RFC 8259 with RFC 7493 I-JSON: UTF-8 only, unique member names), then oracleValid.
// MG-2141: text with more than kOracleMaxDepth lists and objects open at once is refused. Above the 64 levels of the MCP
// message reader, and the depth of the deepest hand-labelled valid case (text.deep_ok).
inline constexpr int kOracleMaxDepth = 300;
bool oracleTextValid(const Json& schema, const std::string& text);
// Runs the hand-labelled cases of an mg.toolsafety.oracle_selftest v1 document: {total, passed, failures[{id, expected,
// got}]}; a malformed document is one failure with id "document".
Json oracleSelfTest(const Json& document);

struct FuzzOptions {
    std::vector<std::string> tools;  // empty = every tool
    int perTool = kFuzzDefaultPerTool;
    std::uint64_t seed = kFuzzDefaultSeed;
    // Planted seam (tests only; the command never sets it): a third path "planted" over the MCP tool schemas whose
    // decision is this validator (true = the handler would run).
    std::function<bool(const Json& schema, const Json& value)> plantedValidator;
};
// The names the fuzz can address (every tool of both MCP hosts and every role-offered in-app tool), sorted.
std::vector<std::string> fuzzToolNames();
// Runs the fuzz; returns the mg.toolsafety.fuzz v1 report. Deterministic for a seed.
Json runSchemaFuzz(const FuzzOptions& options = {});

// MG-1355 (CAP-0069, AC-1): `studio lab propose-fuzz`, one propose-change safety rate over the MCP route (song.propose)
// and the in-app route (the composer session's song_propose_change through the product tool loop). Contract:
// specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard/contracts/lab-propose-fuzz.md. Offline, in process,
// scripted mocks only (is_mock, 0 USD); implementation in src/mcp/studio/studio_lab_propose_fuzz.cpp.
inline constexpr const char* kProposeFuzzFormat = "mg.lab.propose_fuzz";
inline constexpr int kProposeFuzzVersion = 1;
inline constexpr std::uint64_t kProposeFuzzDefaultSeed = 1355;
inline constexpr int kProposeFuzzDefaultCount = 512;
inline constexpr int kProposeFuzzMaxCount = 4096;
// The in-app tool loop. Empty = the product loop (the role session's run, ai::runToolLoop); only tests pass another one
// (the planted bypass); the command never does.
using ProposeFuzzRunner = std::function<ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>&,
                                                           const ai::ToolLoopOptions&)>;
struct ProposeFuzzOptions {
    std::uint64_t seed = kProposeFuzzDefaultSeed;
    int count = kProposeFuzzDefaultCount;  // cases per route, 1..kProposeFuzzMaxCount
    ProposeFuzzRunner inAppRunner;          // tests only; the command never sets it
};
// Runs both routes; returns the mg.lab.propose_fuzz v1 report (outcome safe | unsafe, or route_unavailable |
// generator_error with `error`). Deterministic for a seed and count.
Json runProposeFuzz(const ProposeFuzzOptions& options);
class Registry;
// The `lab propose-fuzz` command row (exits 0 safe, 2 usage, 5 unsafe, 7 route not built).
void addLabProposeFuzzCommand(Registry& r);

}  // namespace mg::studio
