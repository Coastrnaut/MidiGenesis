// MGL plan lint (MG-619). Contract: specs/619-mg-619-mgl-plan-lint/contracts/lint.md.
#include "midigenesis/mgl/lint.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/theme_follow.h"
#include "midigenesis/mgl/theme_tiles.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/mgl/warning_place.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

const char* kNames = "lint.names.duplicate";
const char* kChannels = "lint.channels.budget";
const char* kRoleGate = "lint.range.role_gate";
const char* kEngineMin = "lint.register.engine_minimum";
const char* kMissingRegister = "lint.register.missing";
const char* kBand = "lint.band.sustained_overlap";
const char* kBarSum = "lint.theme.bar_sum";
const char* kBarline = "lint.theme.barline_crossing";
const char* kLoop = "lint.theme.loop_length";
const char* kSectionLength = "lint.theme.section_length";
const char* kStrongBeat = "lint.theme.strong_beat_chord";
const char* kDirective = "lint.directive.no_effect";  // MG-637
const char* kKeyMismatch = "lint.theme.key_mismatch";  // MG-3760
const char* kEnginePrecondition = "lint.engine.precondition";  // MG-3793
const char* kCadence = "lint.harmony.cadence_not_realised";  // MG-4837

constexpr int kMaxProbeSpan = 60;
constexpr std::uint64_t kProbeSeed = 619;

bool isDrumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

// Same resolution as the arrangement (src/mgl/arrangement.cpp resolveRole): ROLE, else the INSTRUMENT's role, else Other.
TrackRole resolveRole(const TrackStmt& t) {
    if (t.role) {
        auto r = roleFromName(*t.role);
        if (r.ok()) return r.value();
    }
    if (t.instrument) {
        auto p = theory::findInstrument(*t.instrument);
        if (p.ok()) return p.value().role;
    }
    return TrackRole::Other;
}

// The range the hard gate checks a track's notes against (MG-618, analysis.cpp hardGate; MG-4139 instrumentForRangeCheck):
// the catalogued instrument of the track's compiled GM program, else the role default. The program is resolved as the arrangement does
// (src/mgl/arrangement.cpp resolveProgram): PROGRAM, else the INSTRUMENT's program, else the role default's.
// This is the single place the lint reads the gate range from.
const theory::InstrumentProfile& gateRange(const TrackStmt& t, TrackRole role, const theory::LowTuning* tuning) {
    int program = theory::defaultInstrumentFor(role).program;
    if (t.program) program = *t.program;
    else if (t.instrument)
        if (auto p = theory::findInstrument(*t.instrument); p.ok()) program = p.value().program;
    // MG-4139 T025: the hard gate's own lookup (version 2): the tuning, the program's entry, the program catalogued under
    // another role (a cello in the bass role is a cello), then the role default.
    return *theory::instrumentForRangeCheck(tuning, role, program).profile;
}

// Range an engine track generates in when it has no REGISTER (compiler.cpp: the instrument, else the role default).
std::pair<int, int> defaultGenerationRange(const TrackStmt& t, TrackRole role) {
    if (t.instrument) {
        auto p = theory::findInstrument(*t.instrument);
        if (p.ok()) return {p.value().low, p.value().high};
    }
    const auto& d = theory::defaultInstrumentFor(role);
    return {d.low, d.high};
}

std::string pitchName(int midi) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (midi < 0 || midi > 127) return std::to_string(midi);
    return std::string(names[midi % 12]) + std::to_string(midi / 12 - 1);
}
// MG-1723: a theme note named as the plan writes it (Bb4 stays Bb4) when the theme is a plain written motif and the
// k-th token spells this very pitch; otherwise the sharp name.
std::string writtenPitchName(const Document& doc, const std::string& theme, std::size_t k, int pitch) {
    for (const auto& th : doc.themes) {
        if (th.name != theme) continue;
        if (th.from || th.intervals || !th.transforms.empty() || k >= th.motif.size()) break;
        const std::string& tok = th.motif[k];
        if (tok.empty()) break;
        static const int base[] = {9, 11, 0, 2, 4, 5, 7};  // A..G
        const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(tok[0])));
        if (letter < 'A' || letter > 'G') break;
        int pc = base[letter - 'A'];
        std::size_t i = 1;
        for (; i < tok.size() && (tok[i] == '#' || tok[i] == 'b'); ++i) pc += tok[i] == '#' ? 1 : -1;
        if (i >= tok.size()) break;
        const bool negative = tok[i] == '-';
        if (negative) ++i;
        if (i >= tok.size() || tok.size() - i > 2) break;
        int octave = 0;
        bool digits = true;
        for (; i < tok.size(); ++i) {
            if (!std::isdigit(static_cast<unsigned char>(tok[i]))) { digits = false; break; }
            octave = octave * 10 + (tok[i] - '0');
        }
        if (!digits) break;
        if (negative) octave = -octave;
        if ((octave + 1) * 12 + pc == pitch) return tok;
        break;
    }
    return pitchName(pitch);
}
std::string pcName(int pc) {
    static const char* names[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return names[((pc % 12) + 12) % 12];
}
std::string rangeText(int lo, int hi) { return pitchName(lo) + ".." + pitchName(hi) + " (" + std::to_string(lo) + ".." + std::to_string(hi) + ")"; }
std::string ratText(const Rational& r) { return r.den == 1 ? std::to_string(r.num) : std::to_string(r.num) + "/" + std::to_string(r.den); }
std::string join(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : sep) + s;
    return out;
}
std::string tpath(std::size_t i) { return "/tracks/" + std::to_string(i); }

std::optional<std::pair<int, int>> trackRegister(const TrackStmt& t) {
    if (!t.registerLow || !t.registerHigh) return std::nullopt;
    auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh);
    if (!lo.ok() || !hi.ok() || lo.value() > hi.value()) return std::nullopt;
    return std::make_pair(lo.value(), hi.value());
}

// Engines a track can run: its ENGINE and every section override ENGINE (in declaration order, unique).
std::vector<std::string> trackEngines(const TrackStmt& t) {
    std::vector<std::string> out;
    if (t.engine) out.push_back(*t.engine);
    for (const auto& o : t.overrides)
        if (o.engine && std::find(out.begin(), out.end(), *o.engine) == out.end()) out.push_back(*o.engine);
    return out;
}

// Whole notes per bar of the meter in force at an MGL bar (single-meter plans: the only meter; default 4/4).
Rational barLength(const Document& doc, int bar) {
    int num = 4, den = 4;
    for (const auto& m : doc.meters)
        if (!m.bar || *m.bar <= bar) { num = m.numerator; den = m.denominator; }
    return Rational(num, den);
}
int meterNumerator(const Document& doc, int bar) {
    int num = 4;
    for (const auto& m : doc.meters)
        if (!m.bar || *m.bar <= bar) num = m.numerator;
    return num;
}

struct Collector {
    std::vector<LintFinding> out;
    // MG-4024: by rule and subject, the finding that was reported and every tick at which it holds. A subject is named once; what
    // is dropped still counts as a place of the one that is named.
    std::map<std::pair<std::string, std::string>, std::pair<std::size_t, std::set<Tick>>> seen;
    void add(const char* rule, Severity sev, const SourceLocation& loc, std::string path, std::string message, std::string hint, std::string track = {},
             std::string section = {}, std::string theme = {}, std::string dedupe = {}, std::optional<Tick> at = {}) {
        if (!dedupe.empty()) {
            const auto [known, first] = seen.try_emplace(std::pair<std::string, std::string>(rule, dedupe), out.size(), std::set<Tick>{});
            if (at) known->second.second.insert(*at);
            if (!first) {
                if (auto& place = out[known->second.first].place; at && place) place->places = known->second.second.size();
                return;
            }
        }
        LintFinding f;
        f.rule = rule;
        f.severity = sev;
        f.location = loc;
        f.path = std::move(path);
        f.message = sanitizeText(message);
        f.hint = sanitizeText(hint);
        f.track = std::move(track);
        f.section = std::move(section);
        f.theme = std::move(theme);
        if (at) {
            f.place = WarningPlace{};
            f.place->lane = f.track;
            f.place->tick = *at;
            f.place->places = 1;
        }
        out.push_back(std::move(f));
    }
};

// ---------------- names and channels ----------------

template <class T>
void duplicates(Collector& c, const std::vector<T>& items, const char* kind, const char* plural, std::map<std::string, std::pair<std::string, int>>* shared = nullptr) {
    std::map<std::string, int> first;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        int prevLine = -1;
        std::string prevKind = kind;
        if (auto f = first.find(it.name); f != first.end()) prevLine = f->second;
        else if (shared) {
            if (auto s = shared->find(it.name); s != shared->end()) { prevLine = s->second.second; prevKind = s->second.first; }
        }
        if (prevLine >= 0) {
            c.add(kNames, Severity::Error, it.loc, "/" + std::string(plural) + "/" + std::to_string(i),
                  std::string(kind) + " name '" + it.name + "' is already used by the " + prevKind + " declared" +
                      (prevLine > 0 ? " on line " + std::to_string(prevLine) : " earlier"),
                  "rename this " + std::string(kind) + " (for example " + it.name + "_2) and update the references that mean it, or merge the two declarations");
            continue;
        }
        first.emplace(it.name, it.loc.line);
    }
    if (shared)
        for (const auto& [n, line] : first) shared->emplace(n, std::make_pair(std::string(kind), line));
}

void checkNames(Collector& c, const Document& doc) {
    duplicates(c, doc.sections, "section", "sections");
    duplicates(c, doc.harmonies, "harmony", "harmonies");
    std::map<std::string, std::pair<std::string, int>> motifNames;  // themes and phrases share one namespace
    duplicates(c, doc.themes, "theme", "themes", &motifNames);
    duplicates(c, doc.phrases, "phrase", "phrases", &motifNames);
    duplicates(c, doc.tracks, "track", "tracks");
}

void checkChannels(Collector& c, const Document& doc) {
    std::set<int> explicitMelodic;
    std::vector<std::size_t> needing;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const auto& t = doc.tracks[i];
        if (t.channel) {
            if (*t.channel >= 1 && *t.channel <= 16 && *t.channel != 10) explicitMelodic.insert(*t.channel);
            continue;
        }
        if (!isDrumRole(resolveRole(t))) needing.push_back(i);
    }
    const auto assigned = assignChannels(doc);  // the arrangement's own assignment decides who runs out
    std::optional<std::size_t> firstWithout;
    for (std::size_t i : needing)
        if (i < assigned.channels.size() && assigned.channels[i] == 0) { firstWithout = i; break; }
    if (!firstWithout) return;
    const std::size_t free = 15 - std::min<std::size_t>(15, explicitMelodic.size());
    const auto& t = doc.tracks[*firstWithout];
    c.add(kChannels, Severity::Error, t.loc, tpath(*firstWithout),
          std::to_string(needing.size()) + " melodic tracks have no CHANNEL but only " + std::to_string(free) +
              " melodic MIDI channels are free (channel 10 is percussion); track '" + t.name + "' and later ones get none",
          "merge parts that never play together into one track (SECTIONS / IN <section> { ENGINE ... }), drop " +
              std::to_string(needing.size() - free) + " track(s), let tracks with the same PROGRAM share a channel with CHANNEL n, or, for a file that a DAW plays, "
              "write CHANNELS REPEAT above the tracks",
          t.name);
}

// ---------------- ranges and registers ----------------

void checkRanges(Collector& c, const Document& doc, const MotifResolution& motifs) {
    const theory::LowTuning* tuning = planTuning(doc);
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const auto& t = doc.tracks[i];
        const TrackRole role = resolveRole(t);
        if (isDrumRole(role)) continue;
        const auto& gate = gateRange(t, role, tuning);
        const std::string roleText = "the " + roleName(role) + " role";
        if (auto reg = trackRegister(t); reg && !trackEngines(t).empty()) {
            if (reg->first < gate.low || reg->second > gate.high) {
                const int lo = std::clamp(reg->first, gate.low, gate.high), hi = std::clamp(reg->second, gate.low, gate.high);
                c.add(kRoleGate, Severity::Error, t.loc, tpath(i) + "/register",
                      "track '" + t.name + "' REGISTER " + rangeText(reg->first, reg->second) + " leaves the range the hard gate checks for " + roleText + " (" +
                          gate.name + " " + rangeText(gate.low, gate.high) + ")",
                      "use REGISTER " + pitchName(lo) + ".." + pitchName(std::max(hi, lo)) + " or a ROLE whose range covers the part", t.name);
                c.out.back().tooLow = reg->first < gate.low;
            }
        }
        if (!t.engine && t.theme) {
            const std::vector<MotifNote>* notes = nullptr;
            if (auto m = motifs.motifs.find(*t.theme); m != motifs.motifs.end()) notes = &m->second.notes;
            else if (auto p = motifs.phrases.find(*t.theme); p != motifs.phrases.end()) notes = &p->second.notes;
            if (!notes) continue;
            int lo = 128, hi = -1;
            for (const auto& n : *notes)
                if (n.pitch) { lo = std::min(lo, *n.pitch); hi = std::max(hi, *n.pitch); }
            if (hi < 0 || (lo >= gate.low && hi <= gate.high)) continue;
            int shift = 0;
            if (lo < gate.low) shift = 12 * ((gate.low - lo + 11) / 12);
            else if (hi > gate.high) shift = -12 * ((hi - gate.high + 11) / 12);
            c.add(kRoleGate, Severity::Error, t.loc, tpath(i) + "/theme",
                  "track '" + t.name + "' plays THEME " + *t.theme + " in " + rangeText(lo, hi) + ", outside the range the hard gate checks for " + roleText +
                      " (" + gate.name + " " + rangeText(gate.low, gate.high) + ")",
                  (lo + shift >= gate.low && hi + shift <= gate.high ? "transpose the theme by " + std::to_string(shift) + " semitones (TRANSFORM TRANSPOSE)"
                                                                     : std::string("narrow the theme's range")) +
                      " or use a ROLE whose range covers it",
                  t.name, {}, *t.theme);
            c.out.back().tooLow = lo < gate.low;
        }
    }
}

void checkEngineRegisters(Collector& c, const Document& doc, const gen::GeneratorRegistry& reg) {
    std::map<std::tuple<std::string, int, int, int>, EngineProbe> cache;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const auto& t = doc.tracks[i];
        const TrackRole role = resolveRole(t);
        if (isDrumRole(role)) continue;
        const auto engines = trackEngines(t);
        if (engines.empty()) continue;
        const auto r = trackRegister(t);
        if (!r) {
            c.add(kMissingRegister, Severity::Warning, t.loc, tpath(i),
                  "track '" + t.name + "' runs engine " + engines.front() + " without REGISTER, so it may use the whole " +
                      rangeText(defaultGenerationRange(t, role).first, defaultGenerationRange(t, role).second) + " range",
                  "give it a REGISTER band of about 1-2 octaves that does not overlap the other parts (for example a lead G4..G5, a pad C3..G4)", t.name);
        }
        const auto [lo, hi] = r ? *r : defaultGenerationRange(t, role);
        for (const auto& e : engines) {
            if (!reg.contains(e)) continue;  // unknown engines are a validation error
            const RegisterFit fit = registerFit(e, role, lo, hi, reg, cache);  // MG-1972: names an engine that fits
            const EngineProbe& p = cache.at(std::make_tuple(e, static_cast<int>(role), lo, hi));
            if (!p.known || p.registerFeasible) continue;
            std::string hint = p.minimumSpan ? "widen REGISTER to at least " + std::to_string(*p.minimumSpan) + " semitones, e.g. " + pitchName(lo) + ".." +
                                                   pitchName(std::min(127, lo + *p.minimumSpan))
                                             : std::string("choose an engine that accepts this register");
            hint += registerFitSentence(fit);
            c.add(kEngineMin, Severity::Error, t.loc, tpath(i) + "/register",
                  "engine " + e + " refuses track '" + t.name + "' register " + rangeText(lo, hi) + " (" + std::to_string(hi - lo) + " semitones): " + p.failure,
                  hint, t.name, {}, {}, t.name + "|" + e);
            if (c.out.back().rule == kEngineMin && !c.out.back().place) {  // MG-4024: only where the track plays this engine
                c.out.back().place = WarningPlace{};
                c.out.back().place->engine = e;
            }
        }
    }
}

// ---------------- arrangement-level rules ----------------

struct ActiveCell {
    std::size_t track;
    std::size_t section;
    std::string engine;  // empty for theme cells
};

void checkBands(Collector& c, const Document& doc, const Arrangement& a, const gen::GeneratorRegistry& reg) {
    struct Part { std::size_t track; int lo, hi; };
    std::map<std::tuple<std::string, int, int, int>, EngineProbe> cache;
    auto sustained = [&](const std::string& engine, TrackRole role, int lo, int hi) {
        if (engine.empty() || !reg.contains(engine)) return false;
        auto key = std::make_tuple(engine, static_cast<int>(role), lo, hi);
        auto it = cache.find(key);
        if (it == cache.end()) it = cache.emplace(key, probeEngine(engine, role, lo, hi, reg)).first;
        return it->second.known && it->second.registerFeasible && it->second.meanPolyphony >= kSustainedPolyphony;
    };
    auto harmonyRole = [](TrackRole r) {
        return r == TrackRole::Pad || r == TrackRole::Strings || r == TrackRole::Chords || r == TrackRole::Piano || r == TrackRole::Guitar ||
               r == TrackRole::Other;
    };
    // pair (track a, track b) -> sections where both hold notes in one band
    std::map<std::pair<std::size_t, std::size_t>, std::vector<std::string>> pairs;
    std::map<std::pair<std::size_t, std::size_t>, Tick> firstShared;  // MG-4024: the start of the first of those sections
    for (std::size_t s = 0; s < a.sections.size(); ++s) {
        std::vector<Part> parts;
        for (const auto& cell : a.cells) {
            if (cell.section != s || cell.muted || cell.engine.empty() || cell.track >= doc.tracks.size()) continue;
            const auto& t = doc.tracks[cell.track];
            const TrackRole role = a.tracks[cell.track].role;
            if (!harmonyRole(role)) continue;
            const auto [lo, hi] = trackRegister(t) ? *trackRegister(t) : defaultGenerationRange(t, role);
            if (sustained(cell.engine, role, lo, hi)) parts.push_back({cell.track, lo, hi});
        }
        for (std::size_t x = 0; x < parts.size(); ++x)
            for (std::size_t y = x + 1; y < parts.size(); ++y) {
                const int overlap = std::min(parts[x].hi, parts[y].hi) - std::max(parts[x].lo, parts[y].lo);
                const int narrow = std::min(parts[x].hi - parts[x].lo, parts[y].hi - parts[y].lo);
                if (overlap <= 0 || narrow <= 0 || double(overlap) <= kBandOverlapShare * double(narrow)) continue;
                const std::pair<std::size_t, std::size_t> pair = std::minmax(parts[x].track, parts[y].track);
                pairs[pair].push_back(a.sections[s].name);
                firstShared.try_emplace(pair, a.sections[s].startTick);
            }
    }
    for (const auto& [ab, secs] : pairs) {
        const auto& ta = doc.tracks[ab.first];
        const auto& tb = doc.tracks[ab.second];
        const auto ra = trackRegister(ta) ? *trackRegister(ta) : defaultGenerationRange(ta, a.tracks[ab.first].role);
        const auto rb = trackRegister(tb) ? *trackRegister(tb) : defaultGenerationRange(tb, a.tracks[ab.second].role);
        c.add(kBand, Severity::Warning, tb.loc, tpath(ab.second),
              "sustained harmony parts '" + ta.name + "' " + rangeText(ra.first, ra.second) + " and '" + tb.name + "' " + rangeText(rb.first, rb.second) +
                  " share one band in " + join(secs),
              "keep one sustained harmony part per band per section: mute one of them there (IN " + secs.front() + " { MUTE }) or move one to its own band (" +
                  "for example above the lead or an octave lower)",
              tb.name, join(secs), {}, {}, firstShared.at(ab));
        c.out.back().place->places = secs.size();
    }
}

const std::vector<MotifNote>* motifNotes(const MotifResolution& m, const std::string& name, SourceLocation& loc, std::string& path, const Document& doc) {
    for (std::size_t i = 0; i < doc.themes.size(); ++i)
        if (doc.themes[i].name == name) { loc = doc.themes[i].loc; path = "/themes/" + std::to_string(i); break; }
    for (std::size_t i = 0; i < doc.phrases.size(); ++i)
        if (doc.phrases[i].name == name) { loc = doc.phrases[i].loc; path = "/phrases/" + std::to_string(i); break; }
    if (auto it = m.motifs.find(name); it != m.motifs.end()) return &it->second.notes;
    if (auto it = m.phrases.find(name); it != m.phrases.end()) return &it->second.notes;
    return nullptr;
}

// Theme names played by theme tracks (a THEME is ignored on a track with an ENGINE), in track order, unique.
std::vector<std::string> playedThemes(const Document& doc) {
    std::vector<std::string> out;
    for (const auto& t : doc.tracks)
        if (!t.engine && t.theme && std::find(out.begin(), out.end(), *t.theme) == out.end()) out.push_back(*t.theme);
    return out;
}

// MGL bar where a theme is first played: the first section (in plan order) of the first theme track playing it; bar 1 when
// unknown. Bar arithmetic for the theme uses the meter in force there.
int firstPlayedBar(const Document& doc, const std::string& theme) {
    for (const auto& t : doc.tracks) {
        if (t.engine || !t.theme || *t.theme != theme) continue;
        int bar = 1;
        for (const auto& s : doc.sections) {
            const bool plays = t.sections.empty() || std::find(t.sections.begin(), t.sections.end(), s.name) != t.sections.end();
            const bool muted = std::any_of(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& o) { return o.section == s.name && o.mute; });
            if (plays && !muted) return bar;
            bar += std::max(0, s.bars);
        }
    }
    return 1;
}

void checkThemeBars(Collector& c, const Document& doc, const MotifResolution& m) {
    for (const auto& name : playedThemes(doc)) {
        const MeterStmt* own = themeMeter(doc, name);  // MG-1400: a theme with its own METER is counted in those bars
        const Rational bar = own ? Rational(own->numerator, own->denominator) : barLength(doc, firstPlayedBar(doc, name));
        SourceLocation loc;
        std::string path;
        const auto* notes = motifNotes(m, name, loc, path, doc);
        if (!notes || notes->empty()) continue;
        const Rational total = totalLength(*notes);
        // MG-1478: the theme's upbeat (its PICKUP item) stands before beat 1 of the section.
        Rational upbeat(0, 1);
        const auto r = m.motifs.find(name);
        const bool hasUpbeat = r != m.motifs.end() && r->second.upbeatItems > 0;
        if (hasUpbeat)
            for (std::size_t k = 0; k < r->second.upbeatItems && k < notes->size(); ++k) upbeat = upbeat + (*notes)[k].length;
        // MG-1962: with an upbeat the bars are counted after it; a whole total (the last bar shortened by the upbeat) is
        // still accepted, so no theme that linted clean before is warned now. Without an upbeat nothing changes.
        const Rational body = hasUpbeat ? total - upbeat : total;
        const Rational bars = body / bar;
        if (bars.den != 1 && (!hasUpbeat || (total / bar).den != 1)) {
            const Rational whole(bars.num / bars.den + 1, 1);
            const Rational missing = whole * bar - body;
            c.add(kBarSum, Severity::Warning, loc, path,
                  "THEME " + name + " lasts " + ratText(body) + " whole notes" + (hasUpbeat ? " after its " + ratText(upbeat) + " upbeat" : std::string()) +
                      ", which is not a whole number of " + ratText(bar) + "-whole-note bars",
                  "add " + ratText(missing) + " (a rest or a longer last note) to fill " + std::to_string(whole.num) + " bar(s)" +
                      (bars.num / bars.den > 0 ? ", or shorten it to " + std::to_string(bars.num / bars.den) + " bar(s)" : std::string()),
                  {}, {}, name);
        }
        // MG-1478: an upbeat ends at a bar line, so the theme is counted from the start of the bar (or bars) that hold it.
        Rational pos(0, 1);
        std::int64_t barsBefore = 0;
        if (hasUpbeat) {
            const Rational q = upbeat / bar;
            barsBefore = (q.num + q.den - 1) / q.den;
            pos = Rational(barsBefore, 1) * bar - upbeat;
        }
        for (std::size_t k = 0; k < notes->size(); ++k) {
            const auto& n = (*notes)[k];
            const Rational q = pos / bar;
            const std::int64_t barIndex = q.num / q.den;  // floor (non-negative)
            const Rational inBar = pos - Rational(barIndex, 1) * bar;
            if (n.pitch && bar < inBar + n.length) {
                const Rational first = bar - inBar;
                c.add(kBarline, Severity::Warning, loc, path,
                      "THEME " + name + " note " + std::to_string(k + 1) + " (" + pitchName(*n.pitch) + ", " + ratText(n.length) + ") starts in bar " +
                          std::to_string(barIndex + 1 - barsBefore) + " and sounds past the bar line",
                      "split it at the bar line (" + ratText(first) + " then " + ratText(n.length - first) + ") or shorten it to " + ratText(first), {}, {}, name,
                      name + "|" + std::to_string(k));
                // MG-4024: the message counts the theme's bars; the place finds the song bar in which this note first sounds.
                WarningPlace noteAt;
                noteAt.namesKind = "theme";
                noteAt.namesName = name;
                noteAt.namesBar = static_cast<int>(barIndex + 1 - barsBefore);
                noteAt.themeItem = k;
                c.out.back().place = std::move(noteAt);
            }
            pos = pos + n.length;
        }
    }
}

void checkThemeHarmony(Collector& c, const Document& doc, const MotifResolution& m, const Arrangement& a, const MusicalTimeline& tl,
                       const HarmonyRealization& harm) {
    std::map<std::string, std::size_t> harmonyIndex;
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) harmonyIndex.emplace(doc.harmonies[i].name, i);
    std::optional<std::vector<ChordEvent>> chords;  // MG-620: score chords for FOLLOW HARMONY realization (built once)
    const KeySignature key = arrangementSkeleton(a, doc, tl).key;
    for (const auto& cell : a.cells) {
        if (cell.muted || !cell.engine.empty() || cell.track >= doc.tracks.size()) continue;
        const auto& t = doc.tracks[cell.track];
        if (t.engine || cell.theme.empty()) continue;  // MG-617: the cell's theme (section override THEME, else track THEME)
        const std::string* theme = &cell.theme;
        const auto& sec = a.sections[cell.section];
        SourceLocation loc;
        std::string path;
        const auto* notes = motifNotes(m, *theme, loc, path, doc);
        if (!notes || notes->empty()) continue;
        const Rational bar = barLength(doc, sec.startBar);
        const Rational lenBars = placedThemeLength(doc, *theme, totalLength(*notes), bar) / bar;
        const std::string hname = sec.harmony.value_or("main");
        const bool wholeBars = lenBars.den == 1 && lenBars.num > 0;
        // MG-620: one fit predicate with the validator (mgl.compile.theme_loop), also for themes that are not whole bars.
        if (auto h = harmonyIndex.find(hname); h != harmonyIndex.end() && lenBars.num > 0) {
            const auto loop = static_cast<std::int64_t>(expandHarmonyBars(doc.harmonies[h->second]).size());
            if (loop > 0 && !themeFitsLoop(lenBars, Rational(loop, 1))) {
                const std::string len = wholeBars ? std::to_string(lenBars.num) : ratText(lenBars);
                c.add(kLoop, Severity::Warning, loc, path,
                      "THEME " + *theme + " is " + len + " bars but harmony " + hname + " loops every " + std::to_string(loop) +
                          " bars, so the melody drifts against the chords (track '" + t.name + "')",
                      "make the theme " + std::to_string(loop) + " bars (or a multiple or divisor of it), or change the harmony loop" +
                          std::string(followsHarmony(t) ? "" : ", or add FOLLOW HARMONY to the track"),
                      t.name, sec.name, *theme, *theme + "|" + hname, sec.startTick);
            }
        }
        if (wholeBars && sec.bars % lenBars.num != 0)
            c.add(kSectionLength, Severity::Warning, cell.section < doc.sections.size() ? doc.sections[cell.section].loc : loc,
                  "/sections/" + std::to_string(cell.section),
                  "section " + sec.name + " is " + std::to_string(sec.bars) + " bars, not a whole number of " + std::to_string(lenBars.num) + "-bar THEME " +
                      *theme + " cycles, so the theme is cut mid-phrase (track '" + t.name + "')",
                  "make the section a multiple of " + std::to_string(lenBars.num) + " bars or use a theme that fits it", t.name, sec.name, *theme,
                  sec.name + "|" + *theme, sec.startTick);
        // strong beats: tile the theme from the section start as the compiler does; a FOLLOW HARMONY theme track is
        // checked on its realized pitches (MG-620, the compiler's realization).
        std::vector<Note> realized;
        std::size_t repeatsFrom = 0;  // MG-2796: the first note of the second statement
        const auto tiled = tileTheme(doc, m, *theme, *notes, sec, tl);
        if (!tiled) return;  // inexact rhythm: the compiler reports it
        for (const ThemeTile& tile : *tiled) {
            Note rn;
            rn.start = tile.start;
            rn.duration = tile.length;
            rn.pitch = tile.pitch;
            realized.push_back(rn);
            if (tile.statement == 0) repeatsFrom = realized.size();
        }
        // MG-3760: the compiler's KEY_CHANGE FOLLOW move (default) before FOLLOW HARMONY
        if (doc.key && t.keyChange.value_or("follow") != "keep") followKeyChanges(realized, harm.spans, key.tonic);
        if (followsHarmony(t)) {
            if (!chords) chords = toChordEvents(harm);
            followHarmony(realized, *chords, tl, key, t.follow->mode.value_or(FollowMode::Snap));
        } else if (repeatsLoopBlindly(doc, t, a.tracks[cell.track], sec, *theme, *notes, tl)) {  // MG-2796, as the compiler does by default
            if (!chords) chords = toChordEvents(harm);
            repeatsFollowHarmony(realized, repeatsFrom, *chords, tl, key);
        }
        for (std::size_t i = 0; i < tiled->size(); ++i) {
            const Tick pos = (*tiled)[i].start;
            const std::size_t k = (*tiled)[i].item;
            const int pitch = realized[i].pitch;
            {
                {
                    auto bp = tl.tickToPosition(pos);
                    if (bp.ok()) {
                        const auto& b = bp.value();
                        const bool strong = b.beat == Rational(1, 1) || (meterNumerator(doc, b.bar) == 4 && b.beat == Rational(3, 1));
                        if (strong) {
                            const ChordSpan* span = nullptr;
                            for (const auto& sp : harm.spans)
                                if (sp.start <= pos && pos < sp.end) { span = &sp; break; }
                            if (span && !span->pitchClasses.empty() &&
                                std::find(span->pitchClasses.begin(), span->pitchClasses.end(), pitch % 12) == span->pitchClasses.end()) {
                                std::vector<std::string> tones;
                                for (int pc : span->pitchClasses) tones.push_back(pcName(pc));
                                c.add(kStrongBeat, Severity::Warning, loc, path,
                                      "THEME " + *theme + " note " + std::to_string(k + 1) + " (" + writtenPitchName(doc, *theme, k, pitch) + ") falls on a strong beat over " +
                                          span->symbol + " in section " + sec.name + " (bar " + std::to_string(b.bar) + ", beat " + beatToString(b.beat) +
                                          ") and is not a chord tone",
                                      "use a chord tone (" + join(tones) + ") there, move the note off the strong beat, or change the chord", t.name,
                                      sec.name, *theme, *theme + "|" + std::to_string(k), pos);  // once per theme note (first chord it clashes with)
                            }
                        }
                    }
                }
            }
        }
    }
}

// MG-3760: a track with KEY_CHANGE KEEP plays its THEME or PHRASE as written under a modulation; name the pitch classes that are not in
// the key in force (one finding per track, section and theme: the first span of the section in another key).
void checkKeyMismatch(Collector& c, const Document& doc, const MotifResolution& m, const Arrangement& a, const HarmonyRealization& harm) {
    if (!doc.key) return;
    auto song = theory::pitchClassFromName(doc.key->tonic);
    if (!song.ok()) return;
    for (const auto& cell : a.cells) {
        if (cell.muted || !cell.engine.empty() || cell.theme.empty() || cell.track >= doc.tracks.size()) continue;
        const auto& t = doc.tracks[cell.track];
        if (t.keyChange.value_or("follow") != "keep") continue;
        const auto& sec = a.sections[cell.section];
        const ChordSpan* foreign = nullptr;
        for (const auto& sp : harm.spans)
            if (sp.start >= sec.startTick && sp.start < sec.endTick && keyChangeShift(harm.spans, song.value(), sp.start) != 0) {
                foreign = &sp;
                break;
            }
        if (!foreign) continue;
        auto tonic = theory::pitchClassFromName(foreign->key.tonic);
        auto scale = theory::findScale(foreign->key.mode);
        if (!tonic.ok() || !scale.ok()) continue;
        SourceLocation loc;
        std::string path;
        const auto* notes = motifNotes(m, cell.theme, loc, path, doc);
        if (!notes) continue;
        std::set<int> outside;
        for (const auto& n : *notes) {
            if (!n.pitch) continue;
            const int rel = ((*n.pitch - tonic.value()) % 12 + 12) % 12;
            if (std::find(scale.value().intervals.begin(), scale.value().intervals.end(), rel) == scale.value().intervals.end()) outside.insert(((*n.pitch % 12) + 12) % 12);
        }
        if (outside.empty()) continue;
        std::string names;
        for (int pc : outside) {
            std::string name = theory::midiPitchName(60 + pc);
            while (!name.empty() && (std::isdigit(static_cast<unsigned char>(name.back())) || name.back() == '-')) name.pop_back();
            names += (names.empty() ? "" : ", ") + name;
        }
        c.add(kKeyMismatch, Severity::Warning, t.loc, "/tracks/" + std::to_string(cell.track) + "/key_change",
              "THEME " + cell.theme + " in section " + sec.name + " (track '" + t.name + "') plays " + names + ", which " + (outside.size() == 1 ? "is" : "are") +
                  " not in " + foreign->key.tonic + " " + foreign->key.mode + " (KEY_CHANGE KEEP)",
              "remove KEY_CHANGE KEEP so the theme follows the modulation, or write the theme in the new key", t.name, sec.name, cell.theme,
              t.name + "|" + sec.name + "|" + cell.theme, std::max(foreign->start, sec.startTick));
    }
}

}  // namespace

const std::vector<std::string>& lintRules() {
    static const std::vector<std::string> rules{kNames,   kChannels, kRoleGate, kEngineMin,      kMissingRegister, kBand,
                                                kBarSum,  kBarline,  kLoop,     kSectionLength,  kStrongBeat, kDirective};
    return rules;
}

std::size_t LintReport::errors() const {
    return static_cast<std::size_t>(std::count_if(findings.begin(), findings.end(), [](const LintFinding& f) { return f.severity == Severity::Error; }));
}
std::size_t LintReport::warnings() const {
    return static_cast<std::size_t>(std::count_if(findings.begin(), findings.end(), [](const LintFinding& f) { return f.severity == Severity::Warning; }));
}

EngineProbe probeEngine(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& reg) {
    EngineProbe p;
    auto info = reg.info(engine);
    if (!info.ok() || !reg.enabled(engine)) return p;
    p.known = true;
    auto run = [&](int lo, int hi) {
        gen::StrategyInput in = gen::catalogFixtureInput(info.value());
        in.role = role;
        in.low = lo;
        in.high = hi;
        return reg.run(engine, in, RandomStream(kProbeSeed).substream("lint/" + engine));
    };
    auto isRegisterRefusal = [](const Error& e) {
        return e.code.find("infeasible") != std::string::npos &&
               (e.message.find("register") != std::string::npos || e.message.find("semitones") != std::string::npos);
    };
    auto r = run(low, high);
    if (!r.ok()) {
        if (!isRegisterRefusal(r.error())) { p.known = false; return p; }  // other refusals (bars, params) are not this rule's
        p.registerFeasible = false;
        p.failure = "[" + r.error().code + "] " + r.error().message;
        for (int span = std::max(0, high - low) + 1; span <= kMaxProbeSpan && low + span <= 127; ++span) {
            auto w = run(low, low + span);
            if (w.ok() || !isRegisterRefusal(w.error())) { p.minimumSpan = span; break; }
        }
        return p;
    }
    const auto& notes = r.value();
    if (notes.empty()) return p;
    const double ppq = double(gen::catalogFixtureContext().timeMap.ppq());
    double sum = 0;
    for (const auto& n : notes) sum += double(n.duration) / ppq;
    p.meanHoldQuarters = sum / double(notes.size());
    const double spanQuarters = 4.0 * double(gen::catalogFixtureInput(info.value()).bars);  // fixture: 4/4
    p.meanPolyphony = spanQuarters > 0 ? sum / spanQuarters : 0.0;
    return p;
}

RegisterFit registerFit(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& reg, ProbeCache& cache) {
    auto probe = [&](const std::string& e) -> const EngineProbe& {
        const auto key = std::make_tuple(e, static_cast<int>(role), low, high);
        auto it = cache.find(key);
        if (it == cache.end()) it = cache.emplace(key, probeEngine(e, role, low, high, reg)).first;
        return it->second;
    };
    RegisterFit f;
    f.engine = engine;
    f.role = role;
    f.low = low;
    f.high = high;
    const EngineProbe& p = probe(engine);
    f.known = p.known;
    f.feasible = !p.known || p.registerFeasible;
    f.minimumSpan = p.minimumSpan;
    if (f.feasible) return f;
    std::vector<std::string> candidates;
    auto add = [&](const std::string& id) {
        if (id != engine && std::find(candidates.begin(), candidates.end(), id) == candidates.end()) candidates.push_back(id);
    };
    for (const auto& id : gen::fallbackChain(role)) add(id);
    for (const auto& s : reg.list(true))
        if (std::find(s.roles.begin(), s.roles.end(), role) != s.roles.end()) add(s.id);
    for (const auto& id : candidates) {
        const EngineProbe& c = probe(id);
        if (c.known && c.registerFeasible) {  // its own probe says it plays this register
            f.fit = id;
            break;
        }
    }
    return f;
}

std::string registerFitSentence(const RegisterFit& f) {
    const std::string range = pitchName(f.low) + ".." + pitchName(f.high);
    if (f.fit) return "; or use " + *f.fit + ", which works in " + range;
    return "; no built-in engine of role " + roleName(f.role) + " works in " + range;
}

std::string registerFitMessage(const std::string& track, const RegisterFit& f) {
    std::string m = "engine " + f.engine + " cannot play track '" + track + "' in REGISTER " + pitchName(f.low) + ".." + pitchName(f.high) + " (" +
                    std::to_string(f.high - f.low) + " semitones); ";
    if (f.minimumSpan)
        m += "it needs at least " + std::to_string(*f.minimumSpan) + " semitones, e.g. " + pitchName(f.low) + ".." + pitchName(std::min(127, f.low + *f.minimumSpan));
    else
        m += "it refuses this register at every width up to " + std::to_string(kMaxProbeSpan) + " semitones";
    return m + registerFitSentence(f);
}

LintReport lintPlan(const Document& doc, const LintOptions& options) {
    const gen::GeneratorRegistry& reg = options.registry ? *options.registry : gen::GeneratorRegistry::builtin();
    LintReport report;
    Collector c;
    MotifOptions mo;
    mo.reportThemeGraph = false;
    const MotifResolution motifs = resolveMotifs(doc, mo);

    checkNames(c, doc);
    checkChannels(c, doc);
    checkRanges(c, doc, motifs);
    checkEngineRegisters(c, doc, reg);
    checkThemeBars(c, doc, motifs);
    for (const char* r : {kNames, kChannels, kRoleGate, kEngineMin, kMissingRegister, kBarSum, kBarline}) report.rulesRun.emplace_back(r);

    SemanticOptions so;
    so.registry = &reg;
    const auto sem = validateSemantics(doc, so);
    std::string reason;
    std::optional<MusicalTimeline> tl;
    std::optional<Arrangement> arrangement;
    std::optional<HarmonyRealization> harm;
    if (!sem.ok()) reason = "the plan has validation errors (fix them first)";
    else {
        auto t = buildTimeline(doc);
        if (!t.ok()) reason = "the plan's timeline is invalid";
        else {
            tl = *t.timeline;
            auto ar = compileArrangement(doc, *tl);
            auto h = realizeHarmony(doc, *tl);
            if (!ar.ok()) reason = "the arrangement cannot be built";
            else if (!h.ok()) reason = "the harmony cannot be realized";
            else { arrangement = *ar.arrangement; harm = std::move(h); }
        }
    }
    // MG-3760: lint.theme.key_mismatch runs, and is listed, only for a plan with a track that says KEY_CHANGE KEEP, so the reports of
    // every other plan (and lintRules(), which pinned experiment prompts quote) stay as they were.
    const bool keeps = std::any_of(doc.tracks.begin(), doc.tracks.end(), [](const TrackStmt& t) { return t.keyChange.value_or("follow") == "keep"; });
    if (keeps) {
        if (arrangement) {
            checkKeyMismatch(c, doc, motifs, *arrangement, *harm);
            report.rulesRun.emplace_back(kKeyMismatch);
        } else {
            report.rulesSkipped.emplace_back(kKeyMismatch, reason);
        }
    }
    if (arrangement) {
        checkBands(c, doc, *arrangement, reg);
        checkThemeHarmony(c, doc, motifs, *arrangement, *tl, *harm);
        // MG-637: the validator's no-effect warnings for plan directives (one analysis with compile and preview).
        for (const auto& d : directiveNoEffectDiagnostics(doc, *arrangement, motifs, *tl))
            c.add(kDirective, Severity::Warning, d.location, d.path, d.message, d.hint);
        for (const char* r : {kBand, kLoop, kSectionLength, kStrongBeat, kDirective}) report.rulesRun.emplace_back(r);
    } else {
        for (const char* r : {kBand, kLoop, kSectionLength, kStrongBeat, kDirective}) report.rulesSkipped.emplace_back(r, reason);
    }

    // MG-3793: every engine cell whose engine refuses its input, found by one compile with the per-section fallback on
    // (the compile announces each refusing cell instead of stopping at the first). Opt-in; listed only when it reports.
    if (options.engineCells) {
        if (const auto preview = previewCompile(doc); preview.ok && preview.estimate.withinLimits) {
            std::set<std::pair<std::string, std::string>> registerKnown;  // (track, engine) already lint.register.engine_minimum
            for (const auto& t : doc.tracks)
                if (t.engine && std::any_of(c.out.begin(), c.out.end(), [&](const LintFinding& x) { return x.rule == kEngineMin && x.track == t.name; }))
                    registerKnown.insert({t.name, *t.engine});
            CompileOptions co;
            co.seed = 1;
            co.engineFallback = true;
            co.registry = &reg;
            co.classifyRefusals = true;  // MG-1976: each refusing cell carries its cause
            const CompileResult cr = compile(doc, co);
            std::map<std::string, int> songMinBars;  // measured once per engine for this lint call
            auto minBarsInSong = [&](const std::string& engine) {
                auto it = songMinBars.find(engine);
                if (it != songMinBars.end()) return it->second;
                int n = 0;
                if (auto info = reg.info(engine); info.ok()) n = gen::measureEngineLimits(reg, info.value(), gen::LimitSituation::Song).minBars;
                return songMinBars.emplace(engine, n).first->second;
            };
            auto sectionBars = [&](const std::string& name) {
                for (const auto& s : doc.sections)
                    if (s.name == name) return s.bars;
                return 0;
            };
            std::vector<const Diagnostic*> notes;
            for (const auto& d : cr.diagnostics)
                if (d.code == "mgl.compile.engine_fallback") notes.push_back(&d);
            const auto& cells = cr.familyCounts.fallbacks;
            std::size_t reported = 0;
            for (std::size_t i = 0; i < cells.size() && i < notes.size(); ++i) {
                const auto& cell = cells[i];
                if (registerKnown.count({cell.track, cell.requested})) continue;
                const Diagnostic& d = *notes[i];
                // MG-1976: a longer section only explains the refusal when this section is below the engine's measured
                // minimum in a song; otherwise the chords run decides.
                std::string cause = cell.cause;
                const int bars = sectionBars(cell.section);
                int needed = 0;
                if (cause == "section_length") {
                    needed = minBarsInSong(cell.requested);
                    if (!(needed > bars)) cause = cell.chordsFit ? "chords" : "other";
                }
                std::string message = "before compile: " + d.message, hint = d.hint;
                if (cause == "section_length") {
                    message = "before compile: section '" + cell.section + "' is " + std::to_string(bars) + (bars == 1 ? " bar" : " bars") + "; engine " +
                              cell.requested + " needs at least " + std::to_string(needed) + " bars in a song (track " + cell.track + ")";
                    hint = "lengthen the section to " + std::to_string(needed) + " bars or choose another engine";
                } else if (cause == "chords") {
                    message = "before compile: engine " + cell.requested + " refuses the chords of section '" + cell.section + "' ([" + cell.code + "]) (track " + cell.track + ")";
                    hint = "change the section's harmony or choose an engine that follows any chords";
                }
                c.add(kEnginePrecondition, Severity::Error, d.location, d.path, message, hint, cell.track, cell.section);
                if (!c.out.empty() && c.out.back().rule == kEnginePrecondition) {
                    c.out.back().cause = cause;
                    c.out.back().place = WarningPlace{};  // MG-4024: this section only
                    c.out.back().place->section = cell.section;
                }
                ++reported;
            }
            if (reported) report.rulesRun.emplace_back(kEnginePrecondition);
            // MG-4837: a CADENCE that no track of this compile realises (its warning is printed by compile, not by validate).
            const std::size_t before = c.out.size();
            for (const auto& d : cr.diagnostics)
                if (d.message.rfind("CADENCE ", 0) == 0 && d.message.find(kCadenceNotRealised) != std::string::npos)
                    c.add(kCadence, Severity::Warning, d.location, d.path, d.message + " (compiled with seed 1)", d.hint, {}, {}, {}, {},
                          d.place ? d.place->tick : std::optional<Tick>{});
            if (c.out.size() > before) report.rulesRun.emplace_back(kCadence);
        }
    }

    auto& f = c.out;
    const auto& order = lintRules();
    auto rank = [&](const std::string& r) { return std::find(order.begin(), order.end(), r) - order.begin(); };
    std::stable_sort(f.begin(), f.end(), [&](const LintFinding& x, const LintFinding& y) {
        if (x.location.line != y.location.line) return x.location.line < y.location.line;
        if (x.rule != y.rule) return rank(x.rule) < rank(y.rule);
        return x.message < y.message;
    });
    if (f.size() > kMaxLintFindings) {
        f.resize(kMaxLintFindings);
        LintFinding more;
        more.rule = "lint.too_many_findings";
        more.severity = Severity::Warning;
        more.message = "more than " + std::to_string(kMaxLintFindings) + " findings; the rest were dropped";
        more.hint = "fix the findings above and lint again";
        f.push_back(std::move(more));
    }
    report.findings = std::move(f);
    return report;
}

std::string formatLintFinding(const LintFinding& f) {
    std::string where = f.location.known() ? std::to_string(f.location.line) + ":" + std::to_string(f.location.column) : (f.path.empty() ? "-" : f.path);
    std::string s = where + ": " + severityName(f.severity) + " " + f.rule + ": " + f.message;
    if (!f.hint.empty()) s += " (fix: " + f.hint + ")";
    return sanitizeText(s, 4096);
}

Json lintReportJson(const LintReport& r) {
    Json j = Json::object();
    j["ok"] = Json(r.ok());
    j["errors"] = Json(static_cast<int>(r.errors()));
    j["warnings"] = Json(static_cast<int>(r.warnings()));
    JsonArray fs;
    for (const auto& f : r.findings) {
        Json e = Json::object();
        e["rule"] = Json(f.rule);
        e["severity"] = Json(severityName(f.severity));
        e["line"] = Json(f.location.line);
        e["column"] = Json(f.location.column);
        e["path"] = Json(f.path);
        e["message"] = Json(f.message);
        e["hint"] = Json(f.hint);
        e["track"] = Json(f.track);
        e["section"] = Json(f.section);
        e["theme"] = Json(f.theme);
        if (!f.cause.empty()) e["cause"] = Json(f.cause);  // MG-1976: only lint.engine.precondition carries one
        if (f.place && f.place->complete()) e["place"] = placeJson(*f.place);  // MG-4024
        fs.push_back(std::move(e));
    }
    j["findings"] = Json(std::move(fs));
    JsonArray run;
    for (const auto& s : r.rulesRun) run.push_back(Json(s));
    j["rulesRun"] = Json(std::move(run));
    JsonArray skipped;
    for (const auto& [rule, why] : r.rulesSkipped) {
        Json e = Json::object();
        e["rule"] = Json(rule);
        e["reason"] = Json(why);
        skipped.push_back(std::move(e));
    }
    j["rulesSkipped"] = Json(std::move(skipped));
    return j;
}

std::vector<const Diagnostic*> checkErrorsNotInLint(const LintReport& r, const std::vector<Diagnostic>& check) {
    std::vector<const Diagnostic*> out;
    for (const auto& d : check) {
        if (d.severity != Severity::Error) continue;
        const auto samePlace = [&d](const SourceLocation& l) { return l.line == d.location.line && l.column == d.location.column; };
        const bool known = std::any_of(r.findings.begin(), r.findings.end(), [&](const LintFinding& f) { return f.rule == d.code && samePlace(f.location); }) ||
                           std::any_of(out.begin(), out.end(), [&](const Diagnostic* o) { return o->code == d.code && samePlace(o->location); });
        if (!known) out.push_back(&d);
    }
    return out;
}

void addDiagnosticFindings(Json& report, const std::vector<const Diagnostic*>& diagnostics) {
    Json findings = report["findings"];
    for (const auto* d : diagnostics) {
        if (findings.asArray().size() >= kMaxLintFindings + 1) break;
        Json e = Json::object();
        e["rule"] = Json(d->code);
        e["severity"] = Json(severityName(d->severity));
        e["line"] = Json(d->location.line);
        e["column"] = Json(d->location.column);
        e["path"] = Json(d->path);
        e["message"] = Json(d->message);
        e["hint"] = Json(d->hint);
        e["track"] = Json(std::string());
        e["section"] = Json(std::string());
        e["theme"] = Json(std::string());
        if (d->place && d->place->complete()) e["place"] = placeJson(*d->place);
        findings.push(std::move(e));
    }
    report["findings"] = std::move(findings);
}

void addCheckErrors(Json& report, const std::vector<const Diagnostic*>& errors) {
    if (errors.empty()) return;
    addDiagnosticFindings(report, errors);
    report["errors"] = Json(report["errors"].asInt() + static_cast<std::int64_t>(errors.size()));
    report["ok"] = Json(false);
}

}  // namespace mg::mgl
