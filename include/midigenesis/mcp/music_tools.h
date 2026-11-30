#pragma once
// Musical MCP tools (MG-186+). Registered by builtinRegistry() through the MG-183 registry only: typed, closed and bounded
// schemas, capabilities from the closed set, one side-effect class each. Read-only tools never change a session; tools that
// produce material return it as data or store it as a workspace candidate through mgl::applyTransaction (locks and base
// revisions enforced) and never write to disk. Toolservice layer: no Qt, no I/O.
//   MG-186 contract: specs/186-mg-186-read-only-inspection-tools/contracts/inspection.md
#include <cstddef>

namespace mg::mcp {

class ToolRegistry;

inline constexpr std::size_t kMaxToolResultBytes = 262144;  // compact JSON of a tool result (bounded context)
inline constexpr std::size_t kMaxToolTextBytes = 512;       // free-text fields in tool results

// score.summary, score.sections, score.notes, score.harmony, score.motifs, metrics.catalog, engines.search (MG-186)
void registerInspectionTools(ToolRegistry& r);

}  // namespace mg::mcp
