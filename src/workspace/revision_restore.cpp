// Revision restore (MG-386). See include/midigenesis/workspace/revision_restore.h.
#include "midigenesis/workspace/revision_restore.h"

namespace mg::ws {

namespace {
Result<Snapshot> target(WorkspaceService& service, std::string_view what) {
    auto s = resolveVersionRef(service, what);
    if (!s.ok() && s.error().code == "ws.diff.unknown") return Error{"ws.restore.unknown", s.error().message};
    return s;
}
}  // namespace

Result<RestorePreview> previewRestore(WorkspaceService& service, std::string_view branch, std::string_view what) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    auto t = target(service, what);
    if (!t.ok()) return t.error();
    RestorePreview p;
    p.head = std::move(head).take();
    p.target = std::move(t).take();
    p.diff = diffEnvelopes(p.head.envelope, p.target.envelope);
    p.summary = p.diff.summary();
    p.nothingToRestore = p.head.token.contentHash == p.target.token.contentHash;
    return p;
}

Result<CommitResult> restoreVersion(DocumentBridge& person, std::string_view what, std::string reason) {
    auto t = target(person.service(), what);
    if (!t.ok()) return t.error();
    if (t->token.contentHash == person.head().token.contentHash)
        return Error{"ws.restore.nothing", "the chosen version has the same content as the current one; nothing to restore"};
    return person.restoreTo(t.value(), reason.empty() ? "restore " + t->revision.id.str() : std::move(reason));
}

}  // namespace mg::ws
