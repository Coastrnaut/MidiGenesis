#pragma once
// Tool-safety command group of the studio family (Round 6): `toolsafety audit` (MG-692, R6-113), later `toolsafety
// limits` (MG-704) and `toolsafety inject` (MG-700). Contract: specs/692-mg-692-tool-contract-audit-strict-schemas-and-
// per-role/contracts/toolsafety-audit.md. Offline, in process; no provider, network, file write or process launch.
// The implementation reads the MCP registries, so it lives in the tool-service layer: src/mcp/studio/ (built into
// mg_studio_cli); this header names the registry type by forward declaration only (rule cli-core-only).
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/role_tools.h"

namespace mg::mcp {
class ToolRegistry;
}  // namespace mg::mcp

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

}  // namespace mg::studio
