// MG-060 genre presets and deterministic song engine.
#include "midigenesis/generators/song.h"
#include "midigenesis/core/jobs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "midigenesis/core/validate.h"
#include "midigenesis/generators/algorithmic_form.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/bass_interaction.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/lyric_prosody.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/generators/tension.h"

namespace mg::gen {

using theory::pc;

const std::vector<GenrePreset>& genrePresets() {
    using T = TrackRole;
    static const std::vector<GenrePreset> p = {
        {"progressive_trance", "Progressive trance", "Driving four-on-the-floor electronic form with long builds, a recurring lead theme and a climactic final section.",
         128, 138, 128, {2, "minor"}, "progressive_trance", "trance", 2,
         {{T::Drums, "drums_four_on_floor", "", 0.4}, {T::Bass, "bass_octave", "", 0.3}, {T::Piano, "comp_block", "electric_piano", 0.5},
          {T::Lead, "contour_arch", "synth_lead", 0.5}, {T::Strings, "pad_voice_led", "strings", 0.55}, {T::Pad, "pad_evolving_sparse", "", 0.0},
          {T::Arpeggio, "arp_updown", "", 0.5}},
         "straight", 0.0, {0.3, 0.4, 0.2, 12, 0.5}, {"tempo 128-138 BPM", "minor key, i-VI-III-VII colour", "16-48 bar sections, energy peak in climax", "kick on every beat, off-beat octave bass"}},
        {"techno", "Techno", "Hypnotic, repetitive and percussive; sparse harmony, pedal bass, mechanical patterns evolving by layering.",
         125, 135, 130, {9, "minor"}, "edm_short", "modal", 4,
         {{T::Drums, "drums_four_on_floor", "", 0.3}, {T::Bass, "bass_pedal", "", 0.3}, {T::Lead, "euclidean_melody", "square_lead", 0.6},
          {T::Pad, "drone_fifths", "", 0.0}, {T::Arpeggio, "ca_rule30_rhythm", "arp_synth", 0.5}},
         "mpc_58", 0.5, {0.2, 0.3, 0.1, 8, 0.2}, {"tempo 125-135 BPM", "static modal harmony, 4-bar chords", "Euclidean and automaton-driven riffs", "minimal humanization"}},
        {"ambient", "Ambient", "Slow, spacious, consonant textures with drones, swells and sparse melodic fragments; no drums.",
         60, 80, 70, {0, "major"}, "ambient_arc", "ambient", 4,
         {{T::Pad, "ambient_texture", "", 0.0}, {T::Strings, "pad_voice_led", "strings", 0.3}, {T::Piano, "comp_broken", "acoustic_piano", 0.4},
          {T::Lead, "pink_noise_melody", "flute", 0.5}, {T::Bass, "drone_fifths", "synth_bass", 0.0}},
         "straight", 0.0, {0.6, 0.5, 0.4, 25, 0.8}, {"tempo 60-80 BPM", "consonant major harmony, 4-bar chords", "low note density", "no percussion"}},
        {"synthwave", "Synthwave", "Retro synthesizer pop: backbeat drums, octave bass, bright arpeggios and wide pads in a minor key.",
         84, 118, 100, {4, "minor"}, "pop", "pop", 2,
         {{T::Drums, "drums_rock", "", 0.4}, {T::Bass, "bass_octave", "", 0.3}, {T::Lead, "contour_wave", "synth_lead", 0.5},
          {T::Pad, "pad_voice_led", "", 0.0}, {T::Arpeggio, "arp_up", "", 0.45}, {T::Chords, "comp_comping", "electric_piano", 0.5}},
         "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.5}, {"tempo 84-118 BPM", "verse/chorus form", "eighth-note octave bass", "16th arpeggios"}},
        {"classical", "Classical (ABA)", "Ternary form with functional harmony, Alberti accompaniment, a lyrical upper line and a supporting bass.",
         72, 120, 96, {7, "major"}, "classical_aba", "classical", 2,
         {{T::Piano, "comp_alberti", "acoustic_piano", 0.0}, {T::Lead, "motif_sequence_up", "violin", 0.0}, {T::Strings, "pad_voice_led", "strings", 0.4},
          {T::Bass, "bass_root_fifth", "cello", 0.0}},
         "straight", 0.0, {0.4, 0.5, 0.3, 15, 0.7}, {"tempo 72-120 BPM", "functional cadences per section", "Alberti figuration", "motivic sequences"}},
        {"cinematic", "Cinematic", "Slow-building orchestral textures: sustained strings, brass chords, pedal bass and an augmented recurring motif.",
         70, 100, 84, {0, "minor"}, "cinematic", "classical", 2,
         {{T::Strings, "pad_voice_led", "strings", 0.0}, {T::Brass, "comp_block", "brass_section", 0.55}, {T::Pad, "ambient_texture", "", 0.0},
          {T::Drums, "drums_half_time", "", 0.55}, {T::Bass, "bass_pedal", "cello", 0.0}, {T::Lead, "motif_augmentation_cycle", "french_horn", 0.3}},
         "straight", 0.0, {0.4, 0.5, 0.3, 15, 0.8}, {"tempo 70-100 BPM", "rising energy to a single climax", "half-time percussion", "augmented motif statements"}},
        {"jazz", "Jazz (AABA)", "32-bar AABA form with ii-V-I harmony, walking bass, comping piano, swung ride and a chord-tone melody.",
         100, 180, 140, {5, "major"}, "jazz_aaba", "jazz", 2,
         {{T::Drums, "drums_ambient_pulse", "", 0.0}, {T::Bass, "bass_walking", "electric_bass", 0.0}, {T::Piano, "comp_comping", "acoustic_piano", 0.0},
          {T::Lead, "chord_tone_weighted", "trumpet", 0.0}},
         "swing_8th", 1.0, {0.5, 0.5, 0.3, 15, 0.4}, {"tempo 100-180 BPM", "ii-V-I grammar with secondary dominants", "walking bass", "2:1 swing"}},
        {"progressive_rock", "Progressive rock", "Rock band textures with additive-meter riffs, modal harmony, motivic sequences and a solo section.",
         90, 150, 120, {9, "minor"}, "rock", "modal", 2,
         {{T::Drums, "drums_rock", "", 0.3}, {T::Bass, "tresillo_bass", "electric_bass", 0.3}, {T::Guitar, "additive_meter_riff", "clean_guitar", 0.4},
          {T::Lead, "motif_sequence_up", "synth_lead", 0.5}, {T::Chords, "comp_block", "electric_piano", 0.3}},
         "straight", 0.0, {0.4, 0.5, 0.2, 12, 0.5}, {"tempo 90-150 BPM", "dorian modal harmony", "3+3+2 additive riffs", "solo section"}},
        {"piano_solo", "Piano solo", "Solo piano in ternary form: flowing accompaniment figures under an arching right-hand melody.",
         60, 110, 84, {3, "major"}, "classical_aba", "classical", 2,
         {{T::Piano, "comp_alberti", "acoustic_piano", 0.0, "Left hand"}, {T::Lead, "contour_arch", "acoustic_piano", 0.0, "Right hand"}},
         "straight", 0.0, {0.5, 0.6, 0.3, 18, 0.8}, {"tempo 60-110 BPM", "two-hand texture", "functional harmony", "expressive dynamics"}},
        {"experimental", "Experimental", "Mathematical textures: chaotic melodies, automaton harmonies, Euclidean percussion and number-sequence bass.",
         70, 140, 100, {0, "dorian"}, "ambient_arc", "modal", 2,
         {{T::Lead, "lorenz_melody", "synth_lead", 0.3}, {T::Arpeggio, "ca_rule90_texture", "arp_synth", 0.3}, {T::Drums, "euclid_drum_layers", "", 0.3},
          {T::Bass, "recaman_melody", "synth_bass", 0.0}, {T::Pad, "life_texture", "", 0.0}},
         "straight", 0.0, {0.2, 0.3, 0.2, 10, 0.3}, {"tempo 70-140 BPM", "chaos and automata as source material", "Euclidean percussion", "dorian modal colour"}},
    };
    return p;
}

Result<GenrePreset> findPreset(const std::string& id) {
    for (const auto& p : genrePresets())
        if (p.id == id) return p;
    for (const auto& g : genreProfiles())  // MG-250 profiles (historical entries were matched above)
        if (!g.historical && g.preset.id == id) return g.preset;
    return Result<GenrePreset>::fail("song.unknown_preset", "unknown genre preset '" + id + "'");
}

double sectionDensity(const Composition& c, const Track& t, const Section& s) {
    Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    auto n = std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& x) { return x.start >= a && x.start < b; });
    return s.bars > 0 ? double(n) / s.bars : 0.0;
}

namespace {
bool minorish(const std::string& s) {
    return s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor" || s == "dorian" || s == "phrygian";
}
}  // namespace

double rangeDeviation(double value, double low, double high) {
    if (value < low) return low > 0 ? (low - value) / low : low - value;
    if (value > high) return high > 0 ? (value - high) / high : value - high;
    return 0.0;
}

double softRangePenalty(double deviation) { return deviation <= 0 ? 0.0 : std::min(1.0, deviation / kSoftRangeFullDeviation); }

double tempoRangeDeviation(const GenrePreset& preset, double bpm) { return rangeDeviation(bpm, preset.tempoMin, preset.tempoMax); }

namespace {
constexpr int kMaxSongBars = 2048;

// MG-1395: gives the sections the stated total length. Contract:
// specs/1395-mg-1395-mgl-plan-and-diagnostics-musician-create-part-1-of-2/contracts/generate.md.
Status fitSections(std::vector<FormSection>& sections, int bars) {
    const int count = static_cast<int>(sections.size());
    if (bars < count || bars > kMaxSongBars)
        return Status::fail("song.bad_length", "the length must be " + std::to_string(count) + ".." + std::to_string(kMaxSongBars) +
                                                   " bars for a form of " + std::to_string(count) + " sections, got " + std::to_string(bars));
    int formBars = 0;
    for (const FormSection& s : sections) formBars += s.bars;
    if (formBars == bars) return okStatus();
    int group = 1;
    for (int g : {2, 4})
        if (bars % g == 0 && bars / g >= count) group = g;
    const int groups = bars / group;
    // share[i]: the exact number of groups of a section; given[i]: the whole number it gets.
    std::vector<double> share;
    std::vector<int> given;
    int sum = 0;
    for (const FormSection& s : sections) {
        share.push_back(static_cast<double>(groups) * s.bars / formBars);
        given.push_back(std::max(1, static_cast<int>(share.back())));
        sum += given.back();
    }
    for (; sum != groups; sum += sum < groups ? 1 : -1) {
        // The section furthest below its share gets one more group; the one furthest above it gives one back.
        const int step = sum < groups ? 1 : -1;
        int best = -1;
        for (int i = 0; i < count; ++i) {
            const auto at = static_cast<std::size_t>(i);
            if (step < 0 && given[at] == 1) continue;
            if (best < 0 || step * (share[at] - given[at]) > step * (share[static_cast<std::size_t>(best)] - given[static_cast<std::size_t>(best)])) best = i;
        }
        given[static_cast<std::size_t>(best)] += step;
    }
    for (std::size_t i = 0; i < sections.size(); ++i) sections[i].bars = given[i] * group;
    return okStatus();
}
}  // namespace

// ---------------- MG-1543 theme reuse step ----------------
std::vector<Note> restateSection(const std::vector<Note>& notes, const Context& ctx, Tick fromStart, Tick toStart, Tick length, int low, int high,
                                 int* refitted) {
    std::vector<Note> copy;
    for (const auto& n : notes)
        if (n.start >= fromStart && n.start < fromStart + length) {
            Note m = n;
            m.start += toStart - fromStart;
            copy.push_back(m);
        }
    std::stable_sort(copy.begin(), copy.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    std::vector<int> before;
    for (const auto& n : copy) before.push_back(n.pitch);
    snapStrongBeatsToChordTones(copy, ctx, low, high);
    if (refitted) {
        *refitted = 0;
        for (std::size_t k = 0; k < copy.size(); ++k) *refitted += copy[k].pitch != before[k] ? 1 : 0;
    }
    return copy;
}

// ---------------- MG-1544 pad and bass guard ----------------
std::vector<PadBassFinding> padBassFindings(const std::vector<Note>& notes, const TimeMap& tm, int startBar, int bars, bool wholeChord) {
    std::vector<PadBassFinding> out;
    std::vector<Note> v = notes;
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    // Ticks of [a, b) during which some note of another pitch than `pitch` sounds (the union of their overlaps).
    auto accompanied = [&](int pitch, Tick a, Tick b) {
        std::vector<std::pair<Tick, Tick>> spans;
        for (const auto& n : v)
            if (n.pitch != pitch && n.start < b && n.end() > a) spans.push_back({std::max(a, n.start), std::min(b, n.end())});
        std::stable_sort(spans.begin(), spans.end());
        Tick covered = 0, reach = a;
        for (const auto& [s, e] : spans) {
            const Tick from = std::max(s, reach);
            if (e > from) covered += e - from;
            reach = std::max(reach, e);
        }
        return covered;
    };
    for (std::size_t i = 0; i < v.size();) {
        std::size_t j = i;
        Tick end = v[i].end();
        while (j + 1 < v.size() && v[j + 1].pitch == v[i].pitch) end = std::max(end, v[++j].end());
        const int bar = tm.tickToBar(v[i].start).bar;
        const bool chord = wholeChord && 4 * accompanied(v[i].pitch, v[i].start, end) >= 3 * (end - v[i].start);
        if (!chord && end - v[i].start > tm.barToTick(bar + 4) - tm.barToTick(bar))
            out.push_back({"pad_bass.long_run", bar, v[i].pitch, tm.tickToBar(end - 1).bar + 1, v[i].start, end});
        i = j + 1;
    }
    for (int k = startBar; k + 8 <= startBar + bars; ++k) {
        const Tick a = tm.barToTick(k), b = tm.barToTick(k + 8);
        int starts = 0;
        std::set<int> pitches;
        for (const auto& n : v) {
            if (n.start >= a && n.start < b) {
                ++starts;
                pitches.insert(n.pitch);
            } else if (wholeChord && n.start < b && n.end() > a) {
                pitches.insert(n.pitch);  // a chord held into the window counts with all its pitches
            }
        }
        if (starts >= 2 && pitches.size() == 1) out.push_back({"pad_bass.single_pitch_window", k, *pitches.begin(), k + 8, a, b});
    }
    return out;
}

std::string padBassReason(const PadBassFinding& f) {
    return f.code + " bar " + std::to_string(f.bar + 1) + " pitch " + std::to_string(f.pitch);
}

namespace {
// One repair round of guardPadBassLine for the findings `found` (see song.h).
std::vector<Note> repairPadBassOnce(const std::vector<Note>& notes, const Context& ctx, int startBar, int bars, int low, int high, bool wholeChord,
                                    const std::vector<PadBassFinding>& found) {
    const TimeMap& tm = ctx.timeMap;
    // Lead 2026-12-12 21:36: only the bars of the findings are repaired; every note starting elsewhere stays as it was.
    std::vector<std::pair<Tick, Tick>> ranges;
    std::set<int> foundWindows;
    for (const auto& f : found) {
        ranges.push_back({tm.barToTick(f.bar), tm.barToTick(std::max(f.endBar, f.bar + 1))});
        if (f.code == "pad_bass.single_pitch_window") foundWindows.insert(f.bar);
    }
    auto inFound = [&](Tick t) {
        return std::any_of(ranges.begin(), ranges.end(), [&](const auto& r) { return t >= r.first && t < r.second; });
    };
    auto twoBars = [&](Tick t) {
        const int bar = tm.tickToBar(t).bar;
        return tm.barToTick(bar + 2) - tm.barToTick(bar);
    };
    // Another pitch for a note at `t`: the nearest other chord tone inside the register, else the nearest scale pitch.
    // MG-1544 follow-up (lead 2026-12-13 00:53): never the pitch `avoid` of the note that follows, so the repair does not
    // join the repaired bars to an untouched same-pitch line after them (38 x 8 bars then 41 x 4 must not end on 41).
    const Scale scale = ctx.scale();
    // Amendment 004: nor a pitch that another note of the line holds at the same time (one note would cut the other); a
    // range without any other chord or scale pitch falls back to any other pitch in it.
    std::vector<Note> v;
    auto otherPitch = [&](const Note& note, int avoid) {
        const int pitch = note.pitch;
        const ChordEvent* ch = ctx.chordAt(note.start);
        int best = -1;
        for (int pass = 0; pass < 3 && best < 0; ++pass)
            for (int p = std::max(0, low); p <= std::min(127, high); ++p) {
                if (p == pitch || p == avoid) continue;
                if (std::any_of(v.begin(), v.end(), [&](const Note& o) { return o.pitch == p && o.start < note.end() && o.end() > note.start; })) continue;
                const bool ok = pass == 2 ? true : pass == 0 ? (ch && std::any_of(ch->pitchClasses.begin(), ch->pitchClasses.end(), [&](int c) { return ((c % 12) + 12) % 12 == p % 12; }))
                                          : theory::inScale(p, ctx.key.tonic, scale);
                if (ok && (best < 0 || std::abs(p - pitch) < std::abs(best - pitch))) best = p;
            }
        return best < 0 ? pitch : best;
    };
    for (const auto& n : notes) {
        if (!inFound(n.start) || n.locked) {
            v.push_back(n);
            continue;
        }
        Tick s = n.start;
        const Tick e = n.end();
        for (;;) {
            Note m = n;
            m.start = s;
            const Tick step = twoBars(s);
            if (e - s <= step) {
                m.duration = e - s;
                v.push_back(m);
                break;
            }
            m.duration = step;
            v.push_back(m);
            s += step;
        }
    }
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    // The pitch of the first note starting after `t` (-1: none).
    auto nextPitch = [&](Tick t) {
        for (const auto& n : v)
            if (n.start > t) return n.pitch;
        return -1;
    };
    int runPitch = -1;
    Tick runStart = 0;
    for (auto& n : v) {
        if (n.pitch != runPitch) {
            runPitch = n.pitch;
            runStart = n.start;
            continue;
        }
        if (n.start - runStart < twoBars(runStart) || !inFound(n.start) || n.locked) continue;
        n.pitch = otherPitch(n, nextPitch(n.start));
        runPitch = n.pitch;
        runStart = n.start;
    }
    for (int k : foundWindows) {
        if (k < startBar || k + 8 > startBar + bars) continue;
        const Tick a = tm.barToTick(k), b = tm.barToTick(k + 8);
        std::set<int> pitches;
        Note* last = nullptr;
        int starts = 0;
        for (auto& n : v) {
            if (n.start >= a && n.start < b) {
                ++starts;
                pitches.insert(n.pitch);
                if (!n.locked) last = &n;
            } else if (wholeChord && n.start < b && n.end() > a) {
                pitches.insert(n.pitch);  // lead 2026-12-12: a held note counts as in padBassFindings
            }
        }
        if (starts >= 2 && pitches.size() == 1 && last) {
            last->pitch = otherPitch(*last, nextPitch(last->start));
        }
    }
    // Amendment 004: a short new part in front of kept notes of the same pitch is not reached by the steps above; its
    // last note takes another pitch. The same step ends a line that only the check's stricter span still calls stuck.
    auto changed = [&] {
        if (v.size() != notes.size()) return true;
        std::vector<int> x, y;
        for (const auto& n : v) x.push_back(n.pitch);
        for (const auto& n : notes) y.push_back(n.pitch);
        std::stable_sort(x.begin(), x.end());
        std::stable_sort(y.begin(), y.end());
        return x != y;
    };
    if (!changed())
        for (const auto& f : found) {
            Note* last = nullptr;
            for (auto& n : v)
                if (!n.locked && n.pitch == f.pitch && n.start >= f.from && n.start < f.to) last = &n;
            if (!last) continue;
            last->pitch = otherPitch(*last, nextPitch(last->start));
            break;
        }
    return v;
}
}  // namespace

// Amendment 004: the findings that hold at least one unlocked note of their pitch; the others are not the guard's.
static std::vector<PadBassFinding> openFindings(const std::vector<Note>& notes, const TimeMap& tm, int startBar, int bars, bool wholeChord) {
    auto found = padBassFindings(notes, tm, startBar, bars, wholeChord);
    std::erase_if(found, [&](const PadBassFinding& f) {
        return std::none_of(notes.begin(), notes.end(),
                            [&](const Note& n) { return !n.locked && n.pitch == f.pitch && n.start >= f.from && n.start < f.to; });
    });
    return found;
}

std::vector<Note> guardPadBassLine(std::vector<Note> notes, const Context& ctx, int startBar, int bars, int low, int high, bool wholeChord) {
    // MG-1544 follow-up (lead 2026-12-13 00:53): look for findings again after each repair, so a stuck line the repair
    // left or made beside the repaired bars is repaired too. Without findings the notes come back as they were.
    // Amendment 004: until nothing is found or a round changes nothing (the bound only guards against a cycle).
    for (int round = 0; round < 256; ++round) {
        const auto found = openFindings(notes, ctx.timeMap, startBar, bars, wholeChord);
        if (found.empty()) break;
        auto next = repairPadBassOnce(notes, ctx, startBar, bars, low, high, wholeChord, found);
        const bool same = next == notes;
        notes = std::move(next);
        if (same) break;
    }
    return notes;
}

std::string padBassRepairText(const PadBassRepair& r) {
    auto joined = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& x : v) s += (s.empty() ? "" : "; ") + x;
        return s;
    };
    return "pad_bass_repair: section=" + r.section + " track=" + r.track + " bars=" + std::to_string(r.startBar + 1) + "-" + std::to_string(r.startBar + r.bars) +
           " engine=" + r.engine + " reasons=" + joined(r.reasons) + (r.left.empty() ? "" : " left=" + joined(r.left));
}

Json padBassRepairsJson(const std::vector<PadBassRepair>& repairs) {
    auto texts = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& x : v) a.push(Json(x));
        return a;
    };
    Json out = Json::array();
    for (const auto& r : repairs) {
        Json o = Json::object();
        o["track"] = Json(r.track);
        o["section"] = Json(r.section);
        o["engine"] = Json(r.engine);
        o["start_bar"] = Json(r.startBar + 1);
        o["bars"] = Json(r.bars);
        o["reasons"] = texts(r.reasons);
        if (!r.left.empty()) o["left"] = texts(r.left);
        out.push(std::move(o));
    }
    return out;
}

bool PadBassGuard::covers(TrackRole role) const {
    return on && (role == TrackRole::Pad || role == TrackRole::Bass) && std::find(oneNoteRiff.begin(), oneNoteRiff.end(), role) == oneNoteRiff.end();
}

PadBassGuard padBassGuardOf(const Composition& c) {
    PadBassGuard g;
    const auto on = c.metadata.find(kPadBassGuardMetadata);
    g.on = on != c.metadata.end() && on->second == "on";
    if (const auto riff = c.metadata.find(kPadBassRiffMetadata); g.on && riff != c.metadata.end()) {
        std::stringstream in(riff->second);
        for (std::string name; std::getline(in, name, ',');)
            if (auto role = roleFromName(name); role.ok()) g.oneNoteRiff.push_back(role.value());
    }
    return g;
}

void storePadBassGuard(Composition& c, const PadBassGuard& g) {
    c.metadata.erase(kPadBassGuardMetadata);
    c.metadata.erase(kPadBassRiffMetadata);
    if (!g.on) return;
    c.metadata[kPadBassGuardMetadata] = "on";
    std::string riff;
    for (auto role : g.oneNoteRiff) riff += (riff.empty() ? "" : ",") + roleName(role);
    if (!riff.empty()) c.metadata[kPadBassRiffMetadata] = riff;
}

std::optional<bool> newSongGuard(const Composition* song, const std::optional<bool>& asked, bool newSongs) {
    if (asked) return asked;
    if (!song) return newSongs;
    if (padBassGuardOf(*song).on) return std::nullopt;
    for (const auto& t : song->tracks)
        if (!t.notes.empty()) return std::nullopt;
    return newSongs;
}

PadBassGuard padBassGuardFor(const Composition* song, const std::optional<bool>& asked, const std::vector<TrackRole>& oneNoteRiff) {
    PadBassGuard stored = song ? padBassGuardOf(*song) : PadBassGuard{};
    if (!asked) return stored;
    if (!*asked) return PadBassGuard{};
    stored.on = true;
    if (!oneNoteRiff.empty()) stored.oneNoteRiff = oneNoteRiff;
    return stored;
}

std::vector<Note> guardPadBassTrack(std::vector<Note> open, const std::vector<Note>& fixed, const Context& ctx, const PadBassTrack& track,
                                    const GeneratorRegistry& reg, std::vector<PadBassRepair>& out) {
    const TimeMap& tm = ctx.timeMap;
    const bool wholeChord = track.role == TrackRole::Pad;
    auto spanAt = [&](Tick t) -> const PadBassSpan* {
        for (const auto& s : track.spans)
            if (t >= tm.barToTick(s.startBar) && t < tm.barToTick(s.startBar + s.bars)) return &s;
        return nullptr;
    };
    auto sustained = [&](const PadBassSpan& s) {
        const auto info = reg.info(s.engine);
        return s.engine.empty() || (info.ok() && info.value().sustained);
    };
    std::vector<Note> line, untouched;
    Tick end = 0;
    for (const auto& n : open) {
        const PadBassSpan* s = spanAt(n.start);
        const bool leave = !s || sustained(*s) || n.locked;
        if (leave) untouched.push_back(n);
        line.push_back(n);
        line.back().locked = leave;
        end = std::max(end, n.end());
    }
    for (const auto& n : fixed) {
        line.push_back(n);
        line.back().locked = true;
        end = std::max(end, n.end());
    }
    if (line.empty()) return open;
    const int bars = tm.tickToBar(std::max<Tick>(end - 1, 0)).bar + 1;
    const auto found = openFindings(line, tm, 0, bars, wholeChord);
    if (found.empty()) return open;
    const std::vector<Note> repaired = guardPadBassLine(line, ctx, 0, bars, track.low, track.high, wholeChord);
    const auto left = openFindings(repaired, tm, 0, bars, wholeChord);
    std::vector<Note> result = untouched;
    for (const auto& n : repaired)
        if (!n.locked) result.push_back(n);
    std::stable_sort(result.begin(), result.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    for (const auto& s : track.spans) {
        const Tick a = tm.barToTick(s.startBar), b = tm.barToTick(s.startBar + s.bars);
        auto inSpan = [&](const std::vector<Note>& v) {
            std::vector<Note> x;
            for (const auto& n : v)
                if (n.start >= a && n.start < b && !n.locked) x.push_back(n);
            std::stable_sort(x.begin(), x.end(), [](const Note& p, const Note& q) { return p.start != q.start ? p.start < q.start : p.pitch < q.pitch; });
            return x;
        };
        auto touches = [&](const PadBassFinding& f) { return f.from < b && f.to > a; };
        PadBassRepair r{track.name, s.section, s.engine, s.startBar, s.bars, {}, {}};
        for (const auto& f : found)
            if (touches(f)) r.reasons.push_back(padBassReason(f));
        if (!sustained(s))
            for (const auto& f : left)
                if (touches(f)) r.left.push_back(padBassReason(f));
        if (inSpan(line) != inSpan(repaired) || !r.left.empty()) out.push_back(std::move(r));
    }
    return result;
}

std::vector<Note> kicksFollowBass(std::vector<Note> drums, const std::vector<Note>& bass, const TimeMap& tm, int startBar, int bars, int* changed) {
    int count = 0;
    auto isKick = [](const Note& n) { return n.pitch == 35 || n.pitch == 36; };
    std::vector<Note> added;
    for (int b = startBar; b < startBar + bars; ++b) {
        const Tick a = tm.barToTick(b), z = tm.barToTick(b + 1);
        const Tick eighth = std::max<Tick>(1, tm.ticksPerBeat(b) / 2);
        std::vector<Tick> on;
        for (const auto& n : bass)
            if (n.start >= a && n.start < z && (n.start - a) % eighth == 0) on.push_back(n.start);
        std::sort(on.begin(), on.end());
        on.erase(std::unique(on.begin(), on.end()), on.end());
        if (on.empty()) continue;
        std::vector<int> vel;
        for (const auto& n : drums)
            if (isKick(n) && n.start >= a && n.start < z) vel.push_back(n.velocity);
        std::sort(vel.begin(), vel.end());
        const int v = vel.empty() ? 100 : vel[vel.size() / 2];
        const std::size_t before = drums.size();
        drums.erase(std::remove_if(drums.begin(), drums.end(),
                                   [&](const Note& n) {
                                       return isKick(n) && !n.locked && n.start >= a && n.start < z && n.start != a &&
                                              !std::binary_search(on.begin(), on.end(), n.start);
                                   }),
                    drums.end());
        count += static_cast<int>(before - drums.size());
        for (Tick t : on) {
            const bool has = std::any_of(drums.begin(), drums.end(), [&](const Note& n) { return isKick(n) && n.start == t; });
            if (has) continue;
            Note k;
            k.start = t;
            k.duration = std::min<Tick>(60, z - t);
            k.pitch = 36;
            k.velocity = v;
            added.push_back(k);
            ++count;
        }
    }
    drums.insert(drums.end(), added.begin(), added.end());
    std::stable_sort(drums.begin(), drums.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    if (changed) *changed = count;
    return drums;
}

std::vector<Note> drumsFollowParts(std::vector<Note> drums, const std::vector<Note>& bass, const std::vector<Note>& parts,
                                   const std::vector<ChordEvent>& chords, const TimeMap& tm, int startBar, int bars, bool closing,
                                   DrumFollowCounts* counts) {
    DrumFollowCounts done;
    auto isKick = [](const Note& n) { return n.pitch == 35 || n.pitch == 36; };
    auto isTom = [](const Note& n) { return n.pitch == 41 || n.pitch == 43 || n.pitch == 45 || n.pitch == 47 || n.pitch == 48 || n.pitch == 50; };
    auto isFill = [&](const Note& n) { return isTom(n) || n.pitch == 38 || n.pitch == 40; };
    auto within = [](const Note& n, Tick from, Tick to) { return n.start >= from && n.start < to; };
    for (int b = startBar; b < startBar + bars; ++b) {
        const Tick a = tm.barToTick(b), z = tm.barToTick(b + 1), eighth = std::max<Tick>(1, tm.ticksPerBeat(b) / 2);
        if (std::none_of(drums.begin(), drums.end(), [&](const Note& n) { return within(n, a, z); })) continue;
        if (std::any_of(bass.begin(), bass.end(), [&](const Note& n) { return within(n, a, z) && (n.start - a) % eighth == 0; })) {
            int moved = 0;
            drums = kicksFollowBass(std::move(drums), bass, tm, b, 1, &moved);
            done.kicks += moved;
            continue;
        }
        for (const auto& chord : chords) {
            if (chord.start < a || chord.start >= z || (chord.start - a) % eighth != 0) continue;
            if (std::any_of(drums.begin(), drums.end(), [&](const Note& n) { return isKick(n) && n.start == chord.start; })) continue;
            drums.push_back({0, chord.start, std::min<Tick>(60, z - chord.start), 36, 100});
            ++done.kicks;
        }
    }
    if (closing && bars > 0) {
        const int last = startBar + bars - 1;
        const Tick a = tm.barToTick(last), z = tm.barToTick(last + 1), eighth = std::max<Tick>(1, tm.ticksPerBeat(last) / 2);
        const Tick sixteenth = std::max<Tick>(1, eighth / 2);
        Tick from = z;  // the fill starts at the bar's first tom
        for (const auto& n : drums)
            if (isTom(n) && within(n, a, z)) from = std::min(from, n.start);
        std::set<Tick> onsets;
        for (const auto& n : parts)
            if (within(n, from, z) && (n.start - a) % sixteenth == 0) onsets.insert(n.start);
        if (!onsets.empty()) {
            std::vector<Note> fill;
            for (const auto& n : drums)
                if (isFill(n) && within(n, from, z)) fill.push_back(n);
            std::stable_sort(fill.begin(), fill.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
            const std::size_t before = drums.size();
            drums.erase(std::remove_if(drums.begin(), drums.end(),
                                       [&](const Note& n) { return isFill(n) && !n.locked && within(n, from, z) && (n.start - a) % eighth != 0 && !onsets.count(n.start); }),
                        drums.end());
            done.fillHits += static_cast<int>(before - drums.size());
            for (auto& n : drums)
                if (isFill(n) && !n.locked && within(n, from, z) && onsets.count(n.start)) n.velocity = std::min(127, n.velocity + 8);
            done.fillOnsets = static_cast<int>(onsets.size());
            for (Tick t : onsets) {
                if (std::any_of(fill.begin(), fill.end(), [&](const Note& n) { return n.start == t; })) {
                    ++done.metBefore;
                    continue;
                }
                // The drum and loudness of the last fill hit before it (the fill starts with a tom, so there is one).
                Note hit = fill.front();
                for (const auto& n : fill)
                    if (n.start < t) hit = n;
                drums.push_back({0, t, std::min<Tick>(60, z - t), hit.pitch, std::min(127, hit.velocity + 8)});
                ++done.fillHits;
            }
        }
    }
    std::stable_sort(drums.begin(), drums.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    if (counts) *counts = done;
    return drums;
}

namespace {
// MG-1530 (CAP-0175 AC-1): the pitch classes of the chord sounding at `t`: the chord with start <= t < start + duration,
// else the latest chord that starts before t, else the tonic triad of the song's key (minor third for minor-like scales).
std::vector<int> chordTonesAt(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : c.chords) {
        if (ch.pitchClasses.empty() || ch.start > t) continue;
        if (t < ch.start + ch.duration) return ch.pitchClasses;
        if (!best || ch.start >= best->start) best = &ch;
    }
    if (best) return best->pitchClasses;
    const std::string& sc = c.key.scale;
    const bool minorThird = sc.find("minor") != std::string::npos || sc == "dorian" || sc == "phrygian" || sc == "aeolian" || sc == "locrian";
    return {c.key.tonic % 12, (c.key.tonic + (minorThird ? 3 : 4)) % 12, (c.key.tonic + 7) % 12};
}

// The nearest pitch whose class is one of `pcs` (the lower one on a tie), inside 0..127.
int nearestChordTone(int pitch, const std::vector<int>& pcs) {
    for (int d = 0; d < 128; ++d)
        for (int p : {pitch - d, pitch + d})
            if (p >= 0 && p <= 127 && std::find(pcs.begin(), pcs.end(), ((p % 12) + 12) % 12) != pcs.end()) return p;
    return pitch;
}

double medianLength(const std::vector<Note*>& notes) {
    std::vector<Tick> d;
    for (const Note* n : notes) d.push_back(n->duration);
    std::sort(d.begin(), d.end());
    const std::size_t k = d.size();
    return k % 2 ? double(d[k / 2]) : (double(d[k / 2 - 1]) + double(d[k / 2])) / 2.0;
}

// MG-1530 boundary-aware melody endings (ComposeRequest::boundaryMelody): in every section, each lead track's note that
// starts last (the higher one on a tie) moves to the nearest chord tone and, with two or more notes in the section, is
// held to the section end; while it is still not longer than the median length of the section's notes it is removed and
// the previous note is treated the same way. One report note per changed section.
void applyBoundaryEndings(Composition& c, ComposeReport& rep) {
    bool anyLead = false;
    for (auto& t : c.tracks) {
        if (t.role != TrackRole::Lead) continue;
        anyLead = true;
        for (const auto& s : c.sections) {
            const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            int removed = 0;
            bool changed = false;
            for (;;) {
                std::vector<Note*> in;
                for (auto& n : t.notes)
                    if (n.start >= a && n.start < b) in.push_back(&n);
                if (in.empty()) break;
                Note* last = in.front();
                for (Note* n : in)
                    if (n->start > last->start || (n->start == last->start && n->pitch > last->pitch)) last = n;
                const int tone = nearestChordTone(last->pitch, chordTonesAt(c, last->start));
                if (tone != last->pitch) { last->pitch = tone; changed = true; }
                if (in.size() < 2) break;
                if (last->duration < b - last->start) { last->duration = b - last->start; changed = true; }
                if (double(last->duration) > medianLength(in)) break;
                t.notes.erase(t.notes.begin() + (last - t.notes.data()));
                ++removed;
                changed = true;
            }
            if (changed)
                rep.notes.push_back("section " + s.label + ": " + t.name + " ending held on a chord tone" +
                                    (removed ? " (" + std::to_string(removed) + " later notes removed)" : std::string()));
        }
    }
    if (!anyLead) rep.notes.push_back("boundary-aware melody: the song has no lead track, nothing changed");
    c.metadata["melody_endings"] = "boundary";
}

// MG-1463: lifts the final chorus and everything after it by `lift` semitones (see ComposeRequest::finalChorusLift).
Status applyFinalChorusLift(Composition& c, std::size_t sectionIndex, int lift, ComposeReport& rep) {
    const Section& s = c.sections[sectionIndex];
    const Tick from = c.timeMap.barToTick(s.startBar);
    KeySignature lifted = c.key;
    lifted.tonic = ((c.key.tonic + lift) % 12 + 12) % 12;
    for (auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel) continue;
        for (auto& n : t.notes) {
            if (n.start < from) continue;
            int p = n.pitch + lift;
            while (p > 127) p -= 12;
            while (p < 0) p += 12;
            n.pitch = p;
        }
    }
    const bool flats = theory::keyPrefersFlats(lifted.tonic, lifted.scale);
    for (auto& e : c.chords) {
        if (e.start < from) continue;
        if (!e.roman.empty()) {
            auto chord = theory::romanToChord(e.roman, lifted);
            if (!chord) return chord.error();
            e.symbol = chord.value().symbol(flats);
            e.root = chord.value().root;
            e.pitchClasses = chord.value().pitchClasses();
            if (e.bass >= 0) e.bass = ((e.bass + lift) % 12 + 12) % 12;
        } else {
            e.root = ((e.root + lift) % 12 + 12) % 12;
            for (auto& pcv : e.pitchClasses) pcv = ((pcv + lift) % 12 + 12) % 12;
            if (e.bass >= 0) e.bass = ((e.bass + lift) % 12 + 12) % 12;
        }
    }
    c.keyChanges.push_back({s.startBar, lifted});
    rep.notes.push_back("final chorus " + s.label + ": lifted " + std::string(lift > 0 ? "+" : "") + std::to_string(lift) +
                        " semitones (key change at bar " + std::to_string(s.startBar + 1) + ")");
    return okStatus();
}

// MG-2071 (drum idioms mg-2071-v1, preset-specific, after the groove): see specs/2071-mg-2071-evaluation-rhythm-system-create.
bool isRollHat(const Note& n) { return n.pitch == gm::ClosedHat || n.pitch == gm::PedalHat; }

// Trap: in the last beat of every section followed by another section, the closed and pedal hats of each Drums track
// that plays hats in that section become 8 closed hats on the 32nd grid, velocity rising 60..102. Returns the rolls.
int trapHatRolls(Composition& c) {
    int rolls = 0;
    for (auto& t : c.tracks) {
        if (t.role != TrackRole::Drums) continue;
        for (std::size_t i = 0; i + 1 < c.sections.size(); ++i) {
            const Section& s = c.sections[i];
            if (s.bars <= 0) continue;
            const Tick s0 = c.timeMap.barToTick(s.startBar), end = c.timeMap.barToTick(s.startBar + s.bars);
            const Tick beat = c.timeMap.ticksPerBeat(s.startBar + s.bars - 1);
            const Tick from = std::max(s0, end - beat), step = std::max<Tick>(1, beat / 8);
            bool hats = false, locked = false;
            for (const auto& n : t.notes) {
                if (!isRollHat(n) || n.start < s0 || n.start >= end) continue;
                hats = true;
                if (n.locked && n.start >= from) locked = true;
            }
            if (!hats || locked) continue;
            t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return isRollHat(n) && n.start >= from && n.start < end; }),
                          t.notes.end());
            for (int k = 0; k < 8; ++k) {
                Note n;
                n.start = from + k * step;
                if (n.start >= end) break;
                n.duration = std::max<Tick>(1, std::min(step, end - n.start));
                n.pitch = gm::ClosedHat;
                n.velocity = 60 + 6 * k;
                t.notes.push_back(n);
            }
            ++rolls;
        }
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    }
    return rolls;
}

// Lo-fi hip-hop: every unlocked snare (38, 40) of a Drums track exactly on beat 2 of a 4/4 bar moves late by a 32nd of a
// beat; beat-4 snares stay on the grid. Returns the moved snares.
int lofiLateBeat2Snares(Composition& c) {
    int moved = 0;
    for (auto& t : c.tracks) {
        if (t.role != TrackRole::Drums) continue;
        for (auto& n : t.notes) {
            if ((n.pitch != gm::Snare && n.pitch != 40) || n.locked) continue;
            const auto pos = c.timeMap.tickToBar(n.start);
            const auto m = c.timeMap.meterAtBar(pos.bar);
            if (m.numerator != 4 || m.denominator != 4) continue;
            const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
            if (pos.tickInBar != beat) continue;
            n.start += beat / 32;
            ++moved;
        }
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    }
    return moved;
}
}  // namespace

Result<Composition> composeSong(const ComposeRequest& req, ComposeReport* report) {
    jobs::noteUiThreadEntry("generation.composeSong");  // MG-547: recorded when entered on the registered UI thread
    using R = Result<Composition>;
    auto presetR = findPreset(req.preset);
    if (!presetR) return presetR.error();
    const GenrePreset& preset = presetR.value();
    ComposeReport localReport;
    ComposeReport& rep = report ? *report : localReport;
    double tempo = req.tempo.value_or(preset.tempoDefault);
    if (!(tempo >= 40 && tempo <= 200)) return R::fail("song.bad_tempo", "tempo must be within 40..200 BPM");
    if (tempoRangeDeviation(preset, tempo) > 0) rep.notes.push_back("tempo outside the preset's typical range (allowed)");
    KeySignature key = req.key.value_or(preset.defaultKey);
    if (!theory::findScale(key.scale) || key.tonic < 0 || key.tonic > 11) return R::fail("song.bad_key", "invalid key");
    if (req.finalChorusLift < -11 || req.finalChorusLift > 11)
        return R::fail("song.bad_lift", "the final-chorus lift must be within -11..11 semitones");

    Composition c;
    c.title = req.title;
    c.seed = req.seed;
    c.key = key;
    try {
        TimeMap tm(480);
        tm.setTempo(0, tempo);
        tm.setMeter(0, req.meterNumerator, req.meterDenominator);
        c.timeMap = tm;
    } catch (const std::exception& e) {
        return R::fail("song.bad_meter", e.what());
    }
    std::string formSpec = req.form.empty() ? preset.form : req.form;
    auto form = formSpec.find(':') != std::string::npos ? parseForm(formSpec) : formTemplate(formSpec);
    std::optional<ArrangementTemplate> arrangement;  // MG-251 template (explicit energies, per-section roles)
    if (!form && formSpec.find(':') == std::string::npos) {
        if (auto t = findArrangementTemplate(formSpec); t && !t.value().historical) {
            arrangement = t.value();
            form = templateFormSections(*arrangement);
        }
    }
    if (!req.sections.empty()) {
        for (const auto& s : req.sections)
            if (s.bars <= 0 || s.bars > 2048 || s.label.empty()) return R::fail("song.bad_form", "explicit sections need labels and 1..2048 bars");
        form = req.sections;
        formSpec = "explicit";
        arrangement.reset();
    }
    if (!form) return form.error();
    if (req.totalBars)
        if (auto st = fitSections(form.value(), *req.totalBars); !st) return st.error();
    if (auto st = planSections(c, form.value()); !st) return st.error();
    if (req.tempoEnd && *req.tempoEnd != tempo) {  // MG-2550: accelerando, one tempo per bar, linear in BPM
        const double end = *req.tempoEnd;
        if (!(end >= 40 && end <= 200)) return R::fail("song.bad_tempo", "tempo_end must be within 40..200 BPM");
        int bars = 0;
        for (const auto& sec : c.sections) bars = std::max(bars, sec.startBar + sec.bars);
        for (int b = 1; b < bars; ++b) c.timeMap.setTempo(c.timeMap.barToTick(b), tempo + (end - tempo) * b / (bars - 1));
        auto bpm = [](double v) { std::ostringstream o; o << v; return o.str(); };
        if (bars > 1) rep.notes.push_back("accelerando " + bpm(tempo) + " to " + bpm(end) + " BPM over " + std::to_string(bars) + " bars");
    }
    // MG-1463: the final chorus (last section of type "chorus") is found before any generation work.
    std::optional<std::size_t> finalChorus;
    if (req.finalChorusLift != 0) {
        for (std::size_t si = 0; si < c.sections.size(); ++si)
            if (c.sections[si].type == "chorus") finalChorus = si;
        if (!finalChorus) return R::fail("song.no_final_chorus", "a final-chorus lift needs a section of type chorus");
    }
    // Declared section tension (research mismatch item 14); absent = neutral, the notes are unchanged.
    std::vector<std::optional<double>> sectionTension;
    for (const auto& fs : form.value()) sectionTension.push_back(fs.tension);
    // MG-2024 (only with req.shareLabelMaterial): sharesWith[j] = the first earlier section whose material section j takes.
    std::vector<std::optional<std::size_t>> sharesWith(c.sections.size());
    if (req.shareLabelMaterial) {
        auto tensionAt = [&](std::size_t i) { return i < sectionTension.size() ? sectionTension[i] : std::optional<double>{}; };
        auto partsAt = [&](std::size_t i) {
            return arrangement && i < arrangement->sections.size() ? arrangement->sections[i].roles : std::vector<TrackRole>{};
        };
        for (std::size_t j = 0; j < c.sections.size(); ++j) {
            const auto& later = c.sections[j];
            const std::string type = later.type.empty() ? later.label : later.type;
            std::optional<std::size_t> firstSameType;
            for (std::size_t i = 0; i < j && !sharesWith[j]; ++i) {
                const auto& first = c.sections[i];
                if ((first.type.empty() ? first.label : first.type) != type || sharesWith[i]) continue;
                if (!firstSameType) firstSameType = i;
                if (first.bars == later.bars && first.energy == later.energy && tensionAt(i) == tensionAt(j) && partsAt(i) == partsAt(j)) sharesWith[j] = i;
            }
            if (sharesWith[j]) {
                rep.notes.push_back("section " + later.label + ": shares " + c.sections[*sharesWith[j]].label + "'s material (label " + type + ")");
            } else if (firstSameType) {
                const auto& first = c.sections[*firstSameType];
                const std::string why = first.bars != later.bars ? "length differs" : first.energy != later.energy ? "energy differs"
                                        : tensionAt(*firstSameType) != tensionAt(j) ? "tension differs" : "parts differ";
                rep.notes.push_back("section " + later.label + ": not shared with " + first.label + " (" + why + ")");
            }
        }
    }

    // Roles
    std::vector<RoleSpec> roles;
    if (!req.roleSpecs.empty()) {  // MG-1068 opt-in recipe seam
        if (!req.roles.empty()) return R::fail("song.bad_roles", "give either roles or explicit role specs, not both");
        roles = req.roleSpecs;
    } else if (req.roles.empty()) roles = preset.roles;
    else
        for (TrackRole r : req.roles) {
            auto it = std::find_if(preset.roles.begin(), preset.roles.end(), [&](const RoleSpec& s) { return s.role == r; });
            if (it != preset.roles.end()) { roles.push_back(*it); continue; }
            auto ov = req.strategyOverride.find(r);
            if (ov == req.strategyOverride.end()) return R::fail("song.role_unavailable", "preset '" + preset.id + "' offers no " + roleName(r) + " role (give a strategy override)");
            roles.push_back({r, ov->second, "", 0.3});
        }
    const auto& reg = GeneratorRegistry::builtin();
    for (auto& rs : roles) {
        auto ov = req.strategyOverride.find(rs.role);
        if (ov != req.strategyOverride.end()) rs.strategy = ov->second;
        const auto io = req.instrumentOverride.find(rs.role);  // MG-3321
        if (io != req.instrumentOverride.end() && theory::findInstrument(io->second)) rs.instrument = io->second;
        if (!reg.contains(rs.strategy)) return R::fail("song.unknown_strategy", "unknown strategy '" + rs.strategy + "'");
    }

    RandomStream root(req.seed);
    // Harmony per section
    auto harmonyRng = root.substream("harmony");
    auto grammar = theory::grammarFor(preset.grammar, minorish(key.scale));
    for (std::size_t si = 0; si < c.sections.size(); ++si) {
        const auto& s = c.sections[si];
        if (sharesWith[si]) {  // MG-2024: the first section's chords, moved here; no progression is drawn
            const auto& first = c.sections[*sharesWith[si]];
            const Tick a0 = c.timeMap.barToTick(first.startBar), a1 = c.timeMap.barToTick(first.startBar + first.bars);
            const Tick shift = c.timeMap.barToTick(s.startBar) - a0;
            std::vector<ChordEvent> copied;
            for (const auto& e : c.chords)
                if (e.start >= a0 && e.start < a1) {
                    ChordEvent x = e;
                    x.start += shift;
                    copied.push_back(x);
                }
            c.chords.insert(c.chords.end(), copied.begin(), copied.end());
            continue;
        }
        int bpc = s.bars % preset.barsPerChord == 0 ? preset.barsPerChord : 1;
        theory::ProgressionRequest pr;
        pr.bars = s.bars;
        pr.barsPerChord = bpc;
        bool last = si + 1 == c.sections.size();
        pr.endCadence = last ? theory::Cadence::Authentic : (s.type == "build" || s.type == "rise") ? theory::Cadence::Half : theory::Cadence::Authentic;
        if (s.bars / bpc < 2) pr.endCadence = theory::Cadence::None;
        auto prog = theory::generateProgression(grammar, pr, harmonyRng);
        if (!prog) {
            std::string why = prog.error().message;  // capture before retrying (prog is overwritten)
            pr.endCadence = theory::Cadence::None;
            prog = theory::generateProgression(grammar, pr, harmonyRng);
            if (!prog) return prog.error();
            rep.notes.push_back("section " + s.label + ": cadence relaxed (" + why + ")");
        }
        int bar = s.startBar;
        for (const auto& step : prog.value()) {
            auto chord = theory::romanToChord(step.roman, key);
            if (!chord) return chord.error();
            ChordEvent e;
            e.start = c.timeMap.barToTick(bar);
            e.duration = c.timeMap.barToTick(bar + step.bars) - e.start;
            e.roman = step.roman;
            e.symbol = chord.value().symbol(theory::keyPrefersFlats(key.tonic, key.scale));
            e.root = chord.value().root;
            e.pitchClasses = chord.value().pitchClasses();
            c.chords.push_back(e);
            bar += step.bars;
        }
    }
    Context ctx;
    ctx.timeMap = c.timeMap;
    ctx.key = key;
    ctx.chords = c.chords;
    ctx.compoundBeats = req.compoundBeats;  // MG-1645

    // Main theme and where it recurs
    auto themeRng = root.substream("theme");
    Motif theme = makeMotif(themeRng, 6, c.timeMap.ticksPerBeat(0), "theme");
    c.motifs.push_back(toMotifDef(theme, "song-engine theme seed=" + std::to_string(req.seed)));
    std::vector<std::string> themeSections;
    for (const auto& s : c.sections)
        if (s.energy >= 0.75 || s.type == "breakdown" || s.type == "a" || s.type == "chorus" || s.type == "bloom") themeSections.push_back(s.label);
    if (themeSections.size() < 3)
        for (const auto& s : c.sections)
            if (std::find(themeSections.begin(), themeSections.end(), s.label) == themeSections.end() && themeSections.size() < 3) themeSections.push_back(s.label);
    int themeTrack = -1;
    for (std::size_t i = 0; i < roles.size(); ++i)
        if (roles[i].role == TrackRole::Lead) { themeTrack = static_cast<int>(i); break; }
    if (themeTrack < 0)
        for (std::size_t i = 0; i < roles.size(); ++i)
            if (roles[i].role != TrackRole::Drums && roles[i].role != TrackRole::Bass) { themeTrack = static_cast<int>(i); break; }

    auto lanes = defaultLanes();
    // MG-1063: generation order. The default is the role order; the opt-in coordinated route generates the Drums
    // role(s) first so each section's bass can read that section's actual kick. Tracks keep the role order.
    std::vector<std::size_t> genOrder;
    for (std::size_t ri = 0; ri < roles.size(); ++ri)
        if (req.coordinatedKickBass && roles[ri].role == TrackRole::Drums) genOrder.push_back(ri);
    for (std::size_t ri = 0; ri < roles.size(); ++ri)
        if (!(req.coordinatedKickBass && roles[ri].role == TrackRole::Drums)) genOrder.push_back(ri);
    if (req.coordinatedKickBass) rep.notes.push_back("coordinated kick-bass route");
    if (req.velocityArc == "section") rep.notes.push_back("velocity arc: per section");  // MG-2116
    std::map<std::size_t, std::vector<Note>> drumsBySection;  // coordinated route only: section index -> drum notes
    std::vector<std::optional<Track>> built(roles.size());
    std::map<std::size_t, std::vector<PadBassSpan>> playedBy;  // MG-1544, only with the guard: role index -> engine per section
    std::map<std::string, std::string> asked;  // MG-4274: track name -> requested engine, for the song's metadata
    for (std::size_t ri : genOrder) {
        const RoleSpec& rs = roles[ri];
        RoleLane lane = roleLane(rs);
        if (rs.low >= 0 && rs.high >= 0) { lane.low = rs.low; lane.high = rs.high; }  // MG-1068: declared range (recipes)
        const int low = lane.low, high = lane.high;
        Track t;
        t.role = rs.role;
        t.name = rs.name.empty() ? roleName(rs.role) : rs.name;
        t.program = lane.program;
        t.engine = rs.strategy;
        auto info = reg.info(rs.strategy).value();
        // MG-1464: af_sonata in a sonata form realises one plan (one theme pair) over the whole song; each section
        // below takes its notes from it. A refused plan keeps the per-section route, reported.
        std::optional<std::vector<Note>> sonataPlan;
        if (rs.strategy == "af_sonata" && !c.sections.empty() && c.sections.front().startBar == 0) {
            std::vector<std::string> labels;
            std::vector<af::SonataSpan> spans;
            for (const auto& s : c.sections) {
                labels.push_back(s.label);
                spans.push_back({s.label, s.bars});
            }
            if (af::isSonataForm(labels)) {
                Section whole{"sonata", "sonata", 0, c.totalBars(), 0.5};
                StrategyInput win = roleSectionInput(rs, info, ctx, whole, lane, req.roleParams);
                auto stream = root.substream(t.name + "#sonata");
                auto plan = af::sonataFormNotes(spans, win, stream);
                if (plan) {
                    sonataPlan = std::move(plan).value();
                    rep.notes.push_back(t.name + ": af_sonata realises the sonata sections");
                } else {
                    rep.notes.push_back(t.name + ": sonata plan refused (" + plan.error().code + "); per-section route");
                }
            }
        }
        bool swapped = false;
        std::vector<std::string> writers;
        for (std::size_t si = 0; si < c.sections.size(); ++si) {
            const auto& s = c.sections[si];
            if (s.energy < rs.minEnergy) continue;
            if (arrangement && si < arrangement->sections.size() && !templateSectionHasRole(arrangement->sections[si], rs.role)) continue;
            StrategyInput in = roleSectionInput(rs, info, ctx, s, lane, req.roleParams);
            // MG-636: a failing engine is replaced for this section only by the role's fallback engine, always reported.
            // MG-1063: on the coordinated route the bass of a section with drums is bi_kick_guided/1 over that
            // section's actual kick, from the same substream; a refused guide falls back to the role engine (reported).
            std::optional<SectionRun> guided;
            if (req.coordinatedKickBass && rs.role == TrackRole::Bass) {
                const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
                std::string why = "rhythm_guide.empty";
                if (auto d = drumsBySection.find(si); d != drumsBySection.end()) {
                    auto g = makeRhythmGuide(d->second, c.timeMap, a, b);
                    if (g) {
                        auto gs = root.substream(t.name + "#" + std::to_string(si));
                        GuidedBassReport gbr;
                        auto gb = guidedBass(g.value(), in, GuidedBassControls{std::clamp(s.energy, 0.0, 1.0), 0.25, std::max(0, req.kickBassBudget)}, gs, &gbr);
                        if (gb) {
                            guided = SectionRun{};
                            guided->notes = gb.value();
                            // MG-3496 AC-2: every kick whose bass note the budget dropped is named (bar and beat, 1-based).
                            for (const auto& dk : gbr.droppedKicks) {
                                const auto pos = c.timeMap.tickToBar(dk.tick);
                                const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
                                rep.notes.push_back("section " + s.label + ": bass budget " + std::to_string(gbr.budget) + " dropped the bass note on the " +
                                                    (dk.accent ? "accented " : "") + "kick at bar " + std::to_string(pos.bar + 1) + " beat " +
                                                    std::to_string(beat > 0 ? pos.tickInBar / beat + 1 : 1) + " (tick " + std::to_string(dk.tick) + ")");
                            }
                            if (gbr.droppedComplementary > 0)
                                rep.notes.push_back("section " + s.label + ": bass budget " + std::to_string(gbr.budget) + " dropped " +
                                                    std::to_string(gbr.droppedComplementary) + " notes between the kicks");
                        } else {
                            why = gb.error().code;
                        }
                    } else {
                        why = g.error().code;
                    }
                }
                if (!guided)
                    rep.notes.push_back("section " + s.label + ": coordinated bass fell back to " + rs.strategy + " (" + why + ")" +
                                        (req.kickBassBudget > 0 ? "; the bass budget " + std::to_string(req.kickBassBudget) + " does not apply here" : std::string()));
            }
            std::optional<SectionRun> fromPlan;
            if (sonataPlan && !guided) {
                const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
                fromPlan = SectionRun{};
                for (const auto& n : *sonataPlan)
                    if (n.start >= a && n.start < b) fromPlan->notes.push_back(n);
            }
            auto run = guided ? *guided : fromPlan ? *fromPlan : runWithFallback(reg, rs.strategy, in, root.substream(t.name + "#" + std::to_string(si)));
            if (run.fallback) {
                rep.notes.push_back(describeFallback(*run.fallback, t.name, s.label));
                rep.fallbacks.push_back({t.name, s.label, *run.fallback, s.startBar, s.bars});
                swapped = true;
            }
            // MG-4274: the engines that wrote this track, each once, in the order of the sections.
            const std::string wrote = guided ? std::string("bi_kick_guided") : run.fallback ? run.fallback->used : rs.strategy;
            if (!wrote.empty() && std::find(writers.begin(), writers.end(), wrote) == writers.end()) writers.push_back(wrote);
            std::vector<Note> sectionNotes = scaleSectionVelocity(run.notes, s.energy);
            // Same mapping as the MGL compiler's section TENSION (gen::applyTension): dynamics and the tension-tone /
            // stable-tone share of this section's engine notes; bass notes on chord changes keep their pitch.
            if (si < sectionTension.size() && sectionTension[si])
                applyTension(sectionNotes, *sectionTension[si], rs.role, c.chords, key, low, high, root.substream(t.name + "#" + std::to_string(si) + "/tension"));
            // MG-1543 (only with req.independentBass): the bass keeps its rhythm and takes its own chord tones.
            if (req.independentBass && rs.role == TrackRole::Bass && !sectionNotes.empty()) {
                if (auto ind = bassint::independentBassLine(sectionNotes, in); ind.ok()) {
                    sectionNotes = std::move(ind).value();
                    rep.notes.push_back("section " + s.label + ": " + t.name + " independent bass line (rhythm kept, own chord tones)");
                }
            }
            // MG-1544 (only with req.guardPadBass): no stuck pad or bass line, judged on the engine that really played the
            // section (after a fallback or the coordinated bass); sustained engines and intended one-note riffs are left
            // alone, and a pad is judged by its whole chord. Each repair is listed with its reasons.
            if (req.guardPadBass && (rs.role == TrackRole::Pad || rs.role == TrackRole::Bass) &&
                std::find(req.oneNoteRiff.begin(), req.oneNoteRiff.end(), rs.role) == req.oneNoteRiff.end()) {
                const std::string& played = wrote;
                const auto playedInfo = reg.info(played);
                const bool sustained = playedInfo.ok() && playedInfo.value().sustained;
                const bool wholeChord = rs.role == TrackRole::Pad;
                playedBy[ri].push_back({s.label, played, s.startBar, s.bars});
                if (!played.empty() && !sustained) {
                    const auto found = padBassFindings(sectionNotes, c.timeMap, s.startBar, s.bars, wholeChord);
                    if (!found.empty()) {
                        sectionNotes = guardPadBassLine(std::move(sectionNotes), ctx, s.startBar, s.bars, low, high, wholeChord);
                        PadBassRepair pr{t.name, s.label, played, s.startBar, s.bars, {}, {}};
                        for (const auto& f : found) pr.reasons.push_back(padBassReason(f));
                        rep.padBassRepairs.push_back(pr);
                        rep.notes.push_back("section " + s.label + ": " + t.name + " degenerate line repaired (pad and bass guard)");
                    }
                }
            }
            if (req.coordinatedKickBass && rs.role == TrackRole::Drums)
                drumsBySection[si].insert(drumsBySection[si].end(), sectionNotes.begin(), sectionNotes.end());
            t.notes.insert(t.notes.end(), sectionNotes.begin(), sectionNotes.end());
        }
        if (static_cast<int>(ri) == themeTrack) {
            auto recurRng = root.substream("recurrence");
            int tonicPitch = (low + high) / 2;
            auto rec = recurTheme(theme, c.sections, themeSections, ctx, tonicPitch, recurRng);
            if (!rec) return rec.error();
            for (const auto& inst2 : rec.value().instances) {
                Tick span = 0;
                for (auto d : theme.durations) span += d;
                span *= 2;  // augmented statements are twice as long
                t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= inst2.start && n.start < inst2.start + span; }), t.notes.end());
            }
            for (auto n : rec.value().notes) {
                while (n.pitch > high && n.pitch - 12 >= low) n.pitch -= 12;
                while (n.pitch < low && n.pitch + 12 <= high) n.pitch += 12;
                t.notes.push_back(n);
            }
            rep.notes.push_back("theme " + theme.id + " recurs in " + std::to_string(rec.value().instances.size()) + " sections");
            // MG-1543 theme reuse (only with req.reuseTheme): a later section of an earlier section's type and length
            // restates the earlier section's final notes, re-fitted to its own chords.
            if (req.reuseTheme) {
                for (std::size_t j = 0; j < c.sections.size(); ++j) {
                    const auto& later = c.sections[j];
                    if (later.type.empty()) continue;
                    std::size_t i = 0;
                    while (i < j && !(c.sections[i].type == later.type && c.sections[i].bars == later.bars)) ++i;
                    if (i == j) continue;
                    const auto& first = c.sections[i];
                    const Tick a0 = c.timeMap.barToTick(first.startBar), a1 = c.timeMap.barToTick(first.startBar + first.bars);
                    const Tick b0 = c.timeMap.barToTick(later.startBar), b1 = c.timeMap.barToTick(later.startBar + later.bars);
                    int moved = 0;
                    std::vector<Note> copy = restateSection(t.notes, ctx, a0, b0, a1 - a0, low, high, &moved);
                    t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= b0 && n.start < b1; }), t.notes.end());
                    t.notes.insert(t.notes.end(), copy.begin(), copy.end());
                    rep.notes.push_back("section " + later.label + ": restates " + first.label + " (theme reuse, " + std::to_string(moved) +
                                        " strong-beat notes re-fitted)");
                }
            }
        }
        asked[t.name] = rs.strategy;
        std::string played;
        for (const auto& id : writers) played += (played.empty() ? "" : ", ") + id;
        rep.engines[t.name] = writers.empty() && !swapped ? rs.strategy : played;  // no section at all: the requested engine
        built[ri] = std::move(t);
    }
    for (auto& bt : built) c.tracks.push_back(std::move(*bt));
    orchestrate(c.tracks, lanes, c.timeMap);
    if (arrangement) {
        // MG-251: a track only sounds in sections whose role list includes its role (also removes theme
        // recurrences placed in excluded sections). Applied before groove and humanization.
        for (auto& t : c.tracks) {
            t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(),
                                         [&](const Note& n) {
                                             for (std::size_t si = 0; si < c.sections.size() && si < arrangement->sections.size(); ++si) {
                                                 const auto& s = c.sections[si];
                                                 if (n.start >= c.timeMap.barToTick(s.startBar) && n.start < c.timeMap.barToTick(s.startBar + s.bars))
                                                     return !templateSectionHasRole(arrangement->sections[si], t.role);
                                             }
                                             return false;
                                         }),
                          t.notes.end());
        }
    }

    // MG-1068: a declared range is kept after arrangement (orchestration may move a clashing note an octave inside its
    // lane); every pitched note outside it is moved by octaves into it and counted, never silently.
    if (!req.roleSpecs.empty())
        for (std::size_t ri = 0; ri < roles.size() && ri < c.tracks.size(); ++ri) {
            const RoleSpec& rs = roles[ri];
            if (rs.low < 0 || rs.high < 0 || rs.role == TrackRole::Drums || rs.role == TrackRole::Percussion) continue;
            int moves = 0;
            for (auto& n : c.tracks[ri].notes) {
                if (n.pitch >= rs.low && n.pitch <= rs.high) continue;
                int x = n.pitch;
                while (x < rs.low) x += 12;
                while (x > rs.high) x -= 12;
                if (x >= rs.low && x <= rs.high) { n.pitch = x; ++moves; }
            }
            rep.rangeMoves[c.tracks[ri].name] = moves;
        }

    // MG-2073 (opt-in): the kicks of every Drums track follow the Bass tracks' onsets, section by section.
    if (req.drumsFollowParts) {
        std::vector<Note> bassAll, partsAll;
        for (const auto& t : c.tracks) {
            if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
            partsAll.insert(partsAll.end(), t.notes.begin(), t.notes.end());
            if (t.role == TrackRole::Bass) bassAll.insert(bassAll.end(), t.notes.begin(), t.notes.end());
        }
        for (auto& t : c.tracks) {
            if (t.role != TrackRole::Drums) continue;
            for (std::size_t si = 0; si < c.sections.size(); ++si) {
                const auto& s = c.sections[si];
                DrumFollowCounts done;
                t.notes = drumsFollowParts(std::move(t.notes), bassAll, partsAll, c.chords, c.timeMap, s.startBar, s.bars, si + 1 < c.sections.size(), &done);
                if (done.kicks > 0) rep.notes.push_back("section " + s.label + ": " + t.name + " kicks follow the bass (" + std::to_string(done.kicks) + " kicks added or removed)");
                if (done.fillOnsets > 0)
                    rep.notes.push_back("section " + s.label + ": " + t.name + " fill fits the parts (" + std::to_string(done.metBefore) + " of " + std::to_string(done.fillOnsets) +
                                        " part onsets met before, all now; " + std::to_string(done.fillHits) + " hits added or removed)");
            }
        }
    } else if (req.drumsFollowBass) {
        std::vector<Note> bassAll;
        for (const auto& t : c.tracks)
            if (t.role == TrackRole::Bass) bassAll.insert(bassAll.end(), t.notes.begin(), t.notes.end());
        for (auto& t : c.tracks) {
            if (t.role != TrackRole::Drums || bassAll.empty()) continue;
            for (const auto& s : c.sections) {
                int changed = 0;
                t.notes = kicksFollowBass(std::move(t.notes), bassAll, c.timeMap, s.startBar, s.bars, &changed);
                if (changed > 0) rep.notes.push_back("section " + s.label + ": " + t.name + " kicks follow the bass (" + std::to_string(changed) + " kicks added or removed)");
            }
        }
    }

    // Groove and humanization
    Tick songEnd = c.timeMap.barToTick(c.totalBars());
    auto groove = findGroove(preset.groove);
    for (auto& t : c.tracks) {
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        if (groove && preset.grooveAmount > 0) t.notes = applyGroove(t.notes, groove.value(), preset.grooveAmount, ctx);
        if (req.humanize && t.role != TrackRole::Drums) {
            auto hr = root.substream("humanize:" + t.name);
            HumanizeOptions ho = preset.humanize;
            if (req.coordinatedKickBass && t.role == TrackRole::Bass) ho.timing = 0.0;  // MG-1063: keep the kick lock
            if (req.velocityArc == "section")  // MG-2116: every humanized part, percussion included (drums are not humanized)
                for (const auto& s : c.sections)
                    ho.sectionSpans.push_back({c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + 1), c.timeMap.barToTick(s.startBar + s.bars)});
            t.notes = humanize(t.notes, ho, c.timeMap, hr);
        }
        for (auto& n : t.notes) {
            n.start = std::clamp<Tick>(n.start, 0, songEnd - 1);
            n.duration = std::max<Tick>(1, std::min(n.duration, songEnd - n.start));
        }
    }
    // MG-2024: each sharing section takes, in every track, the first section's notes moved to its start (after groove and
    // humanization, so the copy is exact; before the lyric and the final-chorus lift, which edit chosen sections).
    for (std::size_t j = 0; j < c.sections.size(); ++j) {
        if (!sharesWith[j]) continue;
        const auto& first = c.sections[*sharesWith[j]];
        const auto& later = c.sections[j];
        const Tick a0 = c.timeMap.barToTick(first.startBar), a1 = c.timeMap.barToTick(first.startBar + first.bars);
        const Tick b0 = c.timeMap.barToTick(later.startBar), b1 = c.timeMap.barToTick(later.startBar + later.bars);
        for (auto& t : c.tracks) {
            std::vector<Note> copy;
            for (const auto& n : t.notes)
                if (n.start >= a0 && n.start < a1) {
                    Note x = n;
                    x.start += b0 - a0;
                    x.duration = std::max<Tick>(1, std::min(x.duration, songEnd - x.start));
                    copy.push_back(x);
                }
            t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= b0 && n.start < b1; }), t.notes.end());
            t.notes.insert(t.notes.end(), copy.begin(), copy.end());
            std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        }
    }
    // MG-2071: preset drum idioms (version mg-2071-v1), after the groove and the shared-section copy, so a copied
    // section never carries a roll into the song end; only the trap and lofi_hiphop presets change.
    if (preset.id == "trap") {
        c.metadata["drum_idioms"] = "mg-2071-v1";
        rep.notes.push_back("drum idioms mg-2071-v1: trap hi-hat rolls before " + std::to_string(trapHatRolls(c)) + " section changes");
    } else if (preset.id == "lofi_hiphop") {
        c.metadata["drum_idioms"] = "mg-2071-v1";
        const int moved = lofiLateBeat2Snares(c);
        rep.notes.push_back("drum idioms mg-2071-v1: lo-fi beat-2 snare late by a 32nd of a beat (" + std::to_string(moved) + " snares)");
    }
    if (!req.lyrics.empty()) {  // MG-1613: last, so every other step is the exact existing route
        auto lines = applyLyric(c, req.lyrics);
        if (!lines) return lines.error();
        for (auto& line : lines.value()) rep.notes.push_back(std::move(line));
    }
    if (req.boundaryMelody) applyBoundaryEndings(c, rep);  // MG-1530: after every note step, before channels and the lift
    if (auto st = assignChannels(c); !st) return st.error();
    if (finalChorus)
        if (auto st = applyFinalChorusLift(c, *finalChorus, req.finalChorusLift, rep); !st) return st.error();
    // MG-1544 amendment 004: the guard once more over each finished Pad and Bass track, because a line can be stuck only
    // across a section boundary, and later steps (range moves, shared sections, the lift) can join two good lines.
    if (req.guardPadBass) {
        Context whole = ctx;
        whole.chords = c.chords;
        for (const auto& [ri, spans] : playedBy) {
            Track& t = c.tracks[ri];
            RoleLane lane = roleLane(roles[ri]);
            if (roles[ri].low >= 0 && roles[ri].high >= 0) { lane.low = roles[ri].low; lane.high = roles[ri].high; }
            std::vector<PadBassRepair> more;
            t.notes = guardPadBassTrack(std::move(t.notes), {}, whole, {t.name, t.role, lane.low, lane.high, spans}, reg, more);
            for (auto& m : more) {
                const auto it = std::find_if(rep.padBassRepairs.begin(), rep.padBassRepairs.end(),
                                             [&](const PadBassRepair& p) { return p.track == m.track && p.section == m.section && p.startBar == m.startBar; });
                if (it == rep.padBassRepairs.end()) {
                    rep.notes.push_back("section " + m.section + ": " + m.track + " degenerate line repaired (pad and bass guard)");
                    rep.padBassRepairs.push_back(std::move(m));
                    continue;
                }
                for (auto& x : m.reasons)
                    if (std::find(it->reasons.begin(), it->reasons.end(), x) == it->reasons.end()) it->reasons.push_back(std::move(x));
                it->left = std::move(m.left);
            }
        }
        storePadBassGuard(c, {true, req.oneNoteRiff});
    }
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
        t.sortEvents();
    }
    // MG-3844: the theme track holds no note in a theme section whose energy is below the track's minimum energy (the
    // genre profile's entry rule). Done last, after every note step and the note ids, so every other note, track and id
    // stays as it was; the theme statements at or above the threshold are untouched. A lyric's verse is left as placed.
    if (!req.themeBelowEntryEnergy && themeTrack >= 0 && static_cast<std::size_t>(themeTrack) < c.tracks.size() &&
        roles[static_cast<std::size_t>(themeTrack)].minEnergy > 0.0) {
        const double threshold = roles[static_cast<std::size_t>(themeTrack)].minEnergy;
        Track& tt = c.tracks[static_cast<std::size_t>(themeTrack)];
        const Tick early = c.timeMap.ticksPerBeat(0) / 8;  // a note up to 1/8 beat early belongs to the next section
        const auto sectionAt = [&](Tick start) -> int {
            const Tick t = start + early;
            for (std::size_t i = 0; i < c.sections.size(); ++i)
                if (t >= c.timeMap.barToTick(c.sections[i].startBar) && t < c.timeMap.barToTick(c.sections[i].startBar + c.sections[i].bars)) return static_cast<int>(i);
            return c.sections.empty() ? -1 : static_cast<int>(c.sections.size()) - 1;
        };
        int lyricSection = -1;
        if (!req.lyrics.empty())
            for (std::size_t i = 0; i < c.sections.size(); ++i)
                if (c.sections[i].type == "verse") { lyricSection = static_cast<int>(i); break; }
        std::vector<bool> quiet(c.sections.size(), false);
        for (std::size_t i = 0; i < c.sections.size(); ++i)
            quiet[i] = c.sections[i].energy < threshold && static_cast<int>(i) != lyricSection &&
                       std::find(themeSections.begin(), themeSections.end(), c.sections[i].label) != themeSections.end();
        std::map<int, int> dropped;  // section index -> notes left out
        tt.notes.erase(std::remove_if(tt.notes.begin(), tt.notes.end(),
                                      [&](const Note& n) {
                                          const int si = sectionAt(n.start);
                                          if (si < 0 || !quiet[static_cast<std::size_t>(si)]) return false;
                                          ++dropped[si];
                                          return true;
                                      }),
                       tt.notes.end());
        if (!dropped.empty()) {
            const std::string prefix = "theme " + theme.id + " recurs in ";
            for (auto& line : rep.notes)
                if (line.rfind(prefix, 0) == 0) {
                    const int n = std::atoi(line.c_str() + prefix.size());
                    line = prefix + std::to_string(std::max(0, n - static_cast<int>(dropped.size()))) + " sections";
                }
            for (const auto& [si, count] : dropped) {
                char buf[160];
                std::snprintf(buf, sizeof buf, "theme not stated in %s: energy %.2f below the %s entry energy %.2f (%d notes)",
                              c.sections[static_cast<std::size_t>(si)].label.c_str(), c.sections[static_cast<std::size_t>(si)].energy, tt.name.c_str(), threshold, count);
                rep.notes.push_back(buf);
            }
        }
    }
    c.metadata["generator"] = std::string("midigenesis ") + MIDIGENESIS_VERSION;
    c.metadata["preset"] = preset.id;
    c.metadata["form"] = formSpec;
    c.metadata["engine"] = "algorithmic";
    if (req.compoundBeats) c.metadata[kBeatsMetadata] = kDottedBeats;  // MG-1645
    for (const auto& [k, v] : asked) c.metadata["engine." + k] = v;  // MG-4274: the saved song keeps the requested engine
    auto diags = validateComposition(c);
    if (hasErrors(diags)) return R::fail("song.invalid", "generated composition failed validation:\n" + formatDiagnostics(diags));
    return c;
}

// ---------------- MG-1066 shared role runner steps ----------------
RoleLane roleLane(const RoleSpec& rs) {
    auto inst = rs.instrument.empty() ? theory::defaultInstrumentFor(rs.role) : theory::findInstrument(rs.instrument).value();
    RoleLane lane;
    lane.low = inst.low;
    lane.high = inst.high;
    for (const auto& l : defaultLanes())
        if (l.role == rs.role) {
            int lo = std::max(lane.low, l.low), hi = std::min(lane.high, l.high);
            if (hi - lo >= 12) {
                lane.low = lo;
                lane.high = hi;
            }
        }
    lane.program = rs.role == TrackRole::Drums ? 0 : inst.program;
    return lane;
}

StrategyInput roleSectionInput(const RoleSpec& rs, const StrategyInfo& info, const Context& ctx, const Section& s, const RoleLane& lane,
                               const std::map<TrackRole, std::map<std::string, double>>& roleParams) {
    StrategyInput in;
    in.ctx = ctx;
    in.role = rs.role;
    in.startBar = s.startBar;
    in.bars = s.bars;
    in.low = lane.low;
    in.high = lane.high;
    for (const auto& p : info.params) {
        if (p.name == "energy") in.params["energy"] = std::clamp(s.energy, p.min, p.max);
        // MG-653: section energy already scales every engine's velocities (0.75 + 0.35 x energy), so drum engines keep
        // their threshold-only pattern response here instead of scaling twice.
        if (p.name == "energy_velocity") in.params["energy_velocity"] = 0.0;
        if (p.name == "density") in.params["density"] = std::clamp(std::round(1.0 + s.energy * 2.0), p.min, p.max);
    }
    // MG-621 amendment 2026-12-03 (second): role parameters of AI-authored requests, only where the engine declares them.
    if (auto rp = roleParams.find(rs.role); rp != roleParams.end())
        for (const auto& [name, value] : rp->second)
            for (const auto& p : info.params)
                if (p.name == name) in.params[name] = std::clamp(value, p.min, p.max);
    return in;
}

std::vector<Note> scaleSectionVelocity(const std::vector<Note>& notes, double energy) {
    std::vector<Note> out;
    out.reserve(notes.size());
    for (auto n : notes) {
        n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * (0.75 + 0.35 * energy))), 1, 127);
        out.push_back(n);
    }
    return out;
}

}  // namespace mg::gen
