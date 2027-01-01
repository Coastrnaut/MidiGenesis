// MG-097, MG-098, MG-100..MG-104, MG-106 rendering and production export.
#include "midigenesis/export/package.h"
#include "midigenesis/export/daw_warnings.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/export/roundtrip_report.h"
#include "midigenesis/export/soundfont_record.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <ostream>
#include <set>
#include <sstream>
#include <system_error>
#include <tuple>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/file_names.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/core/seed_scope.h"
#include "midigenesis/core/text.h"
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_marks.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

#include "bundle_recovery.h"

namespace mg::platform::detail {
unsigned long currentProcessId();  // the platform seam of MG-1025 (platform_windows.cpp / platform_posix.cpp)
}

namespace mg::exporter {

namespace fs = std::filesystem;
using theory::pc;

// ---------------- MG-097 ----------------
std::vector<ScheduledEvent> schedule(const Composition& c, int sampleRate) {
    std::vector<ScheduledEvent> ev;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            auto s0 = static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(n.start) * sampleRate));
            auto s1 = static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(n.end()) * sampleRate));
            if (s1 <= s0) s1 = s0 + 1;
            ev.push_back({s0, true, t.channel, n.pitch, n.velocity, n.id});
            ev.push_back({s1, false, t.channel, n.pitch, 0, n.id});
        }
    std::stable_sort(ev.begin(), ev.end(), [](const ScheduledEvent& a, const ScheduledEvent& b) {
        if (a.sample != b.sample) return a.sample < b.sample;
        if (a.noteOn != b.noteOn) return !a.noteOn;  // offs first
        if (a.channel != b.channel) return a.channel < b.channel;
        return a.pitch < b.pitch;
    });
    return ev;
}

// ---------------- MG-098 ----------------
Result<std::vector<SoundFontEntry>> parseSoundFontManifest(const std::string& text) {
    using R = Result<std::vector<SoundFontEntry>>;
    auto j = Json::parse(text);
    if (!j || !j.value().isObject()) return R::fail("soundfont.bad_manifest", "manifest is not a JSON object");
    std::vector<SoundFontEntry> out;
    for (const auto& e : j.value()["soundfonts"].asArray()) {
        SoundFontEntry s{e["name"].asString(), e["file"].asString(), e["license"].asString(), e["sha256"].asString(), e["approved"].asBool(), e["approver"].asString()};
        if (s.name.empty()) return R::fail("soundfont.bad_entry", "entry without name");
        if (s.approved && (s.license.empty() || s.license == "unknown" || s.sha256.size() != 64 || s.approver.empty() || s.file.empty()))
            return R::fail("soundfont.bad_entry", "approved SoundFont '" + s.name + "' lacks file, license, sha256 or approver");
        out.push_back(s);
    }
    return out;
}

BackendChoice chooseBackend(const std::vector<SoundFontEntry>& sfs, bool libPresent) {
    BackendChoice c;
    c.backend = std::make_unique<OscillatorBackend>();
    bool approved = std::any_of(sfs.begin(), sfs.end(), [](const SoundFontEntry& s) { return s.approved; });
    if (!approved) c.reason = "no approved SoundFont; fallback to original oscillator instruments";
    else if (!libPresent) c.reason = "FluidSynth library not present; fallback to original oscillator instruments";
    else c.reason = "FluidSynth is never linked: the studio loads a user-installed library at run time (MG-294, qt::resolveBackend); this core-only choice falls back to original oscillator instruments";
    return c;
}

// ---------------- MG-100 ----------------
Result<WavReport> renderWav(const Composition& c, const std::string& path, const audio::RenderOptions& opt, const SynthBackend* backend) {
    OscillatorBackend fallback;
    const SynthBackend& b = backend ? *backend : static_cast<const SynthBackend&>(fallback);
    auto buf = b.render(c, opt);
    if (!buf) return buf.error();
    auto bytes = audio::encodeWav16(buf.value());
    if (auto st = midi::writeFileAtomic(path, bytes); !st) return st.error();
    const std::string rendererName = b.nameFor(c, opt);
    if (auto st = writeSoundFontRecord(b, rendererName, path, bytes); !st) return st.error();  // MG-3522: SoundFont renders only
    auto d = audio::describe(buf.value());
    return WavReport{path, buf.value().sampleRate, buf.value().seconds(), d.peakDbfs, d.clippedSamples, rendererName};
}

// ---------------- MG-101 ----------------
std::vector<Variation> defaultVariations() {
    return {{"alternative_melody", TrackRole::Lead, "motif_sequence_up"}, {"alternative_bass", TrackRole::Bass, "bass_walking"},
            {"alternative_arrangement", TrackRole::Pad, "pad_evolving_sparse"}};
}

Result<Composition> makeVariation(const Composition& base, const Variation& v, std::uint64_t seed) {
    Composition c = base;
    Track* t = nullptr;
    for (auto& x : c.tracks) if (x.role == v.role) { t = &x; break; }
    if (!t) return Result<Composition>::fail("variation.no_role", "composition has no " + roleName(v.role) + " track");
    if (t->locked) return Result<Composition>::fail("variation.locked", "track is locked");
    const gen::Context ctx = gen::contextFromComposition(c);
    int lo = 127, hi = 0;
    for (auto& n : t->notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    const auto& inst = theory::roleRangeInSong(c, t->role, t->program);  // MG-3547
    if (lo > hi) { lo = inst.low; hi = inst.high; }
    std::vector<Note> fresh;
    for (auto& n : t->notes) if (n.locked) fresh.push_back(n);
    RandomStream root(seed);
    int idx = 0;
    std::vector<gen::PadBassSpan> spans;
    std::vector<Section> secs = c.sections;
    if (secs.empty()) secs.push_back({"all", "all", 0, std::max(1, c.totalBars()), 0.5, 0.5, false});
    for (const auto& s : secs) {
        gen::StrategyInput in;
        in.ctx = ctx; in.ctx.key = edit::keyInBar(c, s.startBar);  // MG-1663
        in.role = t->role; in.startBar = s.startBar; in.bars = s.bars;
        in.low = std::max(inst.low, lo - 3); in.high = std::min(inst.high, std::max(hi + 3, in.low + 12));
        auto notes = gen::GeneratorRegistry::builtin().run(v.strategy, in, root.substream("var" + std::to_string(idx++)));
        if (!notes) return notes.error();
        for (auto n : notes.value()) { n.id = c.allocateId(); fresh.push_back(n); }
        spans.push_back({s.label, v.strategy, s.startBar, s.bars});
    }
    if (const auto guard = gen::padBassGuardOf(c); guard.covers(t->role)) {  // MG-1544: the song's stored setting
        std::vector<Note> locked, open;
        for (const auto& n : fresh) (n.locked ? locked : open).push_back(n);
        std::vector<gen::PadBassRepair> repairs;
        open = gen::guardPadBassTrack(std::move(open), locked, ctx, {t->name, t->role, std::max(inst.low, lo - 3), std::min(inst.high, std::max(hi + 3, lo + 12)), spans},
                                      gen::GeneratorRegistry::builtin(), repairs);
        for (auto& n : open) n.id = c.allocateId();
        fresh = std::move(locked);
        fresh.insert(fresh.end(), open.begin(), open.end());
        if (!repairs.empty()) c.metadata["pad_bass_repairs"] = gen::padBassRepairsJson(repairs).dump();
    }
    t->notes = std::move(fresh);
    t->engine = v.strategy;
    t->sortEvents();
    c.metadata["variation"] = v.name;
    return c;
}

std::string safeFileName(const std::string& raw) {
    // MG-1093b: one shared rule with the archive import (mg::isReservedDeviceName); every result imports again.
    std::string s;
    for (std::size_t i = 0; i < raw.size();) {
        const auto u = static_cast<unsigned char>(raw[i]);
        std::size_t n = 0;  // continuation bytes of a valid UTF-8 sequence starting here
        if (u >= 0xc2 && u <= 0xdf) n = 1;
        else if (u >= 0xe0 && u <= 0xef) n = 2;
        else if (u >= 0xf0 && u <= 0xf4) n = 3;
        bool valid = u < 0x80 || n > 0;
        for (std::size_t k = 1; valid && k <= n; ++k)
            valid = i + k < raw.size() && (static_cast<unsigned char>(raw[i + k]) & 0xC0u) == 0x80u;
        if (!valid) {  // a byte that is not part of a valid UTF-8 character (MG-1093b FR-005)
            s += '_';
            ++i;
            continue;
        }
        if (n > 0) {
            s.append(raw, i, n + 1);
            i += n + 1;
            continue;
        }
        const char ch = raw[i++];
        if (u < 32 || u == 0x7f || ch == '<' || ch == '>' || ch == ':' || ch == '"' || ch == '/' || ch == '\\' || ch == '|' || ch == '?' || ch == '*') s += '_';
        else s += ch;
    }
    for (std::size_t p; (p = s.find("..")) != std::string::npos;) s.erase(p, 2);
    std::string collapsed;
    for (char ch : s) if (!(ch == '_' && !collapsed.empty() && collapsed.back() == '_')) collapsed += ch;
    s = collapsed;
    auto trimEnd = [](std::string& t) {
        while (!t.empty() && (t.back() == '_' || t.back() == '.' || t.back() == ' ')) t.pop_back();
    };
    while (!s.empty() && (s.front() == '_' || s.front() == '.' || s.front() == ' ')) s.erase(s.begin());
    trimEnd(s);
    if (s.size() > 100) {  // MG-1093b FR-004: cut at a whole character, then trim again
        s = mg::cutUtf8(s, 100);
        trimEnd(s);
    }
    if (s.empty()) return "untitled";
    if (mg::isReservedDeviceName(s)) s = "_" + s;
    return s;
}

// ---------------- MG-102 ----------------
namespace {
// MG-4869: valid UTF-8 without the characters that XML forbids (control characters except tab and line breaks, U+FFFE, U+FFFF).
std::string xmlEscape(const std::string& raw) {
    const std::string s = mg::text::readableText(raw);
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char ch = s[i];
        if (static_cast<unsigned char>(ch) < 0x20 && ch != '\t' && ch != '\n' && ch != '\r') continue;
        if (s.compare(i, 3, "\xEF\xBF\xBE") == 0 || s.compare(i, 3, "\xEF\xBF\xBF") == 0) {
            i += 2;
            continue;
        }
        switch (ch) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            default: o += ch;
        }
    }
    return o;
}
struct Pitch { char step; int alter; int octave; };
// MG-5349: how notes are named: by `fifths` of the key signature, and by `flats` for the notes that it doesn't hold.
struct Spelling { int fifths = 0; bool flats = false; };
Pitch spell(int midi, const Spelling& s) {
    static const char letters[7] = {'F', 'C', 'G', 'D', 'A', 'E', 'B'};  // the order of the sharps; the flats come from the end
    static const int sounds[7] = {5, 0, 7, 2, 9, 4, 11};
    for (int i = 0; i < 7; ++i) {
        const int alter = i < s.fifths ? 1 : 6 - i < -s.fifths ? -1 : 0;
        if (pc(sounds[i] + alter) == pc(midi)) return {letters[i], alter, (midi - alter) / 12 - 1};  // E# has the octave of its E
    }
    static const char sharpStep[12] = {'C', 'C', 'D', 'D', 'E', 'F', 'F', 'G', 'G', 'A', 'A', 'B'};
    static const int sharpAlt[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    static const char flatStep[12] = {'C', 'D', 'D', 'E', 'E', 'F', 'G', 'G', 'A', 'A', 'B', 'B'};
    static const int flatAlt[12] = {0, -1, 0, -1, 0, 0, -1, 0, -1, 0, -1, 0};
    int p = pc(midi);
    return {s.flats ? flatStep[p] : sharpStep[p], s.flats ? flatAlt[p] : sharpAlt[p], midi / 12 - 1};
}
std::string typeFor(Tick dur, int div, bool& dotted) {
    struct T { double q; const char* name; };
    static const T types[] = {{4, "whole"}, {2, "half"}, {1, "quarter"}, {0.5, "eighth"}, {0.25, "16th"}, {0.125, "32nd"}, {0.0625, "64th"}};
    double q = double(dur) / div;
    for (const auto& t : types) { if (std::abs(q - t.q * 1.5) < 1e-9) { dotted = true; return t.name; } }
    dotted = false;
    for (const auto& t : types) if (q >= t.q - 1e-9) return t.name;
    return "64th";
}
int fifthsFor(const KeySignature& k) {
    static const int sf[12] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};
    // MG-4194: a scale without an exact signature follows the rule of the third shared with the MIDI file and score.abc
    // (theory::minorThirdOnly: A minor_pentatonic and A blues are A minor). The church modes keep the score's earlier
    // signature (the root's major key); they are not part of MG-4194.
    const bool church = k.scale == "dorian" || k.scale == "phrygian" || k.scale == "lydian" || k.scale == "mixolydian" || k.scale == "locrian";
    const bool minor = k.scale == "minor" || k.scale == "aeolian" || k.scale == "harmonic_minor" || k.scale == "melodic_minor" ||
                       (!church && theory::minorThirdOnly(k.scale));
    return sf[pc(minor ? k.tonic + 3 : k.tonic)];
}
std::string keyXml(const KeySignature& k) {
    return "<key><fifths>" + std::to_string(fifthsFor(k)) + "</fifths><mode>" + (fifthsFor(k) == fifthsFor({k.tonic, "major"}) ? "major" : "minor") +
           "</mode></key>";
}
// The notes follow the signature in major, minor and the scales built on them. The church modes keep the names they had until
// their written signature is their own (MG-4216); the remaining scales keep them too, a known limit. With 0 fifths only the
// natural notes come from the signature.
Spelling spellingOf(const KeySignature& k) {
    bool follows = false;
    for (const char* s : {"major", "ionian", "major_pentatonic", "minor", "aeolian", "harmonic_minor", "melodic_minor", "minor_pentatonic", "blues"})
        follows = follows || k.scale == s;
    return {follows ? fifthsFor(k) : 0, theory::keyPrefersFlats(k.tonic, k.scale)};
}
// Key in force at `bar` (0-based): the latest key change at or before it, else the song key.
KeySignature keyAtBarOf(const Composition& c, int bar) {
    const KeyChange* best = nullptr;
    for (const auto& k : c.keyChanges)
        if (k.bar <= bar && (!best || k.bar >= best->bar)) best = &k;
    return best ? best->key : c.key;
}
std::string tempoDirection(double bpm, Tick offset) {
    const int t = static_cast<int>(std::lround(bpm));
    std::string d = "<direction placement=\"above\"><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>" + std::to_string(t) +
                    "</per-minute></metronome></direction-type>";
    if (offset != 0) d += "<offset sound=\"yes\">" + std::to_string(offset) + "</offset>";
    return d + "<sound tempo=\"" + std::to_string(t) + "\"/></direction>\n";
}
// MG-3917: a hairpin, pedal mark or tempo word, placed by the rule of the tempo marks (an offset inside a note).
std::string markDirection(const char* placement, const std::string& type, Tick offset) {
    std::string d = std::string("<direction placement=\"") + placement + "\"><direction-type>" + type + "</direction-type>";
    if (offset != 0) d += "<offset sound=\"yes\">" + std::to_string(offset) + "</offset>";
    return d + "</direction>\n";
}
struct ScoreMark {
    Tick tick;
    int order;  // at one tick, stops (0) before starts (1)
    const char* placement;
    std::string type;
};
// MG-3917: the marks of a part from its controllers. Hairpins: runs of controller 11 or 7 in one direction that change by at
// least 16 over at least one quarter note (a run's last event may start the next run). Pedal marks: controller 64 on a part
// that is not a percussion part; a press still down at the end stops at the end of the last note. `written` counts the
// controller events the marks stand for; events at or after the end of the score are not written.
std::vector<ScoreMark> scoreMarks(const Track& t, bool perc, int ppq, Tick endOfScore, std::size_t& written) {
    std::vector<ScoreMark> out;
    written = 0;
    const auto inTime = [&](int number) {
        std::vector<const ControlEvent*> ev;
        for (const auto& e : t.controls)
            if (e.type == ControlType::ControlChange && e.a == number && e.tick < endOfScore) ev.push_back(&e);
        std::stable_sort(ev.begin(), ev.end(), [](const ControlEvent* a, const ControlEvent* b) { return a->tick < b->tick; });
        return ev;
    };
    for (const int number : {11, 7}) {
        const auto ev = inTime(number);
        std::vector<bool> used(ev.size(), false);
        for (std::size_t i = 0; i + 1 < ev.size();) {
            const int dir = (ev[i + 1]->b > ev[i]->b) - (ev[i + 1]->b < ev[i]->b);
            if (dir == 0) { ++i; continue; }
            std::size_t j = i + 1;
            while (j + 1 < ev.size() && (ev[j + 1]->b - ev[j]->b) * dir > 0) ++j;
            if (std::abs(ev[j]->b - ev[i]->b) >= 16 && ev[j]->tick - ev[i]->tick >= ppq) {
                out.push_back({ev[i]->tick, 1, "below", std::string("<wedge type=\"") + (dir > 0 ? "crescendo" : "diminuendo") + "\"/>"});
                out.push_back({ev[j]->tick, 0, "below", "<wedge type=\"stop\"/>"});
                for (std::size_t k = i; k <= j; ++k) used[k] = true;
            }
            i = j;
        }
        written += static_cast<std::size_t>(std::count(used.begin(), used.end(), true));
    }
    if (!perc) {
        bool down = false;
        for (const ControlEvent* e : inTime(64)) {
            ++written;
            const bool press = e->b >= 64;
            if (press == down) continue;
            down = press;
            out.push_back({e->tick, press ? 1 : 0, "below", std::string("<pedal type=\"") + (press ? "start" : "stop") + "\" line=\"yes\"/>"});
        }
        if (down) {
            Tick last = 0;
            for (const auto& n : t.notes) last = std::max(last, n.start + n.duration);
            out.push_back({std::min(last, endOfScore), 0, "below", "<pedal type=\"stop\" line=\"yes\"/>"});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const ScoreMark& a, const ScoreMark& b) { return a.tick != b.tick ? a.tick < b.tick : a.order < b.order; });
    return out;
}

// ---------------- MG-2246 chord symbols ----------------
struct ChordDegree { int value, alter; const char* type; };
struct ChordKind { const char* quality; const char* kind; std::vector<ChordDegree> degrees; };

// The chord qualities of the theory library as MusicXML 4.0 kinds. Degrees say what the kind leaves open: an added seventh
// is the minor one, and the 11th and 13th chords of MusicXML hold notes that ours leave out.
const std::vector<ChordKind>& chordKinds() {
    static const std::vector<ChordKind> k = {
        {"", "major", {}}, {"m", "minor", {}}, {"dim", "diminished", {}}, {"aug", "augmented", {}},
        {"sus2", "suspended-second", {}}, {"sus4", "suspended-fourth", {}}, {"5", "power", {}},
        {"6", "major-sixth", {}}, {"m6", "minor-sixth", {}}, {"6/9", "major-sixth", {{9, 0, "add"}}},
        {"7", "dominant", {}}, {"maj7", "major-seventh", {}}, {"m7", "minor-seventh", {}},
        {"m7b5", "half-diminished", {}}, {"dim7", "diminished-seventh", {}}, {"m(maj7)", "major-minor", {}},
        {"aug7", "augmented-seventh", {}}, {"7sus4", "suspended-fourth", {{7, 0, "add"}}}, {"7b5", "dominant", {{5, -1, "alter"}}},
        {"add9", "major", {{9, 0, "add"}}}, {"madd9", "minor", {{9, 0, "add"}}},
        {"9", "dominant-ninth", {}}, {"maj9", "major-ninth", {}}, {"m9", "minor-ninth", {}},
        {"11", "dominant-11th", {{3, 0, "subtract"}}}, {"m11", "minor-11th", {}},
        {"13", "dominant-13th", {{11, 0, "subtract"}}}, {"maj13", "major-13th", {{11, 0, "subtract"}}}, {"m13", "minor-13th", {{11, 0, "subtract"}}},
        {"7b9", "dominant", {{9, -1, "add"}}}, {"7#9", "dominant", {{9, 1, "add"}}}, {"7#11", "dominant", {{11, 1, "add"}}}};
    return k;
}

// The note name at the start of `text` when it names `pitchClass`, else the name in the key. `length` gets the number
// of characters used, 0 when the text does not name it.
Pitch chordNoteName(const std::string& text, int pitchClass, const Spelling& spelling, std::size_t& length) {
    length = 0;
    std::size_t n = text.empty() ? 0 : 1;
    if (n < text.size() && (text[n] == '#' || text[n] == 'b')) ++n;
    const auto named = theory::pitchClassFromName(text.substr(0, n));
    if (n == 0 || !named.ok() || named.value() != pc(pitchClass)) return spell(60 + pc(pitchClass), spelling);
    length = n;
    const char letter = text[0] >= 'a' ? static_cast<char>(text[0] - 'a' + 'A') : text[0];
    return {letter, n == 1 ? 0 : text[1] == '#' ? 1 : -1, 4};
}

std::string chordSymbolXml(const ChordEvent& chord, const Spelling& spelling, Tick offset) {
    const std::string& text = chord.symbol;
    const auto parsed = theory::parseChordSymbol(text);
    std::size_t used = 0;
    const Pitch root = chordNoteName(text, chord.root, spelling, used);
    // The song's own text behind the root, without the bass note; a text that names another root is shown whole.
    std::string suffix = text.substr(used);
    const std::size_t slash = suffix.rfind('/');
    const std::string bassText = parsed.ok() && parsed->bass >= 0 && slash != std::string::npos ? suffix.substr(slash + 1) : std::string();
    if (!bassText.empty()) suffix.resize(slash);
    const ChordKind* kind = nullptr;
    if (parsed.ok())
        for (const auto& k : chordKinds())
            if (parsed->quality.symbol == k.quality) kind = &k;
    const auto note = [](const char* what, const Pitch& p) {
        std::string s = std::string("<") + what + "-step>" + p.step + "</" + what + "-step>";
        if (p.alter) s += std::string("<") + what + "-alter>" + std::to_string(p.alter) + "</" + what + "-alter>";
        return s;
    };
    std::string x = "<harmony><root>" + note("root", root) + "</root><kind text=\"" + xmlEscape(suffix) + "\">" + (kind ? kind->kind : "other") + "</kind>";
    if (chord.bass >= 0 && pc(chord.bass) != pc(chord.root)) x += "<bass>" + note("bass", chordNoteName(bassText, chord.bass, spelling, used)) + "</bass>";
    if (kind)  // not printed a second time: the text holds them
        for (const auto& d : kind->degrees)
            x += "<degree print-object=\"no\"><degree-value>" + std::to_string(d.value) + "</degree-value><degree-alter>" + std::to_string(d.alter) +
                 "</degree-alter><degree-type>" + d.type + "</degree-type></degree>";
    if (offset != 0) x += "<offset>" + std::to_string(offset) + "</offset>";
    return x + "</harmony>\n";
}
}  // namespace

namespace {
std::string fmt2(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}
std::string keyName(const KeySignature& k) { return theory::spellPitchClass(k.tonic, false) + " " + k.scale; }

// MG-1269: drum staff place, note head and General MIDI name of a MIDI drum key (spec FR-003; E4 for any other key).
struct DrumPlace { const char* step; int octave; const char* head; };
DrumPlace drumPlace(int k) {
    switch (k) {
        case 35: case 36: return {"F", 4, "normal"};
        case 37: case 39: return {"C", 5, "x"};
        case 38: case 40: return {"C", 5, "normal"};
        case 41: case 43: return {"A", 4, "normal"};
        case 45: case 47: return {"D", 5, "normal"};
        case 48: case 50: return {"E", 5, "normal"};
        case 42: return {"G", 5, "x"};
        case 44: return {"D", 4, "x"};
        case 46: return {"G", 5, "circle-x"};
        case 49: case 52: case 55: case 57: return {"A", 5, "x"};
        case 51: case 59: return {"F", 5, "x"};
        case 53: return {"F", 5, "diamond"};
        default: return {"E", 4, "normal"};
    }
}
std::string drumName(int k) {
    static const char* const kGm[] = {
        "Acoustic Bass Drum", "Bass Drum 1", "Side Stick", "Acoustic Snare", "Hand Clap", "Electric Snare", "Low Floor Tom",
        "Closed Hi-Hat", "High Floor Tom", "Pedal Hi-Hat", "Low Tom", "Open Hi-Hat", "Low-Mid Tom", "Hi-Mid Tom",
        "Crash Cymbal 1", "High Tom", "Ride Cymbal 1", "Chinese Cymbal", "Ride Bell", "Tambourine", "Splash Cymbal", "Cowbell",
        "Crash Cymbal 2", "Vibraslap", "Ride Cymbal 2", "Hi Bongo", "Low Bongo", "Mute Hi Conga", "Open Hi Conga", "Low Conga",
        "High Timbale", "Low Timbale", "High Agogo", "Low Agogo", "Cabasa", "Maracas", "Short Whistle", "Long Whistle",
        "Short Guiro", "Long Guiro", "Claves", "Hi Wood Block", "Low Wood Block", "Mute Cuica", "Open Cuica", "Mute Triangle", "Open Triangle"};
    if (k >= 35 && k < 35 + static_cast<int>(sizeof kGm / sizeof kGm[0])) return kGm[k - 35];
    return "Drum " + std::to_string(k);
}
bool isDrumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

// MG-1266: dynamics level of a velocity (spec FR-001).
const char* dynamicsLevel(int v) {
    if (v <= 23) return "ppp";
    if (v <= 39) return "pp";
    if (v <= 55) return "p";
    if (v <= 71) return "mp";
    if (v <= 87) return "mf";
    if (v <= 103) return "f";
    if (v <= 119) return "ff";
    return "fff";
}
}  // namespace

Result<MusicXmlReport> toMusicXml(const Composition& c, const AiProvenanceMark* aiProvenance, const ScoreOptions& options) {
    MusicXmlReport rep;
    // MG-648: every category insert below also records its items (rep.drops) for the export report.
    auto drop = [&rep](std::string kind, std::string disposition, int track, std::string trackName, Tick tick, int pitch, std::string detail) {
        rep.drops.push_back({"score.musicxml", std::move(kind), std::move(disposition), track, std::move(trackName), tick, pitch, std::move(detail)});
    };
    auto trackLabel = [](const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; };
    const int div = c.timeMap.ppq();
    int bars = std::max(1, c.totalBars());
    std::set<std::string> unsupported;
    // Research mismatch item 10 (C08): tempo changes after the start and key changes are written; what cannot be
    // written is listed in the fidelity report instead of being dropped silently.
    const Tick endOfScore = c.timeMap.barToTick(bars);
    std::vector<TempoChange> laterTempi;  // written into the first part, in the measure (and position) where they fall
    for (const auto& tc : c.timeMap.tempos()) {
        const bool after = tc.tick > 0 && tc.tick >= endOfScore;
        if (std::abs(tc.bpm() - std::round(tc.bpm())) > 0.01) {
            unsupported.insert("tempo values rounded to whole BPM");
            if (!after) drop("tempo_change", "changed", -1, "", tc.tick, -1, "tempo " + fmt2(tc.bpm()) + " BPM written as " + std::to_string(std::lround(tc.bpm())) + " BPM");
        }
        if (tc.tick <= 0) continue;
        if (after) {
            unsupported.insert("tempo change after the last measure not exported");
            drop("tempo_change", "dropped", -1, "", tc.tick, -1, "tempo " + fmt2(tc.bpm()) + " BPM at tick " + std::to_string(tc.tick) + " is after the last measure (" + std::to_string(bars) + " bars)");
            continue;
        }
        laterTempi.push_back(tc);
    }
    std::sort(laterTempi.begin(), laterTempi.end(), [](const TempoChange& a, const TempoChange& b) { return a.tick < b.tick; });
    // MG-3917: two or more successive tempo changes, each slower (faster) than the tempo before, give "rit." ("accel.") at the
    // first of them, written right after its metronome mark in the first part.
    std::map<std::size_t, const char*> tempoWords;
    {
        double before = c.timeMap.bpmAt(0);
        int runDir = 0;
        std::size_t runStart = 0, runLength = 0;
        for (std::size_t i = 0; i < laterTempi.size(); ++i) {
            const double now = laterTempi[i].bpm();
            const int d = now < before ? -1 : (now > before ? 1 : 0);
            if (d != 0 && d == runDir) {
                ++runLength;
            } else {
                runDir = d;
                runStart = i;
                runLength = d != 0 ? 1 : 0;
            }
            if (runLength == 2) tempoWords[runStart] = d < 0 ? "rit." : "accel.";
            before = now;
        }
    }
    for (const auto& k : c.keyChanges)
        if (k.bar >= bars) {
            unsupported.insert("key change after the last measure not exported");
            drop("key_change", "dropped", -1, "", c.timeMap.barToTick(k.bar), -1, "key change to " + keyName(k.key) + " at bar " + std::to_string(k.bar + 1) + " is after the last measure (" + std::to_string(bars) + " bars)");
        }
    // MG-3920 (part a of MG-2119): a key change inside the song that the score cannot show is reported, not lost silently. The score keeps
    // only the last change of a bar (keyAtBarOf), and a change to a key with the signature of the bar before writes no
    // new key. The score bytes do not change; only the report gains these items.
    for (std::size_t i = 0; i < c.keyChanges.size(); ++i) {
        const KeyChange& k = c.keyChanges[i];
        if (k.bar < 0 || k.bar >= bars) continue;
        const std::string what = "key change to " + keyName(k.key) + " at bar " + std::to_string(k.bar + 1);
        bool replaced = false;
        for (std::size_t j = i + 1; j < c.keyChanges.size() && !replaced; ++j) replaced = c.keyChanges[j].bar == k.bar;
        if (replaced) {
            drop("key_change", "dropped", -1, "", c.timeMap.barToTick(k.bar), -1, what + ": replaced by a later key change in bar " + std::to_string(k.bar + 1));
            continue;
        }
        if (k.bar > 0 && keyXml(k.key) == keyXml(keyAtBarOf(c, k.bar - 1)))
            drop("key_change", "changed", -1, "", c.timeMap.barToTick(k.bar), -1, what + ": same signature as before; written as no change");
    }
    std::ostringstream x;
    x << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n"
      << "<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" \"http://www.musicxml.org/dtds/partwise.dtd\">\n"
      << "<score-partwise version=\"4.0\">\n<work><work-title>" << xmlEscape(c.title) << "</work-title></work>\n"
      << "<identification>";
    if (!options.licence.empty()) x << "<rights>" << xmlEscape(options.licence) << "</rights>";  // MG-2120
    x << "<encoding><software>MidiGenesis " << MIDIGENESIS_VERSION << "</software></encoding>";
    if (aiProvenance)  // MG-1225: opt-in mark, one miscellaneous field after the encoding
        x << "<miscellaneous><miscellaneous-field name=\"midigenesis-ai-provenance\">" << xmlEscape(aiProvenance->text()) << "</miscellaneous-field></miscellaneous>";
    x << "</identification>\n<part-list>\n";
    std::vector<const Track*> parts;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (t.notes.empty()) continue;
        parts.push_back(&t);  // MG-1269: drum and percussion tracks are percussion parts, in track order
    }
    for (std::size_t i = 0; i < parts.size(); ++i) {
        std::string id = "P" + std::to_string(i + 1);
        std::string nm = parts[i]->name.empty() ? roleName(parts[i]->role) : parts[i]->name;
        if (isDrumRole(parts[i]->role)) {
            std::set<int> keys;
            for (const auto& n : parts[i]->notes) keys.insert(n.pitch);
            x << "<score-part id=\"" << id << "\"><part-name>" << xmlEscape(nm) << "</part-name>";
            for (int k : keys) x << "<score-instrument id=\"" << id << "-I" << k << "\"><instrument-name>" << xmlEscape(drumName(k)) << "</instrument-name></score-instrument>";
            for (int k : keys)
                x << "<midi-instrument id=\"" << id << "-I" << k << "\"><midi-channel>" << parts[i]->channel + 1 << "</midi-channel><midi-program>" << parts[i]->program + 1
                  << "</midi-program><midi-unpitched>" << k + 1 << "</midi-unpitched></midi-instrument>";
            x << "</score-part>\n";
            continue;
        }
        x << "<score-part id=\"" << id << "\"><part-name>" << xmlEscape(nm) << "</part-name><score-instrument id=\"" << id << "-I1\"><instrument-name>" << xmlEscape(nm)
          << "</instrument-name></score-instrument><midi-instrument id=\"" << id << "-I1\"><midi-channel>" << parts[i]->channel + 1 << "</midi-channel><midi-program>"
          << parts[i]->program + 1 << "</midi-program></midi-instrument></score-part>\n";
    }
    x << "</part-list>\n";
    std::vector<const ChordEvent*> chords;  // MG-2246: written into one part, in song order at the same beat
    if (options.chordSymbols) {
        for (const auto& ch : c.chords) {
            const bool late = ch.start >= endOfScore;
            if (!late && ch.duration > 0 && !parts.empty()) { chords.push_back(&ch); continue; }
            unsupported.insert("chord symbols after the last measure or without length not exported");
            drop("chord_symbol", "dropped", -1, "", ch.start, -1, "chord symbol " + ch.symbol + " at tick " + std::to_string(ch.start) +
                 (late ? " is after the last measure" : parts.empty() ? " has no part to stand above" : " has no length"));
        }
        std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    }
    std::size_t ci = 0;  // next chord symbol to write
    std::size_t chordPart = 0;  // the first part that is not drums; the first part of a song with drums only
    while (chordPart < parts.size() && isDrumRole(parts[chordPart]->role)) ++chordPart;
    if (chordPart == parts.size()) chordPart = 0;
    for (std::size_t pi = 0; pi < parts.size(); ++pi) {
        const Track& t = *parts[pi];
        const int tIdx = static_cast<int>(parts[pi] - c.tracks.data());
        const std::string tName = trackLabel(t);
        const bool perc = isDrumRole(t.role);
        const std::string partId = "P" + std::to_string(pi + 1);
        std::vector<int> pitches;
        for (auto& n : t.notes) pitches.push_back(n.pitch);
        std::nth_element(pitches.begin(), pitches.begin() + static_cast<std::ptrdiff_t>(pitches.size() / 2), pitches.end());
        bool bass = pitches[pitches.size() / 2] < 55;
        {
            std::size_t offGrid = 0;
            for (auto& n : t.notes) if (n.start % std::max(1, div / 8) != 0) ++offGrid;
            if (offGrid) {
                unsupported.insert("microtiming quantized to 1/32 notes");
                drop("microtiming", "changed", tIdx, tName, -1, -1, std::to_string(offGrid) + " note onsets quantized to 1/32 notes; performed onsets kept as note attack offsets");
            }
        }
        // MG-3917: swells and pedalling become marks; the item counts only the controller events still not written.
        std::size_t writtenControls = 0;
        const std::vector<ScoreMark> partMarks = scoreMarks(t, perc, div, endOfScore, writtenControls);
        if (writtenControls < t.controls.size()) {
            unsupported.insert("controllers (CC, pitch bend, aftertouch) not represented");
            const std::string all = std::to_string(t.controls.size());
            drop("controllers", "dropped", tIdx, tName, -1, -1,
                 (writtenControls == 0 ? all : std::to_string(t.controls.size() - writtenControls) + " of " + all) + " controller events not written");
        }
        unsupported.insert("note velocities written as eight dynamics levels (ppp to fff)");
        // Build note groups by onset (quantized to 1/32), clipped to the next onset for notation. MG-1267/MG-1268: each
        // quantized length at an onset is its own layer (longest first), and the n-th copy of a pitch within one length
        // goes to that length's n-th layer; layer k is written as voice k + 1, so no note is lengthened or merged.
        Tick q = std::max(1, div / 8);
        std::map<Tick, std::vector<const Note*>> groups;
        for (const auto& n : t.notes) groups[(n.start + q / 2) / q * q].push_back(&n);
        // MG-2319: attacks[k] is the performed onset of pitches[k] after the written (1/32 group) onset; 0 when on it.
        struct Layer { Tick dur; std::vector<int> pitches; Articulation art; std::vector<Tick> attacks; };
        struct Ev { Tick start, dur; std::vector<int> pitches; Articulation art; std::vector<Layer> extra; int velocity; std::vector<Tick> attacks; };
        std::vector<Ev> evs;
        std::size_t maxVoice = 1;
        for (auto it = groups.begin(); it != groups.end(); ++it) {
            std::map<Tick, std::vector<const Note*>, std::greater<Tick>> lengths;
            for (auto* n : it->second) lengths[std::max<Tick>(q, (n->duration + q / 2) / q * q)].push_back(n);
            std::vector<Layer> layers;
            for (auto& [len, ns] : lengths) {
                std::vector<Layer> copies;
                std::map<int, std::size_t> seen;
                for (auto* n : ns) {
                    const std::size_t k = seen[n->pitch]++;
                    if (k >= copies.size()) copies.push_back({len, {}, n->articulation, {}});
                    copies[k].pitches.push_back(n->pitch);
                    copies[k].attacks.push_back(n->start - it->first);
                }
                for (auto& l : copies) {  // pitches in order, each keeping its own attack
                    std::vector<std::pair<int, Tick>> pa;
                    for (std::size_t i = 0; i < l.pitches.size(); ++i) pa.emplace_back(l.pitches[i], l.attacks[i]);
                    std::sort(pa.begin(), pa.end());
                    for (std::size_t i = 0; i < pa.size(); ++i) { l.pitches[i] = pa[i].first; l.attacks[i] = pa[i].second; }
                    layers.push_back(std::move(l));
                }
            }
            Tick dur = layers.front().dur;
            auto nx = std::next(it);
            if (nx != groups.end() && it->first + dur > nx->first) {
                drop("overlap_truncated", "changed", tIdx, tName, it->first, -1,
                     "onset length " + std::to_string(dur) + " notated as " + std::to_string(nx->first - it->first) + " ticks before the next onset at tick " + std::to_string(nx->first));
                dur = nx->first - it->first;
                unsupported.insert("overlapping notes in one part truncated for notation");
            }
            int loudest = 1;
            for (auto* n : it->second) loudest = std::max(loudest, static_cast<int>(n->velocity));
            Ev e{it->first, dur, layers.front().pitches, layers.front().art, {}, loudest, layers.front().attacks};
            for (std::size_t k = 1; k < layers.size(); ++k) {
                layers[k].dur = std::min(layers[k].dur, dur);
                e.extra.push_back(std::move(layers[k]));
            }
            maxVoice = std::max(maxVoice, e.extra.size() + 1);
            evs.push_back(std::move(e));
        }
        x << "<part id=\"P" << pi + 1 << "\">\n";
        std::size_t ei = 0;
        Tick carryStart = -1, carryDur = 0;
        std::vector<int> carryP;
        Articulation carryArt = Articulation::Normal;
        Spelling carrySpelling;
        struct Carry { Tick dur; std::vector<int> pitches; Spelling spelling; };
        std::string lastLevel;  // MG-1266: last dynamics level written in this part
        int marks = 0;
        std::map<std::size_t, Carry> voiceCarry;  // further voices tied across a bar line
        bool inLegato = false;  // MG-2319: the last voice-1 onset of this part was legato
        std::size_t ti = 0;  // next tempo change to write (first part only)
        std::size_t mi = 0;  // MG-3917: next mark of this part to write
        for (int b = 0; b < bars; ++b) {
            Tick m0 = c.timeMap.barToTick(b), m1 = c.timeMap.barToTick(b + 1);
            auto meter = c.timeMap.meterAtBar(b);
            const KeySignature key = keyAtBarOf(c, b);
            const Spelling spelling = spellingOf(key);
            x << "<measure number=\"" << b + 1 << "\">\n";
            bool meterChange = b == 0 || c.timeMap.meterAtBar(b - 1).numerator != meter.numerator || c.timeMap.meterAtBar(b - 1).denominator != meter.denominator;
            bool keyChange = !perc && b > 0 && keyXml(key) != keyXml(keyAtBarOf(c, b - 1));
            if (meterChange || keyChange) {
                x << "<attributes>";
                if (b == 0) x << "<divisions>" << div << "</divisions>";
                if (!perc && (b == 0 || keyChange)) x << keyXml(key);
                if (meterChange) x << "<time><beats>" << meter.numerator << "</beats><beat-type>" << meter.denominator << "</beat-type></time>";
                if (b == 0 && perc) x << "<clef><sign>percussion</sign></clef>";
                else if (b == 0) x << "<clef><sign>" << (bass ? "F" : "G") << "</sign><line>" << (bass ? 4 : 2) << "</line></clef>";
                x << "</attributes>\n";
            }
            if (b == 0 && pi == 0) x << "<direction placement=\"above\"><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>" << static_cast<int>(std::lround(c.timeMap.bpmAt(0)))
                                     << "</per-minute></metronome></direction-type><sound tempo=\"" << static_cast<int>(std::lround(c.timeMap.bpmAt(0))) << "\"/></direction>\n";
            // Tempo changes and chord symbols falling before `until` are written at position `pos` (sounding offset when inside a note).
            auto flushTempi = [&](Tick pos, Tick until, bool atEnd = false) {
                while (pi == 0 && ti < laterTempi.size() && laterTempi[ti].tick < until) {
                    x << tempoDirection(laterTempi[ti].bpm(), laterTempi[ti].tick - pos);
                    if (const auto w = tempoWords.find(ti); w != tempoWords.end())
                        x << markDirection("above", std::string("<words>") + w->second + "</words>", laterTempi[ti].tick - pos);
                    ++ti;
                }
                for (; mi < partMarks.size() && (partMarks[mi].tick < until || (atEnd && partMarks[mi].tick <= until)); ++mi)
                    x << markDirection(partMarks[mi].placement, partMarks[mi].type, partMarks[mi].tick - pos);
                if (pi != chordPart) return;
                for (; ci < chords.size() && chords[ci]->start < until; ++ci) x << chordSymbolXml(*chords[ci], spelling, chords[ci]->start - pos);
            };
            Tick cursor = m0;
            auto emitRest = [&](Tick dur) {
                flushTempi(cursor, cursor + dur);
                bool dot;
                std::string ty = typeFor(dur, div, dot);
                x << "<note><rest/><duration>" << dur << "</duration><voice>1</voice><type>" << ty << "</type>" << (dot ? "<dot/>" : "") << "</note>\n";
            };
            auto emitNotes = [&](Tick pos, Tick dur, const std::vector<int>& ps, bool tieStop, bool tieStart, Articulation art, const Spelling& names, std::size_t voice = 1,
                                 int velocity = 0, const std::vector<Tick>* attacks = nullptr) {
                if (voice == 1) flushTempi(pos, pos + dur);
                if (velocity > 0 && dynamicsLevel(velocity) != lastLevel) {  // MG-1266: first onset and every level change
                    lastLevel = dynamicsLevel(velocity);
                    ++marks;
                    x << "<direction placement=\"below\"><direction-type><dynamics><" << lastLevel << "/></dynamics></direction-type><sound dynamics=\""
                      << std::lround(100.0 * velocity / 90.0) << "\"/></direction>\n";
                }
                bool dot;
                std::string ty = typeFor(dur, div, dot);
                for (std::size_t k = 0; k < ps.size(); ++k) {
                    x << "<note";
                    if (attacks && k < attacks->size() && (*attacks)[k] != 0) x << " attack=\"" << (*attacks)[k] << "\"";  // MG-2319: performed onset
                    x << ">" << (k ? "<chord/>" : "");
                    if (perc) {  // MG-1269: unpitched hit on its drum staff place, linked to its instrument
                        const DrumPlace dp = drumPlace(ps[k]);
                        x << "<unpitched><display-step>" << dp.step << "</display-step><display-octave>" << dp.octave << "</display-octave></unpitched>";
                    } else {
                        auto sp = spell(ps[k], names);
                        x << "<pitch><step>" << sp.step << "</step>";
                        if (sp.alter) x << "<alter>" << sp.alter << "</alter>";
                        x << "<octave>" << sp.octave << "</octave></pitch>";
                    }
                    x << "<duration>" << dur << "</duration>";
                    if (tieStop) x << "<tie type=\"stop\"/>";
                    if (tieStart) x << "<tie type=\"start\"/>";
                    if (perc) x << "<instrument id=\"" << partId << "-I" << ps[k] << "\"/>";
                    x << "<voice>" << voice << "</voice><type>" << ty << "</type>" << (dot ? "<dot/>" : "");
                    if (perc && std::string(drumPlace(ps[k]).head) != "normal") x << "<notehead>" << drumPlace(ps[k]).head << "</notehead>";
                    std::string notations;
                    if (tieStop) notations += "<tied type=\"stop\"/>";
                    if (tieStart) notations += "<tied type=\"start\"/>";
                    if (k == 0) {
                        if (art == Articulation::Staccato) notations += "<articulations><staccato/></articulations>";
                        else if (art == Articulation::Accent) notations += "<articulations><accent/></articulations>";
                        else if (art == Articulation::Tenuto) notations += "<articulations><tenuto/></articulations>";
                        else if (art == Articulation::Marcato) notations += "<articulations><strong-accent/></articulations>";
                    }
                    if (!notations.empty()) x << "<notations>" << notations << "</notations>";
                    x << "</note>\n";
                }
            };
            if (carryStart >= 0) {
                Tick d = std::min(carryDur, m1 - m0);
                emitNotes(m0, d, carryP, true, carryDur > d, carryArt, carrySpelling);  // spelled as where it started
                cursor = m0 + d;
                carryDur -= d;
                if (carryDur <= 0) carryStart = -1;
            }
            std::vector<const Ev*> inMeasure;
            while (ei < evs.size() && evs[ei].start < m1) {
                Ev& e = evs[ei];
                if (e.start < cursor) { ++ei; continue; }
                inMeasure.push_back(&e);
                if (e.start > cursor) emitRest(e.start - cursor);
                Tick inBar = std::min(e.dur, m1 - e.start);
                bool crosses = e.dur > inBar;
                const bool legato = e.art == Articulation::Legato;
                if (legato != inLegato) {  // MG-2319: text at the start of each legato run (voice 1); MG-2991: "ord." ends it
                    flushTempi(e.start, e.start + 1);
                    x << "<direction placement=\"above\"><direction-type><words>" << (legato ? "legato" : "ord.") << "</words></direction-type></direction>\n";
                }
                inLegato = legato;
                emitNotes(e.start, inBar, e.pitches, false, crosses, e.art, spelling, 1, e.velocity, &e.attacks);
                if (crosses) { carryStart = m1; carryDur = e.dur - inBar; carryP = e.pitches; carryArt = Articulation::Normal; carrySpelling = spelling; }
                cursor = e.start + inBar;
                ++ei;
            }
            if (cursor < m1 && carryStart < 0) emitRest(m1 - cursor);
            else if (cursor < m1 && carryStart >= 0) emitRest(m1 - cursor);
            flushTempi(std::max(cursor, m1), m1, b + 1 == bars);  // safety: anything left in this measure, placed by a backward offset; marks at the score's end
            // MG-1267/MG-1268: further voices follow voice 1, from the measure start; gaps are forward moves.
            for (std::size_t v = 2; v <= maxVoice; ++v) {
                const std::size_t li = v - 2;
                auto cit = voiceCarry.find(v);
                bool sounding = cit != voiceCarry.end();
                for (const Ev* e : inMeasure) sounding = sounding || e->extra.size() > li;
                if (!sounding) continue;
                x << "<backup><duration>" << (m1 - m0) << "</duration></backup>\n";
                auto forward = [&](Tick d) { x << "<forward><duration>" << d << "</duration><voice>" << v << "</voice></forward>\n"; };
                Tick pos = m0;
                if (cit != voiceCarry.end()) {
                    Carry& cr = cit->second;
                    const Tick d = std::min(cr.dur, m1 - m0);
                    emitNotes(m0, d, cr.pitches, true, cr.dur > d, Articulation::Normal, cr.spelling, v);
                    pos = m0 + d;
                    cr.dur -= d;
                    if (cr.dur <= 0) voiceCarry.erase(cit);
                }
                for (const Ev* e : inMeasure) {
                    if (e->extra.size() <= li) continue;
                    const Layer& l = e->extra[li];
                    if (e->start > pos) forward(e->start - pos);
                    const Tick inBar = std::min(l.dur, m1 - e->start);
                    const bool crosses = l.dur > inBar;
                    if (l.art == Articulation::Legato && e->art != Articulation::Legato) {  // no legato text covers this voice
                        unsupported.insert("legato articulation not represented");
                        drop("legato", "dropped", tIdx, tName, e->start, -1, "legato articulation of a further voice not written");
                    }
                    emitNotes(e->start, inBar, l.pitches, false, crosses, l.art, spelling, v, 0, &l.attacks);
                    if (crosses) voiceCarry[v] = {l.dur - inBar, l.pitches, spelling};
                    pos = e->start + inBar;
                }
                if (pos < m1) forward(m1 - pos);
            }
            x << "</measure>\n";
        }
        x << "</part>\n";
        // MG-1533 (CAP-0178 AC-7): a chord (two or more notes of this pitched track starting together) whose top note is at
        // least kTopVoiceAccentSteps louder than every other note, written without an accent or marcato mark, loses that accent: the
        // score writes one dynamics mark for the chord, not a velocity per note.
        if (!perc) {
            std::map<Tick, std::vector<const Note*>> byStart;
            for (const auto& n : t.notes) byStart[n.start].push_back(&n);
            for (const auto& [at, group] : byStart) {
                if (group.size() < 2) continue;
                const Note* top = group.front();
                for (const Note* n : group)
                    if (n->pitch > top->pitch || (n->pitch == top->pitch && n->velocity > top->velocity)) top = n;
                // The score writes the chord with the mark of its first note (the layer's articulation): an accent or marcato
                // there keeps the accent audible in the score.
                if (group.front()->articulation == Articulation::Accent || group.front()->articulation == Articulation::Marcato) continue;
                int others = 0;
                for (const Note* n : group)
                    if (n != top) others = std::max(others, n->velocity);
                if (top->velocity - others < kTopVoiceAccentSteps) continue;
                drop("top_voice_accent", "dropped", tIdx, tName, at, top->pitch,
                     "chord at bar " + std::to_string(c.timeMap.tickToBar(at).bar + 1) + ": top-voice accent (velocity " + std::to_string(top->velocity) +
                         " over " + std::to_string(others) + ") not written");
            }
        }
        drop("velocities", "changed", tIdx, tName, -1, -1,
             "velocities of " + std::to_string(t.notes.size()) + " notes written as " + std::to_string(marks) + " dynamics marks");
    }
    x << "</score-partwise>\n";
    rep.xml = x.str();
    rep.parts = static_cast<int>(parts.size());
    rep.measures = bars;
    rep.unsupported.assign(unsupported.begin(), unsupported.end());
    return rep;
}

std::vector<std::string> checkMusicXmlStructure(const std::string& xml) {
    std::vector<std::string> problems;
    std::vector<std::string> stack;
    std::set<std::string> scoreParts;
    bool sawPartList = false, sawRoot = false;
    int expectedMeasure = 0;
    bool inNote = false, noteHasDuration = false, noteIsChordOrGrace = false;
    std::string currentPart;
    bool firstMeasureHasDivisions = false;
    std::size_t p = 0;
    auto attr = [](const std::string& tag, const std::string& name) {
        auto k = tag.find(name + "=\"");
        if (k == std::string::npos) return std::string();
        auto e = tag.find('"', k + name.size() + 2);
        return tag.substr(k + name.size() + 2, e - k - name.size() - 2);
    };
    while ((p = xml.find('<', p)) != std::string::npos) {
        auto e = xml.find('>', p);
        if (e == std::string::npos) { problems.push_back("unterminated tag"); break; }
        std::string tag = xml.substr(p + 1, e - p - 1);
        p = e + 1;
        if (tag.empty() || tag[0] == '?' || tag[0] == '!') continue;
        bool closing = tag[0] == '/';
        bool selfClosing = tag.back() == '/';
        std::string name = tag.substr(closing ? 1 : 0);
        name = name.substr(0, name.find_first_of(" /"));
        if (!closing) {
            if (stack.empty()) { if (name != "score-partwise") problems.push_back("root must be score-partwise"); sawRoot = true; }
            if (name == "part-list") sawPartList = true;
            if (name == "score-part") scoreParts.insert(attr(tag, "id"));
            if (name == "part") {
                if (!sawPartList) problems.push_back("part before part-list");
                currentPart = attr(tag, "id");
                if (!scoreParts.count(currentPart)) problems.push_back("part '" + currentPart + "' not declared in part-list");
                expectedMeasure = 1;
                firstMeasureHasDivisions = false;
            }
            if (name == "measure") {
                if (attr(tag, "number") != std::to_string(expectedMeasure)) problems.push_back("measure numbering not sequential in part " + currentPart);
                ++expectedMeasure;
            }
            if (name == "divisions" && expectedMeasure == 2) firstMeasureHasDivisions = true;
            if (name == "note") { inNote = true; noteHasDuration = false; noteIsChordOrGrace = false; }
            if (inNote && name == "duration") noteHasDuration = true;
            if (inNote && name == "grace") noteIsChordOrGrace = true;
            if (!selfClosing) stack.push_back(name);
        } else {
            if (stack.empty() || stack.back() != name) { problems.push_back("mismatched closing tag </" + name + ">"); return problems; }
            stack.pop_back();
            if (name == "note") { if (!noteHasDuration && !noteIsChordOrGrace) problems.push_back("note without duration"); inNote = false; }
            if (name == "measure" && expectedMeasure == 2 && !firstMeasureHasDivisions) problems.push_back("first measure lacks divisions in part " + currentPart);
        }
    }
    if (!sawRoot) problems.push_back("empty document");
    if (!stack.empty()) problems.push_back("unclosed elements");
    if (!sawPartList) problems.push_back("part-list missing");
    return problems;
}

// ---------------- MG-106 ----------------
namespace {
Json requestJsonImpl(const gen::ComposeRequest& r) {
    Json j = Json::object();
    j["title"] = r.title; j["preset"] = r.preset; j["seed"] = static_cast<std::int64_t>(r.seed); j["humanize"] = r.humanize;
    if (r.tempo) j["tempo"] = *r.tempo;
    if (r.key) { Json k = Json::object(); k["tonic"] = r.key->tonic; k["scale"] = r.key->scale; j["key"] = k; }
    j["meter"] = Json(JsonArray{Json(r.meterNumerator), Json(r.meterDenominator)});
    j["form"] = r.form;
    if (r.totalBars) j["totalBars"] = *r.totalBars;  // MG-1395
    Json secs = Json::array();
    for (const auto& s : r.sections) {
        Json e = Json::object(); e["label"] = s.label; e["type"] = s.type; e["bars"] = s.bars; e["energy"] = s.energy;
        if (s.tension) e["tension"] = *s.tension;  // MG-3846: written only when declared
        secs.push(e);
    }
    j["sections"] = secs;
    if (r.tempoEnd) j["tempoEnd"] = *r.tempoEnd;  // MG-3846 (MG-2550 end tempo): written only when set
    {  // MG-3846: chord snap per role, written only when a role carries it (an explicit 0 included)
        Json snap = Json::object();
        for (const auto& [ro, params] : r.roleParams)
            if (auto x = params.find("chord_snap"); x != params.end()) snap[roleName(ro)] = x->second;
        if (!snap.asObject().empty()) j["chordSnap"] = snap;
    }
    Json roles = Json::array(); for (auto ro : r.roles) roles.push(roleName(ro)); j["roles"] = roles;
    Json ov = Json::object(); for (auto& [ro, s] : r.strategyOverride) ov[roleName(ro)] = s; j["strategyOverride"] = ov;
    // MG-1543/MG-1544 opt-in song switches: written only when on, so existing packages stay byte-identical; a package
    // made with a switch rebuilds the same song.
    if (r.reuseTheme) j["reuseTheme"] = true;
    if (r.shareLabelMaterial) j["shareLabelMaterial"] = true;  // MG-2024: written only when on
    if (r.independentBass) j["independentBass"] = true;
    if (r.guardPadBass) j["guardPadBass"] = true;
    if (r.boundaryMelody) j["boundaryMelody"] = true;  // MG-1530
    if (r.drumsFollowBass) j["drumsFollowBass"] = true;  // MG-2073: written only when on
    if (r.drumsFollowParts) j["drumsFollowParts"] = true;
    if (r.compoundBeats) j["compoundBeats"] = true;      // MG-1645: written only when on
    if (!r.lyrics.empty()) j["lyrics"] = r.lyrics;        // MG-1613: written only when set
    if (r.coordinatedKickBass) j["kickBass"] = true;      // MG-3496: written only when on
    if (r.velocityArc == "section") j["velocityArc"] = "section";  // MG-2116: written only when on
    if (r.kickBassBudget > 0) j["kickBassBudget"] = static_cast<std::int64_t>(r.kickBassBudget);
    // MG-3844 (new songs only): the new theme rule is recorded; a stored request without the key replays the earlier route.
    if (!r.themeBelowEntryEnergy) j["themeEntryEnergy"] = true;
    // MG-1550/MG-1493: drum rules 2 (generate --drum-rules 2), written only when asked for.
    if (auto d = r.roleParams.find(TrackRole::Drums); d != r.roleParams.end())
        if (auto x = d->second.find("rules"); x != d->second.end() && x->second == 2.0) j["drumRules"] = 2;
    if (!r.oneNoteRiff.empty()) {  // MG-1544: intended one-note parts, written only when named
        Json riff = Json::array();
        for (auto ro : r.oneNoteRiff) riff.push(roleName(ro));
        j["oneNoteRiff"] = riff;
    }
    return j;
}
gen::ComposeRequest requestFromImpl(const Json& j) {
    gen::ComposeRequest r;
    r.title = j["title"].asString("Untitled"); r.preset = j["preset"].asString(); r.seed = static_cast<std::uint64_t>(j["seed"].asInt()); r.humanize = j["humanize"].asBool(true);
    if (j.contains("tempo")) r.tempo = j["tempo"].asDouble();
    if (j.contains("key")) r.key = KeySignature{static_cast<int>(j["key"]["tonic"].asInt()), j["key"]["scale"].asString()};
    if (j["meter"].size() == 2) { r.meterNumerator = static_cast<int>(j["meter"].asArray()[0].asInt()); r.meterDenominator = static_cast<int>(j["meter"].asArray()[1].asInt()); }
    r.form = j["form"].asString();
    if (j.contains("totalBars")) r.totalBars = static_cast<int>(j["totalBars"].asInt());
    for (const auto& s : j["sections"].asArray()) {
        r.sections.push_back({s["label"].asString(), s["type"].asString(), static_cast<int>(s["bars"].asInt()), s["energy"].asDouble()});
        if (s["tension"].isNumber()) r.sections.back().tension = s["tension"].asDouble();  // MG-3846
    }
    if (j["tempoEnd"].isNumber()) r.tempoEnd = j["tempoEnd"].asDouble();  // MG-3846
    for (const auto& [k, v] : j["chordSnap"].asObject())               // MG-3846
        if (auto x = roleFromName(k); x && v.isNumber()) r.roleParams[x.value()]["chord_snap"] = v.asDouble();
    for (const auto& ro : j["roles"].asArray()) { auto x = roleFromName(ro.asString()); if (x) r.roles.push_back(x.value()); }
    for (const auto& [k, v] : j["strategyOverride"].asObject()) { auto x = roleFromName(k); if (x) r.strategyOverride[x.value()] = v.asString(); }
    r.reuseTheme = j["reuseTheme"].asBool(false);            // MG-1543
    r.shareLabelMaterial = j["shareLabelMaterial"].asBool(false);  // MG-2024
    r.independentBass = j["independentBass"].asBool(false);  // MG-1543
    r.guardPadBass = j["guardPadBass"].asBool(false);        // MG-1544
    r.boundaryMelody = j["boundaryMelody"].asBool(false);    // MG-1530
    r.drumsFollowBass = j["drumsFollowBass"].asBool(false);  // MG-2073
    r.drumsFollowParts = j["drumsFollowParts"].asBool(false);
    r.compoundBeats = j["compoundBeats"].asBool(false);      // MG-1645
    r.lyrics = j["lyrics"].asString();                       // MG-1613 (absent: no lyric)
    r.coordinatedKickBass = j["kickBass"].asBool(false);      // MG-3496
    if (j["velocityArc"].asString() == "section") r.velocityArc = "section";  // MG-2116: only this value turns it on
    r.kickBassBudget = static_cast<int>(std::clamp<std::int64_t>(j["kickBassBudget"].asInt(0), 0, 4096));
    r.themeBelowEntryEnergy = !j["themeEntryEnergy"].asBool(false);  // MG-3844: missing = written before MG-3844
    if (j["drumRules"].asInt(1) == 2) r.roleParams[TrackRole::Drums]["rules"] = 2.0;  // MG-1550/MG-1493
    for (const auto& ro : j["oneNoteRiff"].asArray()) { auto x = roleFromName(ro.asString()); if (x) r.oneNoteRiff.push_back(x.value()); }
    return r;
}
}  // namespace

Json requestToJson(const gen::ComposeRequest& r) { return requestJsonImpl(r); }
gen::ComposeRequest requestFromJson(const Json& j) { return requestFromImpl(j); }

namespace {
// MG-3832: the three entries of the manifest that say what can be brought back and what cannot.
void addSeedAndPlanRecords(const Composition& c, const gen::ComposeRequest* request, const RecordedPlan* recorded, Json& manifest) {
    const auto text = [&](const char* key) {
        const auto it = c.metadata.find(key);
        return it == c.metadata.end() ? std::string() : it->second;
    };
    const std::string plan = text("mgl.plan");
    const std::string planHash = recorded && !recorded->planSha256.empty() ? recorded->planSha256 : plan.empty() ? std::string() : sha256Hex(plan);
    const std::string planSeed = text("mgl.seed");
    Json scope = Json::object();
    if (request) scope["seed"] = Json(request->seed);
    else scope["seed"] = planSeed.empty() ? Json() : Json(planSeed);
    scope["governs"] = textList(seedGoverns());
    scope["doesNotGovern"] = textList(seedDoesNotGovern());
    manifest["seedScope"] = scope;

    std::set<std::string> models;
    Json model = Json::object();
    if (recorded && !recorded->model.empty()) {
        models.insert(recorded->model);
        if (recorded->auditId) model["auditId"] = Json(*recorded->auditId);
        if (recorded->support) model["support"] = *recorded->support;  // MG-2322: only with a readable recorded call
    } else {
        for (const auto& t : c.tracks)
            if (t.engine.rfind("llm:", 0) == 0) models.insert(t.engine.substr(4));
        const std::string written = text("planProvenance");  // the compose window: who wrote the plan
        if (written.rfind("llm:", 0) == 0) models.insert(written.substr(4));
    }
    model["state"] = models.empty() ? "not_recorded" : "recorded";
    model["models"] = textList({models.begin(), models.end()});
    manifest["modelRequest"] = model;

    Json planRecord = Json::object();
    planRecord["state"] = planHash.empty() ? "none" : "recorded";
    if (!planHash.empty()) {
        planRecord["sha256"] = planHash;
        planRecord["seed"] = planSeed.empty() ? Json() : Json(planSeed);
    }
    manifest["plan"] = planRecord;
}
}  // namespace

Json reproducibilityManifest(const Composition& c, const gen::ComposeRequest* request, const std::map<std::string, std::string>& environment,
                             const RecordedPlan* recorded) {
    Json j = Json::object();
    j["schema"] = "midigenesis.reproducibility";
    j["engineVersion"] = std::string("midigenesis ") + MIDIGENESIS_VERSION;
    j["build"] = mg::thisBuild().toJson();  // MG-645: the build that wrote the manifest (same object as --version --json)
    const auto& reg = gen::GeneratorRegistry::builtin();
    j["catalog"] = Json(JsonObject{{"strategies", Json(static_cast<std::int64_t>(reg.size()))}, {"sha256", Json(gen::catalogueSha256(reg))}});
    if (request) j["request"] = requestJsonImpl(*request);
    Json engines = Json::object();
    bool deterministic = request != nullptr;
    std::vector<std::string> missing;
    for (const auto& t : c.tracks) {
        engines[t.name] = t.engine;  // the asked engine
        if (t.engine.rfind("neural:", 0) == 0 || t.engine.rfind("llm:", 0) == 0 || t.engine.find("mock") != std::string::npos) deterministic = false;
        else if (!reg.contains(t.engine) && t.engine != "import") missing.push_back(t.engine);
    }
    j["engines"] = engines;
    j["deterministic"] = deterministic && missing.empty();
    Json miss = Json::array(); for (auto& m : missing) miss.push(m); j["missingAssets"] = miss;
    Json env = Json::object();
#ifdef _MSC_VER
    env["compiler"] = "MSVC " + std::to_string(_MSC_FULL_VER);
#endif
    for (const auto& [k, v] : environment) env[k] = v;
    env["toolchain"] = toolchainReport(thisToolchain());  // MG-2609
    j["environment"] = env;
    {  // MG-2609: how the song was made, as recorded in the song; null when not recorded
        Json made = Json::object();
        const auto stored = [&](const char* key) {
            const auto it = c.metadata.find(key);
            return it == c.metadata.end() ? Json() : Json(it->second);
        };
        made["seed"] = stored("mgl.seed");
        made["planSha256"] = stored("mgl.source_sha256");
        made["servedModel"] = recorded && !recorded->model.empty() ? Json(recorded->model) : Json();  // MG-2609
        Json parameters = Json::object();
        for (const char* key : {"compiler", "genre", "style", "engine_mode", "follow_chords", "theme_stream", "drum_feel", "sound_rules", "voicing"})
            if (const Json v = stored((std::string("mgl.") + key).c_str()); !v.isNull()) parameters[key] = v;
        made["parameters"] = parameters.asObject().empty() ? Json() : parameters;
        j["creation"] = made;
    }
    auto lin = c.metadata.find("lineage");
    j["lineage"] = lin == c.metadata.end() ? std::string("direct") : lin->second;
    j["midiExportVersion"] = midi::kSmfExportVersion;
    j["midiSha256"] = sha256Hex(midi::writeSmf(midi::compositionToSmf(c)));
    j["dependencies"] = "see docs/licenses/dependencies.json";
    addSeedAndPlanRecords(c, request, recorded, j);  // MG-3832
    return j;
}

namespace detail {
// MG-3483: the manifest's renderer entry (contracts/bundle-renderer-entry.md in the spec folder).
Json rendererEntry(const SoundFontUse& use, const std::string& rendererName, const std::string& rendererVersion) {
    std::string version = text::trim(rendererVersion).empty() ? std::string("unknown") : rendererVersion;
    if (version.size() > 64) {  // cut without splitting a UTF-8 character
        std::size_t n = 64;
        while (n > 0 && (static_cast<unsigned char>(version[n]) & 0xC0u) == 0x80u) --n;
        version.resize(n);
    }
    Json sf = Json::object();
    sf["name"] = use.name;
    sf["sha256"] = text::asciiLower(use.sha256);
    sf["version"] = text::trim(use.version).empty() ? std::string("unknown") : use.version;
    Json r = Json::object();
    r["name"] = rendererName;
    r["version"] = version;
    r["soundfont"] = sf;
    return r;
}

// MG-3483: the renderer-entry rule of checkBundleFiles, run after every listed file matched its hash.
Status checkRendererEntry(const fs::path& root, const Json& manifest) {
    const std::string recordName = std::string("preview.wav") + kSoundFontRecordSuffix;
    if (!manifest["files"].contains(recordName)) return okStatus();
    const auto changed = [](const std::string& file, const std::string& why) { return Status::fail("bundle.changed", file + ": " + why); };
    auto recordText = readText(pathToUtf8(root / pathFromUtf8(recordName)), 1u * 1024u * 1024u);
    if (!recordText) return changed(recordName, "it is not a SoundFont record");
    auto record = Json::parse(recordText.value());
    if (!record || !record.value().isObject() || !record.value()["soundfont"].isObject())
        return changed(recordName, "it is not a SoundFont record");
    const Json& entry = manifest["audio"]["renderer"];
    const Json& sf = entry["soundfont"];
    if (!entry.isObject() || !entry["name"].isString() || !entry["version"].isString() || !sf.isObject() || !sf["name"].isString() ||
        !sf["sha256"].isString() || !sf["version"].isString())
        return changed("manifest.json", "the preview has a SoundFont record but no complete renderer entry (export again to add it)");
    const Json& rsf = record.value()["soundfont"];
    const std::pair<const char*, std::pair<std::string, std::string>> pairs[] = {
        {"renderer", {entry["name"].asString(), record.value()["renderer"].asString()}},
        {"SoundFont", {sf["name"].asString(), rsf["name"].asString()}},
        {"SoundFont SHA-256", {sf["sha256"].asString(), rsf["sha256"].asString()}},
    };
    for (const auto& [what, values] : pairs)
        if (values.first != values.second)
            return changed("manifest.json", std::string("the renderer entry names ") + what + " " + values.first + " but the SoundFont record names " + values.second);
    return okStatus();
}
}  // namespace detail

Status checkBundleFiles(const std::string& folder) {
    const auto changed = [](const std::string& file, const std::string& why) { return Status::fail("bundle.changed", file + ": " + why); };
    const fs::path root = pathFromUtf8(folder), list = root / "manifest.json";
    std::error_code ec;
    if (!fs::exists(list, ec)) return okStatus();
    auto text = readText(pathToUtf8(list), 16u * 1024u * 1024u);
    if (!text) return changed("manifest.json", "it cannot be read");
    auto m = Json::parse(text.value());
    if (!m) return changed("manifest.json", "it is not valid JSON");
    if (m.value()["schema"].asString() != "midigenesis.bundle") return okStatus();
    if (!m.value()["files"].isObject()) return changed("manifest.json", "it has no list of files");
    for (const auto& [name, hash] : m.value()["files"].asObject()) {
        const fs::path rel = pathFromUtf8(name);
        if (name.empty() || name.find_first_of("\\:") != std::string::npos || rel.is_absolute() || rel.has_root_path() ||
            std::any_of(rel.begin(), rel.end(), [](const fs::path& part) { return part == ".."; }))
            return changed("manifest.json", "it lists a file outside the folder");
        if (!fs::is_regular_file(root / rel, ec)) return changed(name, "the file is missing");
        const auto got = sha256File(pathToUtf8(root / rel));
        if (!got) return changed(name, "the file cannot be read");
        if (got.value().first != hash.asString()) return changed(name, "the file was changed after the export");
    }
    return detail::checkRendererEntry(root, m.value());
}

namespace {
// An AI model or a mock wrote the track (reproducibilityManifest marks the same names as not deterministic).
bool aiOrMockEngine(const std::string& engine) {
    return engine.rfind("neural:", 0) == 0 || engine.rfind("llm:", 0) == 0 || engine.find("mock") != std::string::npos;
}

// MG-5329: the sentence that names the engines this program does not have (contracts/reproduce-answers.md).
std::string missingEngineReason(const std::vector<std::string>& names) {
    constexpr std::size_t kNamed = 5;
    std::string list;
    for (std::size_t i = 0; i < std::min(names.size(), kNamed); ++i) list += (i ? ", '" : "'") + names[i] + "'";
    if (names.size() > kNamed) list += " and " + std::to_string(names.size() - kNamed) + " more";
    return (names.size() == 1 ? "engine missing: " + list + " is not" : "engines missing: " + list + " are not") +
           " in this program's engine list, so the song cannot be made again exactly";
}
}  // namespace

ReproCheck reproduce(const Json& m, const std::string& expected) {
    ReproCheck r;
    // MG-5329: the reasons themselves are asked first and the mark "deterministic" last. The export sets this mark to false for
    // every one of them, so it does not say which one it is.
    bool aiOrMock = false, nameless = false;
    std::set<std::string> missing;  // named in the file, not in this program's catalogue
    const auto lookUp = [&](const std::string& engine) {
        if (aiOrMockEngine(engine)) aiOrMock = true;
        else if (engine != "import" && !gen::GeneratorRegistry::builtin().contains(engine)) {
            const std::string name = text::cutBetweenLetters(text::oneLine(engine), 80);
            if (name.empty()) nameless = true;
            else missing.insert(name);
        }
    };
    for (const auto& [track, engine] : m["engines"].asObject()) lookUp(engine.asString());
    for (const auto& engine : m["missingAssets"].asArray()) lookUp(engine.asString());  // two tracks of one name share an entry above
    r.missingAssets.assign(missing.begin(), missing.end());
    const std::string nondeterministic = "neural/LLM or mock engines are nondeterministic; exact reproduction is not expected";
    if (aiOrMock) { r.reason = nondeterministic; return r; }
    if (!m.contains("request")) { r.reason = "no compose request recorded"; return r; }
    if (!missing.empty()) { r.reason = missingEngineReason(r.missingAssets); return r; }
    if (nameless) { r.reason = "a track names no engine, so the song cannot be made again exactly"; return r; }
    if (!m["deterministic"].asBool() && m["missingAssets"].asArray().empty()) { r.reason = nondeterministic; return r; }
    r.deterministic = true;
    gen::ComposeReport report;
    const gen::ComposeRequest req = requestFromImpl(m["request"]);
    auto c = gen::composeSong(req, &report);
    if (!c) { r.reason = "re-composition failed: " + c.error().message; return r; }
    r.engineSwaps = gen::engineSwaps(report);
    // Manifests written before the version field hold the version 1 (historical) MIDI hash.
    const int ver = m.contains("midiExportVersion") ? static_cast<int>(m["midiExportVersion"].asInt(1)) : 1;
    const auto hashOf = [&](const Composition& song) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(song, midi::smfExportVersionFromInt(ver)))); };
    std::string got = hashOf(c.value());
    r.identical = got == expected;
    r.reason = r.identical ? "identical canonical MIDI" : "MIDI differs (expected " + expected.substr(0, 12) + ", got " + got.substr(0, 12) + ")";
    return r;
}

// ---------------- MG-648 (R6-027) ----------------
std::map<std::string, int> ExportDropReport::counts() const {
    std::map<std::string, int> n;
    for (const auto& d : items) ++n[d.kind];
    return n;
}

Json ExportDropReport::toJson() const {
    Json j = Json::object();
    j["schema"] = "midigenesis.export_report";
    j["version"] = 1;
    Json arr = Json::array();
    auto orNull = [](std::int64_t v) { return v < 0 ? Json(nullptr) : Json(v); };
    for (const auto& d : items) {
        Json e = Json::object();
        e["target"] = d.target;
        e["kind"] = d.kind;
        e["disposition"] = d.disposition;
        e["track"] = orNull(d.track);
        e["trackName"] = d.trackName;
        e["tick"] = orNull(d.tick);
        e["pitch"] = orNull(d.pitch);
        e["detail"] = d.detail;
        arr.push(e);
    }
    j["items"] = arr;
    Json cnt = Json::object();
    for (const auto& [k, v] : counts()) cnt[k] = v;
    j["counts"] = cnt;
    j["total"] = static_cast<std::int64_t>(items.size());
    Json st = Json::object();
    st["checked"] = musicxmlStructureChecked;
    Json issues = Json::array();
    for (const auto& i : musicxmlStructureIssues) issues.push(i);
    st["issues"] = issues;
    j["musicxmlStructure"] = st;
    j["interchange"] = interchange.toJson();  // MG-2319
    if (!fidelity.isNull()) j["fidelity"] = fidelity;  // MG-2614
    if (!length.isNull()) j["length"] = length;        // MG-2276 (opt-in)
    return j;
}

Json lengthReport(const Composition& song, const midi::SmfFile& full) {
    Tick first = -1, last = -1, endMark = 0;
    for (const auto& t : full.tracks)
        for (const auto& e : t.events) {
            if (e.isMeta() && e.metaType == 0x2F) endMark = std::max(endMark, e.tick);
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            const bool on = e.kind() == 0x90 && e.data[1] > 0;
            const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
            if (on && (first < 0 || e.tick < first)) first = e.tick;
            if (off) last = std::max(last, e.tick);
        }
    const int bars = song.totalBars();
    const Tick arrangedEnd = song.timeMap.barToTick(bars);
    bool fromSections = false;
    for (const auto& s : song.sections) fromSections = fromSections || s.bars > 0;
    Json j = Json::object();
    j["arrangedBars"] = bars;
    j["arrangedEndTick"] = static_cast<std::int64_t>(arrangedEnd);
    j["arrangedFrom"] = fromSections ? "sections" : "notes";
    j["endOfTrackTick"] = static_cast<std::int64_t>(endMark);
    const bool sounds = first >= 0 && last >= first;
    auto tickOrNull = [sounds](Tick v) { return sounds ? Json(static_cast<std::int64_t>(v)) : Json(); };
    j["soundedStartTick"] = tickOrNull(first);
    j["soundedEndTick"] = tickOrNull(last);
    j["soundedStartBar"] = sounds ? Json(song.timeMap.tickToBar(first).bar + 1) : Json();
    j["soundedEndBar"] = sounds ? Json(song.timeMap.tickToBar(std::max(first, last - 1)).bar + 1) : Json();
    j["silentLeadTicks"] = tickOrNull(first);
    j["silentTailTicks"] = tickOrNull(std::max<Tick>(0, arrangedEnd - last));
    j["overrunTicks"] = tickOrNull(std::max<Tick>(0, last - arrangedEnd));
    return j;
}

Json disclosureSidecar(const AiProvenanceMark* mark, const std::string& licence,
                       const std::vector<std::pair<std::string, std::vector<std::uint8_t>>>& midiFiles) {
    Json j = Json::object();
    j["schema"] = "midigenesis.ai_disclosure";
    j["version"] = 1;
    j["ai_involvement"] = mark ? "ai_assisted" : "none_recorded";
    j["mark"] = mark ? Json(mark->text()) : Json();
    Json models = Json::array(), roles = Json::array();
    if (mark) {
        for (const auto& m : mark->models) models.push(m);
        for (const auto& r : mark->roles) roles.push(r);
    }
    j["models"] = models;
    j["roles"] = roles;
    j["app"] = mark ? Json(mark->appVersion) : Json();
    j["revision"] = mark ? Json(mark->revisionToken) : Json();
    j["licence"] = licence;
    Json files = Json::array();
    for (const auto& [name, bytes] : midiFiles) {
        Json f = Json::object();
        f["file"] = name;
        f["sha256"] = sha256Hex(bytes);
        f["carries_mark"] = mark != nullptr;
        files.push(f);
    }
    j["files"] = files;
    return j;
}

std::string lengthReportLine(const Json& l) {
    auto v = [&](const char* key) { return l[key].isNull() ? std::string("none") : std::to_string(l[key].asInt()); };
    const std::string sounded = l["soundedStartBar"].isNull() ? std::string("none") : v("soundedStartBar") + "-" + v("soundedEndBar");
    return "export_length: arranged_bars=" + v("arrangedBars") + " sounded_bars=" + sounded + " silent_lead_ticks=" + v("silentLeadTicks") +
           " silent_tail_ticks=" + v("silentTailTicks") + " end_of_track_tick=" + v("endOfTrackTick");
}

Json InterchangeCheck::toJson() const {
    Json j = Json::object();
    j["level"] = level;
    j["schema"] = "not checked by the product";
    Json st = Json::object();
    st["run"] = structureRun;
    st["issues"] = static_cast<std::int64_t>(structureIssues);
    j["structure"] = st;
    Json rb = Json::object();
    rb["run"] = readBackRun;
    rb["ok"] = readBackOk;
    rb["notes"] = static_cast<std::int64_t>(readBackNotes);
    rb["kept"] = static_cast<std::int64_t>(readBackKept);
    rb["losses"] = static_cast<std::int64_t>(readBackLosses);
    rb["error"] = readBackError;
    j["read_back"] = rb;
    return j;
}

// MG-1530: three separate counts of the export report (package.h).
LossSummary summarizeLosses(const ExportDropReport& report) {
    LossSummary s;
    for (const auto& d : report.items) {
        if (d.kind == "key_change") ++s.keyNames;
        else if (d.target == "score.musicxml") ++s.musicxml;
        else ++s.midi;
    }
    return s;
}

std::string LossSummary::line() const {
    return "export_summary: midi_losses=" + std::to_string(midi) + " musicxml_losses=" + std::to_string(musicxml) +
           " key_name_changes=" + std::to_string(keyNames);
}

// MG-648 detail of a key the MIDI key signature cannot name. SMF export version 3 (chore RP-178 F3-03) writes the
// parent scale's signature and keeps the exact key in an mg:key text event.
namespace {
std::string keyApproxDetail(const midi::SmfKeyApprox& k) {
    std::string d = "key " + keyName(k.key) + " at bar " + std::to_string(k.bar + 1) + " written as a " + (k.writtenMinor ? "minor" : "major") + " key signature";
    if (!k.modeText) return d;
    const int majorPc = ((k.sharpsFlats * 7) % 12 + 12) % 12;
    const KeySignature written{k.writtenMinor ? (majorPc + 9) % 12 : majorPc, k.writtenMinor ? "minor" : "major"};
    const int n = std::abs(k.sharpsFlats);
    const std::string acc = n == 0 ? "no sharps or flats" : std::to_string(n) + (k.sharpsFlats < 0 ? (n == 1 ? " flat" : " flats") : (n == 1 ? " sharp" : " sharps"));
    return d + " (" + keyName(written) + ", " + acc + "); the exact key is kept in an mg:key text event";
}
}  // namespace

// ---------------- MG-1533 (CAP-0178) ----------------
std::string dropAudibility(const std::string& kind) {
    return kind == "key_change" || kind == "chord_symbol" || kind == "muted_track" || kind == "lyric_left_out" ? "cosmetic" : "audible";
}

std::vector<std::string> exportDropClassLines(const ExportDropReport& report) {
    std::vector<std::string> out;
    for (const auto& [kind, n] : report.counts()) out.push_back("export_drop_class: " + kind + "=" + dropAudibility(kind));
    return out;
}

std::vector<std::string> exportReportRows(const ExportDropReport& report) {
    std::vector<std::string> rows;
    for (const auto& d : report.items) rows.push_back(exportReportRow(d));
    return rows;
}

std::string exportReportRow(const ExportDrop& d) {
    return d.target + " | " + d.kind + " | " + d.disposition + " | " + dropAudibility(d.kind) + " | track " +
           (d.track < 0 ? std::string("-") : d.trackName) + " | tick " + (d.tick < 0 ? std::string("-") : std::to_string(d.tick)) + " | " + d.detail;
}

RegisterCheck registerCheck(const Composition& c) {
    RegisterCheck r;
    std::string first;
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel) continue;
        const theory::ResolvedInstrument ri = theory::instrumentInSong(c, t.role, t.program);
        const theory::InstrumentProfile& inst = *ri.profile;
        for (const auto& n : t.notes) {
            if (n.pitch >= inst.low && n.pitch <= inst.high) continue;
            if (r.outside++ == 0)
                first = "track " + (t.name.empty() ? roleName(t.role) : t.name) + " note " + theory::midiPitchName(n.pitch) + " at bar " +
                        std::to_string(c.timeMap.tickToBar(n.start).bar + 1) + " (" + inst.name + " range " + theory::midiPitchName(inst.low) + ".." +
                        theory::midiPitchName(inst.high) + ")";
        }
    }
    r.passed = r.outside == 0;
    r.line = r.passed ? "register check: pass - every pitched note is inside its instrument's range"
                      : "register check: " + std::to_string(r.outside) + (r.outside == 1 ? " note" : " notes") +
                            " outside their instrument's range - first: " + first;
    return r;
}

std::vector<std::string> midiExportReportLines(const midi::SmfExportReport& r) {
    std::vector<std::string> out;
    for (const auto& l : r.describe()) out.push_back("midi_rewritten: " + l);
    for (const auto& k : r.keyApprox) out.push_back("midi_key_approximated: " + keyApproxDetail(k));
    for (const auto& l : r.limitLines()) out.push_back("midi_value_limited: " + l);  // MG-4193
    for (const auto& l : r.lyricLines()) out.push_back("midi_lyric_left_out: " + l);  // MG-4123
    // Counts in kind-name order, as the bundle's export_drop lines.
    if (!r.keyApprox.empty()) out.push_back("export_drop: key_change=" + std::to_string(r.keyApprox.size()));
    if (!r.lyricsLeftOut.empty()) out.push_back("export_drop: lyric_left_out=" + std::to_string(r.lyricsLeftOut.size()));
    if (!r.rewrites.empty()) out.push_back("export_drop: same_pitch_overlap=" + std::to_string(r.rewrites.size()));
    if (!r.limited.empty()) out.push_back("export_drop: value_limited=" + std::to_string(r.limited.size()));
    return out;
}

Json midiExportReportJson(const midi::SmfExportReport& r) {
    Json lines = Json::array();
    for (const auto& l : midiExportReportLines(r)) lines.push(l);
    Json j = Json::object();
    j["lines"] = lines;
    j["rewrites"] = static_cast<std::int64_t>(r.rewrites.size());
    j["key_approximations"] = static_cast<std::int64_t>(r.keyApprox.size());
    return j;
}

std::vector<std::string> midiExportReportText(const std::string& target, const midi::SmfExportReport& r) {
    auto lines = midiExportReportLines(r);
    if (lines.empty()) return lines;
    lines.insert(lines.begin(), "export_report: " + target + " items=" +
                                    std::to_string(r.rewrites.size() + r.keyApprox.size() + r.limited.size() + r.lyricsLeftOut.size()));
    return lines;
}

void printMidiExportReport(std::ostream& out, const std::string& target, const midi::SmfExportReport& r) {
    for (const auto& l : midiExportReportText(target, r)) out << l << '\n';  // MG-1517: the lines the studio shows too
}

namespace {
bool byPlace(const ExportDrop& a, const ExportDrop& b) {
    return std::tie(a.target, a.track, a.tick, a.pitch, a.kind, a.detail) < std::tie(b.target, b.track, b.tick, b.pitch, b.kind, b.detail);
}
}  // namespace

ExportDropReport makeExportDropReport(const MusicXmlReport* score, const std::vector<std::pair<std::string, midi::SmfExportReport>>& midiFiles,
                                      const Composition* song) {
    ExportDropReport r;
    for (const auto& [target, m] : midiFiles) {
        const auto lines = m.describe();
        for (std::size_t i = 0; i < m.rewrites.size(); ++i) {
            const auto& w = m.rewrites[i];
            r.items.push_back({target, "same_pitch_overlap", "fixed", w.track, w.trackName, w.earlierStart, w.pitch, lines[i]});
        }
        for (const auto& k : m.keyApprox)
            r.items.push_back({target, "key_change", "changed", -1, "", k.tick, -1, keyApproxDetail(k)});
        const auto limits = m.limitLines();  // MG-4193: the first 100 values carry their line, the rest the count line
        for (std::size_t i = 0; i < m.limited.size(); ++i) {
            const auto& l = m.limited[i];
            r.items.push_back({target, "value_limited", "changed", l.track, l.trackName, l.tick, l.noteId != 0 ? l.number : -1,
                               i < 100 ? limits[i] : limits.back()});
        }
        for (const auto& g : m.lyricsLeftOut)  // MG-4123
            r.items.push_back({target, "lyric_left_out", "dropped", g.track, g.trackName, g.tick, -1,
                               "fitted syllable '" + g.text + "' at bar " + std::to_string(g.bar) + " left out: no note starts at its place any more"});
        for (const auto& g : m.tuningGaps) {  // MG-3916: tuning gaps are listed, never silent
            if (g.track < 0) {
                r.items.push_back({target, "tuning_gap", "dropped", -1, "", 0, -1, "the tuning record cannot be read"});
                continue;
            }
            if (g.keyTuned > 0)
                r.items.push_back({target, "tuning_gap", "changed", g.track, g.trackName, 0, -1, std::to_string(g.keyTuned) + " notes tuned by key, not by bend"});
            if (g.notKept > 0)
                r.items.push_back({target, "tuning_gap", "dropped", g.track, g.trackName, 0, -1,
                                   std::to_string(g.notKept) + " notes kept on the channel's bend (same key overlap or bend change during the note)"});
        }
    }
    if (score) {
        r.items.insert(r.items.end(), score->drops.begin(), score->drops.end());
        r.musicxmlStructureChecked = true;
        r.musicxmlStructureIssues = checkMusicXmlStructure(score->xml);
        // MG-2319: the interchange level, structure first, then the read-back (losses counted, not failed).
        InterchangeCheck& ic = r.interchange;
        ic.structureRun = true;
        ic.structureIssues = static_cast<int>(r.musicxmlStructureIssues.size());
        if (ic.structureIssues == 0) ic.level = "structure";
        if (song) {
            ic.readBackRun = true;
            auto back = musicXmlLosses(*song, score->xml);
            if (back) {
                ic.readBackOk = true;
                ic.readBackNotes = back.value().notes;
                ic.readBackKept = back.value().kept;
                ic.readBackLosses = static_cast<int>(back.value().losses.size());
                if (ic.level == "structure") ic.level = "read_back";
            } else {
                ic.readBackError = back.error().code;
            }
        }
    }
    std::sort(r.items.begin(), r.items.end(), byPlace);
    return r;
}

std::vector<ScoreFinding> scoreNotation(const std::string& xml) {
    auto read = readMusicXml(xml);
    if (read) return std::move(read.value().notation);
    if (read.error().code == "musicxml.no_notes") return {};  // a song without notes has no notation to check
    return {{"not_checked", 0, "", 0, "the score could not be read back, so its notation was not checked: " + read.error().message}};
}

// ---------------- MG-1529 muted tracks ----------------
namespace {
bool hasMusic(const Track& t) { return !t.notes.empty() || !t.controls.empty(); }
}  // namespace

void reportMutedTracks(ExportDropReport& report, const Composition& song, const std::string& target) {
    std::vector<int> numbers;  // of the tracks that were kept
    std::vector<ExportDrop> muted;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (!t.muted) numbers.push_back(static_cast<int>(i));
        else if (hasMusic(t))
            muted.push_back({target, "muted_track", "dropped", static_cast<int>(i), t.name.empty() ? roleName(t.role) : t.name, -1, -1,
                             "muted track left out with its " + std::to_string(t.notes.size()) + " notes"});
    }
    for (auto& d : report.items)
        if (d.track >= 0 && static_cast<std::size_t>(d.track) < numbers.size()) d.track = numbers[static_cast<std::size_t>(d.track)];
    report.items.insert(report.items.end(), muted.begin(), muted.end());
    std::stable_sort(report.items.begin(), report.items.end(), byPlace);
}

Result<Composition> withoutMutedTracks(const Composition& song) {
    Composition heard = song;
    heard.tracks.erase(std::remove_if(heard.tracks.begin(), heard.tracks.end(), [](const Track& t) { return t.muted; }), heard.tracks.end());
    if (std::any_of(song.tracks.begin(), song.tracks.end(), hasMusic) && std::none_of(heard.tracks.begin(), heard.tracks.end(), hasMusic))
        return Result<Composition>::fail("bundle.all_muted", "every track with music is muted, so nothing would be left to export");
    return heard;
}

// MG-4195: the muted parts named for the output; the written files do not change.
std::vector<std::string> mutedPartLines(const Composition& song, bool leftOut, bool optionHint, const std::string& where) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (!t.muted) continue;
        const std::size_t n = t.notes.size();
        const std::string count = n == 0 ? "no notes" : n == 1 ? "1 note" : std::to_string(n) + " notes";
        std::string line = "track " + std::to_string(i + 1) + " '" + (t.name.empty() ? roleName(t.role) : t.name) + "' is muted in the song ";
        if (leftOut) line += "and is left out of " + where + " (" + count + ")";
        else line += "but is in " + where + " with " + (n == 0 ? count : "its " + count + ", so it plays there") + (optionHint ? " (--exclude-muted leaves it out)" : "");
        out.push_back(std::move(line));
    }
    return out;
}

// ---------------- MG-103 ----------------
namespace {
std::vector<std::uint8_t> trackFile(const Composition& c, std::size_t ti, const AiProvenanceMark* mark, const std::string& licence,
                                    midi::SmfExportReport* report = nullptr) {
    Composition one = c;
    one.tracks = {c.tracks[ti]};
    auto f = midi::compositionToSmf(one, midi::SmfExportVersion::V3, report);  // V3 is the default version
    midi::namePartFile(f);  // SMF export version 2: the part name is the first track name a DAW sees
    if (mark) addToSmf(*mark, f);  // MG-1225
    addLicenceToSmf(licence, f);   // MG-2120: before the mark
    return midi::writeSmf(f);
}

// MG-1041 (FR-001, Clarifications answer 3): a token no other export call shares (process id, steady clock and a
// process-wide counter), so a helper folder never collides with a user folder or another call's folder.
std::string helperToken() {
    static std::atomic<unsigned long long> counter{0};
    char token[64];
    std::snprintf(token, sizeof token, "%llx-%llx-%llx", static_cast<unsigned long long>(platform::detail::currentProcessId()),
                  static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count()), counter.fetch_add(1) + 1);
    return token;
}
}  // namespace

Result<BundleResult> exportBundle(const Composition& c, const gen::ComposeRequest* request, const std::string& parentDir, const std::string& name, const BundleOptions& opt) {
    const auto target = detail::bundleTarget(parentDir, name);
    if (!target) return target.error();
    // MG-1529: `heard` is what is listened to or read as notes; `c` stays the whole song.
    std::optional<Composition> audible;
    if (opt.excludeMuted) {
        auto rest = withoutMutedTracks(c);
        if (!rest) return rest.error();
        audible = std::move(rest.value());
    }
    const Composition& heard = audible ? *audible : c;
    // MG-1524: the text notation is made before anything is written, so a refusal leaves nothing behind.
    std::optional<TextNotation> textNotation;
    if (opt.textNotation) {
        auto tn = toTextNotation(heard);
        if (!tn) return tn.error();
        textNotation = std::move(tn).take();
    }
    const std::string& safe = target.value().safe;
    const fs::path& parent = target.value().parent;
    const fs::path& finalDir = target.value().folder;
    std::error_code ec;
    // MG-1041 amendment 001 (FR-009): an old bundle left aside by an interrupted replace goes back first.
    BundleRecovery putBack;
    {
        auto earlier = recoverInterruptedBundle(parentDir, name, opt.swapWaitMs);
        if (!earlier) return earlier.error();
        putBack = std::move(earlier.value());
    }
    // Every error from here on also says that the old bundle was put back.
    auto failed = [&putBack](Error e) {
        if (putBack.restored) e.message += "; " + putBack.note;
        return e;
    };
    // Amendment 002 (FR-015): only a bundle or an empty folder may be replaced; a folder with other content is never touched.
    const ExistingBundle before = detail::existingBundle(finalDir);
    if (before == ExistingBundle::Other) return failed(detail::notABundleError(target.value()));
    // MG-4876: the whole old folder is removed later, so it may hold nothing but the bundle. Said also without the replace
    // choice, because that choice is no way out.
    if (before == ExistingBundle::Bundle)
        if (const auto others = detail::otherFiles(finalDir); !others.empty()) return failed(detail::otherFilesError(target.value(), others));
    if (before != ExistingBundle::None && !opt.replace)
        return failed(Error{"bundle.exists", (before == ExistingBundle::Bundle ? "a bundle named '" : "an empty folder named '") + safe + "' already exists (pass replace to replace it)"});
    const std::string token = helperToken();
    fs::path staging = parent / pathFromUtf8(safe + ".partial-" + token);
    if (fs::exists(staging, ec)) return failed(Error{"bundle.io", "the staging folder name is already taken"});
    bool stagingOk = fs::create_directory(staging, ec) && !ec;
    stagingOk = stagingOk && fs::create_directory(staging / "tracks", ec) && !ec;
    stagingOk = stagingOk && fs::create_directory(staging / "variations", ec) && !ec;
    if (!stagingOk) {
        std::error_code e2;
        if (fs::exists(staging, e2)) fs::remove_all(staging, e2);
        return failed(Error{"bundle.io", "cannot create staging directory"});
    }
    Json files = Json::object();
    std::vector<std::string> written;
    bool injected = false;
    auto cleanup = [&] { std::error_code e2; fs::remove_all(staging, e2); };
    auto writeBytes = [&](const std::string& rel, const std::vector<std::uint8_t>& bytes) -> Status {
        if (injected) return Status::fail("bundle.injected", "simulated failure");
        auto st = midi::writeFileAtomic(pathToUtf8(staging / pathFromUtf8(rel)), bytes);
        if (!st) return st;
        files[rel] = sha256Hex(bytes);
        written.push_back(rel);
        if (!opt.failAfterFile.empty() && rel == opt.failAfterFile) { injected = true; return Status::fail("bundle.injected", "simulated failure after " + rel); }
        return okStatus();
    };
    auto writeText = [&](const std::string& rel, const std::string& text) { return writeBytes(rel, std::vector<std::uint8_t>(text.begin(), text.end())); };
// MG-1041 (FR-008): a failed file write is bundle.io (the cause stays in the message); this call's staging is removed.
#define MG_TRY(expr) do { auto _st = (expr); if (!_st) { cleanup(); return failed(Error{"bundle.io", "[" + _st.error().code + "] " + _st.error().message}); } } while (0)
    midi::SmfExportReport midiReport;
    const AiProvenanceMark* mark = opt.aiProvenance ? &*opt.aiProvenance : nullptr;  // MG-1225 (opt-in)
    auto marked = [mark, &opt](midi::SmfFile f) {
        if (mark) addToSmf(*mark, f);
        addLicenceToSmf(opt.licence, f);  // MG-2120: before the mark
        return midi::writeSmf(f);
    };
    midi::SmfFile full = midi::compositionToSmf(heard, midi::SmfExportVersion::V3, &midiReport);
    if (opt.songMarks) midi::addSongMarks(heard, full);
    // MG-2723: the format 0 copy below is joined from `full`, so only full_composition.mid carries plan marks.
    midi::SmfFile fullWithPlan = full;
    if (opt.planMarks) midi::addPlanMarks(heard, fullWithPlan);
    const std::vector<std::uint8_t> fullBytes = marked(fullWithPlan);  // MG-2991: also read back for the round-trip report
    MG_TRY(writeBytes("full_composition.mid", fullBytes));
    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> midiWritten{{"full_composition.mid", fullBytes}};  // MG-2318
    std::vector<std::string> formatNotes;
    if (opt.format0Midi) {
        auto one = midi::joinTracks(full, c.timeMap);
        if (!one) { cleanup(); return failed(one.error()); }
        midiWritten.emplace_back("full_composition_format0.mid", marked(std::move(one.value())));
        MG_TRY(writeBytes("full_composition_format0.mid", midiWritten.back().second));
        if (std::string mixed = channelConflictText(heard); !mixed.empty()) formatNotes.push_back("full_composition_format0.mid: " + mixed);  // MG-3546 amendment 001
    }
    Json chords = Json::array();
    for (const auto& ch : c.chords) { Json e = Json::object(); e["start"] = static_cast<std::int64_t>(ch.start); e["duration"] = static_cast<std::int64_t>(ch.duration); e["symbol"] = ch.symbol; e["roman"] = ch.roman; chords.push(e); }
    Json chordDoc = Json::object(); chordDoc["key"] = theory::spellPitchClass(c.key.tonic, false) + " " + c.key.scale; chordDoc["ppq"] = c.timeMap.ppq(); chordDoc["chords"] = chords;
    MG_TRY(writeText("chord_progression.json", chordDoc.dump(1) + "\n"));
    MG_TRY(writeText("composition.json", toJson(withoutStoredOnly(c)).dump(1) + "\n"));  // MG-4263
    std::vector<std::pair<std::size_t, std::vector<std::uint8_t>>> trackBytes;
    std::vector<std::pair<std::string, midi::SmfExportReport>> trackReports;  // MG-2614: the per-track files' rewrites too
    int heardIndex = -1;  // the part's place in the heard song, the numbering every report item uses before MG-1529 renumbers
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (opt.excludeMuted && c.tracks[i].muted) continue;  // the other files keep their numbers
        ++heardIndex;
        char idx[24]; std::snprintf(idx, sizeof idx, "%02zu", i + 1);
        const std::string rel = "tracks/" + std::string(idx) + "_" + safeFileName(c.tracks[i].name.empty() ? roleName(c.tracks[i].role) : c.tracks[i].name) + ".mid";
        midi::SmfExportReport tr;
        trackBytes.emplace_back(i, trackFile(c, i, mark, opt.licence, &tr));  // MG-2614: also read back for the fidelity block
        // The file holds one part: number it as the full file does, and leave the key out (the full file reports it).
        for (auto& w : tr.rewrites) w.track = heardIndex;
        for (auto& g : tr.tuningGaps) g.track = heardIndex;
        for (auto& g : tr.lyricsLeftOut) g.track = heardIndex;  // MG-4123
        tr.keyApprox.clear();
        trackReports.emplace_back(rel, std::move(tr));
        MG_TRY(writeBytes(rel, trackBytes.back().second));
        midiWritten.emplace_back(rel, trackBytes.back().second);
    }
    std::vector<std::pair<std::string, midi::SmfExportReport>> midiReports{{"full_composition.mid", midiReport}};  // MG-648
    for (auto& tr : trackReports) midiReports.push_back(std::move(tr));  // MG-2614: complete drop report
    if (opt.includeVariations)
        for (const auto& v : defaultVariations()) {
            auto var = makeVariation(heard, v, opt.variationSeed);
            if (!var) continue;  // role absent or locked: skipped (recorded below)
        {
            midi::SmfExportReport vr;
            MG_TRY(writeBytes("variations/" + v.name + ".mid", marked(midi::compositionToSmf(var.value(), midi::SmfExportVersion::V3, &vr))));
            midiReports.emplace_back("variations/" + v.name + ".mid", std::move(vr));
        }
        }
    Json structure = Json::object();
    Json secs = Json::array();
    for (const auto& s : c.sections) { Json e = Json::object(); e["label"] = s.label; e["type"] = s.type; e["startBar"] = s.startBar; e["bars"] = s.bars; e["energy"] = s.energy; secs.push(e); }
    structure["sections"] = secs;
    Json motifs = Json::array(); for (auto& m : c.motifs) motifs.push(m.id); structure["motifs"] = motifs;
    structure["bars"] = c.totalBars();
    structure["seconds"] = c.timeMap.tickToSeconds(c.endTick());
    MG_TRY(writeText("musical_structure.json", structure.dump(1) + "\n"));
    MG_TRY(writeText("generation_settings.json", reproducibilityManifest(c, request, {}, opt.recordedPlan ? &*opt.recordedPlan : nullptr).dump(1) + "\n"));
    auto metrics = analysis::computeMetrics(c);
    Json q = Json::object();
    Json ms = Json::array();
    for (auto& m : metrics) { Json e = Json::object(); e["id"] = m.id; e["value"] = m.value; e["confidence"] = m.confidence; e["unknown"] = m.unknown; e["explanation"] = m.explanation; ms.push(e); }
    q["metrics"] = ms;
    analysis::WeightProfile w = opt.weights;
    if (w.weights.empty()) { auto p = c.metadata.find("preset"); auto wp = analysis::weightProfileFor(p == c.metadata.end() ? "" : p->second); if (wp) w = wp.value(); }
    auto comp = analysis::compositeScore(metrics, w);
    q["composite"] = Json(JsonObject{{"profile", Json(w.name)}, {"score", Json(comp.score)}, {"coverage", Json(comp.coverage)}});
    analysis::GateConfig gc;
    auto gate = analysis::hardGate(c, gc);
    q["hardGatePassed"] = gate.passed;
    q["hardGateRangeCheckVersion"] = gate.rangeCheckVersion;  // MG-4139: the range check that gave the verdict
    if (!gate.passed) q["hardGateReasons"] = analysis::gateReasonsJson(c, gate);  // MG-618
    q["disclaimer"] = "Metrics are explained estimates, not aesthetic judgements; no originality or noninfringement guarantee.";
    // MG-102 / research mismatch item 10: the MusicXML fidelity report (what score.musicxml cannot carry) and the
    // structure check are written here and returned to the caller, never dropped silently.
    std::optional<MusicXmlReport> musicXml;
    if (opt.includeMusicXml) {
        auto mx = toMusicXml(heard, mark, {opt.chordSymbols, opt.licence});
        if (!mx) { cleanup(); return failed(mx.error()); }
        musicXml = std::move(mx).take();
        Json uns = Json::array(); for (auto& u : musicXml->unsupported) uns.push(u);
        q["musicxmlUnsupported"] = uns;
        Json issues = Json::array(); for (auto& i : checkMusicXmlStructure(musicXml->xml)) issues.push(i);
        q["musicxmlStructureIssues"] = issues;
    }
    MG_TRY(writeText("quality_report.json", q.dump(1) + "\n"));
    Json audioInfo = Json::object();
    if (opt.renderAudio) {
        auto buf = opt.audioBackend ? opt.audioBackend->render(heard, opt.audio) : audio::render(heard, opt.audio);
        if (!buf) { cleanup(); return failed(buf.error()); }
        const auto wav = audio::encodeWav16(buf.value());
        MG_TRY(writeBytes("preview.wav", wav));
        // MG-3522: the SoundFont record beside preview.wav, only when the backend plays a SoundFont (oscillator bundles unchanged).
        if (const auto use = opt.audioBackend ? opt.audioBackend->soundFont() : std::nullopt)
            MG_TRY(writeText(std::string("preview.wav") + kSoundFontRecordSuffix,
                             soundFontRecordText(*use, opt.audioBackend->nameFor(heard, opt.audio), "preview.wav", wav)));
        audioInfo["sampleRate"] = buf.value().sampleRate;
        audioInfo["seconds"] = buf.value().seconds();
        audioInfo["instrumentSet"] = opt.audioBackend ? opt.audioBackend->name() : std::string(audio::kInstrumentSetId);
        // MG-3483: the renderer entry, only with a SoundFont (oscillator manifests keep their bytes).
        if (const auto use = opt.audioBackend ? opt.audioBackend->soundFont() : std::nullopt)
            audioInfo["renderer"] = detail::rendererEntry(*use, opt.audioBackend->nameFor(heard, opt.audio), opt.audioBackend->rendererVersion());
    }
    if (musicXml) MG_TRY(writeText("score.musicxml", musicXml->xml));
    if (textNotation) {  // MG-1524
        MG_TRY(writeText("score.abc", textNotation->abc));
        MG_TRY(writeText("score.ly", textNotation->ly));
    }
    // MG-648 (R6-027): one export report sidecar listing every dropped, changed or fixed detail (never silent).
    ExportDropReport dropReport = makeExportDropReport(musicXml ? &*musicXml : nullptr, midiReports, &heard);  // MG-2319: read back too
    if (opt.excludeMuted) reportMutedTracks(dropReport, c, "full_composition.mid");
    // MG-2614: every written format read back and counted (full MIDI file, per-track files, score).
    dropReport.fidelity = fidelityJson(exportFidelity(heard, fullBytes, trackBytes, musicXml ? &musicXml->xml : nullptr, dropReport, &c));
    if (opt.lengthReport) {  // MG-2276: read back from the written file, so the report describes what was written
        auto readBack = midi::readSmf(fullBytes);
        dropReport.length = lengthReport(heard, readBack ? readBack.value() : full);
    }
    {
        Json rj = dropReport.toJson();
        if (mark) rj["aiProvenance"] = mark->text();  // MG-1225: listed only when a mark was written
        if (!opt.revision.isNull()) rj["revision"] = opt.revision;  // MG-1532

        MG_TRY(writeText("export_report.json", rj.dump(1) + "\n"));
    }
    if (opt.disclosureSidecar)  // MG-2318 (opt-in): before manifest.json, so the manifest lists it
        MG_TRY(writeText("ai_disclosure.json", disclosureSidecar(mark, opt.licence, midiWritten).dump(1) + "\n"));
    // MG-2991: opt-in round-trip report: the written score and full MIDI file read back and compared with the song.
    std::string roundTripSummary;
    if (opt.roundTripReport && musicXml) {
        const RoundTripReport rt = roundTripReport(heard, musicXml->xml, fullBytes);
        roundTripSummary = rt.summary();
        MG_TRY(writeText("roundtrip_report.json", rt.toJson().dump(1) + "\n"));
    }
    // MG-669 (R6-008): opt-in near-literal screen report (the GUI export sets it).
    if (opt.originalityScreen) {
        analysis::ScreenOptions screenOptions;
        screenOptions.baseline = true;  // MG-3806
        screenOptions.mode = opt.screenMode;          // MG-4007
        screenOptions.tracks = opt.screenTracks;      // MG-2304
        screenOptions.features = opt.screenFeatures;  // MG-2304
        if (!opt.screenFeatures.empty()) screenOptions.mode = analysis::ScreenMode::AllVoice;  // only that mode compares features
        screenOptions.recordReferenceSet = opt.screenRecordReferenceSet;  // MG-2417
        auto screen = analysis::originalityScreenJson(c, opt.screenSources, analysis::kScreenDefaultThreshold, false, screenOptions);
        if (!screen) { cleanup(); return failed(screen.error()); }
        MG_TRY(writeText("originality_screen.json", screen.value().dump(1) + "\n"));
    }
    std::size_t notes = 0;
    for (auto& t : heard.tracks) notes += t.notes.size();
    Json manifest = Json::object();
    manifest["schema"] = "midigenesis.bundle";
    manifest["midiExportVersion"] = midi::kSmfExportVersion;
    manifest["title"] = c.title;
    manifest["ppq"] = c.timeMap.ppq();
    manifest["tempoBpm"] = c.timeMap.bpmAt(0);
    manifest["noteCount"] = static_cast<std::int64_t>(notes);
    manifest["audio"] = audioInfo;
    if (opt.excludeMuted) manifest["excludeMuted"] = true;
    manifest["files"] = files;
    // MG-1637: the song's reference licence declarations, only when it has some (other manifests keep their bytes).
    if (auto refs = licenceDeclarationsOf(c); refs.ok() && !refs.value().empty()) manifest["referenceLicences"] = licenceDeclarationsJson(refs.value());
    // MG-1041 (FR-006, Clarifications answer 5): the repeat-export identity contract of this bundle.
    {
        Json identity = Json::object();
        Json same = Json::array();
        for (const char* pattern : {"*.mid", "*.json", "score.musicxml"}) same.push(Json(std::string(pattern)));
        identity["byte_identical"] = same;
        Json build = Json::array();
        for (const char* field : {"generation_settings.json:engineVersion", "generation_settings.json:build", "generation_settings.json:environment.compiler", "generation_settings.json:environment.toolchain"})
            build.push(Json(std::string(field)));
        identity["build_dependent"] = build;
        identity["audio"] = "preview.wav depends on the audio backend and is outside the MIDI identity";
        manifest["identity"] = identity;
    }
    std::string manText = manifest.dump(1) + "\n";
    {
        auto st = midi::writeFileAtomic(pathToUtf8(staging / "manifest.json"), std::vector<std::uint8_t>(manText.begin(), manText.end()));
        if (!st) { cleanup(); return failed(Error{"bundle.io", "[" + st.error().code + "] " + st.error().message}); }
        // MG-3924 (FR-001): the test hook covers manifest.json too, the last file written before the swap.
        if (opt.failAfterFile == "manifest.json") { cleanup(); return failed(Error{"bundle.io", "[bundle.injected] simulated failure after manifest.json"}); }
    }
#undef MG_TRY
    // MG-1041 (FR-002, FR-003): the target is checked again (it may have appeared meanwhile); the previous bundle moves
    // to a folder of this call only after the new one is complete and is removed only after the new one is in place.
    // Amendment 001 (FR-011): all of it under one lock, so no other export takes the gap between the moves for a stop.
    platform::NamedProcessLock swapLock(detail::swapLockName(parent));
    if (!detail::acquireWithin(swapLock, opt.swapWaitMs)) { cleanup(); return failed(detail::busyError(target.value())); }
    {
        auto earlier = detail::putBackPreviousBundle(target.value());  // another export may have stopped meanwhile
        if (!earlier) { cleanup(); return failed(earlier.error()); }
        if (earlier.value().restored) putBack = std::move(earlier.value());
    }
    auto swapStep = [&opt](const char* step) { if (opt.onSwapStep) opt.onSwapStep(step); };
    const ExistingBundle now = detail::existingBundle(finalDir);
    const bool oldNow = now != ExistingBundle::None;
    if (now == ExistingBundle::Other) { cleanup(); return failed(detail::notABundleError(target.value())); }
    if (oldNow && !opt.replace) {
        cleanup();
        return failed(Error{"bundle.exists", "'" + safe + "' appeared during export (never replaced)"});
    }
    if (now == ExistingBundle::Bundle)
        if (const auto others = detail::otherFiles(finalDir); !others.empty()) { cleanup(); return failed(detail::otherFilesError(target.value(), others)); }
    fs::path old = parent / pathFromUtf8(safe + ".previous-" + token);
    swapStep("before_moves");
    // Another program (a virus scanner, a file index) can have a file of either folder open for a moment: each move waits for it (MG-5245).
    if (oldNow && !platform::renameFolder(finalDir, old)) { cleanup(); return failed(Error{"bundle.swap", "cannot move existing bundle aside; it was not changed"}); }
    swapStep("between_moves");
    if (opt.failAfterSwap || !platform::renameFolder(staging, finalDir)) {
        bool restored = true;
        if (oldNow) { std::error_code e3; restored = platform::renameFolder(old, finalDir).ok() || (fs::exists(finalDir, e3) && !fs::exists(old, e3)); }  // or an exporter outside the lock did it
        cleanup();
        return failed(Error{"bundle.swap", oldNow ? (restored ? "cannot move new bundle into place; previous bundle restored"
                                                         : "cannot move new bundle into place; previous bundle NOT restored, it is in " + pathToUtf8(old))
                                             : "cannot move new bundle into place"});
    }
    swapStep("after_moves");
    std::vector<std::string> aboutEarlier;
    if (putBack.restored) aboutEarlier.push_back(detail::putBackNote(target.value(), putBack.unfinishedCopy, oldNow));
    std::string notRemoved;  // FR-014: what is left of the replaced bundle, when another program holds a file of it
    if (oldNow) {
        std::error_code removeError, e4;
        // FR-016: the folder may have been exchanged after the check above, so the moved one is checked before it is deleted.
        const ExistingBundle moved = detail::existingBundle(old);
        const bool asChecked = moved == ExistingBundle::EmptyFolder || (moved == ExistingBundle::Bundle && now == ExistingBundle::Bundle && detail::otherFiles(old).empty());
        if (moved == ExistingBundle::EmptyFolder) fs::remove(old, removeError);  // fails when a file was put into it meanwhile
        else if (asChecked) fs::remove_all(old, removeError);
        if (!asChecked && moved != ExistingBundle::None) {
            notRemoved = pathToUtf8(old.filename());
            aboutEarlier.push_back("the folder that was replaced changed during the export and was kept; it is in '" + notRemoved + "'");
        } else if (removeError || fs::exists(old, e4)) {
            notRemoved = pathToUtf8(old.filename());
            aboutEarlier.push_back("the replaced folder could not be fully removed; what is left is in '" + notRemoved + "'");
        }
    }
    aboutEarlier.insert(aboutEarlier.end(), formatNotes.begin(), formatNotes.end());
    if (std::string kept = detail::keptCopiesNote(target.value(), notRemoved); !kept.empty()) aboutEarlier.push_back(std::move(kept));
    written.push_back("manifest.json");
    BundleResult done{pathToUtf8(finalDir), written, sha256Hex(manText), musicXml ? musicXml->unsupported : std::vector<std::string>{}, midiReport.describe(), std::move(dropReport), std::move(aboutEarlier),
                      musicXml ? scoreNotation(musicXml->xml) : std::vector<ScoreFinding>{}};
    done.textNotation = std::move(textNotation);
    done.roundTrip = std::move(roundTripSummary);  // MG-2991
    for (const auto& warning : dawExportWarnings(heard)) done.dawWarnings.push_back(warning.text);  // MG-2318
    return done;
}

}  // namespace mg::exporter
