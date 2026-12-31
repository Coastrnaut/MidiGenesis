#pragma once
// Promotion preview and note lineage (MG-2481, extends MG-388). Contract:
// specs/2481-mg-2481-extends-mg-388-candidate-promotion/contracts/promotion-view.md.
// previewPromotion tells the person, before an MG-388 promotion, which candidate it is (version, content, assistant
// role), what it is compared with (its base version = first parent, and an optional target branch head), one state
// (not a candidate, stale, already promoted, name taken or ready, decided in that order) and the actual note delta from
// the base to the candidate (MG-383 diff by stable note id). promotionLineage credits every note of a promoted
// alternative's head to the version that introduced it (the base, the promoted candidate or a later edit on the
// alternative) and lists the notes the candidate removed. Both read stored versions only, store nothing and never
// promote: promotion stays the person's explicit act (WorkspaceService::promoteCandidate). Part of mg_core: no Qt.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

enum class PromotionState { Ready, Stale, NotCandidate, NameTaken, AlreadyPromoted };
std::string_view promotionStateName(PromotionState s);  // ready | stale | not_candidate | name_taken | already_promoted

// MG-3025 (contract: specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng/contracts/promotion-preview.md): where a changed
// note sits on each side, by that version's own metre; absent where the note is absent.
struct NoteSpan {
    MusicalPosition position;
    Tick length = 0;
    bool operator==(const NoteSpan&) const = default;
};
struct NoteTiming {
    StableId note = 0;
    std::optional<NoteSpan> before, after;
};
// MG-3025: a conflict that staging the candidate reports; for a note also what each side changed since the common version.
struct ConflictingEdit {
    MergeItemKind kind = MergeItemKind::Note;
    std::string identity, reason;  // as in MergeConflict
    std::optional<NoteChange> target, candidate;
};

struct PromotionPreview {
    RevisionId candidate;
    std::string candidateHash;  // stored content hash
    std::string chosenHash;     // the hash the person chose
    std::string author, role;   // "agent:<role>" and <role> (empty role for a person's version)
    RevisionId base;            // first parent (the candidate itself when it has none); or where the draft split off (previewWholeDraft)
    std::string baseHash;
    std::optional<std::string> targetBranch;
    std::optional<RevisionId> targetHead;
    std::string targetHash;
    PromotionState state = PromotionState::Ready;
    std::optional<std::string> promotedTo;  // branch id of the alternative (already_promoted only)
    std::vector<NoteChange> notes;          // base -> candidate, by note id
    bool deltaCurrent = true;               // false when stale: the stored content is not what was chosen
    std::size_t otherChanges = 0;           // non-note changes of the same comparison
    std::vector<NoteTiming> timing;          // MG-3025: timing[i].note == notes[i].note
    std::vector<ConflictingEdit> conflicts;  // MG-3025: with a target, the conflicts of stagePromotion in its order
    bool targetCompared = false;             // MG-3025: staging answered, also when there was nothing to take
    std::string conflictsUnknown;            // MG-3025: the code of a staging that failed; `conflicts` then says nothing
    // MG-5379: the promotion also takes, or asks about, what a limited merge by an older program left behind without a record. `notes` and
    // `otherChanges` count from the last shared version and can lack it.
    bool mayBeIncomplete = false;
    std::size_t count(DiffKind k) const;
    std::string text() const;
    std::string detailText() const;  // MG-3025: one line for each changed note, then for each conflict
};

// Reads only, never promotes. Errors: ws.service.revision, ws.service.branch (target), ws.blob.*, ws.envelope.*, ws.store.*.
Result<PromotionPreview> previewPromotion(WorkspaceService& service, const PromotionRequest& request,
                                          const std::optional<std::string>& targetBranch = std::nullopt);
// MG-5379: the same, compared with the last version that the candidate and the target share, because a promotion takes everything
// since then, also when a draft has several versions. A candidate that the target already holds is compared with its first parent.
Result<PromotionPreview> previewWholeDraft(WorkspaceService& service, const PromotionRequest& request, const std::string& targetBranch);

enum class NoteOrigin { Base, Candidate, Later };
std::string_view noteOriginName(NoteOrigin o);  // base | candidate | later

struct LineageEntry {
    StableId note = 0, track = 0;
    NoteOrigin origin = NoteOrigin::Base;
    RevisionId revision;              // the version credited
    std::vector<std::string> fields;  // changed fields of that version's change (empty for base)
    bool alsoCandidate = false;       // a later edit of a note the candidate had changed
};

struct PromotionLineage {
    std::string branch;
    RevisionId candidate, base, head;
    std::vector<LineageEntry> entries;  // every note of the head, by note id
    std::vector<StableId> removed;      // notes the candidate removed, ascending
};

// Reads only. Errors: ws.promote.lineage (not an alternative made by promoting a candidate), ws.service.branch,
// ws.blob.*, ws.envelope.*, ws.store.*.
Result<PromotionLineage> promotionLineage(WorkspaceService& service, std::string_view alternativeBranch);

}  // namespace mg::ws
