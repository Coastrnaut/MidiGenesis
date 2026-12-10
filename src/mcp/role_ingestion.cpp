// Role tool-run ingestion (MG-362). See include/midigenesis/mcp/role_ingestion.h.
#include "midigenesis/mcp/role_ingestion.h"

namespace mg::mcp {

std::vector<orch::StagedCandidateRef> stagedRefs(const RoleToolRun& run) {
    std::vector<orch::StagedCandidateRef> out;
    out.reserve(run.proposals.size());
    for (const auto& p : run.proposals) out.push_back(orch::StagedCandidateRef{p.tool, p.candidateRevision, p.candidateBranch, p.candidateHash, p.baseToken});
    return out;
}

orch::ToolRunVerdict ingestRoleToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const orch::IngestScope& scope,
                                       const std::vector<ai::ClientTool>& offered, const ai::ToolLoopResult& loop, const RoleToolRun& run,
                                       const orch::IngestOptions& options) {
    std::vector<ai::ToolDefinition> defs;
    defs.reserve(offered.size());
    for (const auto& t : offered) defs.push_back(t.definition);
    auto v = orch::ingestToolRun(song, base, scope, defs, loop.transcript, stagedRefs(run), options);
    if (run.mainChanged) {
        v.issues.push_back(orch::IngestIssue{"ingest.main_changed", "/main", "the main branch head changed while the role used its tools"});
        if (v.outcome != orch::IngestOutcome::Quarantined) {
            v.outcome = orch::IngestOutcome::Quarantined;
            for (auto& s : v.staged) v.withheld.push_back(std::move(s));
            v.staged.clear();
        }
    }
    return v;
}

}  // namespace mg::mcp
