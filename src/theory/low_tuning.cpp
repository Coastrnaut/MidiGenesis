// MG-3538: see include/midigenesis/theory/low_tuning.h.
#include "midigenesis/theory/low_tuning.h"

namespace mg::theory {

namespace {

constexpr int kPickedBass = 34, kDistortedGuitar = 30;  // General MIDI programs, counted from 0

LowTuning tuning(const std::string& id, const std::string& title, int bassLow, int guitarLow) {
    using A = Articulation;
    const std::vector<A> all = {A::Normal, A::Staccato, A::Legato, A::Accent, A::Tenuto, A::Marcato};
    return {id, title, {id + "_bass", TrackRole::Bass, kPickedBass, bassLow, 67, 0, 1, all},
            {id + "_guitar", TrackRole::Guitar, kDistortedGuitar, guitarLow, 88, 0, 6, all}};
}

}  // namespace

const std::vector<LowTuning>& lowTunings() {
    static const std::vector<LowTuning> list = {tuning("drop_d", "Drop D", 26, 38), tuning("drop_c_sharp", "Drop C sharp", 25, 37),
                                                tuning("drop_c", "Drop C", 24, 36)};
    return list;
}

const LowTuning* findLowTuning(std::string_view id) {
    for (const auto& t : lowTunings())
        if (t.id == id) return &t;
    return nullptr;
}

const LowTuning* tuningOfInstrument(std::string_view name) {
    for (const auto& t : lowTunings())
        if (t.bass.name == name || t.guitar.name == name) return &t;
    return nullptr;
}

const InstrumentProfile* tunedInstrument(const LowTuning* tuning, TrackRole role) {
    if (tuning && role == TrackRole::Bass) return &tuning->bass;
    if (tuning && role == TrackRole::Guitar) return &tuning->guitar;
    return nullptr;
}

const LowTuning* tuningOfSong(const Composition& song) {
    const auto it = song.metadata.find(kLowTunedMetadata);
    return it == song.metadata.end() ? nullptr : findLowTuning(it->second);
}

ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program) {
    if (const InstrumentProfile* tuned = tunedInstrument(tuningOfSong(song), role)) return {tuned, RangeSource::Tuning};
    return instrumentForTrack(role, program);
}

}  // namespace mg::theory
