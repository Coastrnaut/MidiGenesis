// MG-3538: tunings below standard E, which a person can choose for a song. Without a choice nothing here is used and the
// lowest bass note stays E1. Part of mg_core: no Qt, no network.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/theory/theory.h"

namespace mg::theory {

struct LowTuning {
    std::string id;     // drop_d | drop_c_sharp | drop_c
    std::string title;  // "Drop D"
    int bassLow = 28;   // lowest note of the bass, MIDI number
    int guitarLow = 40;
};
const std::vector<LowTuning>& lowTunings();
const LowTuning* findLowTuning(std::string_view id);  // nullptr when unknown

// The instruments for such songs: low_tuned_bass and low_tuned_guitar. findInstrument knows them by name; instruments() does
// not list them, so that every choice made from that list stays as it was. nullptr for every other role or name.
const InstrumentProfile* lowTunedInstrument(TrackRole role);
const InstrumentProfile* lowTunedInstrument(std::string_view name);

// The key of the composition metadata written by the MGL compile when a track uses one of them.
inline constexpr const char* kLowTunedMetadata = "mgl.low_tuned";

// instrumentForTrack, but with the low range for basses and guitars of a song that carries that key.
ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program);

}  // namespace mg::theory
