#pragma once
// Layered piano roll: read-only proposal overlay (MG-427). Qt-free, part of mg_core.
// A proposal is a candidate song. diffProposal compares it with the base song by stable note ID (added / removed /
// changed), appendProposalOverlay draws the changes over the roll in the track colours with non-colour cues (pattern,
// outline, badge) and proposalLines writes the accessible textual diff. Nothing here changes either song: the overlay
// lives in the Overlay/Label draw layers, which hit testing and drawnNotes() never consider. The preview is bound to
// a content fingerprint of its base; a roll showing a song with a different fingerprint must drop it (stale).
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"

namespace mg::roll {

inline constexpr std::size_t kProposalTextCap = 500;

// FNV-1a 64 over: track count, each track (song order) ID, lock, channel, item count and every NoteItem field
// (ID, track, start, duration, pitch, velocity, lock); then the time map (ticks per quarter and meter changes) when given.
std::uint64_t sceneFingerprint(const Scene& scene, const TimeMap* timeMap);

enum class ChangeKind : std::uint8_t { Added, Removed, Changed };

struct ProposalEntry {
    ChangeKind kind = ChangeKind::Added;
    StableId noteId = 0;
    NoteItem before{};  // Removed, Changed
    NoteItem after{};   // Added, Changed
    bool locked = false;           // before.locked || after.locked (FR-008)
    std::size_t trackOrder = 0;    // song order of the shown track (after for Added/Changed, before for Removed)
    StableId shownTrack() const { return kind == ChangeKind::Removed ? before.trackId : after.trackId; }
    Tick sortTick() const { return kind == ChangeKind::Removed ? before.start : after.start; }
    bool operator==(const ProposalEntry&) const = default;
};

struct ProposalDiff {
    std::uint64_t baseFingerprint = 0;
    std::uint64_t candidateFingerprint = 0;
    std::vector<ProposalEntry> entries;  // FR-009 order: sortTick, trackOrder, shown pitch, note ID
    std::size_t added = 0, removed = 0, changed = 0, locked = 0, tracks = 0;
    bool empty() const { return entries.empty(); }
};

// Errors: pianoroll.proposal_invalid_base / pianoroll.proposal_invalid_candidate (scene build failed; the message
// names the scene error code), pianoroll.proposal_invalid_note (a note outside the scene domain in either song).
Result<ProposalDiff> diffProposal(const Composition& base, const Composition& candidate);

// "Proposal: 3 added, 1 removed, 2 changed in 2 tracks" (+ ", 1 locked") or "Proposal: no changes".
std::string proposalSummary(const ProposalDiff& diff);

// One line per change (FR-004/FR-009). Track names and the time map come from `names` (the base song; tracks only in
// the candidate are named by ID). Lines beyond `cap` are replaced by one "and N more changes" line. With `order`,
// changes on hidden layers end with " (track hidden)"; locked ones end with " (locked: cannot be applied)".
std::vector<std::string> proposalLines(const ProposalDiff& diff, const Composition& names,
                                       std::size_t cap = kProposalTextCap, const LayerOrder* order = nullptr);

// Appends the overlay (Overlay layer rectangles, Label layer badges) before any existing Label batch. Added:
// Diagonal + Thick + "+"; Removed: CrossHatch + Dashed + "x"; Changed: old place no fill + Dashed, new place Dots +
// Thick + "~"; "L" is prefixed for locked changes. Fill/stroke use theme.trackColor of the shown track. Entries on
// hidden layers (or tracks unknown to `order`) are skipped; rectangles are culled to the list's extent.
void appendProposalOverlay(DrawList& list, const ProposalDiff& diff, const LayerOrder& order, const Viewport& vp,
                           const RenderTheme& theme);

}  // namespace mg::roll
