// MG-4153 Qt-free check: the phrase-end check reads the engine itself. MG-2714's checks (backlog.r8_441.ac02/ac03 in
// position_response_check.cpp) read compiled notes; the compiler closes every lead part at a declared cadence on its own
// (src/mgl/compiler.cpp:894, src/mgl/directives.cpp:566-590), so they stay green when an engine ignores the phrase ends.
// Here each of the 8 phrase engines is wrapped under a test id that records the input the compiler hands it, and is then
// run directly through the registry on that input; its own notes must close at each declared end.
//   direct:   8 engines x 5 seeds close at 4 of 4 declared ends (SC-001);
//   planted:  the same inputs with the phrase ends removed (the rule switched off): each engine misses at least one of its
//             20 ends (SC-002);
//   ignoring: an engine told the ends that plays the same notes everywhere is reported by the direct reading, while its
//             compiled notes close at the ends, which is the compiler's closing (SC-003, the compiled case).
// Spec: specs/4153-mg-4153-phrase-end-check-tests-engine. No product code changes; offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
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

// MG-2714's plan: two sections of eight bars in C major with one lead; the harmony repeats with a cadence every 4 bars.
std::string plan(const std::string& engine) {
    return "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n"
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
std::map<int, gen::StrategyInput> recordedInputs(const std::string& engine, std::uint64_t seed) {
    std::map<int, gen::StrategyInput> seen;
    const auto& builtin = gen::GeneratorRegistry::builtin();
    const auto reg = withEngine("mg4153_" + engine, engine, [&](const gen::StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
        seen[in.form.sectionIndex] = in;
        return builtin.run(engine, in, rng, false);
    });
    compileLead(plan("mg4153_" + engine), seed, reg);
    return seen;
}

// The latest note that starts in [from, to): greatest start, then highest pitch (the engines' and MG-2714's order).
const Note* lastIn(const std::vector<Note>& notes, Tick from, Tick to) {
    const Note* last = nullptr;
    for (const auto& n : notes)
        if (n.start >= from && n.start < to && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
    return last;
}

// Closed end (spec §Key Entities): the latest note starting in the cadence chord has one of the end's target pitch
// classes (the list the compiler hands over; an octave move keeps the pitch class) and sounds until the end. Empty
// string when closed, else the reason.
std::string notClosed(const std::vector<Note>& notes, const gen::CadenceCue& cue) {
    const Note* n = lastIn(notes, cue.start, cue.end);
    if (!n) return "no note in the cadence chord";
    bool target = false;
    for (int t : cue.targets) target = target || n->pitch % 12 == t;
    if (!target) return "pitch class " + std::to_string(n->pitch % 12) + " is not a target";
    if (n->end() < cue.end) return "ends at " + std::to_string(n->end()) + ", not at " + std::to_string(cue.end);
    return {};
}

struct Count {
    int ends = 0, closed = 0;
    std::vector<std::string> misses;
};

// Runs `engine` directly through the registry on each recorded input (optionally with the phrase ends removed) and reads
// every declared end of the recorded input.
Count readDirect(const gen::GeneratorRegistry& reg, const std::string& engine, std::uint64_t seed,
                 const std::map<int, gen::StrategyInput>& inputs, bool removeEnds) {
    Count c;
    for (const auto& [section, recorded] : inputs) {
        gen::StrategyInput in = recorded;
        if (removeEnds) in.form.cadences.clear();
        auto out = reg.run(engine, in, RandomStream(seed));
        expect(out.ok(), engine + " seed " + std::to_string(seed) + " section " + std::to_string(section) + ": run refused");
        if (!out.ok()) continue;
        for (const auto& cue : recorded.form.cadences) {
            ++c.ends;
            const std::string why = notClosed(out.value(), cue);
            if (why.empty()) ++c.closed;
            else c.misses.push_back(engine + " seed " + std::to_string(seed) + " section " + std::to_string(section) + " end " +
                                    std::to_string(cue.end) + ": " + why);
        }
    }
    return c;
}

void direct() {
    for (const char* engine : kEngines)
        for (std::uint64_t seed : kSeeds) {
            const auto inputs = recordedInputs(engine, seed);
            expect(inputs.size() == 2, std::string(engine) + ": the compiler did not hand over both sections");
            int told = 0;
            for (const auto& [s, in] : inputs) told += static_cast<int>(in.form.cadences.size());
            expect(told == 4, std::string(engine) + " seed " + std::to_string(seed) + ": " + std::to_string(told) + " phrase ends told, not 4");
            const Count c = readDirect(gen::GeneratorRegistry::builtin(), engine, seed, inputs, false);
            expect(c.ends == 4 && c.closed == 4, std::string(engine) + " seed " + std::to_string(seed) + ": " + std::to_string(c.closed) +
                                                     " of " + std::to_string(c.ends) + " ends closed");
            for (const auto& m : c.misses) std::printf("  not closed: %s\n", m.c_str());
        }
}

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
}  // namespace

MG_TEST_MAIN_ARGS(phrase_end_engine_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    if (name == "direct") direct();
    else if (name == "planted") planted();
    else if (name == "ignoring") ignoring();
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
