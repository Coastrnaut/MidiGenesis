#pragma once
// MG-1423 (album, musician: present, part 2 of 2, part 2): the low-energy sequence profile. Contract:
// specs/1423-mg-1423-album-musician-present-part-2-of-2-part-2/contracts/album-sequence-low-energy.md.
// An advisory profile of `studio album sequence`, outside the frozen MG-695/MG-702 order-profile catalogue (which keeps
// its three profiles and its freeze record; this name is deliberately not one of album.h's profile constants).
//  - Low set: the ceil(n/3) measured tracks with the lowest measured combined energy (TrackReadings::energy), ties by
//    album position (the earlier track counts as lower). Opener zone: positions 1..ceil(n/3).
//  - An order breaks the profile once per low-set track inside the opener zone. For n >= 2 an order with no break exists.
// Descriptions and guards, not quality judgements. Qt-free, offline, deterministic.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"

namespace mg::album {

inline constexpr const char* kLowEnergyProfileName = "low-energy-v1";

struct LowEnergyPlan {
    std::vector<std::size_t> lowSet;  // indices into the readings, ascending energy (ties: lower index first)
    std::size_t zone = 0;             // opener zone size: positions 0..zone-1 (0-based)
};

// `readings` of the measured tracks, in album order.
LowEnergyPlan lowEnergyPlan(const std::vector<TrackReadings>& readings);
// `order` = indices into the readings, one per position.
std::size_t lowEnergyBreaks(const LowEnergyPlan& plan, const std::vector<std::size_t>& order);
// {profile, low_set [{id, energy}], opener_zone [1..zone], positions [{id, position}] (1-based, in low-set order),
//  breaks, keeps_away, statement}
Json lowEnergyJson(const LowEnergyPlan& plan, const std::vector<TrackReadings>& readings, const std::vector<std::size_t>& order);

}  // namespace mg::album
