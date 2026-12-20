#pragma once
// MG-443 person-facing region lock operations (Qt-free, module `arrange`). Contract:
// specs/443-mg-443-region-locks/contracts/region-locks.md. The model and the shared check are core/region_locks.h.
// Each operation is a pure edit of one song; the studio commits it through StudioDocument::apply (one undo step; in a
// workspace one lock_change version, which only the person may make).
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

enum class RegionScope { Section, Track, Chord, Note, Range };
std::string_view regionScopeName(RegionScope s);  // section | track | chord | note | range

struct RegionLockRequest {
    RegionScope scope = RegionScope::Range;
    std::size_t section = 0;       // Section: index into Composition::sections
    int startBar = 0, endBar = 0;  // other scopes: 0-based bars, endBar exclusive
    std::vector<StableId> tracks;  // Track and Note: required (at least one); Range: optional (empty = all)
    std::string reason;
    // MG-1559: "all" (default), "time" or "edit". Time and edit locks protect notes only (kinds = notes); a chord-scope
    // request for one is refused (region.bad_aspect).
    std::string aspect = "all";
};

// The lock the request describes, with the next free id. Section: all tracks, all kinds over the section's ticks.
// Track: the tracks, all kinds. Chord: chords only, all tracks. Note: notes only on the tracks. Range: all kinds.
// Errors: region.bad_section, region.bad_range (bars), region.bad_tracks (missing/unknown track), plus validation.
Result<RegionLock> regionLockFor(const Composition& c, const RegionLockRequest& r);
Status addRegionLock(Composition& c, const RegionLockRequest& r);  // region.malformed when stored locks are unreadable
Status removeRegionLock(Composition& c, std::string_view id);       // region.unknown; repairs malformed data when id == "malformed"
std::string nextRegionLockId(const std::vector<RegionLock>& locks);
// "rl1: bars 9.1-16.4 (ticks 15360-30720), all tracks, protects notes, controller events, chords - reason: ..."
// MG-1559: a time lock says "time lock: protects note start and length" and an edit lock "edit lock: protects note
// pitch, velocity, articulation and motif" in place of "protects <kinds>".
std::string regionLockText(const Composition& c, const RegionLock& l);
// The reasons behind "region:<id>" violations (from the locks of `before`), one line each; other items passed through.
std::string explainViolations(const Composition& before, const std::vector<std::string>& violations);

}  // namespace mg::arrange
