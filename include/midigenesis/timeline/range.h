#pragma once
// Arrangement timeline: exact range scopes for edits and AI instructions (MG-435). Qt-free.
// Contract: specs/435-mg-435-section-range-selection/contracts/range-contract.md.
// A scope is a half-open tick range on a set of tracks of one song snapshot: note IDs are the valid notes whose start
// lies in [begin, end); notes sounding into the range are counted as held over; locked notes are counted, never
// filtered. Every scope carries the snapshot fingerprint so consumers can refuse stale scopes or remap them.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::tl {

inline constexpr int kScopeVersion = 1;
inline constexpr const char* kScopeKind = "mg.timelineScope";

struct RangeScope {
    Tick begin = 0;
    Tick end = 0;
    int firstBar = 0;  // 0-based, half-open [firstBar, endBar)
    int endBar = 0;
    bool barAligned = false;
    std::vector<StableId> tracks;  // sorted unique
    std::vector<StableId> notes;   // sorted
    std::size_t heldOver = 0;
    std::size_t locked = 0;
    std::vector<std::string> sections;  // keys of intersecting sections, section order
    std::string fingerprint;
    bool operator==(const RangeScope&) const = default;
};

struct BarRange {
    int first = 0;
    int end = 0;  // half-open
};
BarRange extendBars(int anchorBar, int focusBar);  // [min, max + 1)
// Bar containing the first tick of column x (x < 0 treated as 0).
int barAtColumn(const Timeline& tl, const roll::Viewport& vp, std::int64_t x);

// `song` must be the snapshot `tl` was built from (timeline.timeline_stale otherwise). Empty `tracks` = all lanes.
// Errors: timeline.range_empty, timeline.range_bounds, timeline.unknown_track, timeline.unknown_section,
// timeline.timeline_stale.
Result<RangeScope> selectTicks(const Timeline& tl, const Composition& song, Tick begin, Tick end, std::vector<StableId> tracks = {});
Result<RangeScope> selectBars(const Timeline& tl, const Composition& song, int firstBar, int endBar, std::vector<StableId> tracks = {});
Result<RangeScope> selectSectionRange(const Timeline& tl, const Composition& song, std::size_t section, std::vector<StableId> tracks = {});

// MG-4079: those of `tracks` that have a note starting in the bars [firstBar, endBar), in the song's order. The one rule
// for the tracks that a range of bars brings to an AI action, and for the inspector's list of them.
std::vector<StableId> tracksStartingIn(const Composition& song, const std::vector<StableId>& tracks, int firstBar, int endBar);

Status validateScope(const RangeScope& s, const Composition& song);  // timeline.selection_stale
// Same ticks, surviving tracks, re-derived IDs on a new snapshot. Errors as selectTicks (unknown_track if none left).
Result<RangeScope> remapScope(const RangeScope& s, const Timeline& tl, const Composition& song);

std::string scopeText(const RangeScope& s, const Timeline& tl);
Json scopeJson(const RangeScope& s);  // kind "mg.timelineScope", version 1, IDs and counts only
roll::PixelRect rangeBand(const RangeScope& s, const roll::Viewport& vp);  // x = x(begin), w = max(1, x(end) - x(begin))

}  // namespace mg::tl
