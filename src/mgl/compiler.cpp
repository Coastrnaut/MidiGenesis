// MGL compiler (MG-157). Contract: specs/157-mg-157-mgl-compiler/contracts/compiler.md and mgl-ast-v1.md §9.6.
// Pipeline: semantic -> timeline -> arrangement skeleton -> harmony -> motifs -> per-cell generation (registered engines)
// and theme tiling -> locked base merge -> id allocation -> patches -> score validation -> metadata. The only score is
// the returned mg::Composition; the source map stores ids and plan paths.
#include "midigenesis/mgl/compiler.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <tuple>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <utility>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/drum_feel.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/melody_search.h"
#include "midigenesis/generators/transition_generation.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/pickup.h"
#include "midigenesis/mgl/silent_cells.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/theme_follow.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

// MG-1976: the cause of a refusing cell, from two runs of the refusing engine on copies of the cell's input with the
// cell's own seed stream. Read-only: the notes of these runs are discarded and nothing else of the compile changes.
void classifyRefusal(FamilyFallback& cell, const gen::GeneratorRegistry& reg, const std::string& engine, const gen::StrategyInput& in,
                     const RandomStream& stream) {
    bool longer = false;
    if (in.bars < gen::kLimitProbeMaxBars) {
        gen::StrategyInput l = in;
        l.bars = gen::kLimitProbeMaxBars;
        longer = reg.run(engine, l, stream).ok();
    }
    gen::StrategyInput c = in;
    c.ctx.chords.clear();
    static const char* const loop[] = {"I", "V", "vi", "IV"};  // the song situation's loop (gen::limitProbeInput, Song)
    for (int b = 0; b < in.bars; ++b) {
        const int bar = in.startBar + b;
        auto chord = theory::romanToChord(loop[b % 4], in.ctx.key);
        if (!chord.ok()) continue;
        ChordEvent e;
        e.start = c.ctx.timeMap.barToTick(bar);
        e.duration = c.ctx.timeMap.ticksPerBar(bar);
        e.roman = loop[b % 4];
        e.symbol = chord.value().symbol(true);
        e.root = chord.value().root;
        e.pitchClasses = chord.value().pitchClasses();
        c.ctx.chords.push_back(e);
    }
    cell.chordsFit = reg.run(engine, c, stream).ok();
    if (longer) {
        cell.cause = "section_length";
        cell.neededBars = gen::kLimitProbeMaxBars;
    } else {
        cell.cause = cell.chordsFit ? "chords" : "other";
    }
}

void note(std::vector<Diagnostic>& ds, const std::string& code, const std::string& message, const std::string& path, SourceLocation loc,
          const std::string& hint = {}) {
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = code;
    d.message = message;
    d.path = path;
    d.location = loc;
    d.hint = hint;
    ds.push_back(std::move(d));
}

// MG-3562: a compile over a base song writes the unlocked tracks anew from the plan, so their controller events are only those that the
// plan writes. Names, per track, each controller whose base events the compiled track does not have (same tick, kind, number and value,
// counted with multiplicity). The compiled song is not changed. Contract: specs/3562-mg-3562-compile-base-keeps-controllers/contracts/.
void nameDroppedControllers(std::vector<Diagnostic>& ds, const Document& doc, const Composition& base, const Composition& c,
                            const std::vector<bool>& lockedTrack) {
    // Sort key: program change, controllers by number, pitch bend, channel pressure, key pressure by key.
    auto order = [](const ControlEvent& e) -> std::pair<int, int> {
        switch (e.type) {
            case ControlType::ProgramChange: return {0, 0};
            case ControlType::ControlChange: return {1, e.a};
            case ControlType::PitchBend: return {2, 0};
            case ControlType::ChannelPressure: return {3, 0};
            case ControlType::PolyPressure: return {4, e.a};
        }
        return {5, 0};
    };
    auto name = [](const ControlEvent& e) {
        switch (e.type) {
            case ControlType::ProgramChange: return std::string("program change");
            case ControlType::ControlChange: return "controller " + std::to_string(e.a);
            case ControlType::PitchBend: return std::string("pitch bend");
            case ControlType::ChannelPressure: return std::string("channel pressure");
            case ControlType::PolyPressure: return "pressure on key " + std::to_string(e.a);
        }
        return std::string("controller");
    };
    for (std::size_t ti = 0; ti < c.tracks.size() && ti < doc.tracks.size(); ++ti) {
        if (lockedTrack[ti]) continue;
        const auto bt = std::find_if(base.tracks.begin(), base.tracks.end(), [&](const Track& t) { return t.name == c.tracks[ti].name; });
        if (bt == base.tracks.end() || bt->locked || bt->controls.empty()) continue;
        std::vector<ControlEvent> left = c.tracks[ti].controls;
        struct Group {
            std::size_t count = 0;
            int first = 0, last = 0;
            std::string name;
        };
        std::map<std::pair<int, int>, Group> dropped;
        std::size_t total = 0;
        for (const ControlEvent& e : bt->controls) {
            if (auto same = std::find(left.begin(), left.end(), e); same != left.end()) {
                left.erase(same);
                continue;
            }
            const int bar = c.timeMap.tickToBar(e.tick).bar + 1;
            Group& g = dropped[order(e)];
            if (g.count == 0) {
                g.first = g.last = bar;
                g.name = name(e);
            }
            g.first = std::min(g.first, bar);
            g.last = std::max(g.last, bar);
            ++g.count;
            ++total;
        }
        if (dropped.empty()) continue;
        std::string parts;
        for (const auto& [key, g] : dropped) {
            if (!parts.empty()) parts += "; ";
            parts += g.name + " (" + std::to_string(g.count) + (g.count == 1 ? " event, " : " events, ") +
                     (g.first == g.last ? "bar " + std::to_string(g.first) : "bars " + std::to_string(g.first) + "-" + std::to_string(g.last)) + ")";
        }
        note(ds, "mgl.compile.base_controllers_dropped",
             "track '" + c.tracks[ti].name + "' loses " + std::to_string(total) + " controller event(s) of the base song: " + parts, idx("tracks", ti),
             doc.tracks[ti].loc,
             "a plan keeps only the controller events that it writes: write them with a PATCH (cc, bend, pressure) or set the instrument of the "
             "TRACK in the plan, or lock the track to keep it as it is");
        ds.back().severity = Severity::Warning;
    }
}

void error(std::vector<Diagnostic>& ds, const std::string& code, const std::string& message, const std::string& path, SourceLocation loc,
           const std::string& hint = {}) {
    Diagnostic d;
    d.code = code;
    d.message = message;
    d.path = path;
    d.location = loc;
    d.hint = hint;
    ds.push_back(std::move(d));
}

void append(std::vector<Diagnostic>& to, const std::vector<Diagnostic>& from) { to.insert(to.end(), from.begin(), from.end()); }
// The semantic stage already reports the channel assignment's warnings (checkArrangement); the arrangement stage repeats
// them, so a warning that the semantic stage gave word for word is not added twice (MG-3546: "with one warning").
void appendChannelStage(std::vector<Diagnostic>& to, const std::vector<Diagnostic>& from, const std::vector<Diagnostic>& semantic) {
    for (const auto& d : from) {
        const bool again = d.severity == Severity::Warning && std::any_of(semantic.begin(), semantic.end(), [&](const Diagnostic& s) {
                               return s.severity == d.severity && s.code == d.code && s.path == d.path && s.message == d.message;
                           });
        if (!again) to.push_back(d);
    }
}

bool sameTimeMap(const TimeMap& a, const TimeMap& b) {
    if (a.ppq() != b.ppq() || a.tempos().size() != b.tempos().size() || a.meters().size() != b.meters().size()) return false;
    for (std::size_t i = 0; i < a.tempos().size(); ++i)
        if (a.tempos()[i].tick != b.tempos()[i].tick || a.tempos()[i].microsPerQuarter != b.tempos()[i].microsPerQuarter) return false;
    for (std::size_t i = 0; i < a.meters().size(); ++i)
        if (a.meters()[i].bar != b.meters()[i].bar || a.meters()[i].numerator != b.meters()[i].numerator ||
            a.meters()[i].denominator != b.meters()[i].denominator)
            return false;
    return true;
}

TrackRole planRole(const TrackStmt& t) {
    if (t.role)
        if (auto r = roleFromName(*t.role); r.ok()) return r.value();
    if (t.instrument)
        if (auto i = theory::findInstrument(*t.instrument); i.ok()) return i.value().role;
    return TrackRole::Other;
}

// MG-164 arrangement density: keeps the notes whose index i (in start, pitch, duration, velocity order) satisfies
// floor((i + 1) * d) > floor(i * d), an evenly spread, seed-independent selection; d >= 1 keeps all, d <= 0 none.
// MG-621 sustain mode (density_mode = 1): the same notes are kept; each group of kept notes sharing an onset is held
// until the next kept onset, but not beyond the latest end among the group and the notes dropped before that onset,
// and never beyond `limit` (the section end). Kept notes are never shortened.
void thinByDensity(std::vector<Note>& notes, double d, bool sustain = false, Tick limit = 0) {
    if (!(d < 1.0)) return;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& x, const Note& y) {
        return std::tie(x.start, x.pitch, x.duration, x.velocity) < std::tie(y.start, y.pitch, y.duration, y.velocity);
    });
    std::vector<Note> kept;
    std::vector<Tick> reach;  // per kept note: latest end of itself and the notes dropped after it (sustain mode)
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (d > 0.0 && std::floor(static_cast<double>(i + 1) * d) > std::floor(static_cast<double>(i) * d)) {
            kept.push_back(notes[i]);
            reach.push_back(notes[i].end());
        } else if (sustain && !kept.empty()) {
            // a dropped note extends the reach of every kept note at the latest kept onset
            for (std::size_t k = kept.size(); k-- > 0 && kept[k].start == kept.back().start;) reach[k] = std::max(reach[k], notes[i].end());
        }
    }
    if (sustain) {
        for (std::size_t k = 0; k < kept.size(); ++k) {
            Tick next = limit > 0 ? limit : reach[k];
            for (std::size_t j = k + 1; j < kept.size(); ++j)
                if (kept[j].start > kept[k].start) { next = kept[j].start; break; }
            const Tick end = std::min(reach[k], next);
            if (end > kept[k].end()) kept[k].duration = end - kept[k].start;
        }
    }
    notes = std::move(kept);
}

// MG-3756 ARRANGE ENERGY: keeps the onsets (distinct note starts, in time order) whose index i satisfies floor((i + 1) * d) >
// floor(i * d), with every note that starts there, so a chord stays whole and the rhythm thins evenly; d >= 1 keeps all.
void thinOnsets(std::vector<Note>& notes, double d) {
    if (!(d < 1.0)) return;
    std::set<Tick> distinct;  // ticks are a total order, so the set gives one fixed sequence
    for (const auto& n : notes) distinct.insert(n.start);
    const std::vector<Tick> starts(distinct.begin(), distinct.end());
    std::set<Tick> kept;
    for (std::size_t i = 0; i < starts.size(); ++i)
        if (d > 0.0 && std::floor(static_cast<double>(i + 1) * d) > std::floor(static_cast<double>(i) * d)) kept.insert(starts[i]);
    std::erase_if(notes, [&](const Note& n) { return !kept.count(n.start); });
}

std::string fmtDensity(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

// MG-621: strong beats as the engines define them (beat 1; beat 3 in 4/4; beat 4 in 6/x).
std::size_t strongBeatOnsets(const std::vector<Note>& notes, const TimeMap& tm) {
    std::size_t n = 0;
    for (const auto& x : notes) {
        const int bar = tm.tickToBar(x.start).bar;
        const Tick pos = x.start - tm.barToTick(bar), beat = tm.ticksPerBeat(bar);
        if (beat <= 0 || pos % beat != 0) continue;
        const Tick k = pos / beat;
        const int num = tm.meterAtBar(bar).numerator;
        if (k == 0 || (num == 4 && k == 2) || (num == 6 && k == 3)) ++n;
    }
    return n;
}

// Plan intents the compiler does not realize (reported, never silently dropped). MG-1401: FOLLOW, a THEME beside an ENGINE and
// a PHRASE no track plays are no-op constructs now, warned (mgl.compile.no_effect) by directiveNoEffectDiagnostics on every surface;
// only GENRE is left here.
void reportUnrealized(const Document& doc, std::vector<Diagnostic>& ds) {
    const char* code = "mgl.compile.unrealized";
    // MG-637: ENERGY ... TO, VARIATION, DEVELOPMENT, section TENSION and CADENCE are realized (VOICING since MG-1518; the cases where a
    // realized directive cannot act) are warnings from directiveNoEffectDiagnostics.
    // MODULATE is realized (chord spelling and score key changes, research mismatch item 10): no note.
    // MG-1396: GENRE is recorded (kept with the song and compared with a brief by analyze) and changes no note, so it is
    // reported like every other recorded construct (MG-164 coverage contract).
    if (doc.genre)
        note(ds, code, "GENRE " + *doc.genre + " is recorded with the song and changes no note", "/genre", tokenSpan(doc, "/genre", doc.loc));
    if (doc.style)  // MG-1959
        note(ds, code, "STYLE " + *doc.style + " is recorded with the song and changes no note", "/style", tokenSpan(doc, "/style", doc.loc));
}

// The keys that the plan's TUNING gives a value for: semitones above the tonic.
struct TunedKeys {
    std::vector<int> steps;
    int tonic = 0;
};
TunedKeys tunedKeys(const Document& doc) {
    TunedKeys k;
    k.steps = theory::findScale(doc.scale ? *doc.scale : doc.key ? doc.key->mode : KeySignature{}.scale)->intervals;
    k.tonic = doc.key ? theory::pitchClassFromName(doc.key->tonic).value() : KeySignature{}.tonic;
    if (doc.tuning->cents.size() != k.steps.size()) {  // one value for each semitone
        k.steps.resize(12);
        std::iota(k.steps.begin(), k.steps.end(), 0);
    }
    return k;
}

// The texts of the warnings that depend on the notes: compile gives them for the song it made, noteWarnings for a song that was edited
// (MG-4262). `cadenceAbout` is how every wording of that warning begins; a fault or tuning text is empty when there is nothing to warn of.
constexpr const char* kTuningBetweenCode = "mgl.compile.tuning_between";
std::string tuningBetweenText(const Document& doc, const TunedKeys& keys, const Composition& c) {
    int between = 0;
    for (const Track& t : c.tracks)
        if (t.channel != kPercussionChannel)
            for (const Note& n : t.notes) between += std::find(keys.steps.begin(), keys.steps.end(), ((n.pitch - keys.tonic) % 12 + 12) % 12) == keys.steps.end();
    if (between == 0) return {};
    return std::to_string(between) + " note(s) lie between two degrees of TUNING " + doc.tuning->name + " and are placed in proportion between them";
}
using CadenceChecks = std::vector<std::pair<std::string, CadenceCheck>>;  // track name, result
std::string cadenceFault(const CadenceChecks& checks) {
    bool anyNote = false;
    std::string missed;
    for (const auto& [name, r] : checks) {
        if (r != CadenceCheck::NoNote) anyNote = true;
        if (r == CadenceCheck::Missed) missed += (missed.empty() ? "" : ", ") + name;
    }
    if (checks.empty() || (anyNote && missed.empty())) return {};
    return anyNote ? "track " + missed + " misses the cadence target" : std::string("no pitched ENGINE track has a note in the cadence chord");
}
std::string cadenceAbout(const CadencePoint& cp, const Composition& c) {
    std::string type = cp.type;
    for (auto& ch : type) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return "CADENCE " + type + " at score bar " + std::to_string(c.timeMap.tickToBar(cp.start).bar + 1) + kCadenceNotRealised;
}
std::string voicingText(const HarmonyStmt& h) { return "harmony " + h.name + ": VOICING has no effect (no chord of three notes that start together has room for it)"; }

// The lowest and highest key of a track: its REGISTER, else the range of its instrument.
std::pair<int, int> keyRange(const TrackStmt& ts, const std::string& instrument, TrackRole role) {
    const auto inst = theory::findInstrument(instrument);
    const theory::InstrumentProfile prof = inst.ok() ? inst.value() : theory::defaultInstrumentFor(role);
    if (ts.registerLow && ts.registerHigh) {
        const auto lo = pitchToMidi(*ts.registerLow), hi = pitchToMidi(*ts.registerHigh);
        if (lo.ok() && hi.ok()) return {lo.value(), hi.value()};
    }
    return {prof.low, prof.high};
}

// MG-1424: keeps the shifts of the plan's tuning with the song; compositionToSmf plays them. False when a MIDI file has too few channels.
bool recordTuning(const Document& doc, Composition& c, std::vector<Diagnostic>& ds) {
    const SourceLocation at = tokenSpan(doc, "/tuning", doc.loc);
    const TunedKeys keys = tunedKeys(doc);
    c.metadata[midi::kTuningMetadata] = midi::tuningText(midi::tuningFromTable(doc.tuning->name, doc.tuning->cents, keys.steps, keys.tonic));
    if (const int needed = midi::tunedChannelsNeeded(c); needed > midi::kMelodicChannels) {
        error(ds, "mgl.compile.tuning_channels", "TUNING " + doc.tuning->name + " needs " + std::to_string(needed) + " melodic channels, but a MIDI file has " +
              std::to_string(midi::kMelodicChannels), "/tuning", at, "use fewer melodic tracks, or fewer different notes at the same time");
        return false;
    }
    if (const std::string between = tuningBetweenText(doc, keys, c); !between.empty()) {
        note(ds, kTuningBetweenCode, between, "/tuning", at, "give 12 values, one for each semitone, to place them yourself");
        ds.back().severity = Severity::Warning;
    }
    note(ds, "mgl.compile.tuning_export_only", "TUNING " + doc.tuning->name + " is played by the exported MIDI, on a synthesizer that follows pitch bend; the built-in sound plays the usual semitones", "/tuning", at);
    return true;
}

// MG-4818: a plan without TUNING keeps the tuning of the song under it, exactly as stored, and says so. The stored shifts belong to
// pitch classes, so a new KEY in the plan leaves every kept note where it sounds.
bool keepTuning(const Document& doc, const Composition& base, Composition& c, std::vector<Diagnostic>& ds) {
    const auto stored = base.metadata.find(midi::kTuningMetadata);
    if (stored == base.metadata.end()) return true;
    c.metadata[midi::kTuningMetadata] = stored->second;
    const std::string name = midi::tuningName(base);
    if (const int needed = midi::tunedChannelsNeeded(c); needed > midi::kMelodicChannels) {
        error(ds, "mgl.compile.tuning_channels", "the song's TUNING " + name + " needs " + std::to_string(needed) + " melodic channels, but a MIDI file has " +
              std::to_string(midi::kMelodicChannels), "/tuning", doc.loc, "use fewer melodic tracks, or fewer different notes at the same time");
        return false;
    }
    note(ds, kTuningKeptCode, "the plan has no TUNING, so the song keeps its tuning " + name, "/tuning", doc.loc,
         "for the usual semitones write TUNING EQUAL 0 100 200 300 400 500 600 700 800 900 1000 1100");
    return true;
}

// Research mismatch item 10 (C08): the song key map from the realized harmony. Walking the chord spans in time order,
// a key change is written at the score bar of each span whose key in force (latest MODULATE of its harmony, else the
// plan KEY; a span without a key counts as the song key) differs from the key in force before it, so a progression that
// cycles returns to the plan key at its restart. A change at score bar 0 sets the song key itself. Keys the theory
// library cannot read are skipped (realizeHarmony has reported them). Notes are never touched.
void applyKeyMap(Composition& c, const HarmonyRealization& harm, const MusicalTimeline& tl) {
    const KeySignature songKey = c.key;
    KeySignature inForce = songKey;
    for (const auto& sp : harm.spans) {
        KeySignature k = songKey;
        if (!sp.key.tonic.empty()) {
            auto pc = theory::pitchClassFromName(sp.key.tonic);
            if (!pc.ok() || !theory::findScale(sp.key.mode).ok()) continue;
            k = KeySignature{pc.value(), sp.key.mode};
        }
        if (k == inForce) continue;
        inForce = k;
        const int bar = tl.scoreBar(sp.bar);
        if (bar <= 0 && c.keyChanges.empty()) {
            c.key = k;
            continue;
        }
        if (!c.keyChanges.empty() && c.keyChanges.back().bar == bar) c.keyChanges.pop_back();  // two keys in one bar: last wins
        const KeySignature& before = c.keyChanges.empty() ? c.key : c.keyChanges.back().key;
        if (k != before) c.keyChanges.push_back(KeyChange{bar, k});
    }
}

// MG-2370: a transform in its written MGL form ("TRANSPOSE 5", "FRAGMENT 1..4"), for the cell origin.
std::string writtenTransform(const MotifTransform& t) {
    if (t.op == "transpose") return "TRANSPOSE " + std::to_string(t.semitones.value_or(0));
    if (t.op == "diatonic") return "DIATONIC " + std::to_string(t.steps.value_or(0));
    if (t.op == "invert") return "INVERT " + t.axis.value_or("");
    if (t.op == "augment" || t.op == "diminish")
        return std::string(t.op == "augment" ? "AUGMENT " : "DIMINISH ") + (t.factor ? beatToString(*t.factor) : std::string());
    if (t.op == "fragment") return "FRAGMENT " + std::to_string(t.from.value_or(0)) + ".." + std::to_string(t.to.value_or(0));
    return "RETROGRADE";
}

// MG-617: AST path (below the track) of the THEME a section plays: "/overrides/k/theme" when the section's IN block sets
// THEME, else "/theme".
std::string overrideThemePath(const TrackStmt& t, const std::string& section) {
    for (std::size_t k = 0; k < t.overrides.size(); ++k)
        if (t.overrides[k].section == section && t.overrides[k].theme) return "/overrides/" + std::to_string(k) + "/theme";
    return "/theme";
}

struct Cell {
    std::size_t track = 0;
    std::string section;  // empty for retained base notes
    std::size_t sectionIndex = 0;
    std::string origin;
    std::string astPath;
    SourceLocation loc;
    std::vector<Note> notes;
    bool byEngine = false;     // MG-1544: an ENGINE cell, with the range its engine was given
    int low = 0, high = 127;
};

// MG-615: diatonic degree of a pitch in the key (octave-aware; a chromatic pitch takes the scale degree below it).
int absoluteDegree(int pitch, int tonic, const theory::Scale& s) {
    const int n = static_cast<int>(s.intervals.size());
    const int rel = pitch - tonic;
    const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    const int r = rel - oct * 12;
    int idx = 0;
    for (int i = 0; i < n; ++i)
        if (s.intervals[static_cast<std::size_t>(i)] <= r) idx = i;
    return oct * n + idx;
}

// MG-615: a played theme or phrase as a project motif: pitched notes only, degree offsets from the first pitched note in
// the start key (semitone offsets if the key's scale is unknown), tick lengths, provenance with the content identity.
MotifDef themeMotif(const std::string& name, const char* kind, const std::string& identity, const std::vector<MotifNote>& notes,
                    const KeySignature& key, int ppq) {
    MotifDef m;
    m.id = name;
    m.provenance = std::string("mgl ") + kind + " " + name + " " + identity;
    const auto scale = theory::findScale(key.scale);
    std::optional<int> first;
    for (const auto& mn : notes) {
        if (!mn.pitch) continue;
        const int deg = scale.ok() && !scale.value().intervals.empty() ? absoluteDegree(*mn.pitch, key.tonic, scale.value()) : *mn.pitch;
        if (!first) first = deg;
        m.degrees.push_back(deg - *first);
        const Rational ticks = mn.length * Rational(4LL * ppq, 1);
        m.durations.push_back(ticks.den == 1 ? static_cast<Tick>(ticks.num) : 0);
    }
    return m;
}

// MG-1474: one two-bar phrase of a lead section: the onsets relative to the phrase start and the successive intervals of
// the highest pitch at each onset.
struct PhraseShape {
    std::vector<Tick> onsets;
    std::vector<int> intervals;
    bool operator==(const PhraseShape& o) const { return onsets == o.onsets && intervals == o.intervals; }
};

struct PendingPhrases {
    std::size_t track = 0, section = 0;
    std::string trackName, sectionName;
    std::vector<PhraseShape> phrases;
};

std::vector<PhraseShape> phraseShapes(const std::vector<Note>& notes, const TimeMap& tm, int startBar, Tick s0, Tick s1) {
    std::vector<PhraseShape> out;
    Tick p0 = s0;
    for (int bar = startBar; p0 < s1; bar += 2) {
        const Tick len = tm.ticksPerBar(bar) + tm.ticksPerBar(bar + 1);
        if (len <= 0) break;
        const Tick p1 = std::min(s1, p0 + len);
        std::map<Tick, int> top;  // onset -> highest pitch
        for (const Note& n : notes)
            if (n.start >= p0 && n.start < p1) {
                auto [it, fresh] = top.emplace(n.start - p0, n.pitch);
                if (!fresh) it->second = std::max(it->second, static_cast<int>(n.pitch));
            }
        PhraseShape ps;
        int prev = -1;
        for (const auto& [t, pitch] : top) {
            ps.onsets.push_back(t);
            if (prev >= 0) ps.intervals.push_back(pitch - prev);
            prev = pitch;
        }
        out.push_back(std::move(ps));
        p0 = p1;
    }
    return out;
}

bool similarPhrase(const PhraseShape& a, const PhraseShape& b) {
    if (a.onsets == b.onsets) return true;
    const std::size_t n = std::min(a.intervals.size(), b.intervals.size());
    std::size_t equal = 0;
    for (std::size_t i = 0; i < n; ++i) equal += a.intervals[i] == b.intervals[i] ? 1 : 0;
    return equal >= 1 && 2 * equal >= n;
}

std::string phraseLetter(std::size_t i) {
    std::string s(1, static_cast<char>('A' + i % 26));
    if (i >= 26) s += std::to_string(i / 26 + 1);
    return s;
}

// MG-1474 (FR-005): labels in song order per track, against the track's earlier distinct phrases.
std::vector<PhraseStructureEntry> labelPhrases(std::vector<PendingPhrases> pending) {
    std::stable_sort(pending.begin(), pending.end(),
                     [](const PendingPhrases& x, const PendingPhrases& y) { return std::tie(x.track, x.section) < std::tie(y.track, y.section); });
    std::vector<PhraseStructureEntry> out;
    std::map<std::size_t, std::vector<PhraseShape>> distinct;  // per track, in order of first appearance
    for (const auto& p : pending) {
        auto& reps = distinct[p.track];
        PhraseStructureEntry e{p.trackName, p.sectionName, p.section, {}};
        for (const PhraseShape& ps : p.phrases) {
            if (ps.onsets.empty()) {
                e.labels.push_back("-");
                continue;
            }
            std::optional<std::size_t> exact, close;
            for (std::size_t r = 0; r < reps.size() && !exact; ++r) {
                if (reps[r] == ps) exact = r;
                else if (!close && similarPhrase(reps[r], ps)) close = r;
            }
            if (exact) e.labels.push_back(phraseLetter(*exact));
            else if (close) e.labels.push_back(phraseLetter(*close) + "'");
            else {
                e.labels.push_back(phraseLetter(reps.size()));
                reps.push_back(ps);
            }
        }
        out.push_back(std::move(e));
    }
    return out;
}

}  // namespace

std::string sourceKindName(SourceKind k) {
    switch (k) {
    case SourceKind::Track: return "track";
    case SourceKind::Section: return "section";
    case SourceKind::Chord: return "chord";
    case SourceKind::Notes: return "notes";
    }
    return "notes";
}

const SourceMapEntry* SourceMap::forNote(StableId id) const {
    for (const auto& e : entries)
        if (e.kind == SourceKind::Notes && std::binary_search(e.noteIds.begin(), e.noteIds.end(), id)) return &e;
    return nullptr;
}

namespace {
CompileResult compileImpl(const Document& doc, const CompileOptions& options);
CompileResult compileGenre(const Document& doc, const CompileOptions& options);
}  // namespace

std::optional<Diagnostic> chordToneFitAlarm(const std::string& genre, double chordToneRatio) {
    auto prof = gen::findGenreProfile(genre);
    if (!prof.ok()) return std::nullopt;
    for (const auto& b : prof.value().bands) {
        if (b.metricId != "harmony.chord_tone_ratio") continue;
        if (b.high >= 1.0 || !(chordToneRatio > b.high)) return std::nullopt;
        char v[32], h[32];
        std::snprintf(v, sizeof v, "%.3f", chordToneRatio);
        std::snprintf(h, sizeof h, "%.3f", b.high);
        Diagnostic d;
        d.severity = Severity::Note;
        d.code = "mgl.compile.chord_tone_fit";  // == kChordToneFitCode (the registry check reads the literal)
        d.path = "/genre";
        d.message = std::string("harmony.chord_tone_ratio ") + v + " is above the upper edge " + h + " of the GENRE " + genre +
                    " band (advisory only: the band is engine-calibrated, not a quality target)";
        return d;
    }
    return std::nullopt;
}

const char* cellSeedKeysName(CellSeedKeys k) { return k == CellSeedKeys::Position ? "position" : "name"; }

std::vector<gen::EngineSwap> engineSwaps(const CompileResult& compiled) {  // MG-4274
    std::vector<gen::EngineSwap> out;
    for (const FamilyFallback& f : compiled.familyCounts.fallbacks)
        out.push_back({f.track, f.section, f.fromBar, f.toBar, f.requested, f.used, f.code, f.reason});
    return out;
}

std::string tuningKeptText(const std::vector<Diagnostic>& found) {
    for (const auto& d : found)
        if (d.code == kTuningKeptCode) return d.message;
    return {};
}

// MG-166: every compile result carries bounded, sanitized diagnostics.
CompileResult compile(const Document& doc, const CompileOptions& options) {
    CompileResult r = compileImpl(doc, options);
    locateAtTokens(doc, r.diagnostics);  // MG-881
    boundDiagnostics(r.diagnostics);
    return r;
}

namespace {
CompileResult compileDocument(const Document& doc, const CompileOptions& options);

// MG-3763: GENRE fills what the plan leaves open. A track with no ENGINE, THEME, IN material or PATCH takes the
// preset's engine for its role (ROLE, else its INSTRUMENT's role); a track with no INSTRUMENT and no PROGRAM takes the
// preset's instrument for that role when the preset names one. Each fill is a note; nothing the plan states changes.
// Returns nullopt when nothing was filled (the plan compiles as written).
std::optional<Document> applyGenreDefaults(const Document& doc, std::vector<Diagnostic>& notes) {
    if (!doc.genre) return std::nullopt;
    auto prof = gen::findGenreProfile(*doc.genre);
    if (!prof.ok()) return std::nullopt;  // semantic validation refuses unknown ids
    Document out = doc;
    bool filled = false;
    for (std::size_t i = 0; i < out.tracks.size(); ++i) {
        TrackStmt& t = out.tracks[i];
        std::optional<TrackRole> role;
        if (t.role) {
            if (auto r = roleFromName(*t.role); r.ok()) role = r.value();
        } else if (t.instrument) {
            if (auto inst = theory::findInstrument(*t.instrument); inst.ok()) role = inst.value().role;
        }
        if (!role) continue;
        const auto& roles = prof.value().preset.roles;
        const auto spec = std::find_if(roles.begin(), roles.end(), [&](const gen::RoleSpec& r) { return r.role == *role; });
        if (spec == roles.end()) continue;
        const std::string p = idx("tracks", i);
        const SourceLocation at = tokenSpan(doc, p, t.loc);
        const bool hasMaterial = t.engine || t.theme ||
                                 std::any_of(t.overrides.begin(), t.overrides.end(), [](const SectionOverride& o) { return o.engine || o.theme || !o.anchors.empty(); }) ||
                                 std::any_of(doc.patches.begin(), doc.patches.end(), [&](const PatchStmt& x) { return x.track == t.name; });
        if (!hasMaterial && !spec->strategy.empty()) {
            t.engine = spec->strategy;
            note(notes, "mgl.compile.genre_default", "track " + t.name + ": ENGINE " + spec->strategy + " from GENRE " + *doc.genre, p + "/engine", at);
            filled = true;
        }
        if (!t.instrument && !t.program && !spec->instrument.empty()) {
            auto inst = theory::findInstrument(spec->instrument);
            if (!inst.ok()) continue;
            t.instrument = spec->instrument;
            note(notes, "mgl.compile.genre_default",
                 "track " + t.name + ": INSTRUMENT " + spec->instrument + " (program " + std::to_string(inst.value().program) + ") from GENRE " + *doc.genre,
                 p + "/instrument", at);
            filled = true;
        }
    }
    if (!filled) return std::nullopt;
    return out;
}

// MG-1960: the upper edge of the GENRE profile's chord-tone band, when one below 1.00 exists (a ratio cannot pass 1.00).
std::optional<double> chordToneEdge(const std::string& genre) {
    auto prof = gen::findGenreProfile(genre);
    if (!prof.ok()) return std::nullopt;
    for (const auto& b : prof.value().bands)
        if (b.metricId == "harmony.chord_tone_ratio" && b.high < 1.0) return b.high;
    return std::nullopt;
}

// MG-1960: after a successful compile of a plan with GENRE, the advisory chord-tone-fit note (reads the song only).
void addChordToneFit(const Document& doc, CompileResult& r) {
    if (!doc.genre || !r.composition || !chordToneEdge(*doc.genre)) return;
    for (const auto& m : analysis::computeMetrics(*r.composition)) {
        if (m.id != "harmony.chord_tone_ratio" || m.unknown) continue;
        if (auto d = chordToneFitAlarm(*doc.genre, m.value)) {
            d->location = tokenSpan(doc, "/genre", doc.loc);
            r.diagnostics.push_back(std::move(*d));
        }
        break;
    }
}

CompileResult compileImpl(const Document& doc, const CompileOptions& options) {
    CompileResult r = compileGenre(doc, options);
    addChordToneFit(doc, r);
    return r;
}

// noteWarnings of a plan whose GENRE has filled what was open.
std::vector<NoteWarning> filledNoteWarnings(const Document& doc, const Composition& song) {
    std::vector<NoteWarning> out;
    const auto tl = buildTimeline(doc);
    if (!tl.ok()) return out;
    const auto arranged = compileArrangement(doc, *tl.timeline);
    const auto harmony = realizeHarmony(doc, *tl.timeline);
    if (!arranged.ok() || !harmony.ok()) return out;
    const Arrangement& a = *arranged.arrangement;
    const std::vector<CadencePoint> cadences = cadencePoints(doc, harmony.spans);
    std::vector<CadenceChecks> checks(cadences.size());
    std::map<std::size_t, std::size_t> voiced;  // per harmony with VOICING that a chord track plays: its chords in that shape
    for (const ArrangementCell& cell : a.cells) {
        if (cell.muted || cell.engine.empty()) continue;
        const ArrangementTrack& at = a.tracks[cell.track];
        const ArrangementSection& sec = a.sections[cell.section];
        const auto track = std::find_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.name == at.name; });
        std::vector<Note> notes;
        if (track != song.tracks.end())
            std::copy_if(track->notes.begin(), track->notes.end(), std::back_inserter(notes), [&](const Note& n) { return n.start >= sec.startTick && n.start < sec.endTick; });
        if (at.role != TrackRole::Drums && at.role != TrackRole::Percussion)
            for (std::size_t i = 0; i < cadences.size(); ++i)
                if (cadences[i].start >= sec.startTick && cadences[i].start < sec.endTick)
                    checks[i].push_back({at.name, cadenceMet(notes, cadences[i], at.role, sec.endTick)});
        if (!followsVoicing(at.role)) continue;
        const auto [low, high] = keyRange(doc.tracks[cell.track], at.instrument, at.role);
        for (std::size_t i = 0; i < doc.harmonies.size(); ++i)
            if (const HarmonyStmt& h = doc.harmonies[i]; h.voicing && h.name == sec.harmony.value_or("main")) {
                std::vector<Note> shaped = notes;  // a chord that already has the shape counts as shaped
                voiced[i] += applyVoicing(shaped, *h.voicing, low, high);
            }
    }
    for (std::size_t i = 0; i < cadences.size(); ++i) {
        const std::string about = cadenceAbout(cadences[i], song), fault = cadenceFault(checks[i]);
        out.push_back({kNoEffectCode, about, fault.empty() ? "" : about + ": " + fault});
    }
    for (const auto& [i, chords] : voiced) {
        const std::string text = voicingText(doc.harmonies[i]);
        out.push_back({kNoEffectCode, text, chords > 0 ? "" : text});
    }
    if (doc.tuning) out.push_back({kTuningBetweenCode, "", tuningBetweenText(doc, tunedKeys(doc), song)});
    return out;
}

CompileResult compileGenre(const Document& doc, const CompileOptions& options) {
    std::vector<Diagnostic> genreNotes;
    const auto filled = applyGenreDefaults(doc, genreNotes);
    if (!filled) return compileDocument(doc, options);
    CompileResult r = compileDocument(*filled, options);
    // The filled plan states the fields GENRE gave; the unrealized GENRE note no longer applies.
    r.diagnostics.erase(std::remove_if(r.diagnostics.begin(), r.diagnostics.end(),
                                       [](const Diagnostic& d) { return d.code == "mgl.compile.unrealized" && d.path == "/genre"; }),
                        r.diagnostics.end());
    r.diagnostics.insert(r.diagnostics.begin(), genreNotes.begin(), genreNotes.end());
    return r;
}

CompileResult compileDocument(const Document& doc, const CompileOptions& options) {
    CompileResult out;
    auto& ds = out.diagnostics;
    const gen::GeneratorRegistry& reg = options.registry ? *options.registry : gen::GeneratorRegistry::builtin();
    auto fail = [&]() {
        out.composition.reset();
        out.sourceMap.entries.clear();
        out.motifOccurrences.clear();
        out.cadenceEvidence.clear();  // MG-2639
        return out;
    };

    // 1. validation stages
    SemanticOptions so;
    so.registry = &reg;
    auto sem = validateSemantics(doc, so);
    append(ds, sem.diagnostics);
    if (!sem.ok()) return fail();
    auto tlr = buildTimeline(doc);
    append(ds, tlr.diagnostics);
    if (!tlr.ok()) return fail();
    const MusicalTimeline& tl = *tlr.timeline;
    auto arr = compileArrangement(doc, tl);
    appendChannelStage(ds, arr.diagnostics, sem.diagnostics);  // MG-3546: one channel warning, not one per stage
    if (!arr.ok()) return fail();
    const Arrangement& a = *arr.arrangement;
    Composition c = arrangementSkeleton(a, doc, tl);
    for (auto& t : c.tracks) t.id = 0;  // ids are allocated after generation (and after the base merge)
    c.nextId = 1;
    auto harm = realizeHarmony(doc, tl);
    append(ds, harm.diagnostics);
    if (!harm.ok()) return fail();
    auto motifs = resolveMotifs(doc, {.warnOutOfKey = true});
    append(ds, motifs.diagnostics);
    if (!motifs.ok()) return fail();
    append(ds, themeLoopDiagnostics(doc, a, motifs, tl));  // MG-620
    append(ds, directiveNoEffectDiagnostics(doc, a, motifs, tl));  // MG-637
    append(ds, pickupDiagnostics(doc, a, motifs, tl));  // MG-831, MG-1478: a silent pickup or upbeat is warned in compile and validation alike
    append(ds, silencedCellDiagnostics(doc, a));  // MG-4183: a DENSITY 0 engine cell is named in compile and validation alike
    if (doc.sections.empty()) note(ds, "mgl.compile.no_sections", "the plan has no sections, so no notes are generated", "/sections", doc.loc,
                                   "add SECTION statements to give tracks bars to play in");

    // 2. chords (a locked base chord must be reproduced exactly)
    const Composition* base = options.base;
    if (base) {
        if (!sameTimeMap(base->timeMap, c.timeMap)) {
            error(ds, "mgl.compile.timeline_mismatch", "the plan's PPQ, tempo or meter map differs from the base composition's time map", "", doc.loc,
                  "recompile with the composition's PPQ, tempos and meters, or compile without a base");
            return fail();
        }
        c.chords = base->chords;
    }
    if (auto st = applyHarmony(c, toChordEvents(harm)); !st.ok()) {
        error(ds, "mgl.compile.locked_chord", st.error().message, "/harmonies", doc.loc, "keep the locked chord in the plan or unlock it");
        return fail();
    }

    // 3. sections: locked base sections must be reproduced and are kept exactly
    if (base) {
        for (const auto& bs : base->sections) {
            if (!bs.locked) continue;
            auto it = std::find_if(c.sections.begin(), c.sections.end(), [&](const Section& s) { return s.label == bs.label && s.startBar == bs.startBar && s.bars == bs.bars; });
            if (it == c.sections.end()) {
                error(ds, "mgl.compile.locked_section", "locked section '" + bs.label + "' (score bar " + std::to_string(bs.startBar) + ", " + std::to_string(bs.bars) +
                                                            " bars) is not reproduced by the plan", "/sections", doc.loc, "keep the section's name, position and length or unlock it");
                return fail();
            }
            *it = bs;
        }
    }

    // 4. generation per active cell
    RandomStream root(options.seed);
    gen::Context ctx;
    ctx.timeMap = c.timeMap;
    ctx.key = c.key;
    ctx.chords = c.chords;
    ctx.arpMajorThird = options.soundRules < 2;  // MG-3487
    bool newSoundRules = false;                   // MG-3487: a rule of sound rules 2 was at work
    bool tensionApart = false;                    // MG-3833: a rule of sound rules 3 was at work
    std::vector<Cell> cells;
    std::vector<bool> hasMaterial(doc.tracks.size(), false);
    const std::vector<CadencePoint> cadences = cadencePoints(doc, harm.spans);  // research mismatch item 14
    // MG-673 (R6-013): per cadence point, the check of every pitched ENGINE cell that plays it (track name, result).
    std::vector<CadenceChecks> cadenceChecks(cadences.size());
    std::vector<std::vector<CadenceTrackEvidence>> cadenceTracks(cadences.size());  // MG-2639: the same checks with their notes
    std::map<std::size_t, std::size_t> voicedChords;  // MG-1518: per harmony with VOICING that a chord track plays
    std::size_t total = 0, clipped = 0;
    std::size_t energyRested = 0, energyThinned = 0, energyDoubled = 0;  // MG-3756 ARRANGE ENERGY
    // MG-1271: the key of a cell's random streams. Name (default) keeps today's "mgl/<track>/<section>" so every output
    // stays byte-identical; Position uses the track index and the index of the first section entry with that name, so
    // renaming a track or a section leaves its notes unchanged.
    auto cellKey = [&](const auto& cl) -> std::string {
        const ArrangementTrack& kt = a.tracks[cl.track];
        const ArrangementSection& ks = a.sections[cl.section];
        if (options.cellSeedKeys == CellSeedKeys::Name) return "mgl/" + kt.name + "/" + ks.name;
        std::size_t first = cl.section;
        for (std::size_t i = 0; i < a.sections.size(); ++i)
            if (a.sections[i].name == ks.name) {
                first = i;
                break;
            }
        return "mgl/t" + std::to_string(cl.track) + "/s" + std::to_string(first);
    };
    std::vector<PendingPhrases> pendingPhrases;  // MG-1474
    for (const auto& cell : a.cells) {
        const ArrangementTrack& at = a.tracks[cell.track];
        const ArrangementSection& sec = a.sections[cell.section];
        const TrackStmt& ts = doc.tracks[cell.track];
        const std::string tpath = idx("tracks", cell.track);
        if (!cell.engine.empty()) hasMaterial[cell.track] = true;
        else if (!cell.theme.empty() || !cell.anchors.empty()) hasMaterial[cell.track] = true;
        if (cell.muted) continue;
        Cell out1;
        out1.track = cell.track;
        out1.section = sec.name;
        out1.sectionIndex = cell.section;
        out1.astPath = tpath;
        out1.loc = ts.loc;
        const Tick s0 = sec.startTick, s1 = sec.endTick;
        if (!cell.engine.empty()) {
            // MG-3756 ARRANGE ENERGY: a support role (or a track with PARAM energy_entry) rests in a section whose ENERGY is below its entry.
            if (energyRests(doc, cell, at.role)) {  // MG-4183: the rule is shared with the silenced-cell check (same values)
                ++energyRested;
                continue;
            }
            // MG-897: the engine family picks the realising engine (Declared: the plan's engine, unchanged).
            ++out.familyCounts.engineCells;
            const std::optional<std::string> familyPick = gen::familyEngine(reg, options.engineFamily, at.role, cell.engine);
            if (options.engineFamily != gen::EngineFamily::Declared) ++(familyPick ? out.familyCounts.substituted : out.familyCounts.keptDeclared);
            const std::string& cellEngine = familyPick ? *familyPick : cell.engine;
            gen::StrategyInput in;
            in.ctx = ctx;
            in.role = at.role;
            in.startBar = tl.scoreBar(sec.startBar);
            in.bars = sec.bars;
            std::tie(in.low, in.high) = keyRange(ts, at.instrument, at.role);
            in.params = cell.params;
            if (familyPick) {  // MG-897: the substitute keeps only the parameters it declares, clamped (the MG-636 rule)
                std::map<std::string, double> kept;
                if (auto info = reg.info(cellEngine); info.ok())
                    for (const auto& p : info.value().params)
                        if (auto v = in.params.find(p.name); v != in.params.end()) kept[p.name] = std::clamp(v->second, p.min, p.max);
                if (auto dm = in.params.find(kDensityModeParam); dm != in.params.end()) kept[dm->first] = dm->second;  // a track parameter
                in.params = std::move(kept);
            }
            // MG-673 (R6-013) position-in-form cue: section position, declared TENSION and the cadence points in the section.
            in.form.sectionIndex = static_cast<int>(cell.section);
            in.form.sectionCount = static_cast<int>(a.sections.size());
            in.form.tension = sec.tension;
            for (const auto& cp : cadences)
                if (cp.start >= s0 && cp.start < s1) in.form.cadences.push_back({cp.start, cp.end, cp.type, cp.root, cadenceTargets(cp)});
            in.params.erase(kEnergyEntryParam);  // MG-3756: a track parameter, never passed to the engine
            bool sustain = false;  // MG-621: density_mode is a track parameter, never passed to the engine
            if (auto dm = in.params.find(kDensityModeParam); dm != in.params.end()) {
                sustain = dm->second >= 0.5;
                in.params.erase(dm);
            }
            if (auto info = reg.info(cellEngine); info.ok() && cell.energyStart)
                for (const auto& p : info.value().params)
                    if (p.name == "energy" && !in.params.count("energy")) {
                        in.params["energy"] = std::clamp(*cell.energyStart, p.min, p.max);
                        // MG-653: a section ENERGY handed to a drum engine keeps the threshold-only response of the
                        // compiled plans pinned so far (corpus, Round 2 benchmark cells); `PARAM energy_velocity = 1` on the
                        // track opts in. A PARAM energy value always gets the continuous response (engine default).
                        bool declares = false;
                        for (const auto& q : info.value().params) declares = declares || q.name == "energy_velocity";
                        if (declares && !in.params.count("energy_velocity")) in.params["energy_velocity"] = 0.0;
                    }
            // MG-1539 (only with options.followChords): a lead engine runs with chord_snap = 1 when it declares it.
            bool followCell = false;
            if (options.followChords)
                if (auto info = reg.info(cellEngine); info.ok() && gen::isLeadEngine(info.value())) {
                    followCell = true;
                    for (const auto& p : info.value().params)
                        if (p.name == "chord_snap") in.params["chord_snap"] = 1.0;
                }
            // MG-636: a failing engine is replaced for this section only by the role's fallback engine, always announced.
            // MG-1474 (only with options.songTheme): a lead track's engine runs draw from one stream for the whole song.
            const bool songThemeCell = options.songTheme && at.role == TrackRole::Lead;
            const RandomStream cellStream = root.substream(
                !songThemeCell ? cellKey(cell)
                : options.cellSeedKeys == CellSeedKeys::Name ? "mgl/" + at.name + "/song_theme"
                                                             : "mgl/t" + std::to_string(cell.track) + "/song_theme");
            gen::SectionRun run;
            if (options.engineFallback) run = gen::runWithFallback(reg, cellEngine, in, cellStream);
            else {
                auto notes = reg.run(cellEngine, in, cellStream);
                if (!notes.ok()) {
                    error(ds, "mgl.compile.engine_failed", "engine " + cellEngine + " failed for track " + at.name + " in section " + sec.name + ": [" +
                                                               notes.error().code + "] " + notes.error().message,
                          tpath, ts.loc, "check the engine parameters and register; " + gen::fallbackHint(reg, cellEngine, sec.bars, in.high - in.low));  // MG-3790
                    return fail();
                }
                run.notes = notes.value();
            }
            if (followCell && !run.fallback) gen::snapStrongBeatsToChordTones(run.notes, in.ctx, in.low, in.high);  // MG-1539
            out1.origin = cellEngine;
            out1.byEngine = true;
            out1.low = in.low;
            out1.high = in.high;
            if (run.fallback) {
                note(ds, "mgl.compile.engine_fallback", gen::describeFallback(*run.fallback, at.name, sec.name), tpath, ts.loc,
                     gen::fallbackHint(reg, cellEngine, sec.bars, in.high - in.low));
                ds.back().severity = Severity::Warning;
                if (!run.fallback->used.empty()) out1.origin = run.fallback->used;
                ++out.familyCounts.fallback;
                out.familyCounts.fallbacks.push_back({at.name, sec.name, cellEngine, run.fallback->used, run.fallback->code,
                                                      familyPick.has_value() || options.engineFamily == gen::EngineFamily::Declared,
                                                      run.fallback->stage,  // MG-2605
                                                      run.fallback->message, sec.startBar, sec.startBar + sec.bars - 1});  // MG-4274
                if (options.classifyRefusals) classifyRefusal(out.familyCounts.fallbacks.back(), reg, cellEngine, in, cellStream);  // MG-1976
            } else if (familyPick || options.engineFamily == gen::EngineFamily::Declared) {
                ++out.familyCounts.ownEngine;
            }
            // MG-3487: name each arpeggio cell that plays the minor third of the key where no chord sounds.
            if (auto wrote = reg.info(out1.origin); wrote.ok() && wrote.value().category == "arpeggio" && gen::arpFallbackThird(ctx) == 3 &&
                std::any_of(run.notes.begin(), run.notes.end(), [&](const Note& n) { return ctx.chordAt(n.start) == nullptr; })) {
                newSoundRules = true;
                note(ds, "mgl.compile.sound_rules",
                     "track " + at.name + " in section " + sec.name + ": no chord sounds under part of the arpeggio, so it plays the minor third of the key (sound rules 1 played the major third)",
                     tpath, ts.loc, "add a HARMONY to choose the chords, or compile with --sound-rules 1 for the earlier notes");
            }
            for (Note n : run.notes) {
                if (n.start < s0 || n.start >= s1) { ++clipped; continue; }
                if (n.end() > s1) { n.duration = s1 - n.start; ++clipped; }
                n.id = 0;
                n.locked = false;
                out1.notes.push_back(n);
            }
            const std::size_t engineNotes = out1.notes.size();  // MG-4183: what the engine wrote in the section, before any thinning
            std::string silencedBy;
            if (cell.density) {
                const std::size_t strongBefore = (at.role == TrackRole::Drums || at.role == TrackRole::Percussion) ? 0 : strongBeatOnsets(out1.notes, c.timeMap);
                thinByDensity(out1.notes, *cell.density, sustain, s1);  // MG-164 arrangement density; MG-621 sustain mode
                if (strongBefore > 0 && *cell.density > 0.0 && strongBeatOnsets(out1.notes, c.timeMap) == 0)
                    note(ds, "mgl.compile.density_strong_beats",  // a note: shipped corpus plans thin arpeggios this way on purpose
                            "track " + at.name + " in section " + sec.name + ": DENSITY " + fmtDensity(*cell.density) + " leaves no note on a strong beat", tpath,
                            ts.loc, "raise DENSITY, or use an engine with notes on the beat (the kept notes are evenly spaced, not metrically chosen)");
                if (engineNotes > 0 && out1.notes.empty()) silencedBy = "DENSITY " + fmtDensity(*cell.density);
            }
            // MG-3756 ARRANGE ENERGY: below 0.5 pitched cells keep the share 0.4 + 1.2 e of their notes (the DENSITY thinning); from 0.7
            // pitched cells other than the bass double their strong-beat notes an octave up where the register has room.
            if (doc.arrangeEnergy && cell.energyStart && at.role != TrackRole::Drums && at.role != TrackRole::Percussion) {
                const double e = *cell.energyStart;
                if (e < 0.5) {
                    const std::size_t before = out1.notes.size();
                    thinOnsets(out1.notes, 0.4 + 1.2 * e);
                    if (out1.notes.size() < before) ++energyThinned;
                    if (engineNotes > 0 && before > 0 && out1.notes.empty()) silencedBy = "ARRANGE ENERGY " + fmtDensity(e);
                } else if (e >= 0.7 && at.role != TrackRole::Bass) {
                    std::vector<Note> added;
                    for (const auto& n : out1.notes) {
                        if (!isStrongBeat(tl, n.start) || n.pitch + 12 > std::min(in.high, 127)) continue;
                        const auto same = [&](const Note& o) { return o.start == n.start && o.pitch == n.pitch + 12; };
                        if (std::any_of(out1.notes.begin(), out1.notes.end(), same) || std::any_of(added.begin(), added.end(), same)) continue;
                        Note up = n;
                        up.pitch += 12;
                        added.push_back(up);
                    }
                    if (!added.empty()) {
                        ++energyDoubled;
                        out1.notes.insert(out1.notes.end(), added.begin(), added.end());
                    }
                }
            }
            // MG-4183: a cell that its own setting left without notes is named (DENSITY 0 already by silencedCellDiagnostics).
            if (!silencedBy.empty() && !(cell.density && *cell.density == 0.0) && !patchAddsNotes(doc, cell.track, sec))
                ds.push_back(settingSilencesNote(doc, cell.track, sec.name, silencedBy, engineNotes));
            // MG-637: VARIATION moves a seeded share of the engine notes to neighbouring chord tones (drums: velocity spread).
            if (cell.variation && *cell.variation > 0.0)
                applyVariation(out1.notes, *cell.variation, at.role == TrackRole::Drums || at.role == TrackRole::Percussion, c.chords, c.key, in.low, in.high,
                               root.substream(cellKey(cell) + "/variation"));
            // Section TENSION (0.5 neutral) shapes dynamics and the tension-tone share; CADENCE goals shape the cadence chord
            // (research mismatch item 14). A section without TENSION and a plan without CADENCE are unchanged.
            if (sec.tension) {
                // MG-3833 (sound rules 3): where an ENERGY states the loudness, TENSION leaves the velocities alone.
                std::vector<int> velocities;
                if (options.soundRules >= 3 && cell.energyStart)
                    for (const Note& n : out1.notes) velocities.push_back(n.velocity);
                applyTension(out1.notes, *sec.tension, at.role, c.chords, c.key, in.low, in.high, root.substream(cellKey(cell) + "/tension"));
                for (std::size_t i = 0; i < velocities.size(); ++i) {  // applyTension keeps the notes and their order
                    tensionApart = tensionApart || out1.notes[i].velocity != velocities[i];
                    out1.notes[i].velocity = velocities[i];
                }
            }
            // MG-673 (R6-013): the tension curve in density and register as well (pitched roles; own substream, so the
            // MG-637 step above draws exactly as before).
            if (sec.tension)
                gen::applyTensionShape(out1.notes, *sec.tension, at.role, ctx, in.low, in.high, root.substream(cellKey(cell) + "/tension_shape"));
            // MG-1518: the voicing that the harmony of the section names, before CADENCE so that a cadence keeps its top voice.
            if (followsVoicing(at.role))
                for (std::size_t hi = 0; hi < doc.harmonies.size(); ++hi)
                    if (const HarmonyStmt& h = doc.harmonies[hi]; h.voicing && h.name == sec.harmony.value_or("main"))
                        voicedChords[hi] += applyVoicing(out1.notes, *h.voicing, in.low, in.high);  // starts at 0
            const bool pitchedRole = at.role != TrackRole::Drums && at.role != TrackRole::Percussion;
            for (std::size_t ci = 0; ci < cadences.size(); ++ci) {
                const CadencePoint& cp = cadences[ci];
                if (cp.start < s0 || cp.start >= s1) continue;
                CadencePoint local = cp;
                if (local.prevStart < s0) local.prevStart = -1;  // the previous chord belongs to another section
                applyCadence(out1.notes, local, at.role, in.low, in.high);
                if (pitchedRole) {
                    const CadenceCheck check = cadenceMet(out1.notes, local, at.role, s1);
                    cadenceChecks[ci].push_back({at.name, check});  // MG-673
                    CadenceTrackEvidence te;  // MG-2639
                    te.track = at.name;
                    te.trackIndex = cell.track;
                    te.outcome = check == CadenceCheck::Met ? "met" : check == CadenceCheck::Missed ? "missed" : "no_note";
                    if (const Note* n = cadenceDecidingNote(out1.notes, local, at.role); n && check != CadenceCheck::NoNote) {
                        te.hasNote = true;
                        te.pitch = n->pitch;
                        te.tick = n->start;
                        te.bar = c.timeMap.tickToBar(n->start).bar + 1;
                        te.length = n->duration;
                    }
                    cadenceTracks[ci].push_back(std::move(te));
                }
            }
            // MG-760 (R6-200): the boundary-aware melody mode closes the lead's cell after the cadence step (whose
            // check above is unchanged); it reads only the position-in-form cue and the key, and draws no random numbers.
            // MG-766 (R6-201): in the same mode, a cell whose engine (the one that ran, so a fallback counts as itself) is in
            // the registry's `transition` category gets the boundary transition step instead of the melody close.
            const bool transitionCell = options.engineMode == gen::EngineMode::BoundaryAware && [&] {
                auto info = reg.info(out1.origin);
                return info.ok() && info.value().category == "transition";
            }();
            if (transitionCell)
                gen::tr::applyBoundaryTransition(out1.notes, in.form, ctx, s0, s1, at.role, in.low, in.high);
            else if (options.engineMode == gen::EngineMode::BoundaryAware && at.role == TrackRole::Lead)
                gen::applyBoundaryClose(out1.notes, in.form, ctx, s1, in.low, in.high);
            if (songThemeCell)  // MG-1474: the phrase structure of the section as written
                pendingPhrases.push_back({cell.track, cell.section, at.name, sec.name, phraseShapes(out1.notes, c.timeMap, in.startBar, s0, s1)});
        } else if (!cell.theme.empty()) {
            ++out.familyCounts.authoredCells;  // MG-897: authored material, identical across engine families
            // A theme, or (MG-164) a phrase: both resolve to exact motif notes and are tiled the same way. MG-617: the cell's
            // theme is the section override's THEME, else the track's THEME.
            const std::string& theme = cell.theme;
            const std::string themePath = tpath + overrideThemePath(ts, sec.name);
            const std::vector<MotifNote>* material = nullptr;
            const char* kind = "theme";
            const std::string* identity = nullptr;
            std::size_t upbeat = 0;  // MG-1478: the items before the theme's first beat 1
            if (auto m = motifs.motifs.find(theme); m != motifs.motifs.end()) {
                material = &m->second.notes;
                identity = &m->second.identity;
                upbeat = m->second.upbeatItems;
                out1.origin = "theme:" + theme;
            } else if (auto ph = motifs.phrases.find(theme); ph != motifs.phrases.end()) {
                material = &ph->second.notes;
                identity = &ph->second.identity;
                kind = "phrase";
                out1.origin = "phrase:" + theme;
            }
            if (!material) continue;  // unresolvable themes and phrases are reported by resolveMotifs
            // MG-2370: the section's THEME transforms vary a copy of the material; the motif keeps its base identity.
            const std::vector<MotifNote>* unvaried = material;
            std::vector<MotifNote> varied;
            if (!cell.themeTransforms.empty()) {
                varied = *material;
                for (std::size_t k = 0; k < cell.themeTransforms.size(); ++k) {
                    auto r = applyTransform(varied, cell.themeTransforms[k], &c.key);
                    if (!r.ok()) {
                        error(ds, r.error().code, "THEME " + theme + " in section " + sec.name + ": " + r.error().message,
                              themePath + "_transforms/" + std::to_string(k), ts.loc,
                              "see the MGL motif contract: transforms and their arguments");
                        return fail();
                    }
                    varied = std::move(r.value());
                    out1.origin += " " + writtenTransform(cell.themeTransforms[k]);
                }
                material = &varied;
            }
            std::vector<std::pair<std::optional<int>, Tick>> items;
            Tick cycle = 0;
            for (const auto& mn : *material) {
                const Rational ticks = mn.length * Rational(4LL * tl.ppq(), 1);
                if (ticks.den != 1 || ticks.num <= 0) {
                    error(ds, "mgl.time.inexact", "theme " + theme + " has a note value that is not a whole number of ticks at PPQ " + std::to_string(tl.ppq()),
                          themePath, ts.loc, "raise PPQ (e.g. PPQ 960) or change the theme rhythm");
                    return fail();
                }
                items.emplace_back(mn.pitch, ticks.num);
                cycle += ticks.num;
            }
            if (cycle <= 0) continue;
            // MG-615: the played theme or phrase is a project motif (once, first use) and its tiled notes carry its id.
            if (std::none_of(c.motifs.begin(), c.motifs.end(), [&](const MotifDef& md) { return md.id == theme; }))
                c.motifs.push_back(themeMotif(theme, kind, *identity, *unvaried, c.key, tl.ppq()));
            // MG-637: DEVELOPMENT develops every second statement (SEQUENTIAL: each statement a scale step further).
            const std::string* development = nullptr;
            std::size_t themeIndex = 0;
            if (std::string_view(kind) == "theme")
                for (std::size_t ti = 0; ti < doc.themes.size(); ++ti) {
                    const auto& th = doc.themes[ti];
                    if (th.name == theme && th.development && *th.development != "none") { development = &*th.development; themeIndex = ti; }
                }
            const auto meterBars = themeBars(doc, theme, tl, sec.startBar, sec.bars);  // MG-1400: a theme written in another meter
            // MG-1478: the theme's beat 1 is at the section start. Its first upbeat sounds before bar 1 when the pickup has room for it,
            // and is left out otherwise; later statements follow without a gap.
            Tick upbeatTicks = 0;
            for (std::size_t i = 0; i < upbeat; ++i) upbeatTicks += items[i].second;
            const bool upbeatFirst = sec.startBar == 1 && tl.pickupTicks() >= upbeatTicks;
            std::size_t repeatsFrom = 0;                                  // MG-2796: the first note of the second statement
            std::vector<std::pair<std::size_t, std::size_t>> statements;  // MG-2796: (motif occurrence, notes in this cell so far)
            for (Tick pos = upbeatFirst ? s0 - upbeatTicks : s0, statement = 0; pos < s1; ++statement) {
                int folded = 0;
                const std::vector<ThemeItem> developed =
                    development ? developStatement(items, *development, static_cast<int>(statement % 6), c.key,
                                                   options.developmentFoldDiagnostics ? &folded : nullptr)
                                : std::vector<ThemeItem>{};
                if (folded > 0) {  // MG-1071: announce octave folding of developed pitches (option only)
                    note(ds, "mgl.compile.development_fold",
                         "theme " + theme + " statement " + std::to_string(statement + 1) + ": DEVELOPMENT " + *development + " folded " +
                             std::to_string(folded) + " pitch(es) by octaves into 0..127",
                         "/themes/" + std::to_string(themeIndex) + "/development", doc.themes[themeIndex].loc);
                    ds.back().severity = Severity::Warning;
                }
                const std::vector<ThemeItem>& played = development ? developed : items;
                const Tick statementStart = pos;
                const std::size_t notesBefore = out1.notes.size();
                const std::vector<ThemeItem> regrouped = meterBars ? regroupBars(played, *meterBars, pos) : std::vector<ThemeItem>{};
                const std::vector<ThemeItem>& placing = meterBars ? regrouped : played;
                const std::size_t from = statement == 0 && !upbeatFirst ? upbeat : 0;
                for (std::size_t i = from; i < placing.size() && pos < s1; ++i) {
                    const auto& [pitch, len] = placing[i];
                    if (pitch) {
                        Note n;
                        n.start = pos;
                        n.duration = std::min(len, s1 - pos);
                        n.pitch = *pitch;
                        n.velocity = 90;
                        n.motifId = theme;
                        out1.notes.push_back(n);
                        if (total + out1.notes.size() > options.limits.maxNotes) break;
                    }
                    pos += len;
                }
                if (total + out1.notes.size() > options.limits.maxNotes) break;
                // MG-1982: name what was done to the theme this time.
                const std::size_t placed = out1.notes.size() - notesBefore;
                const auto whole = std::count_if(played.begin() + static_cast<std::ptrdiff_t>(from), played.end(), [](const ThemeItem& item) { return item.first.has_value(); });
                std::string operation = "as written";
                if (development && developed != items) {
                    operation = *development;
                    std::replace(operation.begin(), operation.end(), '_', ' ');
                    if (*development == "sequential") operation += ", step " + std::to_string(statement % 3);
                }
                if (std::string_view(kind) == "theme")
                    for (const auto& step : motifs.motifs.at(theme).lineage) operation += ", from " + step;
                if (followsHarmony(ts)) operation += ", fitted to the harmony";
                if (from > 0) operation += ", without the first upbeat";
                if (meterBars && regrouped != played) operation += ", its bars fitted to the metre of the section";  // MG-1400
                if (placed < static_cast<std::size_t>(whole)) operation += ", cut at the section end";
                if (placed > 0) {
                    statements.emplace_back(out.motifOccurrences.size(), out1.notes.size());
                    out.motifOccurrences.push_back({theme, at.name, sec.name, c.timeMap.tickToBar(statementStart).bar + 1, static_cast<int>(statement) + 1, operation, placed});
                }
                if (statement == 0) repeatsFrom = out1.notes.size();
            }
            // MG-3760: KEY_CHANGE FOLLOW (default) moves the authored notes by the tonic move of a modulation; KEEP leaves them as written.
            if (doc.key && ts.keyChange.value_or("follow") != "keep") followKeyChanges(out1.notes, harm.spans, c.key.tonic);
            // MG-620: FOLLOW HARMONY bends the tiled theme to the sounding chords (snap strong beats or transpose per chord).
            if (followsHarmony(ts)) followHarmony(out1.notes, c.chords, tl, c.key, ts.follow->mode.value_or(FollowMode::Snap));
            // MG-2796: the repeats of a theme that does not fit the harmony loop follow the chords; the first statement stays as written.
            if (options.soundRules >= 2 && repeatsLoopBlindly(doc, ts, at, sec, theme, *material, tl))
                if (const auto changed = repeatsFollowHarmony(out1.notes, repeatsFrom, c.chords, tl, c.key); !changed.empty()) {
                    newSoundRules = true;
                    std::size_t begin = 0;
                    for (const auto& [occurrence, end] : statements) {
                        if (std::any_of(changed.begin(), changed.end(), [&](std::size_t i) { return i >= begin && i < end; }))
                            out.motifOccurrences[occurrence].operation += ", repeats fitted to the harmony";
                        begin = end;
                    }
                    note(ds, "mgl.compile.sound_rules",
                         "track " + at.name + " in section " + sec.name + ": theme " + theme + " does not fit the harmony loop, so " +
                             std::to_string(changed.size()) + " strong-beat note(s) of its repeats moved to the chords (sound rules 1 repeated it unchanged)",
                         tpath, ts.loc, "make the theme as long as the harmony loop to keep every repeat as written, or compile with --sound-rules 1");
                }
        } else if (!cell.anchors.empty()) {
            // MG-3812: a melody around the anchors of the plan. Later steps change its loudness only.
            ++out.familyCounts.authoredCells;
            gen::StrategyInput in;
            in.ctx = ctx;
            in.role = at.role;
            in.startBar = tl.scoreBar(sec.startBar);
            in.bars = sec.bars;
            std::tie(in.low, in.high) = trackRange(ts);
            std::vector<gen::search::MelodyAnchor> anchors;
            for (const CellAnchor& n : cell.anchors) anchors.push_back({n.start, n.duration, n.pitch, n.velocity});
            RandomStream stream = root.substream(cellKey(cell) + "/anchors");
            const int maxLeap = ts.maxLeap.value_or(7);
            const auto melody = gen::search::anchoredMelody(in, anchors, maxLeap, stream);
            if (!melody.ok()) {
                std::size_t k = 0;
                while (k < ts.overrides.size() && ts.overrides[k].section != sec.name) ++k;
                const std::string ap = tpath + "/overrides/" + std::to_string(k) + "/anchors/0";
                error(ds, "mgl.compile.engine_failed", "anchors of track " + at.name + " in section " + sec.name + ": no melody joins them with steps of at most " +
                                                           std::to_string(maxLeap) + " semitones: [" + melody.error().code + "] " + melody.error().message,
                      ap, tokenSpan(doc, ap, ts.loc), "raise MAX_LEAP, widen REGISTER, or move the anchors closer together");
                return fail();
            }
            out1.notes = melody.value();
            for (Note& n : out1.notes) n.id = 0;
            out1.origin = "anchored_melody";
        } else {
            continue;
        }
        // MG-637, MG-894: a section ENERGY a [TO b] scales every velocity of the section by (0.6 + 0.4 e) / 0.8 with e ramping
        // from a to b by onset (0.5 neutral; engines still get the start energy as their parameter).
        if (cell.energyStart) applySectionEnergy(out1.notes, s0, s1, *cell.energyStart, cell.energyEnd.value_or(*cell.energyStart));
        total += out1.notes.size();
        if (total > options.limits.maxNotes) {
            error(ds, "mgl.compile.too_large", "the plan would produce more than " + std::to_string(options.limits.maxNotes) + " notes", tpath, ts.loc,
                  "shorten the plan or use fewer or sparser tracks");
            return fail();
        }
        cells.push_back(std::move(out1));
    }
    if (doc.arrangeEnergy)  // MG-3756
        note(ds, "mgl.compile.energy_arranged",
             "ARRANGE ENERGY: " + std::to_string(energyRested) + " cells rest, " + std::to_string(energyThinned) + " thinned, " + std::to_string(energyDoubled) +
                 " doubled",
             "/arrange", doc.loc);
    // MG-673 (R6-013): a cadence point played by pitched ENGINE tracks where none has a note in the cadence chord, or
    // where a track with a note there misses its target, is declared but not realised (warning; exit code unchanged).
    for (std::size_t ci = 0; ci < cadences.size(); ++ci) {
        const std::string fault = cadenceFault(cadenceChecks[ci]);
        if (fault.empty()) continue;
        const CadencePoint& cp = cadences[ci];
        std::size_t hi = 0;
        while (hi < doc.harmonies.size() && doc.harmonies[hi].name != cp.harmony) ++hi;
        if (hi == doc.harmonies.size()) continue;
        note(ds, kNoEffectCode, cadenceAbout(cp, c) + ": " + fault, idx("harmonies", hi) + "/cadences", doc.harmonies[hi].loc,
             "give a pitched ENGINE track notes in the cadence bar and a register that holds the cadence target");
        ds.back().severity = Severity::Warning;
        ds.back().place = WarningPlace{};  // MG-4024: this cadence, not every cadence of the harmony; shown by the plan checks only
        ds.back().place->tick = cp.start;
    }
    bool voicingHeard = false;  // MG-1518: one mgl.compile.voicing_heard for the song
    for (const auto& [hi, chords] : voicedChords)
        if (chords > 0) {
            if (!voicingHeard) note(ds, kVoicingHeardCode, kVoicingHeardText, idx("harmonies", hi) + "/voicing", doc.harmonies[hi].loc);
            voicingHeard = true;
        } else {
            const HarmonyStmt& h = doc.harmonies[hi];
            note(ds, kNoEffectCode, voicingText(h),
                 idx("harmonies", hi) + "/voicing", h.loc, "widen the REGISTER of a chord track, or choose an engine that plays whole chords");
            ds.back().severity = Severity::Warning;
        }
    if (clipped > 0)
        note(ds, "mgl.compile.clipped", std::to_string(clipped) + " engine notes outside their section were dropped or shortened to the section end", "", doc.loc);
    for (std::size_t i = 0; i < doc.tracks.size(); ++i)
        if (!hasMaterial[i] && !doc.sections.empty() &&
            std::none_of(doc.patches.begin(), doc.patches.end(), [&](const PatchStmt& p) { return p.track == doc.tracks[i].name; }))
            note(ds, "mgl.compile.empty_track", "track " + doc.tracks[i].name + " has no ENGINE or THEME, so it stays empty", idx("tracks", i), doc.tracks[i].loc,
                 "give the track an ENGINE or a THEME, or fill it with PATCH directives");
    reportUnrealized(doc, ds);

    // 5. base merge: locked tracks copied; locked notes of unlocked tracks retained (overlapping same-pitch notes dropped)
    std::vector<bool> lockedTrack(c.tracks.size(), false);
    std::vector<StableId> baseTrackId(c.tracks.size(), 0);
    StableId next = 1;
    if (base) {
        next = std::max<StableId>(base->nextId, 1);
        for (const auto& bt : base->tracks) {
            StableId maxId = bt.id;
            for (const auto& n : bt.notes) maxId = std::max(maxId, n.id);
            next = std::max(next, maxId + 1);
            auto it = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == bt.name; });
            const bool hasLockedNotes = std::any_of(bt.notes.begin(), bt.notes.end(), [](const Note& n) { return n.locked; });
            if (it == c.tracks.end()) {
                if (bt.locked || hasLockedNotes) {
                    error(ds, "mgl.compile.locked_track", "track '" + bt.name + "' of the base composition is locked or holds locked notes but the plan has no such track",
                          "/tracks", doc.loc, "keep TRACK " + bt.name + " in the plan or unlock it");
                    return fail();
                }
                continue;
            }
            const std::size_t ti = static_cast<std::size_t>(it - c.tracks.begin());
            baseTrackId[ti] = bt.id;
            if (bt.locked) {
                lockedTrack[ti] = true;
                *it = bt;
                std::erase_if(cells, [&](const Cell& x) { return x.track == ti; });
                std::erase_if(out.motifOccurrences, [&](const MotifOccurrence& x) { return x.track == bt.name; });
                // MG-4274: the notes of a locked track stay, so no other engine wrote anything here: no warning, no swap, no count.
                out.familyCounts.fallback -= std::erase_if(out.familyCounts.fallbacks, [&](const FamilyFallback& x) { return x.track == bt.name; });
                std::erase_if(ds, [&](const Diagnostic& d) { return d.code == "mgl.compile.engine_fallback" && d.path == idx("tracks", ti); });
                Cell keep;
                keep.track = ti;
                keep.origin = "base_lock";
                keep.notes = bt.notes;
                cells.push_back(std::move(keep));
                continue;
            }
            std::vector<Note> keptLocked;
            for (const auto& n : bt.notes)
                if (n.locked) keptLocked.push_back(n);
            if (keptLocked.empty()) continue;
            for (auto& x : cells) {
                if (x.track != ti) continue;
                std::erase_if(x.notes, [&](const Note& n) {
                    return std::any_of(keptLocked.begin(), keptLocked.end(), [&](const Note& l) { return l.pitch == n.pitch && n.start < l.end() && l.start < n.end(); });
                });
            }
            Cell keep;
            keep.track = ti;
            keep.origin = "base_lock";
            keep.notes = std::move(keptLocked);
            cells.push_back(std::move(keep));
        }
    }

    // 5b. MG-2072: the feel of the drums, over the whole track so that locked hits are seen (they do not move)
    for (std::size_t ti = 0; ti < c.tracks.size() && options.drumFeelPercent > 0; ++ti) {
        const bool drums = c.tracks[ti].role == TrackRole::Drums || c.tracks[ti].role == TrackRole::Percussion;
        if (!drums || lockedTrack[ti]) continue;
        std::vector<Note> hits;
        for (const auto& x : cells)
            if (x.track == ti) hits.insert(hits.end(), x.notes.begin(), x.notes.end());
        hits = gen::applyDrumFeel(std::move(hits), c.timeMap, c.tracks[ti].channel == kPercussionChannel, options.drumFeelPercent, options.seed);
        auto nextHit = hits.begin();
        for (auto& x : cells)
            if (x.track == ti)
                for (auto& n : x.notes) n = *nextHit++;
    }

    // 5c. MG-1519, MG-1404: the velocity curve of a section, then the levels of single bars, on the notes that the plan made (locked notes are
    // in cells of their own)
    for (auto& x : cells) {
        if (x.origin == "base_lock") continue;
        const SectionStmt& s = doc.sections[x.sectionIndex];
        if (s.velocity) applyVelocityCurve(x.notes, tl, a.sections[x.sectionIndex].startBar, s.bars, *s.velocity, s.velocityTo.value_or(*s.velocity));
        const bool drums = c.tracks[x.track].role == TrackRole::Drums || c.tracks[x.track].role == TrackRole::Percussion;
        for (const BarLevel& level : s.levels)
            for (int bar = level.from; bar <= level.to; ++bar) {
                const int songBar = a.sections[x.sectionIndex].startBar + bar - 1;
                const auto start = tl.barStart(songBar), length = tl.ticksPerBar(songBar);
                if (start.ok() && length.ok()) applyBarLevel(x.notes, start.value(), start.value() + length.value(), level, drums);
            }
    }

    // 5d. MG-3759: the ENDING of the last section, after every other change to the notes the plan made (locked notes stay).
    if (!doc.sections.empty() && doc.sections.back().ending) {
        const std::size_t last = doc.sections.size() - 1;
        const SectionStmt& s = doc.sections[last];
        const int lastBar = a.sections[last].startBar + s.bars - 1;
        const Tick end = a.sections[last].endTick;
        std::size_t touched = 0;
        if (*s.ending == "hit") {
            auto hit = tl.positionToTick(BeatPosition{lastBar, s.endingBeat.value_or(Rational(1, 1))});
            auto barStart = tl.barStart(lastBar);
            if (hit.ok() && barStart.ok())
                for (auto& x : cells) {
                    if (x.origin == "base_lock" || x.sectionIndex != last) continue;
                    const TrackStmt& ts = doc.tracks[x.track];
                    auto inst = theory::findInstrument(a.tracks[x.track].instrument);
                    const theory::InstrumentProfile prof = inst.ok() ? inst.value() : theory::defaultInstrumentFor(c.tracks[x.track].role);
                    int low = prof.low, high = prof.high;
                    if (ts.registerLow && ts.registerHigh) {
                        auto lo = pitchToMidi(*ts.registerLow), hi = pitchToMidi(*ts.registerHigh);
                        if (lo.ok() && hi.ok()) { low = lo.value(); high = hi.value(); }
                    }
                    if (applyEndingHit(x.notes, barStart.value(), hit.value(), end, c.tracks[x.track].role, c.chords, low, high)) ++touched;
                }
            note(ds, "mgl.compile.ending", "ENDING HIT in section " + s.name + ": " + std::to_string(touched) + " tracks end on one hit at bar " +
                                               std::to_string(lastBar) + " beat " + beatToString(s.endingBeat.value_or(Rational(1, 1))),
                 idx("sections", last) + "/ending", s.loc);
        } else {
            const int bars = std::clamp(s.endingBars.value_or(2), 1, s.bars);
            auto from = tl.barStart(lastBar - bars + 1);
            if (from.ok())
                for (auto& x : cells) {
                    if (x.origin == "base_lock" || x.sectionIndex != last || x.notes.empty()) continue;
                    applyEndingFade(x.notes, from.value(), end);
                    ++touched;
                }
            note(ds, "mgl.compile.ending", "ENDING FADE in section " + s.name + ": " + std::to_string(touched) + " tracks fade over the last " +
                                               std::to_string(bars) + " bars",
                 idx("sections", last) + "/ending", s.loc);
        }
    }

    // 5e. MG-1544: the pad and bass guard, last, over each whole track, so that a line that is stuck only across a section
    // boundary or beside a locked note is found too. Only the notes of engines may change.
    const gen::PadBassGuard guard = gen::padBassGuardFor(base, options.guardPadBass, options.oneNoteRiff);
    for (std::size_t ti = 0; ti < c.tracks.size() && guard.on; ++ti) {
        if (!guard.covers(c.tracks[ti].role) || lockedTrack[ti]) continue;
        gen::PadBassTrack line{c.tracks[ti].name, c.tracks[ti].role, 127, 0, {}};
        std::vector<Note> open, fixed;
        for (const auto& x : cells) {
            if (x.track != ti) continue;
            auto& to = x.byEngine ? open : fixed;
            to.insert(to.end(), x.notes.begin(), x.notes.end());
            if (!x.byEngine) continue;
            line.low = std::min(line.low, x.low);
            line.high = std::max(line.high, x.high);
            const Section& s = c.sections[x.sectionIndex];
            line.spans.push_back({x.section, x.origin, s.startBar, s.bars});
        }
        const std::size_t repairsBefore = out.padBassRepairs.size();
        open = gen::guardPadBassTrack(std::move(open), fixed, ctx, line, reg, out.padBassRepairs);
        if (out.padBassRepairs.size() == repairsBefore) continue;
        for (auto& x : cells) {
            if (x.track != ti || !x.byEngine) continue;
            const Section& s = c.sections[x.sectionIndex];
            const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
            x.notes.clear();
            for (const auto& n : open)
                if (n.start >= s0 && n.start < s1) x.notes.push_back(n);
        }
    }

    std::vector<RegionLock> lockedBars;  // MG-3558: locked sections and region locks of the base that protect notes
    if (base) {
        lockedBars = lockedSectionRegions(*base);
        if (auto locks = regionLocksOf(*base); locks.ok())
            for (const auto& l : locks.value())
                if (l.kinds & kRegionNotes) lockedBars.push_back(l);
    }

    // 6. ids: tracks (base ids kept), then generated notes per track in (start, pitch, duration, velocity) order
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        if (baseTrackId[ti] == 0) c.tracks[ti].id = next++;
        else c.tracks[ti].id = baseTrackId[ti];
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        std::vector<std::pair<std::size_t, std::size_t>> refs;  // (cell, note)
        for (std::size_t ci = 0; ci < cells.size(); ++ci)
            if (cells[ci].track == ti && cells[ci].origin != "base_lock")
                for (std::size_t k = 0; k < cells[ci].notes.size(); ++k) refs.emplace_back(ci, k);
        std::stable_sort(refs.begin(), refs.end(), [&](const auto& x, const auto& y) {
            const Note& p = cells[x.first].notes[x.second];
            const Note& q = cells[y.first].notes[y.second];
            if (p.start != q.start) return p.start < q.start;
            if (p.pitch != q.pitch) return p.pitch < q.pitch;
            if (p.duration != q.duration) return p.duration < q.duration;
            return p.velocity < q.velocity;
        });
        // MG-3558: a note that sounds in locked bars of the base and equals a base note in everything but its id keeps that id,
        // so bars in which nothing changes count as unchanged. Without locked bars every note gets a new id, as before.
        using SameNote = std::tuple<Tick, Tick, int, int, int, std::string>;
        std::multimap<SameNote, StableId> baseIds;
        const auto sameNote = [](const Note& n) { return SameNote{n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation), n.motifId}; };
        const auto inLockedBars = [&](const Note& n) {
            return std::any_of(lockedBars.begin(), lockedBars.end(),
                               [&](const RegionLock& l) { return regionLockCovers(l, baseTrackId[ti]) && noteSoundsIn(n, l); });
        };
        if (!lockedBars.empty() && baseTrackId[ti] != 0)
            for (const auto& bt : base->tracks)
                if (bt.id == baseTrackId[ti])
                    for (const auto& n : bt.notes)
                        if (!n.locked && inLockedBars(n)) baseIds.emplace(sameNote(n), n.id);
        for (const auto& [ci, k] : refs) {
            Note& n = cells[ci].notes[k];
            const auto same = baseIds.empty() ? baseIds.end() : baseIds.find(sameNote(n));
            if (same == baseIds.end()) {
                n.id = next++;
            } else {
                n.id = same->second;
                baseIds.erase(same);
            }
        }
    }
    c.nextId = next;
    for (const auto& x : cells) {
        if (lockedTrack[x.track]) continue;  // copied wholesale above
        auto& notes = c.tracks[x.track].notes;
        notes.insert(notes.end(), x.notes.begin(), x.notes.end());
    }
    // MG-1465: controller curves, before the patches so that exact events replace them and CLEAR CONTROLS removes them
    for (std::size_t ti = 0; ti < doc.tracks.size(); ++ti)
        for (const SectionOverride& o : doc.tracks[ti].overrides)
            for (const ArrangementSection& sec : a.sections)
                if (!lockedTrack[ti] && sec.name == o.section)
                    for (const ControllerCurve& curve : o.controllers)
                        for (const ControlEvent& e : controllerCurve(curve, sec.startTick, sec.endTick, tl.ppq())) c.tracks[ti].controls.push_back(e);
    for (auto& t : c.tracks) t.sortEvents();

    // 7. patches (MG-155 rules, including their own lock checks)
    std::set<StableId> before;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) before.insert(n.id);
    auto pr = applyPatches(c, doc, tl);
    append(ds, pr.diagnostics);
    if (!pr.ok) return fail();
    out.patchReport = pr.report;
    std::size_t finalNotes = 0;
    for (const auto& t : c.tracks) finalNotes += t.notes.size();
    if (finalNotes > options.limits.maxNotes) {
        error(ds, "mgl.compile.too_large", "the plan would produce more than " + std::to_string(options.limits.maxNotes) + " notes", "/patches", doc.loc,
              "shorten the plan or use fewer patches");
        return fail();
    }

    // MG-4839: one note for the song at its first mark. A mark is a label; the notes keep their length and velocity.
    const auto marked = [&]() -> std::pair<std::size_t, const PatchOp*> {
        for (std::size_t p = 0; p < doc.patches.size(); ++p)
            for (const PatchOp& op : doc.patches[p].ops)
                if (op.articulation && *op.articulation != "normal") return {p, &op};
        return {0, nullptr};
    }();
    if (marked.second) {
        std::string word = *marked.second->articulation;
        for (char& ch : word) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        note(ds, kMarkOnlyCode, "ARTICULATION " + word + " is " + kMarkOnlyText, idx("patches", marked.first), marked.second->loc);
    }

    append(ds, trackPromiseDiagnostics(doc, c, tl));  // MG-1404

    // 7b. song key map from MODULATE (after generation, so the notes never depend on it)
    if (doc.scale) c.key.scale = doc.key ? doc.key->mode : KeySignature{}.scale;  // MG-1404: the notes used SCALE, the song is in KEY
    applyKeyMap(c, harm, tl);

    // 8. score validation and provenance
    const auto vd = validateComposition(c);
    if (mg::hasErrors(vd)) {
        std::string report = formatDiagnostics(vd);  // MG-166: one line (diagnostics are single-line, terminal-safe text)
        while (!report.empty() && (report.back() == '\n' || report.back() == '\r')) report.pop_back();
        for (std::size_t k = report.find('\n'); k != std::string::npos; k = report.find('\n', k)) report.replace(k, 1, "; ");
        std::erase(report, '\r');
        error(ds, "mgl.compile.invalid_score", "the compiled composition is not valid: " + report, "", doc.loc,
              "check explicit channels, programs and patches");
        return fail();
    }
    c.seed = options.seed;
    c.metadata[kPlanCompilerMetadata] = kCompilerId;
    if (doc.genre) c.metadata["mgl.genre"] = *doc.genre;  // MG-1396: `analyze` compares it with the brief
    if (doc.style) c.metadata["mgl.style"] = *doc.style;  // MG-1959: `mgl validate --brief` compares it with the brief
    c.metadata["mgl.seed"] = std::to_string(options.seed);
    if (doc.tuning && !recordTuning(doc, c, ds)) return fail();  // MG-1424
    if (!doc.tuning && base && !keepTuning(doc, *base, c, ds)) return fail();  // MG-4818
    if (base) {  // MG-3558: the region locks stay with the song; MG-4036: so does its origin
        if (const auto locks = base->metadata.find(kRegionLocksKey); locks != base->metadata.end()) c.metadata[kRegionLocksKey] = locks->second;
        keepImportOrigin(c, *base);
        keepSongRights(c, *base);  // MG-4351
        KeepPrivateMarks rebuilt;
        rebuilt.rebuilt = true;
        keepPrivateMarks(*base, c, rebuilt);
    }
    if (doc.privateText) markWholeSongPrivate(c);  // MG-4340: written from a song with private parts
    // MG-1539 / MG-760: the compile switches that change the notes are stored with the song (only when not the
    // default, so every existing song keeps its bytes), so a later replay of the stored plan gives the same notes.
    if (options.followChords) c.metadata["mgl.follow_chords"] = "on";
    if (tensionApart) c.metadata[kSoundRulesMetadata] = "3";  // MG-3833
    else if (newSoundRules) c.metadata[kSoundRulesMetadata] = "2";  // MG-3487
    if (options.songTheme) c.metadata["mgl.theme_stream"] = "song";  // MG-1474
    gen::storePadBassGuard(c, guard);  // MG-1544
    if (voicingHeard) c.metadata[kVoicingMetadataKey] = "heard";  // MG-1518
    else c.metadata.erase(kVoicingMetadataKey);
    if (const auto* tuning = planTuning(doc)) c.metadata[theory::kLowTunedMetadata] = tuning->id;  // MG-3538: for the range checks of the song
    if (options.drumFeelPercent > 0) c.metadata["mgl.drum_feel"] = std::to_string(options.drumFeelPercent);  // MG-2072
    if (options.engineMode != gen::EngineMode::Default) c.metadata["mgl.engine_mode"] = gen::engineModeName(options.engineMode);
    c.metadata["mgl.source_sha256"] = sha256Hex(dumpCanonical(doc));

    if (base) nameDroppedControllers(ds, doc, *base, c, lockedTrack);  // MG-3562

    // 9. source map
    auto& sm = out.sourceMap.entries;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        SourceMapEntry e;
        e.kind = SourceKind::Track;
        e.scorePath = idx("tracks", ti);
        e.astPath = idx("tracks", ti);
        e.location = doc.tracks[ti].loc;
        e.origin = lockedTrack[ti] ? "base_lock" : "plan";
        sm.push_back(std::move(e));
    }
    for (std::size_t si = 0; si < c.sections.size(); ++si) {
        SourceMapEntry e;
        e.kind = SourceKind::Section;
        e.scorePath = idx("sections", si);
        e.astPath = idx("sections", si);
        e.location = doc.sections[si].loc;
        e.origin = c.sections[si].locked && base ? "base_lock" : "plan";
        sm.push_back(std::move(e));
    }
    std::map<std::string, std::size_t> harmonyIndex;
    for (std::size_t h = 0; h < doc.harmonies.size(); ++h) harmonyIndex.emplace(doc.harmonies[h].name, h);
    for (std::size_t k = 0; k < c.chords.size(); ++k) {
        SourceMapEntry e;
        e.kind = SourceKind::Chord;
        e.scorePath = idx("chords", k);
        const std::string hname = k < harm.spans.size() ? harm.spans[k].harmony : std::string();
        auto it = harmonyIndex.find(hname);
        const std::size_t h = it == harmonyIndex.end() ? 0 : it->second;
        e.astPath = idx("harmonies", h);
        if (h < doc.harmonies.size()) e.location = doc.harmonies[h].loc;
        e.origin = "harmony:" + hname;
        sm.push_back(std::move(e));
    }
    std::set<StableId> present;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) present.insert(n.id);
    for (const auto& x : cells) {
        SourceMapEntry e;
        e.kind = SourceKind::Notes;
        e.scorePath = idx("tracks", x.track);
        e.astPath = x.origin == "base_lock" ? std::string() : x.astPath;
        e.location = x.origin == "base_lock" ? SourceLocation{} : x.loc;
        e.origin = x.origin;
        e.section = x.section;
        const auto& src = lockedTrack[x.track] ? c.tracks[x.track].notes : x.notes;
        for (const auto& n : src)
            if (present.count(n.id) && (x.origin == "base_lock" || before.count(n.id))) e.noteIds.push_back(n.id);
        std::sort(e.noteIds.begin(), e.noteIds.end());
        e.noteIds.erase(std::unique(e.noteIds.begin(), e.noteIds.end()), e.noteIds.end());
        if (!e.noteIds.empty()) sm.push_back(std::move(e));
    }
    // notes added by patches: attributed to the first patch of that track whose region contains them
    std::map<std::size_t, std::vector<StableId>> byPatch;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        for (const auto& n : c.tracks[ti].notes) {
            if (before.count(n.id)) continue;
            std::size_t owner = doc.patches.size();
            for (std::size_t p = 0; p < doc.patches.size() && owner == doc.patches.size(); ++p) {
                const auto& ps = doc.patches[p];
                if (ps.track != c.tracks[ti].name) continue;
                auto rs = tl.barStart(ps.from), re = tl.barStart(ps.to + 1);
                if (rs.ok() && re.ok() && n.start >= rs.value() && n.end() <= re.value()) owner = p;
            }
            if (owner < doc.patches.size()) byPatch[owner].push_back(n.id);
        }
    for (auto& [p, ids] : byPatch) {
        SourceMapEntry e;
        e.kind = SourceKind::Notes;
        std::size_t ti = 0;
        for (; ti < c.tracks.size(); ++ti)
            if (c.tracks[ti].name == doc.patches[p].track) break;
        e.scorePath = idx("tracks", ti);
        e.astPath = idx("patches", p);
        e.location = doc.patches[p].loc;
        e.origin = "patch";
        std::sort(ids.begin(), ids.end());
        e.noteIds = std::move(ids);
        sm.push_back(std::move(e));
    }
    if (options.songTheme) out.phraseStructure = labelPhrases(std::move(pendingPhrases));  // MG-1474
    // MG-2639: the evidence of every cadence point, from the same points and checks as the MG-673 warning.
    for (std::size_t ci = 0; ci < cadences.size(); ++ci) {
        const CadencePoint& cp = cadences[ci];
        CadenceEvidence ev;
        ev.type = cp.type;
        ev.harmony = cp.harmony;
        ev.startTick = cp.start;
        ev.endTick = cp.end;
        const int bar0 = c.timeMap.tickToBar(cp.start).bar;
        ev.bar = bar0 + 1;
        Tick sectionStart = 0;
        for (const ArrangementSection& as : a.sections)
            if (cp.start >= as.startTick && cp.start < as.endTick) {
                ev.section = as.name;
                sectionStart = as.startTick;
                break;
            }
        ev.phrase = 0;
        for (const CadencePoint& other : cadences)
            if (other.harmony == cp.harmony && other.start >= sectionStart && other.start <= cp.start) ++ev.phrase;
        KeySignature key = c.key;
        int from = -1;
        for (const KeyChange& kc : c.keyChanges)
            if (kc.bar <= bar0 && kc.bar >= from) {
                key = kc.key;
                from = kc.bar;
            }
        static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        ev.key = std::string(kNames[((key.tonic % 12) + 12) % 12]) + " " + key.scale;
        for (const ChordSpan& sp : harm.spans) {
            if (sp.start == cp.start) {
                ev.arrival = {sp.text, sp.symbol, sp.root};
                if (!sp.key.tonic.empty()) ev.planKey = sp.key;  // MG-4137: names are read in this key
            }
            if (cp.prevStart >= sectionStart && sp.start == cp.prevStart) ev.approach = CadenceChordEvidence{sp.text, sp.symbol, sp.root};
        }
        ev.targets = cadenceTargets(cp);
        ev.tracks = std::move(cadenceTracks[ci]);
        std::stable_sort(ev.tracks.begin(), ev.tracks.end(), [](const CadenceTrackEvidence& x, const CadenceTrackEvidence& y) { return x.trackIndex < y.trackIndex; });
        bool anyNote = false, missed = false;
        for (const auto& t : ev.tracks) {
            anyNote = anyNote || t.outcome != "no_note";
            missed = missed || t.outcome == "missed";
        }
        ev.realised = anyNote && !missed;
        out.cadenceEvidence.push_back(std::move(ev));
    }
    out.composition = std::move(c);
    return out;
}
}  // namespace

std::vector<NoteWarning> noteWarnings(const Document& plan, const Composition& song) {
    std::vector<Diagnostic> notes;
    const auto filled = applyGenreDefaults(plan, notes);
    return filledNoteWarnings(filled ? *filled : plan, song);
}

Result<midi::doc::BarScope> planCellBars(const Document& doc, const std::string& track, const std::string& section) {
    using R = Result<midi::doc::BarScope>;
    if (std::none_of(doc.tracks.begin(), doc.tracks.end(), [&](const TrackStmt& t) { return t.name == track; }))
        return R::fail("smf.scope.unknown_cell", "the plan has no TRACK " + track);
    const auto timeline = buildTimeline(doc);
    if (!timeline.ok()) return R::fail(timeline.diagnostics.front().code, timeline.diagnostics.front().message);
    int bar = 1;  // MGL bar of the section's first bar
    for (const auto& s : doc.sections) {
        if (s.name == section) {
            const int first = timeline.timeline->scoreBar(bar) + 1;  // score bars count from 0, file bars from 1
            return midi::doc::BarScope{track, first, first + s.bars - 1};
        }
        bar += s.bars;
    }
    return R::fail("smf.scope.unknown_cell", "the plan has no SECTION " + section);
}

RequestProjection toComposeRequest(const Document& doc, std::uint64_t seed) {
    RequestProjection out;
    auto& ds = out.diagnostics;
    const char* code = "mgl.compile.request_lossy";
    auto lossy = [&](const std::string& path, const std::string& what) { note(ds, code, what + " cannot be expressed by the compose request", path, doc.loc); };
    for (const auto& d : validateSemantics(doc).diagnostics)
        if (d.severity == Severity::Error) ds.push_back(d);
    gen::ComposeRequest& r = out.request;
    r.seed = seed;
    if (doc.title) r.title = *doc.title;
    if (doc.genre) r.preset = *doc.genre;
    if (!doc.tempos.empty()) r.tempo = doc.tempos[0].bpm;
    for (std::size_t i = 1; i < doc.tempos.size(); ++i) lossy(idx("tempos", i), "tempo change");
    if (doc.key)
        if (auto pc = theory::pitchClassFromName(doc.key->tonic); pc.ok()) r.key = KeySignature{pc.value(), doc.key->mode};
    if (!doc.meters.empty()) { r.meterNumerator = doc.meters[0].numerator; r.meterDenominator = doc.meters[0].denominator; }
    for (std::size_t i = 1; i < doc.meters.size(); ++i) lossy(idx("meters", i), "meter change");
    if (doc.ppq && *doc.ppq != 480) lossy("/ppq", "PPQ other than 480");
    if (doc.pickup) lossy("/pickup", "pickup");
    if (doc.scale) lossy("/scale", "scale beside the key");
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const auto& s = doc.sections[i];
        // Section TENSION is carried as the declared section tension and realized by composeSong (research mismatch item 14).
        r.sections.push_back(gen::FormSection{s.name, s.type.value_or("custom"), s.bars, s.energy.value_or(0.5), s.tension});
        if (s.energyTo) lossy(idx("sections", i) + "/energy_to", "energy ramp");
        if (s.velocity) lossy(idx("sections", i) + "/velocity", "velocity curve");
        if (!s.levels.empty()) lossy(idx("sections", i) + "/levels", "levels of single bars");
        if (s.harmony) lossy(idx("sections", i) + "/harmony", "section harmony");
    }
    if (doc.sections.empty()) lossy("/sections", "a plan without sections (the preset form is used)");
    if (!doc.harmonies.empty()) lossy("/harmonies", "plan harmony (the song engine generates its own)");
    if (!doc.themes.empty()) lossy("/themes", "themes");
    if (!doc.phrases.empty()) lossy("/phrases", "phrases");
    if (!doc.patches.empty()) lossy("/patches", "exact-note patches");
    std::set<TrackRole> roles;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = idx("tracks", i);
        const TrackRole role = planRole(t);
        if (roles.count(role)) {
            lossy(p, "a second " + roleName(role) + " track (" + t.name + ")");
            continue;
        }
        roles.insert(role);
        r.roles.push_back(role);
        if (t.engine) r.strategyOverride[role] = *t.engine;
        else lossy(p, "track " + t.name + " without ENGINE (the preset strategy for its role is used)");
        if (t.registerLow || t.registerHigh) lossy(p + "/register", "register");
        if (!t.params.empty()) lossy(p + "/params", "engine parameters");
        if (!t.overrides.empty()) lossy(p + "/overrides", "section overrides");
        if (t.instrument) lossy(p + "/instrument", "instrument");
        if (t.channel) lossy(p + "/channel", "channel");
        if (t.program) lossy(p + "/program", "program");
        if (!t.drumMap.empty()) lossy(p + "/drum_map", "drum map");
        if (t.maxLeap) lossy(p + "/max_leap", "leap limit");
        if (!t.sections.empty()) lossy(p + "/sections", "section membership");
        if (t.theme) lossy(p + "/theme", "track theme");
        if (t.follow) lossy(p + "/follow", "follow");
        if (t.variation) lossy(p + "/variation", "variation");
        if (t.density) lossy(p + "/density", "density");
    }
    return out;
}

Json cadenceEvidenceJson(const std::vector<CadenceEvidence>& evidence) {  // MG-2639
    auto chord = [](const CadenceChordEvidence& ch) {
        Json j = Json::object();
        j["text"] = ch.text;
        j["symbol"] = ch.symbol;
        j["root"] = Json(ch.root);
        return j;
    };
    Json out = Json::array();
    for (const auto& e : evidence) {
        Json j = Json::object();
        j["type"] = e.type;
        j["harmony"] = e.harmony;
        j["section"] = e.section;
        j["phrase"] = Json(e.phrase);
        j["bar"] = Json(e.bar);
        j["start_tick"] = Json(static_cast<std::int64_t>(e.startTick));
        j["end_tick"] = Json(static_cast<std::int64_t>(e.endTick));
        j["key"] = e.key;
        j["approach"] = e.approach ? chord(*e.approach) : Json();
        j["arrival"] = chord(e.arrival);
        Json targets = Json::array();
        for (int t : e.targets) targets.push(Json(t));
        j["targets"] = targets;
        j["realised"] = Json(e.realised);
        Json tracks = Json::array();
        for (const auto& t : e.tracks) {
            Json tj = Json::object();
            tj["track"] = t.track;
            tj["outcome"] = t.outcome;
            if (t.hasNote) {
                Json n = Json::object();
                n["pitch"] = Json(t.pitch);
                n["tick"] = Json(static_cast<std::int64_t>(t.tick));
                n["bar"] = Json(t.bar);
                n["length"] = Json(static_cast<std::int64_t>(t.length));
                tj["note"] = n;
            } else {
                tj["note"] = Json();
            }
            tracks.push(tj);
        }
        j["tracks"] = tracks;
        out.push(j);
    }
    return out;
}

}  // namespace mg::mgl
