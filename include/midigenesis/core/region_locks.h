#pragma once
// MG-443 region locks (Qt-free core). Contract: specs/443-mg-443-region-locks/contracts/region-locks.md.
//
// A region lock protects material inside an exact half-open tick range [start, end) on all tracks or on chosen tracks
// (stable track ids), for the kinds it names (notes, controller events, chords), with a reason written by the person.
// Locks are stored in the song: Composition::metadata["locks.regions"] holds a compact JSON array sorted by id; the key
// is absent when there are no locks, so songs without region locks keep their exact bytes and hashes.
//
// Protected material of a lock: notes on covered tracks whose sounding interval [start, start + max(duration, 1))
// overlaps the range; controller events on covered tracks with start <= tick < end; chords whose interval overlaps the
// range. regionLockViolations() reports "region:<id>" when that material differs between two versions (added, removed,
// moved, shortened or altered), and "region:malformed" for any change of anything other than the stored lock value
// while the stored value cannot be read (fail closed). orch::lockViolations and orch::lockSummaryOf include these, so
// every versioned change and every agent path enforces region locks and only the person may change them.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

inline constexpr const char* kRegionLocksKey = "locks.regions";
inline constexpr std::size_t kMaxRegionLocks = 256;
inline constexpr std::size_t kMaxRegionLockReason = 200;
inline constexpr Tick kMaxRegionLockTick = Tick{1} << 40;

enum RegionLockKind : std::uint8_t { kRegionNotes = 1, kRegionControls = 2, kRegionChords = 4, kRegionAllKinds = 7 };

struct RegionLock {
    std::string id;                // "rl<n>", n = 1..999999
    Tick start = 0, end = 0;       // [start, end)
    std::vector<StableId> tracks;  // ascending, unique; empty = all tracks
    std::uint8_t kinds = kRegionAllKinds;
    std::string reason;            // 1..200 bytes, no control characters
    std::string scope = "range";   // section | track | chord | note | range (display only)
    bool operator==(const RegionLock&) const = default;
};

// region.bad_id, region.bad_range, region.bad_tracks, region.bad_kinds, region.bad_reason, region.bad_scope
Status validateRegionLock(const RegionLock& l);
// The stored locks (empty when the key is absent). region.malformed when the stored value cannot be read or fails
// validation.
Result<std::vector<RegionLock>> regionLocksOf(const Composition& c);
// Validates every lock, rejects duplicate ids (region.duplicate) and more than 256 locks (region.too_many), sorts by id
// and writes the canonical value; erases the key when `locks` is empty. On error `c` is unchanged.
Status setRegionLocks(Composition& c, std::vector<RegionLock> locks);
std::string regionLockJson(const RegionLock& l);  // canonical compact JSON of one lock
std::string regionLockDigest(const RegionLock& l);  // first 16 hex digits of SHA-256 of regionLockJson
bool regionLockCovers(const RegionLock& l, StableId trackId);
std::string regionKindsText(std::uint8_t kinds);  // "notes, controller events, chords"
// Lock-summary keys: "<id>#<digest>" per lock, or "malformed#<16 hex>" when the stored value cannot be read.
std::vector<std::string> regionLockSummaryKeys(const Composition& c);
// Violations of `before`'s region locks by `after`. A lock is exempt when "region:<id>#<digest>" (its before-summary key
// with the "region:" prefix) is in `exempt`; "region:malformed#..." exempts the malformed check.
std::vector<std::string> regionLockViolations(const Composition& before, const Composition& after,
                                              const std::vector<std::string>& exempt = {});
// Whether the material `l` protects (by its range, tracks and kinds; id, reason and scope are not used and `l` need not
// pass validateRegionLock) differs between two versions. MG-202 FR-006 uses it for a locked section: its bar range on
// every track, all kinds.
bool regionMaterialChanged(const Composition& before, const Composition& after, const RegionLock& l);
// MG-655 (R6-029): the note grain of locked sections, shared by every versioned path. One span per locked section of `c`
// with a valid bar range (startBar >= 0, bars > 0, no overflow): [barToTick(startBar), barToTick(startBar + bars)) on all
// tracks, all kinds, id "section", scope "section", reason = the section label; in section order.
std::vector<RegionLock> lockedSectionRegions(const Composition& c);
// Whether the note's sounding interval [start, start + max(duration, 1)) overlaps [l.start, l.end) (tracks not checked).
bool noteSoundsIn(const Note& n, const RegionLock& l);
// Comma-separated violation list for refusal messages; "region:<id>" items carry the lock's reason from `before`,
// e.g. "track:Lead, region:rl1 (reason: approved melody)".
std::string describeLockViolations(const Composition& before, const std::vector<std::string>& violations);

}  // namespace mg
