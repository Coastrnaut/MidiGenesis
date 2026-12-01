#pragma once
// Role tool-run ingestion (MG-362): adapts an MG-361 role tool run (the strict client tools offered to a role, the
// MG-174 tool-loop transcript and the staged proposals recorded by the propose handlers) to the core ingestion check
// orch::ingestToolRun. A run whose main branch head changed while the tools were in use is quarantined
// (ingest.main_changed). Nothing is executed, written or approved here. Toolservice layer: no Qt, no network.
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::mcp {

// The staged proposals of a run as core references.
std::vector<orch::StagedCandidateRef> stagedRefs(const RoleToolRun& run);

orch::ToolRunVerdict ingestRoleToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const orch::IngestScope& scope,
                                       const std::vector<ai::ClientTool>& offered, const ai::ToolLoopResult& loop, const RoleToolRun& run,
                                       const orch::IngestOptions& options = {});

}  // namespace mg::mcp
