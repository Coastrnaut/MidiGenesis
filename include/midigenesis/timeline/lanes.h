#pragma once
// Arrangement timeline: coloured track lanes, density thumbnails and mute/solo/lock cues (MG-434). Qt-free.
// Contract: specs/434-mg-434-track-lanes/contracts/lanes-contract.md.
// Lane colours come from the MG-410 trackStyle() function the piano roll uses (same palette, theme and layer entry),
// so both views show the same colour and pattern for a stable track ID. Thumbnails are exact per-column counts of
// sounding notes from the MG-407 scene's interval index.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/render.h"

namespace mg::tl {

// = roll::trackStyle(p, id, t, layers ? layers->find(id) : nullptr)
roll::TrackStyle laneStyle(const roll::TrackPalette& p, StableId id, roll::Theme t, const roll::TrackLayerModel* layers);

struct TickSpan {
    Tick begin = 0;
    Tick end = 0;
};
// Column x covers [a, b) with a = firstTickAtX(x), b = max(a + 1, firstTickAtX(x + 1)).
TickSpan columnSpan(const roll::Viewport& vp, std::int64_t x);

struct DensityStrip {
    std::vector<std::uint32_t> counts;  // one per column 0..vp.width-1
    std::uint32_t max = 0;
};
// Notes of `items` overlapping each column span (start < b and end > a). Null items -> all zero.
DensityStrip densityStrip(const roll::TrackItems* items, const roll::Viewport& vp);

struct LaneCues {
    std::string badges;       // "M", "S", "L" in that order, space separated
    std::string description;  // "<name>, track <id>: <n> notes in <c> clips[, muted][, solo][, locked][, silent ...]"
    bool silencedBySolo = false;
};
bool anySolo(const Timeline& tl);
LaneCues laneCues(const TrackLane& lane, bool anySolo);

// Lane index under widget y (lanes start at layout.lanesY()); nullopt above the lanes or past the last lane.
std::optional<std::size_t> laneAt(const TimelineLayout& l, std::int64_t y, std::size_t laneCount);
int laneTop(const TimelineLayout& l, std::size_t lane);
// Clip block in canvas coordinates: x0 = x(begin), x1 = max(x0 + 1, x(end)), y = laneTop + 2, h = laneHeight - 4.
roll::PixelRect clipRect(const Clip& c, const roll::Viewport& vp, int laneTop, int laneHeight);

}  // namespace mg::tl
