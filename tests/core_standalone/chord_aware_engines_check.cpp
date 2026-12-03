// MG-621 Qt-free check: chord-aware melody engines. Links only mg_core and runs in the Release and core-only presets.
// Covers the optional strong-beat chord snap (chord_snap) of the motif and phrase engines, the contour span option,
// search_cadence_target in 3/4 with phrase_bars 3, the DENSITY sustain mode (density_mode) and its strong-beat
// warning, and the refusal of fractional values for whole-number engine parameters. Default output must not change.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using gen::GeneratorRegistry;
using gen::StrategyInput;

// The five lead engines the research sweep found chord-blind (docs/lab/params/REPORT.md).
const char* const kChordBlind[] = {"antecedent_consequent", "motif_interpolation", "motif_interval_contraction", "motif_sequence_up",
                                   "phrase_sentence"};
// Engine parameters used for the snap check: every engine at its defaults (MG-621 lead follow-up).
std::map<std::string, double> acceptanceParams(const std::string&) { return {}; }
// Engines whose snap works per statement (motif copies / sentence materials move as a whole) rather than per note.
bool statementSnap(const std::string& id) { return id == "motif_sequence_up" || id == "phrase_sentence"; }
std::map<std::string, double> with(std::map<std::string, double> p, const char* k, double v) {
    p[k] = v;
    return p;
}

gen::Context makeContext(int tonic, const char* mode, int numerator, const std::vector<const char*>& romans, int bars) {
    gen::Context c;
    c.timeMap.setTempo(0, 108);
    c.timeMap.setMeter(0, numerator, 4);
    c.key = {tonic, mode};
    for (int b = 0; b < bars; ++b) {
        const char* r = romans[static_cast<std::size_t>(b) % romans.size()];
        auto ch = theory::romanToChord(r, c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = r;
        e.symbol = ch.symbol(true);
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        c.chords.push_back(e);
    }
    return c;
}

StrategyInput input(const gen::Context& ctx, int bars, int low, int high, std::map<std::string, double> params = {}) {
    StrategyInput in;
    in.ctx = ctx;
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = bars;
    in.low = low;
    in.high = high;
    in.params = std::move(params);
    return in;
}

bool strongBeat(const gen::Context& ctx, Tick t) {
    int bar = ctx.timeMap.tickToBar(t).bar;
    Tick pos = t - ctx.barTick(bar), beat = ctx.beatTicks(bar);
    if (pos % beat != 0) return false;
    auto k = pos / beat;
    int num = ctx.timeMap.meterAtBar(bar).numerator;
    return k == 0 || (num == 4 && k == 2) || (num == 6 && k == 3);
}

bool chordTone(const gen::Context& ctx, const Note& n) {
    const ChordEvent* ch = ctx.chordAt(n.start);
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), ((n.pitch % 12) + 12) % 12) != ch->pitchClasses.end();
}

// Share of strong-beat notes that are chord tones (the docs/lab/songs/fit.py reference; -1 when none on strong beats).
double strongChordTones(const gen::Context& ctx, const std::vector<Note>& notes) {
    int strong = 0, on = 0;
    for (const auto& n : notes)
        if (strongBeat(ctx, n.start)) { ++strong; on += chordTone(ctx, n) ? 1 : 0; }
    return strong ? double(on) / strong : -1.0;
}

std::vector<int> intervals(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    std::vector<int> iv;
    for (std::size_t i = 1; i < notes.size(); ++i) iv.push_back(notes[i].pitch - notes[i - 1].pitch);
    return iv;
}

// melody.motif_recurrence: occurrences of transposition-invariant interval 4-grams that occur more than once.
double motifRecurrence(const std::vector<Note>& notes) {
    auto iv = intervals(notes);
    std::map<std::vector<int>, int> grams;
    for (std::size_t i = 0; i + 4 <= iv.size(); ++i) grams[{iv[i], iv[i + 1], iv[i + 2], iv[i + 3]}]++;
    int total = 0, rec = 0;
    for (const auto& [g, n] : grams) { total += n; if (n > 1) rec += n; }
    return total ? double(rec) / total : 0.0;
}

// melody.stepwise_ratio: moves of 1-2 semitones among non-zero moves.
double stepwise(const std::vector<Note>& notes) {
    int moves = 0, steps = 0;
    for (int d : intervals(notes)) { d = std::abs(d); if (d) ++moves; if (d >= 1 && d <= 2) ++steps; }
    return moves ? double(steps) / moves : 0.0;
}

std::vector<Note> runOk(const std::string& id, const StrategyInput& in, std::uint64_t seed, bool& ok, std::string* error = nullptr) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
    ok = r.ok();
    if (!ok) {
        if (error) *error = r.error().code + ": " + r.error().message;
        return {};
    }
    return r.value();
}

bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code, mgl::Severity sev) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code && d.severity == sev; });
}

mgl::CompileResult compileText(const std::string& text) {
    auto p = mgl::parseText(text);
    if (!p.ok()) {
        mgl::CompileResult r;
        r.diagnostics = p.diagnostics;
        return r;
    }
    return mgl::compile(*p.document);
}

std::vector<mgl::Diagnostic> validateText(const std::string& text) {
    auto p = mgl::parseText(text);
    if (!p.ok()) return p.diagnostics;
    return mgl::validateSemantics(*p.document).diagnostics;
}

std::string plan(const std::string& leadBody, const char* meter = "4/4") {
    return std::string("MGL 1\nCOMPOSITION \"Check\"\nKEY C_MAJOR\nTEMPO 100\nMETER ") + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY main }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.6; HARMONY main }\n"
           "HARMONY main { C | Am | F | G }\nTRACK LEAD { " + leadBody + " }\n";
}

const Track* lead(const Composition& c) {
    for (const auto& t : c.tracks) if (t.name == "LEAD") return &t;
    return nullptr;
}

int checkSnap() {
    // Contexts: the catalogue fixture (D minor 4/4, i-VI-III-VII) and a 3/4 G-major folk loop like the lab folk song.
    const gen::Context fixture = gen::catalogFixtureContext();
    const gen::Context waltz = makeContext(7, "major", 3, {"I", "IV", "V", "I", "vi", "IV", "V", "I"}, 16);
    struct Case { const gen::Context* ctx; int bars, low, high; };
    const Case cases[] = {{&fixture, 8, 60, 91}, {&waltz, 16, 62, 86}};
    int weak = 0;
    for (const char* id : kChordBlind) {
        double ctSum = 0, recSum = 0, recOffSum = 0, recNoteSum = 0;
        int runs = 0;
        for (const auto& c : cases)
            for (std::uint64_t seed : {1u, 2u, 3u}) {
                bool ok0 = false, ok1 = false, okNone = false;
                std::string err;
                const auto base = acceptanceParams(id);
                auto none = runOk(id, input(*c.ctx, c.bars, c.low, c.high, base), seed, okNone);
                auto off = runOk(id, input(*c.ctx, c.bars, c.low, c.high, with(base, "chord_snap", 0)), seed, ok0, &err);
                if (!ok0) std::fprintf(stderr, "%s chord_snap=0: %s\n", id, err.c_str());
                auto on = runOk(id, input(*c.ctx, c.bars, c.low, c.high, with(base, "chord_snap", 1)), seed, ok1, &err);
                if (!ok1) std::fprintf(stderr, "%s chord_snap=1: %s\n", id, err.c_str());
                CHECK(okNone && ok0 && ok1);
                // Off is the default output; on keeps timing, velocity and off-beat notes, and stays in the register.
                CHECK(gen::catalogFingerprint(off) == gen::catalogFingerprint(none));
                CHECK(on.size() == off.size());
                for (std::size_t i = 0; i < on.size(); ++i) {
                    CHECK(on[i].start == off[i].start && on[i].duration == off[i].duration && on[i].velocity == off[i].velocity);
                    // A moved note stays in the register and within an octave of where it was (a statement shift of up to
                    // three scale steps, plus the note snap for the free notes of the phrase engines).
                    CHECK(on[i].pitch == off[i].pitch || (on[i].pitch >= c.low && on[i].pitch <= c.high && std::abs(on[i].pitch - off[i].pitch) <= 12));
                }
                ctSum += strongChordTones(*c.ctx, on);
                recSum += motifRecurrence(on);
                recOffSum += motifRecurrence(off);
                // The plain note-level snap of the same output, for the statement-snap regression below.
                auto noteSnapped = off;
                gen::snapStrongBeatsToChordTones(noteSnapped, *c.ctx, c.low, c.high);
                recNoteSum += motifRecurrence(noteSnapped);
                ++runs;
            }
        const double ct = ctSum / runs, rec = recSum / runs;
        std::printf("snap %s: strong-beat chord tones %.3f, motif recurrence %.3f (off: %.3f, note snap: %.3f)\n", id, ct, rec, recOffSum / runs,
                    recNoteSum / runs);
        // Acceptance (CT >= 0.85, recurrence >= 0.7) is measured on the lab songs by measure_snap.py. These two synthetic
        // contexts are a regression guard with floors just below the measured values (defaults, seeds 1-3): the
        // note-snap engines CT >= 0.85 and recurrence >= 0.7; motif_sequence_up CT 0.907 / recurrence 0.595 (floors
        // 0.85 / 0.55); phrase_sentence CT 0.809 / recurrence 0.457 (floors 0.78 / 0.42). The statement-snap engines must
        // also recur more than a plain note snap of the same output (MG-621 research D7).
        const std::string sid = id;
        const double ctFloor = sid == "phrase_sentence" ? 0.78 : 0.85;
        const double recFloor = sid == "phrase_sentence" ? 0.42 : sid == "motif_sequence_up" ? 0.55 : 0.7;
        if (ct < ctFloor || rec < recFloor) ++weak;
        if (statementSnap(id) && !(rec > recNoteSum / runs)) {
            std::fprintf(stderr, "%s: statement snap recurrence %.3f is not above the note snap's %.3f\n", id, rec, recNoteSum / runs);
            ++weak;
        }
    }
    CHECK(weak == 0);
    // Every motif- and phrase-family engine declares chord_snap with default 0.
    int declared = 0;
    for (const auto& s : GeneratorRegistry::builtin().list())
        if (s.category == "motif" || s.category == "phrase") {
            auto it = std::find_if(s.params.begin(), s.params.end(), [](const gen::ParamSpec& p) { return p.name == "chord_snap"; });
            if (it == s.params.end()) { std::fprintf(stderr, "%s lacks chord_snap\n", s.id.c_str()); return 1; }
            CHECK(it->def == 0.0 && it->min == 0.0 && it->max == 1.0);
            ++declared;
        }
    std::printf("chord_snap declared on %d motif/phrase engines\n", declared);
    CHECK(declared >= 29);
    // Snap edge case: no harmony at all leaves the line unchanged.
    gen::Context bare = fixture;
    bare.chords.clear();
    bool okA = false, okB = false;
    auto a = runOk("motif_sequence_up", input(bare, 8, 60, 91), 5, okA);
    auto b = runOk("motif_sequence_up", input(bare, 8, 60, 91, {{"chord_snap", 1}}), 5, okB);
    CHECK(okA && okB && gen::catalogFingerprint(a) == gen::catalogFingerprint(b));
    return 0;
}

int checkCadenceFold() {
    const gen::Context waltz = makeContext(7, "major", 3, {"I", "IV", "V", "I", "vi", "IV", "V", "I"}, 16);
    // Inputs that worked before the fix keep their exact output (fingerprints recorded before the change).
    const gen::Context common = makeContext(0, "major", 4, {"I", "vi", "IV", "V"}, 16);
    struct Known { const gen::Context* ctx; int bars, phraseBars; const char* fp; };
    const Known known[] = {{&common, 16, 3, "977ccbc23ad7ca93"}, {&common, 15, 2, "be4c5640d985d1d5"}, {&waltz, 16, 2, "fcd8f77708c82668"},
                           {&waltz, 16, 4, "146b3c92a12a4374"}, {&waltz, 12, 3, "174c069c9e0a3f1b"}, {&waltz, 8, 3, "6bd1f965c63d2588"}};
    int mismatches = 0;
    for (const auto& k : known) {
        bool ok = false;
        auto notes = runOk("search_cadence_target", input(*k.ctx, k.bars, 62, 86, {{"phrase_bars", double(k.phraseBars)}}), 1, ok);
        CHECK(ok);
        const std::string fp = gen::catalogFingerprint(notes).substr(0, 16);
        std::printf("search_cadence_target meter %d/4 bars %d phrase_bars %d fingerprint %s\n", k.ctx->timeMap.meterAtBar(0).numerator, k.bars, k.phraseBars, fp.c_str());
        if (fp != k.fp) ++mismatches;
    }
    CHECK(mismatches == 0);
    for (int bars : {16, 4, 1, 2, 7})
        for (std::uint64_t seed : {1u, 2u, 3u}) {
            bool ok = false;
            std::string err;
            auto notes = runOk("search_cadence_target", input(waltz, bars, 62, 86, {{"phrase_bars", 3}}), seed, ok, &err);
            if (!ok) std::fprintf(stderr, "3/4 phrase_bars 3 over %d bars, seed %llu: %s\n", bars, static_cast<unsigned long long>(seed), err.c_str());
            CHECK(ok && !notes.empty());
            CHECK(((notes.back().pitch - 7) % 12 + 12) % 12 == 0);  // closes on the tonic G
            CHECK(strongChordTones(waltz, notes) >= 0.85);
        }
    return 0;
}

int checkDensityMode() {
    // chord_tone_weighted on an eighth grid: DENSITY 0.5 keeps only off-beats.
    auto gaps = compileText(plan("ENGINE chord_tone_weighted; ROLE LEAD; REGISTER C4..C6; DENSITY 0.5"));
    auto sustain = compileText(plan("ENGINE chord_tone_weighted; ROLE LEAD; REGISTER C4..C6; DENSITY 0.5; PARAM density_mode = 1"));
    for (const auto& d : sustain.diagnostics) if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "sustain: %s %s\n", d.code.c_str(), d.message.c_str());
    CHECK(gaps.ok() && sustain.ok());
    CHECK(hasCode(gaps.diagnostics, "mgl.compile.density_strong_beats", mgl::Severity::Note));
    CHECK(hasCode(sustain.diagnostics, "mgl.compile.density_strong_beats", mgl::Severity::Note));
    const Track* g = lead(*gaps.composition);
    const Track* s = lead(*sustain.composition);
    CHECK(g && s && g->notes.size() == s->notes.size() && !s->notes.empty());
    Tick gapTime = 0, sustainTime = 0;
    const Tick sectionEnd = sustain.composition->timeMap.barToTick(16);
    for (std::size_t i = 0; i < s->notes.size(); ++i) {
        CHECK(g->notes[i].start == s->notes[i].start && g->notes[i].pitch == s->notes[i].pitch);
        CHECK(s->notes[i].duration >= g->notes[i].duration);
        if (i + 1 < s->notes.size()) CHECK(s->notes[i].end() <= s->notes[i + 1].start);
        CHECK(s->notes[i].end() <= sectionEnd);
        gapTime += g->notes[i].duration;
        sustainTime += s->notes[i].duration;
    }
    std::printf("density 0.5: sounding ticks gaps %lld, sustain %lld\n", static_cast<long long>(gapTime), static_cast<long long>(sustainTime));
    CHECK(sustainTime > gapTime);
    // A section boundary is never crossed: the last kept note of section A ends by bar 9.
    const Tick aEnd = sustain.composition->timeMap.barToTick(8);
    for (const auto& n : s->notes) if (n.start < aEnd) CHECK(n.end() <= aEnd);
    // IN-block form, and the unused-mode warning.
    auto inBlock = compileText(plan("ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN B { DENSITY 0.5; PARAM density_mode = 1 }"));
    CHECK(inBlock.ok());
    auto unused = validateText(plan("ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; PARAM density_mode = 1"));
    CHECK(hasCode(unused, "mgl.sem.density_mode_unused", mgl::Severity::Warning));
    CHECK(!mgl::hasErrors(unused));
    auto bad = validateText(plan("ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; DENSITY 0.5; PARAM density_mode = 2"));
    CHECK(hasCode(bad, "mgl.sem.param_range", mgl::Severity::Error));
    // No warning when strong beats survive (contour engine at DENSITY 0.75) or when DENSITY is absent.
    auto fine = compileText(plan("ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6"));
    CHECK(fine.ok() && !hasCode(fine.diagnostics, "mgl.compile.density_strong_beats", mgl::Severity::Note));
    return 0;
}

int checkFractional() {
    auto track = validateText(plan("ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6; PARAM length = 4.5"));
    CHECK(hasCode(track, "mgl.sem.param_integer", mgl::Severity::Error));
    bool hinted = false;
    for (const auto& d : track)
        if (d.code == "mgl.sem.param_integer") hinted = d.hint.find("4 or 5") != std::string::npos && d.message.find("length") != std::string::npos;
    CHECK(hinted);
    auto override = validateText(plan("ENGINE phrase_sentence; ROLE LEAD; REGISTER C4..C6; IN B { PARAM unit_bars = 1.5 }"));
    CHECK(hasCode(override, "mgl.sem.param_integer", mgl::Severity::Error));
    auto search = validateText(plan("ENGINE search_cadence_target; ROLE LEAD; REGISTER C4..C6; PARAM phrase_bars = 2.5"));
    CHECK(hasCode(search, "mgl.sem.param_integer", mgl::Severity::Error));
    auto real = validateText(plan("ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; PARAM rest = 0.25"));
    CHECK(!mgl::hasErrors(real));
    auto whole = validateText(plan("ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6; PARAM length = 4"));
    CHECK(!mgl::hasErrors(whole));
    return 0;
}

int checkSpan() {
    gen::Context ctx = gen::catalogFixtureContext();
    const std::pair<const char*, double> cases[] = {{"contour_arch", 7}, {"contour_wave", 4}};
    for (const auto& [id, span] : cases) {
        double before = 0, after = 0;
        for (std::uint64_t seed : {1u, 2u, 3u}) {
            bool ok0 = false, ok1 = false, okD = false;
            auto wide = runOk(id, input(ctx, 8, 36, 96), seed, ok0);
            auto def = runOk(id, input(ctx, 8, 36, 96, {{"span", 0}}), seed, okD);
            auto narrow = runOk(id, input(ctx, 8, 36, 96, {{"span", span}}), seed, ok1);
            CHECK(ok0 && ok1 && okD);
            CHECK(gen::catalogFingerprint(def) == gen::catalogFingerprint(wide));
            before += stepwise(wide);
            after += stepwise(narrow);
            CHECK(strongChordTones(ctx, narrow) >= 0.85);
        }
        before /= 3;
        after /= 3;
        std::printf("span %s: stepwise default %.3f, span %g %.3f\n", id, before, span, after);
        CHECK(after >= 0.5 && after > before);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(chord_aware_engines_check) {
    int failures = 0;
    struct Step { const char* name; int (*fn)(); };
    const Step steps[] = {{"snap", checkSnap}, {"cadence_fold", checkCadenceFold}, {"density_mode", checkDensityMode},
                          {"fractional", checkFractional}, {"span", checkSpan}};
    for (const auto& s : steps) {
        int r = s.fn();
        std::printf("step %s: %s\n", s.name, r == 0 ? "ok" : "FAILED");
        failures += r != 0;
    }
    if (failures) {
        std::printf("chord_aware_engines_check: %d steps failed\n", failures);
        return 1;
    }
    std::printf("chord_aware_engines_check: OK\n");
    return 0;
}
