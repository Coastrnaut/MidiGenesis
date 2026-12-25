#pragma once
// MG-3017: the lock and request sections of `studio branch diff`. Contract:
// specs/3017-mg-3017-cap-workspace-locks-revision-diff-eng/contracts/diff-locks.md.
//
// Read only: compares two versions of a song. Every item locked in the older version (tracks, notes, chords, sections)
// is reported identical, changed or removed; with a request (tracks, a bar range or both, as an MG-655 declared scope)
// the changes inside and outside it are counted. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/scope_check.h"

namespace mg::ws {

inline constexpr std::size_t kMaxNamedOutside = 20;

struct LockCheck {
    std::string subject;   // track | note | chord | section
    std::int64_t identity = 0;  // track id, note id, chord start tick, section start bar (from 1)
    std::string state;     // identical | changed | removed
    std::size_t notesChanged = 0;
    std::size_t controlsChanged = 0;
    bool operator==(const LockCheck&) const = default;
};

struct OutsidePlace {
    StableId track = 0;
    int bar = 0;  // from 1
    bool operator==(const OutsidePlace&) const = default;
};

struct RequestCheck {
    std::vector<StableId> tracks;
    std::optional<int> fromBar, toBar;  // from 1, both included
    std::size_t changedInside = 0;
    bool tookEffect = false;
    std::size_t changedOutside = 0;
    std::vector<OutsidePlace> outside;  // at most kMaxNamedOutside, track then bar ascending
    std::size_t more = 0;
};

struct DiffLocks {
    std::vector<LockCheck> locks;  // subject (track, note, chord, section), then identity ascending
    std::optional<RequestCheck> request;
};

// A request in the person's terms: track ids and 1-based inclusive bars (either may be missing, not both).
struct DiffRequest {
    std::vector<StableId> tracks;
    std::optional<int> fromBar, toBar;
};

// The request as a declared scope on `before`'s time map; ws.service.scope as validateDeclaredScope.
Result<DeclaredScope> requestScope(const DiffRequest& r, const Composition& before, const Composition& after);
DiffLocks checkLocksAndRequest(const Composition& before, const Composition& after, const std::optional<DiffRequest>& request);
Json diffLocksJson(const DiffLocks& d);       // the "locks" array
Json diffRequestJson(const RequestCheck& r);  // the "request" object

}  // namespace mg::ws
