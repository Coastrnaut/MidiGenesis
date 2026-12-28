// MG-3538: see include/midigenesis/theory/low_tuning.h.
#include "midigenesis/theory/low_tuning.h"

#include <algorithm>
#include <map>
#include <utility>

#include "midigenesis/core/provenance_rights.h"

namespace mg::theory {

namespace {

constexpr std::size_t kStrays = 3;  // so many notes below the others are mistakes or effects, not a tuning
constexpr int kLowestSynthBass = 23;  // B0, about 31 Hz

bool isBassGuitar(int program) { return program >= 32 && program <= 37; }  // General MIDI: acoustic to slapped bass
bool isGuitar(int program) { return program >= 24 && program <= 31; }
bool isSynth(int program) { return program == 38 || program == 39 || (program >= 80 && program <= 103); }

constexpr int kPickedBass = 34, kDistortedGuitar = 30;  // General MIDI programs, counted from 0

LowTuning tuning(const std::string& id, const std::string& title, int bassLow, int guitarLow) {
    using A = Articulation;
    const std::vector<A> all = {A::Normal, A::Staccato, A::Legato, A::Accent, A::Tenuto, A::Marcato};
    return {id, title, {id + "_bass", TrackRole::Bass, kPickedBass, bassLow, 67, 0, 1, all},
            {id + "_guitar", TrackRole::Guitar, kDistortedGuitar, guitarLow, 88, 0, 6, all}};
}

// The range of a synth sound in the role of a bass, in a song that was read from a file; nullptr for everything else.
const InstrumentProfile* openedSynthBass(const Composition& song, TrackRole role, int program) {
    if (role != TrackRole::Bass || !isSynth(program) || !readFromFile(song)) return nullptr;
    static const InstrumentProfile range = [] {
        InstrumentProfile p = defaultInstrumentFor(TrackRole::Bass);
        p.low = kLowestSynthBass;
        return p;
    }();
    return &range;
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

const LowTuning* tuningOfNotes(const Composition& song) {
    const std::vector<LowTuning>& all = lowTunings();
    std::size_t lowest = all.size();  // index of the lowest tuning that a part needs; all.size(): none
    for (const Track& t : song.tracks) {
        const bool bass = isBassGuitar(t.program);
        if (t.channel == kPercussionChannel || (!bass && !isGuitar(t.program))) continue;
        const auto openString = [bass](const LowTuning& tuning) { return bass ? tuning.bass.low : tuning.guitar.low; };
        const int usual = defaultInstrumentFor(bass ? TrackRole::Bass : TrackRole::Guitar).low;
        std::vector<int> low;
        for (const Note& n : t.notes)
            if (n.pitch < usual && n.pitch >= openString(all.back())) low.push_back(n.pitch);
        if (low.size() <= kStrays) continue;
        std::sort(low.begin(), low.end());
        std::size_t needed = 0;
        while (openString(all[needed]) > low[kStrays]) ++needed;  // ends: the last tuning reaches every note of the list
        lowest = lowest == all.size() ? needed : std::max(lowest, needed);
    }
    return lowest == all.size() ? nullptr : &all[lowest];
}

std::string setTuningFromNotes(Composition& song) {
    const LowTuning* tuning = tuningOfNotes(song);
    if (!tuning) return {};
    song.metadata[kLowTunedMetadata] = tuning->id;
    return "bass or guitars play below standard tuning, so the song now has the tuning " + tuning->title +
           "; to change or remove it: Edit > Tuning, or studio edit tuning";
}

Status setSongTuning(Composition& song, std::string_view id) {
    const LowTuning* tuning = findLowTuning(id);
    if (!tuning && id != kStandardTuning) return Status::fail("tuning.unknown", "the tuning must be drop_d, drop_c_sharp, drop_c or standard");
    if (tuning == tuningOfSong(song)) return Status::fail("tuning.no_change", "the song already has this tuning");
    if (tuning) song.metadata[kLowTunedMetadata] = tuning->id;
    else song.metadata.erase(kLowTunedMetadata);
    return okStatus();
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
                    all.emplace(std::pair(tuned->name, r), range);
                }
        return all;
    }();
    const auto it = widened.find({sound->name, role});
    return it == widened.end() ? nullptr : &it->second;
}

const InstrumentProfile& roleRangeInSong(const Composition& song, TrackRole role, int program) {
    if (const InstrumentProfile* synth = openedSynthBass(song, role, program)) return *synth;
    const InstrumentProfile* tuned = tunedRange(tuningOfSong(song), role, program);
    return tuned ? *tuned : defaultInstrumentFor(role);
}

ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program) {
    if (const InstrumentProfile* synth = openedSynthBass(song, role, program)) return {synth, instrumentForTrack(role, program).source};
    if (const InstrumentProfile* tuned = tunedRange(tuningOfSong(song), role, program)) return {tuned, RangeSource::Tuning};
    return instrumentForTrack(role, program);
}

std::optional<NoteRange> noteRangeInSong(const Composition& song, TrackRole role, int program) {
    const ResolvedInstrument usual = instrumentForTrack(role, program);
    if (role == TrackRole::Drums || usual.source != RangeSource::Program || !usual.profile) return std::nullopt;
    const ResolvedInstrument here = instrumentInSong(song, role, program);
    const InstrumentProfile& p = here.profile ? *here.profile : *usual.profile;
    return NoteRange{p.name, std::min(p.low, usual.profile->low), std::max(p.high, usual.profile->high)};
}

ResolvedInstrument instrumentForRangeCheck(const LowTuning* tuning, TrackRole role, int program) {  // MG-4139 T025
    if (const InstrumentProfile* tuned = tunedRange(tuning, role, program)) return {tuned, RangeSource::Tuning};
    const ResolvedInstrument usual = instrumentForTrack(role, program);
    if (usual.source != RangeSource::RoleDefault) return usual;  // own-role entry
    if (const InstrumentProfile* other = catalogueInstrumentForProgram(program)) return {other, RangeSource::Program};
    return usual;
}

ResolvedInstrument instrumentForRangeCheck(const Composition& song, TrackRole role, int program) {  // MG-4139
    // The widened synth bass range of an opened song stays first (as instrumentInSong); then the plan lookup above.
    if (const InstrumentProfile* synth = openedSynthBass(song, role, program)) return {synth, instrumentForTrack(role, program).source};
    return instrumentForRangeCheck(tuningOfSong(song), role, program);
}

}  // namespace mg::theory
