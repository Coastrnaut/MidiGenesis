#pragma once
// Lanes: the tracks of a song seen by their identity (MG-3580..3584). A lane is a Track; its stable ID (Track::id) is
// separate from its display name, which may repeat or be empty. Contracts: specs/3580-mg-3580-stable-lane-ids/contracts/.
// Part of mg_core: no Qt, no files, no network.
#include <cstddef>
#include <string>
#include <string_view>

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

}  // namespace mg
