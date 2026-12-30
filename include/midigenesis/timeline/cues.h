#pragma once
// MG-532 noncolour cues (Qt-free, module `timeline`). Contract: specs/532-mg-532-noncolor-cues/contracts/cues.md.
//
// A catalogue of every state the studio distinguishes for locks, proposal status and layers, per surface (piano-roll
// note and layer, timeline lane header, clip, section marker and lane selection, overlay status, approvals list), with the outline,
// fill pattern and text the product draws for it. The roll entries come from roll::cuesFor and the timeline entries
// from the same functions buildTimelineDrawList uses, the words from status_words.h, so the
// catalogue cannot drift from what is painted. The audit
// reports any two states of one surface that differ only by colour. The cue board draws one tile per state, every
// tile of a surface in the same track colour, so a rendered check under simulated colour vision can only succeed
// through noncolour cues. View state only; nothing here touches the song.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::tl {

enum class CueCategory { Lock, Proposal, Layer };
std::string_view cueCategoryName(CueCategory c);  // lock | proposal | layer

struct CueState {
    CueCategory category = CueCategory::Lock;
    std::string surface;  // roll.note, roll.layer, timeline.lane_header, timeline.clip, timeline.marker, timeline.lane_selection, overlay.status, approvals.status
    std::string state;
    roll::Outline outline = roll::Outline::None;
    roll::FillPattern pattern = roll::FillPattern::Solid;
    std::string text;  // badge or words drawn with the state
};

struct CueDefect {
    std::string surface, a, b, reason;
};

// The single source of the timeline's clip and marker outlines (used by buildTimelineDrawList).
roll::Outline clipOutline(bool locked);    // locked: Dashed; else None
roll::Outline markerOutline(bool locked);  // locked: Dashed; else Thin

std::vector<CueState> cueCatalog(const roll::TrackPalette& p, roll::Theme t);
// Pairs of states on one surface (and category) whose outline, pattern and text are all equal.
std::vector<CueDefect> cueDefects(const std::vector<CueState>& states);

inline constexpr int kCueTileWidth = 72;
inline constexpr int kCueTileHeight = 28;
struct CueTile {
    std::size_t state = 0;  // index into the catalogue
    roll::PixelRect rect;
};
struct CueBoard {
    roll::DrawList list;
    std::vector<CueTile> tiles;
};
// One row per surface, tiles at 8 px spacing on the theme canvas; every tile of a surface uses the colour of track 1.
CueBoard cueBoard(const std::vector<CueState>& states, const roll::TrackPalette& p, roll::Theme t);

}  // namespace mg::tl
