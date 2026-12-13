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
    InstrumentProfile bass;    // drop_d_bass: its range starts at the open lowest string
    InstrumentProfile guitar;  // drop_d_guitar
};
const std::vector<LowTuning>& lowTunings();           // from the highest to the lowest
const LowTuning* findLowTuning(std::string_view id);  // nullptr when unknown

// The tuning whose bass or guitar has this instrument name. findInstrument knows these names; instruments() does not list
// them, so that every choice made from that list stays as it was. nullptr for every other name.
const LowTuning* tuningOfInstrument(std::string_view name);

// The bass or guitar of the tuning; nullptr without a tuning and for every other role.
const InstrumentProfile* tunedInstrument(const LowTuning* tuning, TrackRole role);

// The key of the composition metadata written by the MGL compile when a track uses such an instrument; its value is the
// id of the tuning, the lowest one when the plan names several.
inline constexpr const char* kLowTunedMetadata = "mgl.low_tuned";
const LowTuning* tuningOfSong(const Composition& song);  // nullptr = standard tuning

// The range of a track in a song of this tuning: a bass or guitar has the range of its tuning, whatever its program is. Every
// other role except drums and percussion, when it sounds with the tuned bass or guitar (its program), may go down to the same
// lowest string and keeps its upper end. nullptr = the tuning changes nothing for this track.
const InstrumentProfile* tunedRange(const LowTuning* tuning, TrackRole role, int program);

// The notes a track of this role may have in its song: tunedRange, else the usual range of the role (MG-3547).
const InstrumentProfile& roleRangeInSong(const Composition& song, TrackRole role, int program);

// instrumentForTrack, but with tunedRange of the song's tuning.
ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program);

}  // namespace mg::theory
