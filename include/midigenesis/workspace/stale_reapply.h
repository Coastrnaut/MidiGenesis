#pragma once
// Stale gesture: the intervening change and a reapply on the new head (MG-2440, extends MG-327).
// Contract: specs/2440-mg-2440-extends-mg-327-document-bridge/contracts/stale-reapply.md.
// When a person's gesture is refused as stale (ws.service.stale), a front end can list what was committed on the branch
// since the version the gesture started from, and carry the person's own change (base -> edited song) onto the current
// head with the three-way merge of MG-384. A clean result is stored as one manual edit of the person through the
// document bridge's normal stale, lock and read-only checks; a clash stores nothing. The stale refusal itself is
// unchanged: nothing here runs unless a caller asks. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct InterveningVersion {
    RevisionId revision;
    std::uint64_t sequence = 0;
    std::string kind;    // operation: create | manual_edit | approval | undo | ... (changeKindName)
    std::string author;  // actor label as stored with the version
    std::string scope;   // the version's scope label ("" when none)
};

struct InterveningChange {
    std::vector<InterveningVersion> versions;  // after the base, oldest first
    bool truncated = false;                    // kMaxHistoryLimit versions were read without reaching the base
};

struct ReapplyOutcome {
    InterveningChange intervening;
    std::vector<MergeConflict> conflicts;  // empty: the person's change fits on the head
    std::vector<std::string> applied;      // "<kind>:<identity>" taken from the person's change
    std::optional<RevisionEnvelope> proposed;  // the head with the person's change (clean previews only)
    std::optional<CommitResult> commit;    // set by reapplyGesture when stored
};

// The versions committed on `branch` after `base.revision`. Errors: ws.reapply.base (the base is not on the branch's
// first-parent line), service errors.
Result<InterveningChange> interveningChange(WorkspaceService& service, std::string_view branch, const Snapshot& base);

// What a reapply would do on the bridge's current head (after a refresh); never stores anything. Errors:
// ws.reapply.base, ws.bridge.noop (nothing of the person's change is missing from the head), merge and service errors.
Result<ReapplyOutcome> reapplyPreview(DocumentBridge& bridge, const Snapshot& base, const Composition& edited);

// Stores the person's change on the current head as one manual edit labelled "reapply: <label>". Errors:
// ws.reapply.conflicts (message: every clash as "kind:identity (reason)"; nothing stored), the preview's errors, and
// every refusal of DocumentBridge::edit (ws.service.stale, ws.service.locked, ws.store.read_only, ...).
Result<ReapplyOutcome> reapplyGesture(DocumentBridge& bridge, const Snapshot& base, const Composition& edited, std::string label);

}  // namespace mg::ws
