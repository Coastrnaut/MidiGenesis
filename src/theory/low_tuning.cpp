// MG-3538: see include/midigenesis/theory/low_tuning.h.
#include "midigenesis/theory/low_tuning.h"

namespace mg::theory {

const std::vector<LowTuning>& lowTunings() {
    static const std::vector<LowTuning> list = {{"drop_d", "Drop D", 26, 38}, {"drop_c_sharp", "Drop C sharp", 25, 37}, {"drop_c", "Drop C", 24, 36}};
    return list;
}

const LowTuning* findLowTuning(std::string_view id) {
    for (const auto& t : lowTunings())
        if (t.id == id) return &t;
    return nullptr;
}

namespace {
// The ranges start one semitone below the lowest tuning, as a five-string bass and a seven-string guitar do.
const std::vector<InstrumentProfile>& lowTunedInstruments() {
    using A = Articulation;
    static const std::vector<A> all = {A::Normal, A::Staccato, A::Legato, A::Accent, A::Tenuto, A::Marcato};
    static const std::vector<InstrumentProfile> list = {{"low_tuned_bass", TrackRole::Bass, 34, 23, 67, 0, 1, all},
                                                        {"low_tuned_guitar", TrackRole::Guitar, 30, 35, 88, 0, 6, all}};
    return list;
}
}  // namespace

const InstrumentProfile* lowTunedInstrument(TrackRole role) {
    for (const auto& i : lowTunedInstruments())
        if (i.role == role) return &i;
    return nullptr;
}

const InstrumentProfile* lowTunedInstrument(std::string_view name) {
    for (const auto& i : lowTunedInstruments())
        if (i.name == name) return &i;
    return nullptr;
}

ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program) {
    if (song.metadata.count(kLowTunedMetadata) != 0)
        if (const InstrumentProfile* low = lowTunedInstrument(role); low && low->program == program) return {low, RangeSource::Program};
    return instrumentForTrack(role, program);
}

}  // namespace mg::theory
