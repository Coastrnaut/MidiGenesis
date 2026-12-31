// MG-2714 (extends MG-760): engines are told where sections and phrases end, and their notes respond to it.
//   told      backlog.r8_441.ac02: a recording engine receives both sections and all four declared phrase ends; the
//             finished melody closes at the section seam on a tonic held to it (seam report and an own reading of the
//             notes); an engine without phrase closes misses for at least one seed, so the check can fail.
//   response  backlog.r8_441.ac03: with and without phrase ends only the last two notes of a phrase differ, and the last
//             one is a target note held to the end; phrase ends each eight bars move it; planted notes that ignore the
//             phrase ends are reported; without declared phrase ends another lead engine closes its sections in the
//             boundary-aware mode and not in every case in the default mode.
// These checks show that a rule is applied, not a musical benefit (E17 was null).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

using namespace mg;

namespace {
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr Tick kTicksPerQuarter = 480;
constexpr Tick kBar = 4 * kTicksPerQuarter;
const std::string kEvery4 = "I | IV | V | I; CADENCE AUTHENTIC", kNone4 = "I | IV | V | I";
const std::string kEvery8 = "I | IV | V | I | I | IV | V | I; CADENCE AUTHENTIC";

// Two sections of eight bars in C major with one lead.
std::string plan(const std::string& harmony, const std::string& engine) {
    return "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { " + harmony + " }\nTRACK LEAD { ENGINE " + engine +
           "; ROLE LEAD; REGISTER G3..C6 }\n";
}

Composition compile(const std::string& text, std::uint64_t seed, const gen::GeneratorRegistry* reg = nullptr,
                    gen::EngineMode mode = gen::EngineMode::Default) {
    const auto loaded = mgl::loadPlanSource(text);
    if (!loaded.document) {
        expect(false, "plan does not load");
        return {};
    }
    mgl::CompileOptions o;
    o.seed = seed;
    o.registry = reg;
    o.engineMode = mode;
    auto r = mgl::compile(*loaded.document, o);
    for (const auto& d : r.diagnostics)
        if (!r.ok()) std::printf("  %s: %s\n", d.code.c_str(), d.message.c_str());
    expect(r.ok() && r.composition && r.composition->tracks.size() == 1, "plan does not compile");
    return r.ok() && r.composition ? *r.composition : Composition{};
}

std::vector<Note> lead(const Composition& c) { return c.tracks.empty() ? std::vector<Note>{} : c.tracks[0].notes; }

// The last note that starts in [from, to): greatest start, then highest pitch.
const Note* lastIn(const std::vector<Note>& notes, Tick from, Tick to) {
    const Note* last = nullptr;
    for (const auto& n : notes)
        if (n.start >= from && n.start < to && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
    return last;
}

// A tonic (C) that ends at `end`, where `end` closes a one-bar chord.
bool closesAt(const std::vector<Note>& notes, Tick end) {
    const Note* n = lastIn(notes, end - kBar, end);
    return n && n->pitch % 12 == 0 && n->end() == end;
}

// Adds a test engine to a copy of the catalogue.
gen::GeneratorRegistry withEngine(const std::string& id, gen::StrategyFn fn) {
    auto reg = gen::GeneratorRegistry::builtin();
    auto info = reg.info("contour_arch").value();
    info.id = id;
    info.name = id;
    info.params.clear();
    expect(reg.add(info, std::move(fn)).ok(), "test engine is not accepted");
    return reg;
}

// One quarter note per beat, the same pattern wherever it is asked to play.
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

void told() {
    std::map<int, gen::StrategyInput> seen;  // by section index
    const auto reg = withEngine("position_probe", [&](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        seen[in.form.sectionIndex] = in;
        return steadyNotes(in);
    });
    compile(plan(kEvery4, "position_probe"), 1, &reg);
    expect(seen.size() == 2 && seen.count(0) && seen.count(1), "the engine was not told both sections");
    for (const auto& [index, in] : seen) {
        const std::string where = "section " + std::to_string(index) + ": ";
        expect(in.form.sectionCount == 2, where + "number of sections");
        expect(in.startBar == index * 8 && in.bars == 8, where + "first bar and length");
        expect(in.form.cadences.size() == 2, where + "number of phrase ends");
        for (std::size_t i = 0; i < in.form.cadences.size(); ++i) {
            const auto& cue = in.form.cadences[i];
            const Tick end = (index * 8 + 4 * (static_cast<int>(i) + 1)) * kBar;
            expect(cue.end == end && cue.start == end - kBar, where + "place of phrase end " + std::to_string(i + 1));
            expect(std::find(cue.targets.begin(), cue.targets.end(), 0) != cue.targets.end(), where + "target notes of phrase end " + std::to_string(i + 1));
        }
    }
    seen.clear();
    compile(plan(kNone4, "position_probe"), 1, &reg);
    expect(seen.size() == 2 && seen[0].form.cadences.empty() && seen[1].form.cadences.empty(), "a phrase end was told that the plan does not declare");

    int missesWithout = 0;
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        const std::string where = "seed " + std::to_string(seed) + ": ";
        const auto c = compile(plan(kEvery4, "phrase_sentence"), seed);
        expect(closesAt(lead(c), 8 * kBar), where + "the melody does not close at the seam");
        const auto report = analysis::seamReport(c);
        expect(report.boundaries.size() == 1 && report.boundaries[0].tick == 8 * kBar, where + "the seam report has another seam");
        for (const char* id : {"seam.closing_tonic", "seam.closing_long_note"})
            if (report.boundaries.size() == 1) {
                const auto v = report.boundaries[0].values.find(id);
                expect(v != report.boundaries[0].values.end() && v->second == 1.0, where + id + " is not 1");
            }
        missesWithout += !closesAt(lead(compile(plan(kNone4, "contour_arch"), seed)), 8 * kBar);
    }
    expect(missesWithout > 0, "the seam check cannot fail");
}

// "" when the notes of `engine` respond to the declared phrase ends as they should, else what is wrong. A phrase end may
// change the last two notes of its phrase (the closing note and the one that leads to it) and nothing else. `declared` is
// the harmony that states the phrase ends; the planted defect passes one that states none.
std::string respondsToPosition(const std::string& engine, std::uint64_t seed, const std::string& declared = kEvery4) {
    const auto with = lead(compile(plan(declared, engine), seed)), without = lead(compile(plan(kNone4, engine), seed));
    const auto rare = lead(compile(plan(kEvery8, engine), seed));
    if (with.empty() || with.size() != without.size()) return "other number of notes";
    for (std::size_t i = 0; i < with.size(); ++i) {
        const Tick phraseEnd = (with[i].start / (4 * kBar) + 1) * 4 * kBar;
        const auto after = std::count_if(with.begin(), with.end(), [&](const Note& n) { return n.start > with[i].start && n.start < phraseEnd; });
        if (after >= 2 && !(with[i] == without[i])) return "a note away from a phrase end differs";
        // MG-2714 story 2, scenario 1: the note that leads to the closing note may get another pitch and nothing else.
        Note samePitch = without[i];
        samePitch.pitch = with[i].pitch;
        if (with[i].start < phraseEnd - kBar && !(with[i] == samePitch)) return "a note before the closing chord differs in more than its pitch";
    }
    for (int bar : {4, 8, 12, 16})
        if (!closesAt(with, bar * kBar)) return "no closing note at bar " + std::to_string(bar);
    for (int bar : {8, 16})
        if (!closesAt(rare, bar * kBar)) return "no closing note at bar " + std::to_string(bar) + " with a phrase end each eight bars";
    if (with == without) return "the phrase ends change nothing";
    return "";
}

void response() {
    int moved = 0;
    for (std::uint64_t seed = 1; seed <= 5; ++seed)
        for (const char* engine : {"phrase_sentence", "phrase_contrasting_period"}) {
            const auto wrong = respondsToPosition(engine, seed);
            expect(wrong.empty(), std::string(engine) + " seed " + std::to_string(seed) + ": " + wrong);
            // Without the phrase end at bar 4 the closing note there is not forced any more.
            moved += closesAt(lead(compile(plan(kEvery4, engine), seed)), 4 * kBar) && !closesAt(lead(compile(plan(kEvery8, engine), seed)), 4 * kBar);
        }
    expect(moved > 0, "moving the phrase end moves nothing");

    expect(!respondsToPosition("contour_arch", 1, kNone4).empty(), "planted: notes that ignore the phrase ends were not reported");

    int closedInDefault = 0;
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        const auto plain = lead(compile(plan(kNone4, "contour_arch"), seed));
        expect(!plain.empty(), "contour_arch plays nothing");
        closedInDefault += closesAt(plain, 8 * kBar) && closesAt(plain, 16 * kBar);
        const auto aware = lead(compile(plan(kNone4, "contour_arch"), seed, nullptr, gen::EngineMode::BoundaryAware));
        expect(closesAt(aware, 8 * kBar) && closesAt(aware, 16 * kBar), "contour_arch does not close its sections in the boundary-aware mode");
    }
    expect(closedInDefault < 5, "the default mode already closes every section");
    expect(mgl::CompileOptions{}.engineMode == gen::EngineMode::Default, "the default engine mode changed");
}
}  // namespace

MG_TEST_MAIN_ARGS(position_response_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "told") told();
    else if (mode == "response") response();
    else expect(false, "usage: position_response_check told|response");
    if (failures) return 1;
    std::printf("position_response_check %s: OK\n", mode.c_str());
    return 0;
}
