#pragma once
// Time axis of the arrangement timeline (MG-1386). Contract: specs/1386-mg-1386-a-b-player-musician-measure-part-2/
// contracts/. A place in time counts units of 1/960 second from the start of the song: the exact time of a tick from the
// song's own tempo map, rounded down. Two songs drawn by place show the same second at the same column, whatever their
// tempos. The copies below hold places where the originals hold ticks, so the unchanged drawing, zoom and scroll code
// works on them; musical questions (bars, ranges, edits) always go to the originals. Qt-free, part of mg_core.
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::tl {

inline constexpr Tick kPlacesPerSecond = 960;

// Errors: timeline.time_range (a negative tick, or a time beyond the supported range).
Result<Tick> placeOfTick(const TimeMap& tm, Tick tick);
// The last tick whose place is at or before `place`; 0 for a negative place.
Tick tickAtPlace(const TimeMap& tm, Tick place);

// The same sections, regions, lanes and clips with places in time; a length is at least 1. Its time map and its
// fingerprint stay those of the song. Error: timeline.time_range.
Result<Timeline> timeCopy(const Timeline& tl);
// The same tracks and notes with starts and ends as places, for the density drawing only. Notes the timeline rejects
// are left out. Error: timeline.time_range.
Result<Composition> timeCopy(const Composition& song);

}  // namespace mg::tl
