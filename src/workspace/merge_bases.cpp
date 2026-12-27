// Merge base report (MG-1642 AC-3). Contract:
// specs/1642-mg-1642-song-workspace-musician-present-part-1-of-2/contracts/history-and-merge.md (research R2).
#include "midigenesis/workspace/merge_bases.h"

#include <string>

namespace mg::ws {

Result<MergeBaseReport> mergeBaseReport(WorkspaceService& service, std::string_view currentRef, std::string_view incomingRef) {
    using R = Result<MergeBaseReport>;
    auto current = resolveVersionRef(service, currentRef);
    if (!current.ok()) return current.error();
    auto incoming = resolveVersionRef(service, incomingRef);
    if (!incoming.ok()) return incoming.error();
    auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    const auto bases = graph.value().mergeBases(current->revision.id, incoming->revision.id);
    if (bases.empty())
        return R::fail("ws.merge.unrelated", "'" + std::string(currentRef) + "' and '" + std::string(incomingRef) + "' share no version");
    MergeBaseReport report;
    for (const auto& base : bases) {
        auto snap = service.snapshotAt(base.str());
        if (!snap.ok()) return snap.error();
        report.bases.push_back(BaseChanges{base, diffEnvelopes(snap->envelope, current->envelope), diffEnvelopes(snap->envelope, incoming->envelope)});
    }
    return report;
}

}  // namespace mg::ws
