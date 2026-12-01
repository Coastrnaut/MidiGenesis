#pragma once
// Before/after note diff (MG-498). Contract: specs/498-mg-498-before-after-note-diff/contracts/note-diff.md.
// The exact note-level difference between a stored candidate (MG-363) and its base version, or between two stored
// candidates of the same base, labelled for people: every added, removed and changed note by stable note ID with track,
// bar and beat, pitch name, length and velocity, and for a changed note the exact fields that changed (track, start,
// pitch, duration, velocity) as before -> after. Each change carries a non-colour cue (+ added, x removed, ~ changed)
// and a "locked" mark when it touches a locked note. Built on the MG-427 proposal diff (the same entries and order the
// roll overlay draws), so the list and the overlay can never disagree. Reads only: no write, no provider. Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/proposal.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class NoteField { Track, Start, Pitch, Duration, Velocity };
std::string_view noteFieldName(NoteField f);  // track | start | pitch | duration | velocity

struct LabelledNoteChange {
    roll::ChangeKind kind = roll::ChangeKind::Added;
    StableId note = 0;
    std::optional<roll::NoteItem> before, after;
    std::vector<NoteField> fields;  // changed only, in enum order; empty for added/removed
    std::string track;              // shown track name (after; before for removed)
    int bar = 1, beat = 1;          // 1-based onset of the shown side
    bool locked = false;
    std::string cue;    // "+", "x" or "~" (with "L" prefix when locked)
    std::string label;  // "Added", "Removed" or "Changed: pitch, velocity"
    std::string text;   // full readable line
    bool operator==(const LabelledNoteChange&) const = default;
};

struct NoteDiff {
    std::string beforeLabel, afterLabel;
    roll::ProposalDiff diff;  // MG-427 entries (overlay input)
    std::vector<LabelledNoteChange> changes;  // same order as diff.entries
    std::size_t added = 0, removed = 0, changed = 0, unchanged = 0, locked = 0;
    std::string summary() const;  // "3 added, 1 removed, 2 changed, 40 unchanged" (+ ", 1 locked")
    std::string text() const;     // summary, legend and one line per change
};

// Pure. Errors: pianoroll.proposal_* (a song outside the roll domain).
Result<NoteDiff> diffNotes(const Composition& before, const Composition& after, std::string beforeLabel = "before",
                           std::string afterLabel = "after");

struct CandidateNoteDiff {
    std::string candidate;      // the "after" candidate record hash
    std::string baseCandidate;  // "" = the base version is "before"; else the "before" candidate record hash
    ws::RevisionId baseRevision;
    Composition before, after;
    NoteDiff diff;
};
// `before` empty: candidate vs its base version. Otherwise both candidates must share the base (orch.diff.base).
// Errors: cand.*, ws.blob.*, ws.service.*, orch.diff.base, pianoroll.proposal_*.
Result<CandidateNoteDiff> candidateNoteDiff(ws::WorkspaceService& song, std::string_view candidate, std::string_view before = {});

}  // namespace mg::orch
