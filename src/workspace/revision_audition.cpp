// Listening to an earlier version (MG-2479). See include/midigenesis/workspace/revision_audition.h.
#include "midigenesis/workspace/revision_audition.h"

#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

Result<Audition> beginAudition(WorkspaceService& service, std::string_view branch, std::string_view target, PlaybackPosition now) {
    const auto newest = service.history(branch, 1);  // the record only: a damaged current version does not stop the listening
    if (!newest.ok()) return newest.error();
    auto found = resolveVersionRef(service, target);
    if (!found.ok()) return found.error().code == "ws.diff.unknown" ? Error{"ws.restore.unknown", found.error().message} : found.error();
    Audition a;
    a.version = std::move(found).take();
    a.score = a.version.envelope.score;
    a.resumeAt = now;
    a.isHead = !newest->empty() && newest->front().record.id == a.version.revision.id;
    a.label = "Listening to version " + std::to_string(a.version.revision.sequence) + " of " + a.version.branch.name + ", saved " +
              formatUtc(a.version.revision.createdAt) + (a.isHead ? " (the current version)" : "");
    return a;
}

Result<AuditionEnd> endAudition(WorkspaceService& service, std::string_view branch, const Audition& audition) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    AuditionEnd end;
    end.head = std::move(head).take();
    end.score = end.head.envelope.score;
    end.resumeAt = audition.resumeAt;
    return end;
}

Result<BrowseState> browseState(WorkspaceService& service, std::string_view branch, PlaybackPosition now) {
    const auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    const auto undo = service.undoState(branch);
    if (!undo.ok()) return undo.error();
    const auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    const auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    BrowseState s;
    s.headToken = head->token.str();
    s.branchId = head->branch.id.str();
    s.undoDepth = undo->undoDepth;
    s.position = now;
    s.versionCount = graph->size();
    for (const BranchRecord& b : branches.value()) s.branchHeads.emplace_back(b.id.str(), b.head ? b.head->str() : std::string());
    return s;
}

bool sameBrowseState(const BrowseState& a, const BrowseState& b) { return a == b; }

}  // namespace mg::ws
