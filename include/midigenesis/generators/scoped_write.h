#pragma once
// Proposals for writes the person chose in the studio (MG-3575): Regenerate selection (Ctrl+R) and Generate with an
// extension. Engines work on copies; a proposal names its base and its exact scope, and nothing reaches the song until
// the person accepts it (StudioDocument::approve). Qt-free: built on the MG-1059 scoped proposal and its check.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/generators/edit.h"

namespace mg::edit {

// MG-3575: one proposal for one track and the exact ticks the person selected.
struct SelectionProposal {
    ScopedProposal proposal;      // scope: {track}, [selectionStart, selectionEnd)
    int readStartBar = 0;         // bars the engine read, from 0, [readStartBar, readEndBar)
    int readEndBar = 0;
    int added = 0;                // notes of the track that are new in the result
    int removed = 0;              // notes of the track that are not in the result
    int leftOutProtected = 0;     // new notes left out because they would sound in locked material
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: what the pad and bass guard repaired (only with the guard)
};

// Regenerates the whole bars around [selectionStart, selectionEnd) of `track` on a copy, then keeps from that copy only
// new notes with an onset inside the selection (collision and clip rule of MG-1059 against the kept notes and the
// selection end). Every note of the song that starts outside the selection, and every protected note, stays. `base` is
// never changed. Refusals: regen.no_selection, regen.no_track, regen.locked, regen.outside_scope, regen.lock_violation
// and the errors of regenerateRegion. guardPadBass: RegenSpec::guardPadBass (MG-1544; unset = the song's setting).
Result<SelectionProposal> proposeSelectionRegeneration(const Composition& base, std::string baseToken, StableId track,
                                                       Tick selectionStart, Tick selectionEnd, std::uint64_t seed,
                                                       const std::optional<bool>& guardPadBass = std::nullopt);

// Adds `fresh` (an extension's notes) beside the notes of `track`: nothing of the song is removed. Notes with an onset
// outside the selection are dropped; the rest are clipped to the selection end and follow the collision rule; a note
// that would sound in a locked section or a notes region lock is left out and counted. extension.empty when no note
// remains. Other refusals as proposeSelectionRegeneration.
Result<SelectionProposal> proposeExtensionInsert(const Composition& base, std::string baseToken, StableId track,
                                                 Tick selectionStart, Tick selectionEnd, std::vector<Note> fresh);

// One line for the person: "Proposal for <track>: selection <bar.beat>-<bar.beat>, the engine read bars a-b; N notes
// added, M removed[, K left out because of locks]. Nothing is changed until you accept it."
std::string selectionProposalText(const Composition& base, const SelectionProposal& p);

// MG-3576: "Use variant". Adopts from `variant` only the notes of the tracks whose notes differ, over the whole song,
// as one scoped proposal on `base` (new notes get ids from the base). Nothing else of the variant is adopted (its
// lineage, a track's recorded engine name, chords, tempo, other tracks). MG-3579 F4: protected notes of the song stay;
// a variant note with the same content as one (pitch, start, length, velocity) is that note, a variant note that would
// sound in a locked range is skipped, and the rest is adopted. Refusals: variant.other_song (the track ids differ),
// variant.unchanged (no track's notes differ apart from protected ones), regen.locked (unreadable region locks), and
// the scope check's regen.lock_violation / regen.outside_scope.
Result<ScopedProposal> adoptVariant(const Composition& base, std::string baseToken, const Composition& variant);

}  // namespace mg::edit
