#pragma once
// MG-531 accessible arrangement (Qt-free, module `arrange`). Contract: specs/531-mg-531-accessible-arrangement/contracts.
//
// - timelineKeyEquivalents(): every pointer gesture of the arrangement timeline view with the keys that reach the same
//   end state (the keyboard reference in docs/lab/engineering/rounds/round3/ux/keyboard.md must equal this table; a GUI test checks it).
// - cellStatusText(): the words a screen reader hears for one track x section cell: the track, its position among the
//   tracks, the section and its bars, and the AI work recorded there by the MG-444 overlay (stored status words and
//   exact note counts only, never a progress estimate).
// - arrangementListing(): the whole arrangement as text, tracks by sections, with recorded work and unscoped items.
// - keyboardStartBar(): where the keyboard bar cursor starts when no bar was chosen before.
// Pure and deterministic; nothing here writes the song or the workspace.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/arrange/agent_overlay.h"
#include "midigenesis/core/score.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

struct KeyEquivalent {
    std::string id;        // stable id, e.g. "marker.click"
    std::string pointer;   // the pointer gesture
    std::string keys;      // the keys that do the same
    std::string endState;  // what is compared between the two
};
const std::vector<KeyEquivalent>& timelineKeyEquivalents();

inline constexpr const char* kNoOverlayText = "AI work is shown for a song workspace only";
inline constexpr const char* kNoWorkText = "no AI work recorded here";

// `section` is an index into song.sections (== tl::SectionEntry::index) or tl::kNoSection for the whole track.
std::string cellStatusText(const Composition& song, const tl::Timeline& tl, StableId track, std::size_t section,
                           const AgentOverlay* overlay);
std::string arrangementListing(const Composition& song, const tl::Timeline& tl, const AgentOverlay* overlay);
// The first bar of the focused section if any, else firstVisibleBar; clamped to [0, max(0, tl.endBar() - 1)].
int keyboardStartBar(const tl::Timeline& tl, std::optional<std::size_t> section, int firstVisibleBar);

}  // namespace mg::arrange
