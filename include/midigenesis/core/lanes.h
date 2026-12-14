#pragma once
// Lanes: the tracks of a song seen by their identity (MG-3580..3584). A lane is a Track; its stable ID (Track::id) is
// separate from its display name, which may repeat or be empty. Contracts: specs/3580-mg-3580-stable-lane-ids/contracts/.
// Part of mg_core: no Qt, no files, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

// ---- MG-3580: lane references ----
// Resolves a reference to exactly one track and returns its index in stored order. A track whose name equals `ref` is
// taken when it is the only one with that name; two or more give `lane.ambiguous` (the message lists every match as
// "'<name>' (id <n>)" and asks for "id:<n>"). When no track has that name, "id:<n>" (decimal digits, no sign, no leading
// zero) finds the one track that holds the usable ID n. Anything else is `lane.unknown`.
Result<std::size_t> findLane(const Composition& c, std::string_view ref);
// "'<name>'", followed by " (id <n>)" when the name is empty or another track of `c` has the same name.
std::string laneLabel(const Composition& c, std::size_t index);
// Whether no other track of `c` has the stable ID of track `index` and that ID is not 0.
bool laneIdUsable(const Composition& c, std::size_t index);

// ---- MG-3581: lane layouts ----
// The number of lanes one layout may declare: the pipeline's 26-27 named chairs plus headroom. The song itself has no such
// limit (the MIDI reader keeps up to 256 tracks).
inline constexpr std::size_t kMaxLanes = 32;

struct LaneSpec {
    std::string name;  // any text; may repeat
    TrackRole role = TrackRole::Other;
    int program = 0;   // 0..127 (shown 1..128)
};

// Appends one empty track per lane, in order, each with a new usable ID, and returns the IDs. Refuses more than kMaxLanes
// lanes (`lane.too_many`) and a program outside 0..127 (`lane.invalid`) before changing anything. The channel is a starting
// value only (drum roles the GM drum channel, the others 0..15 without 9 in turn); channels are given at export (MG-3582).
Result<std::vector<StableId>> declareLanes(Composition& c, const std::vector<LaneSpec>& lanes);

// ---- MG-3583: lane locks ----
// Locks or unlocks the one lane `ref` names (findLane rules) and returns its index. An ambiguous or unknown reference
// returns findLane's error and changes nothing; setting the state a lane already has is accepted. The lock follows the
// lane's stable ID through edits, reordering, save and reopen (MG-829 lock check).
Result<std::size_t> setLaneLock(Composition& c, std::string_view ref, bool locked);

}  // namespace mg
