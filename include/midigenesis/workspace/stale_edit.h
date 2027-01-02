#pragma once
// What the person is told when a prepared part no longer fits the song it was prepared on. Pure, Qt-free; no service
// access and nothing stored: the refusal itself stays with the workspace service (ws.service.stale).
// - MG-1623: which chords and keys changed in the bars of the part, as one warning sentence over the MG-1238 context rules.
//   Contract: specs/1623-mg-1623-song-workspace-musician-guard-part-5/contracts/stale-edit.md.
// - MG-1633: the same part prepared again on the current song, for the person to accept through the normal path.
//   Contract: specs/1633-mg-1633-song-workspace-musician-persist-part-1-of-2-part-4/contracts/reapplication.md.
// - MG-2169: whether a whole-song proposal made on an older version may be merged into the current song.
//   Contract: specs/2169-mg-2169-proposal-review-system-persist-part-2/contracts/merge-stale.md.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/workspace/stale_proposal.h"

namespace mg::ws {

// Ticks from the start of the first to the end of the last note that only one of the two songs has (compared per track id
// by start, duration, pitch, velocity and articulation); nullopt when no note differs.
std::optional<std::pair<Tick, Tick>> changedRange(const Composition& base, const Composition& prepared);

// The chords and key findings of contextFindings() in the bars of [begin, end); other kinds are not reported.
std::vector<ContextFinding> harmonyFindings(const Composition& base, const Composition& head, Tick begin, Tick end);

// "The harmony under this part changed after it was prepared: chords bars 5-6; key bars 5-8."; "" without a finding.
std::string harmonyWarning(const Composition& base, const Composition& head, Tick begin, Tick end);
// The same for the bars `prepared` changes; "" when it changes no note.
std::string harmonyWarning(const Composition& base, const Composition& head, const Composition& prepared);

struct Reapplication {
    edit::ScopedProposal proposal;    // on `head` (plus the part's empty new tracks) and the head token
    std::vector<StableId> newTracks;  // the ids of the part's new tracks on the head, ascending
    int notesAdded = 0, notesRemoved = 0;
};
// Places the notes of an out-of-date part, unchanged, on the current song. Commits nothing.
// `newTracks`: scope tracks the part creates (not on the head; they get unused ids there); `readTracks`: other tracks the
// part was made around. Refusals: ws.proposal.context_stale (something the part read changed in its bars, a scope track is
// gone, or the song has its own track of a new track's role), ws.service.locked (a scope track is locked),
// ws.proposal.semantic (a clash that neither the head nor the part on its first base had), regen.* (protected notes).
// MG-4968: `source`: the bars a motif answer was made from; other notes there on the head: ws.proposal.context_stale.
Result<Reapplication> prepareReapplication(const edit::ScopedProposal& stale, const std::vector<StableId>& newTracks,
                                           const std::vector<StableId>& readTracks, const Composition& head,
                                           const std::string& headToken, const std::optional<edit::RegenScope>& source = std::nullopt);

// `candidate` was made on `base`; `merged` is its three-way merge into the newer `head` (mergeEnvelopes, without conflicts).
// ws.proposal.context_stale: in the bars of the candidate's changed notes the chords, key, meter, sections or notes of
// its own tracks changed, or the head gained a track of the role of a track the candidate adds. A candidate that changes
// anything but notes and added tracks has the whole song as its bars and every track as its own.
// MG-4156 (contract specs/4156-mg-4156-stale-merge-after-tempo-change/contracts/stale-tempo.md): a tempo change of the head is
// never such a change (the meter is still compared). ws.merge.conflicts: the candidate and the head both changed the tempo, to
// different lists of tempos; the message names both with the place of every change ("the song 100 bpm, the proposal 90 bpm with
// 80 bpm from bar 9") and says how to keep either one.
// ws.proposal.semantic: `merged` has a clash that neither the head nor the candidate had.
Status checkStaleCandidate(const Composition& base, const Composition& candidate, const Composition& head, const Composition& merged);

}  // namespace mg::ws
