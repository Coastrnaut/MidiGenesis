#pragma once
// Revision restore (MG-386). Contract: specs/386-mg-386-revision-restore/contracts/revision-restore.md.
// Restoring appends one new version to the person's active branch whose content is exactly the chosen historical
// version (same envelope content hash): score, plan state, constraints and locks. Nothing is removed, rewritten or moved
// back; every intervening version stays reachable and restorable, and undo returns to the content before the restore
// (MG-379). The target is named by revision id (any branch), branch name or id (its head) or named version (MG-380). The
// new version records the restore target (MG-378 metadata) and a restore decision by the person, in one transaction
// with the version (MG-338). The preview compares the head with the target (MG-383 summary) and writes nothing.
// Refusals: nothing to restore (equal content), unknown target, stale head, locked material, read-only. No provider.
// Part of mg_core: no Qt, no network, no filesystem.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

struct RestorePreview {
    Snapshot head;            // current head of the branch
    Snapshot target;          // verified content to restore
    VersionDiff diff;         // head -> target
    std::string summary;      // diff.summary()
    bool nothingToRestore = false;  // target content equals the head content
};

// Errors: ws.restore.unknown, ws.service.branch, ws.blob.*, ws.envelope.*, ws.version.content, ws.store.*.
Result<RestorePreview> previewRestore(WorkspaceService& service, std::string_view branch, std::string_view target);

// The person's restore on the bridge's branch, prepared against the bridge's observed head. Errors: ws.restore.unknown,
// ws.restore.nothing, ws.service.{stale,locked,read_only}, ws.blob.*, ws.envelope.*, ws.store.*.
Result<CommitResult> restoreVersion(DocumentBridge& person, std::string_view target, std::string reason);

}  // namespace mg::ws
