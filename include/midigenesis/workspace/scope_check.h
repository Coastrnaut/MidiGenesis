#pragma once
// MG-655 (R6-029) shared note-level lock and scope check. Contract:
// specs/655-mg-655-note-level-section-locks-and-declared-scope/contracts/scope-check.md.
//
// One check, called from the workspace commit path (service.cpp) and the selective merge path (selective_merge.cpp), so
// the lock grain is the same on every path: a locked section protects every note on every track whose sounding interval
// overlaps its bar range (core/region_locks.h lockedSectionRegions), and a change may declare the notes it touches
// (tracks and a tick range); notes outside a declared scope must stay unchanged. Every id list is sorted and unique.
// Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ws {

inline constexpr std::size_t kMaxDeclaredScopeTracks = 256;
inline constexpr std::size_t kMaxListedNoteIds = 20;

// The notes a change says it touches. A note version is in scope when it is on a listed track (empty = every track) and
// its start lies in [begin, end) (no range = whole song); with earlyNotes 1 an early first note counts in its own bar (MG-5404). A changed note is in scope when its version before or after the
// change is in scope.
struct DeclaredScope {
    std::vector<StableId> tracks;
    std::optional<Tick> begin, end;
    int earlyNotes = 0;  // core/owned_bars.h; 0 = start tick
    bool operator==(const DeclaredScope&) const = default;
};

// ws.service.scope: one bound only, negative start, end <= start, more than 256 tracks, a track listed twice, or a track
// present in neither version.
Status validateDeclaredScope(const DeclaredScope& s, const Composition& before, const Composition& after);
// Notes added, removed, moved (start or track) or altered (any field) between two versions.
std::vector<StableId> changedNoteIds(const Composition& before, const Composition& after);
// Changed notes with no version in scope.
std::vector<StableId> outOfScopeNoteIds(const Composition& before, const Composition& after, const DeclaredScope& s);
// Per locked section of `before` (section order, each label once), the changed notes whose version before or after sounds
// inside it; sections with no changed note are omitted.
std::vector<std::pair<std::string, std::vector<StableId>>> lockedSectionNoteChanges(const Composition& before, const Composition& after);
// Whether `n` sounds inside any of `sections` (from lockedSectionRegions).
bool noteInLockedSection(const std::vector<RegionLock>& sections, const Note& n);
// "12, 13" with at most 20 ids, then " (+N more)".
std::string describeNoteIds(const std::vector<StableId>& ids);

}  // namespace mg::ws
