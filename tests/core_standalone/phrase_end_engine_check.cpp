// MG-4153 Qt-free check: the phrase-end check reads the engine itself. MG-2714's checks (backlog.r8_441.ac02/ac03 in
// position_response_check.cpp) read compiled notes; the compiler closes every lead part at a declared cadence on its own
// (src/mgl/compiler.cpp:894, src/mgl/directives.cpp:566-590), so they stay green when an engine ignores the phrase ends.
// Here each of the 8 phrase engines is wrapped under a test id that records the input the compiler hands it, and is then
// run directly through the registry on that input; its own notes must close at each declared end.
//   direct:   8 engines x 5 seeds close at 4 of 4 declared ends (SC-001);
//   planted:  the same inputs with the phrase ends removed (the rule switched off): each engine misses at least one of its
//             20 ends (SC-002);
//   ignoring: an engine told the ends that plays the same notes everywhere is reported by the direct reading, while its
//             compiled notes close at the ends, which is the compiler's closing (SC-003, the compiled case);
//   half:     a half cadence (I | IV | I | V), whose targets are G and D, not the tonic: 8 engines x 5 seeds close at 4 of 4
//             ends; planted: an engine that always ends on the tonic is reported at every end (SC-004);
//   lastbar:  the cadence chord fills only the second half of the phrase's last bar (I | IV | I | V I). The aim is 8 of 8
//             engines (SC-005); 2 of 8 reach it. The other six and their open ends are named one by one (kOpenAtHalfBar):
//             another engine, another end, or an end that is closed one day turns the case red. MG-4442 asks whether they
//             should close there. The rule also holds the closing note to the end (phrase_architecture.cpp:546). None of the
//             160 ends of this plan needs that: every engine's last note already lasts to the bar's end. phrase_elision
//             needs it in 2/4, where its cadence note is one beat of a two-beat bar; planted: that line deleted, read as
//             the duration without it.
// The targets come from the spec's rule (specs/4153-.../spec.md, Key Entities), not from the program: an authentic
// cadence targets the root of the cadence chord, a half cadence its root and fifth; the targets the compiler hands over
// must be the same set.
// Spec: specs/4153-mg-4153-phrase-end-check-tests-engine. No product code changes; offline, no provider.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

namespace {
using namespace mg;

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr Tick kTicksPerQuarter = 480;
constexpr Tick kBar = 4 * kTicksPerQuarter;
const char* kEngines[] = {"phrase_sentence",          "phrase_contrasting_period", "phrase_compound_period",
                          "phrase_rounded",           "phrase_sequence_to_cadence", "phrase_antecedent_expansion",
                          "phrase_elision",           "phrase_truncation"};
constexpr std::uint64_t kSeeds[] = {1, 2, 3, 4, 5};

// A harmony line and the targets the spec's rule gives its phrase end, in C major.
struct Harmony {
    const char* line;
    std::vector<int> targets;
    const char* meter = "";  // a METER line; empty = 4/4
};
const Harmony kAuthentic = {"I | IV | V | I; CADENCE AUTHENTIC", {0}};    // root of I: C
const Harmony kHalf = {"I | IV | I | V; CADENCE HALF", {7, 2}};           // root and fifth of V: G, D
const Harmony kHalfBar = {"I | IV | I | V I; CADENCE AUTHENTIC", {0}};    // I on beats 3-4 of the last bar: C
const Harmony kTwoFour = {"I | IV | V | I; CADENCE AUTHENTIC", {0}, "METER 2/4\n"};

// MG-2714's plan: two sections of eight bars in C major with one lead; the harmony repeats with a cadence every 4 bars.
std::string plan(const std::string& engine, const Harmony& h = kAuthentic) {
    return "MGL 1\nKEY C_MAJOR\nTEMPO 100\n" + std::string(h.meter) + "SECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { " + std::string(h.line) + " }\n"
           "TRACK LEAD { ENGINE " + engine + "; ROLE LEAD; REGISTER G3..C6 }\n";
}

std::vector<Note> compileLead(const std::string& text, std::uint64_t seed, const gen::GeneratorRegistry& reg) {
    const auto loaded = mgl::loadPlanSource(text);
    if (!loaded.document) {
        expect(false, "plan does not load");
        return {};
    }
    mgl::CompileOptions o;
    o.seed = seed;
    o.registry = &reg;
    auto r = mgl::compile(*loaded.document, o);
    for (const auto& d : r.diagnostics)
        if (!r.ok()) std::printf("  %s: %s\n", d.code.c_str(), d.message.c_str());
    const bool ok = r.ok() && r.composition && r.composition->tracks.size() == 1;
    expect(ok, "plan does not compile");
    return ok ? r.composition->tracks[0].notes : std::vector<Note>{};
}

// A copy of the catalogue with `id` added under the info of `like` (same roles and parameters, so the compiler hands it
// exactly what it hands `like`).
gen::GeneratorRegistry withEngine(const std::string& id, const std::string& like, gen::StrategyFn fn) {
    auto reg = gen::GeneratorRegistry::builtin();
    auto info = reg.info(like).value();
    info.id = id;
    info.name = id;
    expect(reg.add(info, std::move(fn)).ok(), "test engine " + id + " is not accepted");
    return reg;
}

// The inputs the compiler hands `engine` for one seed, one per section (by section index), recorded through a wrapper
// that runs the real engine.
std::map<int, gen::StrategyInput> recordedInputs(const std::string& engine, std::uint64_t seed, const Harmony& h = kAuthentic) {
    std::map<int, gen::StrategyInput> seen;
    const auto& builtin = gen::GeneratorRegistry::builtin();
    const auto reg = withEngine("mg4153_" + engine, engine, [&](const gen::StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
        seen[in.form.sectionIndex] = in;
        return builtin.run(engine, in, rng, false);
    });
    compileLead(plan("mg4153_" + engine, h), seed, reg);
    return seen;
}

// The latest note that starts in [from, to): greatest start, then highest pitch (the engines' and MG-2714's order).
const Note* lastIn(const std::vector<Note>& notes, Tick from, Tick to) {
    const Note* last = nullptr;
    for (const auto& n : notes)
        if (n.start >= from && n.start < to && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
    return last;
}

const char* kNoNote = "no note in the cadence chord";

// Closed end (spec §Key Entities): the latest note starting in the cadence chord has one of the end's target pitch
// classes (the spec's rule; an octave move keeps the pitch class) and sounds until the end. Empty string when closed,
// else the reason.
std::string notClosed(const std::vector<Note>& notes, const gen::CadenceCue& cue, const std::vector<int>& targets) {
    const Note* n = lastIn(notes, cue.start, cue.end);
    if (!n) return kNoNote;
    bool target = false;
    for (int t : targets) target = target || n->pitch % 12 == t;
    if (!target) return "pitch class " + std::to_string(n->pitch % 12) + " is not a target";
    if (n->end() < cue.end) return "ends at " + std::to_string(n->end()) + ", not at " + std::to_string(cue.end);
    return {};
}

struct Count {
    int ends = 0, closed = 0;
    std::vector<std::string> misses;
    std::vector<int> openBars;   // the last bar (1-based, in the song) of each end that is not closed
    bool onlyWithoutNote = true;  // every open end has the reason kNoNote
};

// The ends that stay open when the cadence chord fills only the second half of the last bar: engine -> last bar of the
// phrase, the same for each seed. There the engine writes its own closing note from the start of the bar over the whole
// bar, so no note starts in the cadence chord. Every engine that is not named closes at 4 of 4 ends.
using OpenEnds = std::map<std::string, std::vector<int>>;
const OpenEnds kOpenAtHalfBar = {
    {"phrase_sentence", {8, 16}},       {"phrase_contrasting_period", {4, 8, 12, 16}}, {"phrase_compound_period", {8, 16}},
    {"phrase_rounded", {4, 12}},        {"phrase_sequence_to_cadence", {8, 16}},       {"phrase_truncation", {4, 12}},
};

// Runs `engine` directly through the registry on each recorded input (optionally with the phrase ends removed) and reads
// every declared end of the recorded input.
Count readDirect(const gen::GeneratorRegistry& reg, const std::string& engine, std::uint64_t seed,
                 const std::map<int, gen::StrategyInput>& inputs, bool removeEnds, const Harmony& h = kAuthentic) {
    Count c;
    for (const auto& [section, recorded] : inputs) {
        gen::StrategyInput in = recorded;
        if (removeEnds) in.form.cadences.clear();
        auto out = reg.run(engine, in, RandomStream(seed));
        expect(out.ok(), engine + " seed " + std::to_string(seed) + " section " + std::to_string(section) + ": run refused");
        if (!out.ok()) continue;
        for (const auto& cue : recorded.form.cadences) {
            ++c.ends;
            std::vector<int> handed = cue.targets;
            std::sort(handed.begin(), handed.end());
            std::vector<int> want = h.targets;
            std::sort(want.begin(), want.end());
            expect(handed == want, engine + " seed " + std::to_string(seed) + " end " + std::to_string(cue.end) +
                                       ": the compiler hands targets other than the spec's rule gives");
            const std::string why = notClosed(out.value(), cue, h.targets);
            if (why.empty()) ++c.closed;
            else {
                c.misses.push_back(engine + " seed " + std::to_string(seed) + " section " + std::to_string(section) + " end " +
                                   std::to_string(cue.end) + ": " + why);
                c.openBars.push_back(static_cast<int>(cue.end / kBar));
                c.onlyWithoutNote = c.onlyWithoutNote && why == kNoNote;
            }
        }
    }
    return c;
}

std::string barList(const std::vector<int>& bars) {
    std::string s;
    for (int b : bars) s += (s.empty() ? "" : ", ") + std::to_string(b);
    return s.empty() ? "none" : s;
}

// Every engine and seed closes at 4 of 4 ends of the plan with harmony `h`, except exactly the ends named in `open`.
void closesAll(const Harmony& h, const OpenEnds& open = {}) {
    for (const char* engine : kEngines)
        for (std::uint64_t seed : kSeeds) {
            const auto inputs = recordedInputs(engine, seed, h);
            expect(inputs.size() == 2, std::string(engine) + ": the compiler did not hand over both sections");
            int told = 0;
            for (const auto& [s, in] : inputs) told += static_cast<int>(in.form.cadences.size());
            expect(told == 4, std::string(engine) + " seed " + std::to_string(seed) + ": " + std::to_string(told) + " phrase ends told, not 4");
            const Count c = readDirect(gen::GeneratorRegistry::builtin(), engine, seed, inputs, false, h);
            const auto known = open.find(engine);
            const std::vector<int> want = known == open.end() ? std::vector<int>{} : known->second;
            auto got = c.openBars;
            std::sort(got.begin(), got.end());
            expect(c.ends == 4 && got == want && c.onlyWithoutNote,
                   std::string(engine) + " seed " + std::to_string(seed) + ": " + std::to_string(c.closed) + " of " + std::to_string(c.ends) +
                       " ends closed; open at bars " + barList(got) + ", expected open at bars " + barList(want));
            for (const auto& m : c.misses) std::printf("  not closed: %s\n", m.c_str());
        }
}

void direct() { closesAll(kAuthentic); }

void planted() {
    for (const char* engine : kEngines) {
        int ends = 0, missed = 0;
        for (std::uint64_t seed : kSeeds) {
            const Count c = readDirect(gen::GeneratorRegistry::builtin(), engine, seed, recordedInputs(engine, seed), true);
            ends += c.ends;
            missed += c.ends - c.closed;
        }
        expect(ends == 20, std::string(engine) + ": " + std::to_string(ends) + " ends read, not 20");
        expect(missed >= 1, std::string(engine) + ": with the phrase ends removed all " + std::to_string(ends) +
                                " ends still close, so the check would not catch the rule switched off");
    }
}

// One quarter note per beat, the same pattern wherever it is asked to play: told the phrase ends, it ignores them.
std::vector<Note> steadyNotes(const gen::StrategyInput& in) {
    std::vector<Note> out;
    static const int kPattern[4] = {62, 64, 65, 67};
    for (int beat = 0; beat < in.bars * 4; ++beat) {
        Note n;
        n.start = in.startBar * kBar + beat * kTicksPerQuarter;
        n.duration = kTicksPerQuarter;
        n.pitch = kPattern[beat % 4];
        n.velocity = 80;
        out.push_back(n);
    }
    return out;
}

void ignoring() {
    std::map<int, gen::StrategyInput> seen;
    const auto reg = withEngine("mg4153_ignoring", "phrase_sentence", [&](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        seen[in.form.sectionIndex] = in;
        return steadyNotes(in);
    });
    const auto compiled = compileLead(plan("mg4153_ignoring"), 1, reg);
    int told = 0;
    for (const auto& [s, in] : seen) told += static_cast<int>(in.form.cadences.size());
    expect(seen.size() == 2 && told == 4, "the ignoring engine was not told the 4 phrase ends");
    // The direct reading reports it.
    const Count c = readDirect(reg, "mg4153_ignoring", 1, seen, false);
    expect(c.ends == 4 && c.closed == 0, "the ignoring engine: " + std::to_string(c.closed) + " of " + std::to_string(c.ends) +
                                             " ends read as closed, so the direct check would not report it");
    // The compiled case: read as MG-2714 reads compiled notes (the latest note of the phrase's last bar is a C held to
    // the end), the same engine closes at every end, because the compiler closes the phrase itself.
    int compiledClosed = 0;
    for (int bar = 4; bar <= 16; bar += 4) {
        const Tick end = bar * kBar;
        const Note* n = lastIn(compiled, end - kBar, end);
        compiledClosed += n && n->pitch % 12 == 0 && n->end() == end ? 1 : 0;
    }
    expect(compiledClosed == 4, "compiled case: " + std::to_string(compiledClosed) +
                                    " of 4 ends close in the compiled notes; the compiler's closing is no longer what MG-2714 reads");
}

// SC-004: a half cadence targets G and D. The real engines close there; an engine that always ends on the tonic (the real
// engine, then its latest note in each cadence chord moved to the nearest C in the register and held) is reported.
void half() {
    closesAll(kHalf);
    const auto& builtin = gen::GeneratorRegistry::builtin();
    for (std::uint64_t seed : kSeeds) {
        std::map<int, gen::StrategyInput> seen;
        const auto reg = withEngine("mg4153_tonic", "phrase_sentence", [&](const gen::StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
            seen[in.form.sectionIndex] = in;
            auto out = builtin.run("phrase_sentence", in, rng, false);
            if (!out.ok()) return out;
            auto notes = out.value();
            for (const auto& cue : in.form.cadences) {
                Note* last = nullptr;
                for (auto& n : notes)
                    if (n.start >= cue.start && n.start < cue.end && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
                if (!last) continue;
                int best = -1;
                for (int q = in.low; q <= in.high; ++q)
                    if (q % 12 == 0 && (best < 0 || std::abs(q - last->pitch) < std::abs(best - last->pitch))) best = q;
                if (best >= 0) last->pitch = best;
                if (last->end() < cue.end) last->duration = cue.end - last->start;
            }
            return notes;
        });
        compileLead(plan("mg4153_tonic", kHalf), seed, reg);
        const Count c = readDirect(reg, "mg4153_tonic", seed, seen, false, kHalf);
        expect(c.ends == 4 && c.closed == 0, "planted tonic engine seed " + std::to_string(seed) + ": " + std::to_string(c.closed) +
                                                 " of " + std::to_string(c.ends) + " ends read as closed at a half cadence");
    }
}

// The ends of the plan with harmony `h` that are closed only by the rule's lengthening: run with the phrase ends removed (the
// engine's own note, before the rule), the same note ends before the phrase end. With phrase_architecture.cpp:546 deleted that
// note keeps that duration, so the end would read as not closed: the planted fault.
int lengthenedEnds(const Harmony& h) {
    int lengthened = 0;
    for (const char* engine : kEngines) {
        int mine = 0;
        for (std::uint64_t seed : kSeeds) {
            const auto inputs = recordedInputs(engine, seed, h);
            for (const auto& [section, recorded] : inputs) {
                auto on = gen::GeneratorRegistry::builtin().run(engine, recorded, RandomStream(seed));
                gen::StrategyInput bare = recorded;
                bare.form.cadences.clear();
                auto off = gen::GeneratorRegistry::builtin().run(engine, bare, RandomStream(seed));
                expect(on.ok() && off.ok(), std::string(engine) + ": the engine runs with and without the phrase ends");
                if (!on.ok() || !off.ok()) continue;
                for (const auto& cue : recorded.form.cadences) {
                    const Note* a = lastIn(on.value(), cue.start, cue.end);
                    const Note* b = lastIn(off.value(), cue.start, cue.end);
                    if (!a || !b) continue;
                    expect(a->start == b->start, std::string(engine) + ": the rule picked another note than the engine played");
                    // Planted: line 546 deleted = the closed note with the engine's own duration.
                    Note planted = *a;
                    planted.duration = b->duration;
                    if (a->end() >= cue.end && planted.end() < cue.end) ++mine;
                }
            }
        }
        if (mine) std::printf("  %s: %d end(s) closed only by the lengthening\n", engine, mine);
        lengthened += mine;
    }
    return lengthened;
}

// SC-005: the cadence chord fills only the second half of the last bar. Each engine closes at 4 of 4 ends, apart from the
// named ones. None of the 160 ends needs the lengthening there; in 2/4 at least one does, so its deletion is caught.
void lastbar() {
    closesAll(kHalfBar, kOpenAtHalfBar);
    const int half = lengthenedEnds(kHalfBar), twoFour = lengthenedEnds(kTwoFour);
    std::printf("  closed only by the lengthening: %d end(s) with the half-bar chord, %d in 2/4\n", half, twoFour);
    expect(half == 0, "an end with the half-bar chord needs the lengthening: enter it in SC-005 and name it here");
    expect(twoFour >= 1, "no end in 2/4 needs the lengthening, so deleting phrase_architecture.cpp:546 would not be caught");
}
}  // namespace

MG_TEST_MAIN_ARGS(phrase_end_engine_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    if (name == "direct") direct();
    else if (name == "planted") planted();
    else if (name == "ignoring") ignoring();
    else if (name == "half") half();
    else if (name == "lastbar") lastbar();
    else {
        std::printf("unknown case %s\n", name.c_str());
        return 1;
    }
    if (failures) {
        std::printf("phrase_end_engine_check %s: %d failure(s)\n", name.c_str(), failures);
        return 1;
    }
    std::printf("phrase_end_engine_check %s: OK\n", name.c_str());
    return 0;
}
