#pragma once
// Per-role MCP tool sets (MG-361, owner amendment 2026-12-01). Contract: specs/361-mg-361-role-context/contracts/role-context.md.
// A versioned data table naming, for each of the 20 role profiles, the small curated set of MidiGenesis musical tools
// (read, analyze, propose) that a Claude or local Qwen provider may be offered through the strict client tool loop -
// never the whole registry (definitions are sent and billed on every request and long lists lower selection accuracy:
// sources S580, S581, S584, S586). Offline-only roles get no tools; only roles whose contract proposes changes get a
// propose tool. Each entry also lists the optional input parameters that are offered (the provider's strict-mode limits
// count optional parameters across all tools: S582). Admission against the actual registry (classes, side effects,
// strict projection) is checked by the MCP bridge (include/midigenesis/mcp/role_tools.h). Part of mg_core: data only.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::orch {

inline constexpr int kRoleToolSetVersion = 1;
inline constexpr std::size_t kMaxRoleTools = 12;
inline constexpr const char* kRoleToolsSchema = "mg.role.tools/1";

enum class ToolClass { Read, Analyze, Propose };
std::string_view toolClassName(ToolClass c);  // read | analyze | propose
std::optional<ToolClass> toolClassFromName(std::string_view name);

struct RoleToolEntry {
    std::string tool;                   // MCP tool name, e.g. "song.read"
    ToolClass cls = ToolClass::Read;    // declared class (checked against the registry by the bridge)
    std::vector<std::string> optional;  // optional input parameters offered to the model
};

struct RoleToolSet {
    std::string role;
    std::vector<RoleToolEntry> tools;  // at most kMaxRoleTools
};

// The 20 sets in role-profile order.
const std::vector<RoleToolSet>& roleToolSets();
const RoleToolSet* roleToolSet(std::string_view role);  // null for an unknown role
std::vector<std::string> roleToolNames(std::string_view role);  // MCP names, table order; empty for unknown roles
// Core rules (no registry): every built-in role exactly once and no unknown role, at most 12 tools, unique names per
// role, empty sets for roles that never consult a provider, propose entries only for roles that propose changes.
// One message per problem; empty = valid.
std::vector<std::string> roleToolSetProblems(const std::vector<RoleToolSet>& sets);
// {"schema":"mg.role.tools/1","version":1,"roles":[{"role","tools":[{"tool","class","optional":[...]}]}]}
Json roleToolSetsToJson();

}  // namespace mg::orch
