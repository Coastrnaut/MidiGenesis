// MG-3538: see include/midigenesis/theory/low_tuning.h.
#include "midigenesis/theory/low_tuning.h"

#include <algorithm>
#include <map>
#include <utility>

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

const InstrumentProfile* tunedRange(const LowTuning* tuning, TrackRole role, int program) {
    if (!tuning || role == TrackRole::Drums || role == TrackRole::Percussion) return nullptr;
    if (const InstrumentProfile* own = tunedInstrument(tuning, role)) return own;
    const InstrumentProfile* sound = program == tuning->bass.program ? &tuning->bass : program == tuning->guitar.program ? &tuning->guitar : nullptr;
    if (!sound) return nullptr;
    // One entry for each tuning, sound and role, made once: callers keep the pointer.
    static const std::map<std::pair<std::string, TrackRole>, InstrumentProfile> widened = [] {
        std::map<std::pair<std::string, TrackRole>, InstrumentProfile> all;
        for (const auto& t : lowTunings())
            for (const InstrumentProfile* tuned : {&t.bass, &t.guitar})
                for (TrackRole r : {TrackRole::Piano, TrackRole::Lead, TrackRole::Pad, TrackRole::Strings, TrackRole::Arpeggio, TrackRole::Winds, TrackRole::Brass,
                                    TrackRole::Chords, TrackRole::Other}) {
                    InstrumentProfile range = *instrumentForTrack(r, tuned->program).profile;
                    range.name = tuned->name;
                    range.low = std::min(range.low, tuned->low);
                    range.high = std::max(range.high, tuned->high);
                    all.emplace(std::pair(tuned->name, r), range);
                }
        return all;
    }();
    const auto it = widened.find({sound->name, role});
    return it == widened.end() ? nullptr : &it->second;
}

const InstrumentProfile& roleRangeInSong(const Composition& song, TrackRole role, int program) {
    const InstrumentProfile* tuned = tunedRange(tuningOfSong(song), role, program);
    return tuned ? *tuned : defaultInstrumentFor(role);
}

ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program) {
    if (const InstrumentProfile* tuned = tunedRange(tuningOfSong(song), role, program)) return {tuned, RangeSource::Tuning};
    return instrumentForTrack(role, program);
}

}  // namespace mg::theory
