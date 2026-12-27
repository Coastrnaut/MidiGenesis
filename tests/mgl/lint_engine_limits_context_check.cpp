// MG-1976: mgl.lint_engine_limits_in_context (specs/1976-mg-1976-mgl-plan-and-diagnostics-system-measure).
//   lint_engine_limits_context_check <tests/fixtures/mgl/mg1976> [case]
// Cases section_length, chords, default_unchanged, timing. With engine cells, lint.engine.precondition names why the
// engine refused: a section below the engine's measured minimum in a song, or the section's chords; the default lint
// and the default compile run no classification. Qt-free, offline.
#include "mg_test_main.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::string readText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

mgl::Document load(const std::string& fx, const std::string& name) {
    auto p = mgl::parseAny(readText(fx + "/" + name));
    check(p.ok(), name + " parses");
    return p.ok() ? *p.document : mgl::Document{};
}

std::vector<mgl::LintFinding> preconditions(const mgl::Document& doc, bool engineCells = true) {
    mgl::LintOptions o;
    o.engineCells = engineCells;
    std::vector<mgl::LintFinding> out;
    for (const auto& f : mgl::lintPlan(doc, o).findings)
        if (f.rule == "lint.engine.precondition") out.push_back(f);
    return out;
}

void caseSectionLength(const std::string& fx) {
    const auto f = preconditions(load(fx, "short_section.mgl"));
    check(f.size() == 1, "section_length: one finding on short_section");
    if (!f.empty()) {
        std::printf("section_length: %s | %s\n", f[0].message.c_str(), f[0].hint.c_str());
        const auto info = gen::GeneratorRegistry::builtin().info("expect_leap_compensation");
        const int need = info.ok() ? gen::measureEngineLimits(gen::GeneratorRegistry::builtin(), info.value(), gen::LimitSituation::Song).minBars : -1;
        check(f[0].cause == "section_length", "section_length: cause section_length");
        check(f[0].message.find("section 'A' is 2 bars; engine expect_leap_compensation needs at least " + std::to_string(need) + " bars in a song") !=
                  std::string::npos,
              "section_length: both numbers (2 and the measured " + std::to_string(need) + ")");
        check(f[0].hint == "lengthen the section to " + std::to_string(need) + " bars or choose another engine", "section_length: the hint");
        const auto json = mgl::lintReportJson(mgl::lintPlan(load(fx, "short_section.mgl"), mgl::LintOptions{nullptr, true})).dump();
        check(json.find("\"cause\":\"section_length\"") != std::string::npos, "section_length: JSON carries cause");
    }
    check(preconditions(load(fx, "fixed_section.mgl")).empty(), "section_length: none on fixed_section");
}

void caseChords(const std::string& fx) {
    const auto f = preconditions(load(fx, "hostile_chords.mgl"));
    check(f.size() == 1, "chords: one finding on hostile_chords");
    if (!f.empty()) {
        std::printf("chords: %s | %s\n", f[0].message.c_str(), f[0].hint.c_str());
        check(f[0].cause == "chords", "chords: cause chords");
        check(f[0].message.find("engine beam_search_melody refuses the chords of section 'A' ([search.infeasible])") != std::string::npos,
              "chords: the wording names engine, section and code");
    }
    check(preconditions(load(fx, "fixed_chords.mgl")).empty(), "chords: none on fixed_chords");
}

// A registry of the planted engine (counting its runs) and the lead fallback chain.
struct Counting {
    gen::GeneratorRegistry reg;
    int runs = 0;
};

void caseDefaultUnchanged(const std::string& fx) {
    for (const char* name : {"short_section.mgl", "fixed_section.mgl", "hostile_chords.mgl", "fixed_chords.mgl"}) {
        const auto lint = mgl::lintPlan(load(fx, name));
        for (const auto& x : lint.findings) {
            check(x.rule != "lint.engine.precondition", std::string(name) + ": the default lint has no engine-cell finding");
            check(x.cause.empty(), std::string(name) + ": the default lint sets no cause");
        }
    }
    static Counting c;  // the engine functions keep a pointer to it
    const auto& builtin = gen::GeneratorRegistry::builtin();
    std::vector<std::string> ids{"expect_leap_compensation"};
    for (const auto& id : gen::fallbackChain(TrackRole::Lead)) ids.push_back(id);
    for (const auto& id : ids) {
        const auto info = builtin.info(id);
        check(info.ok(), "registry: " + id);
        if (!info.ok()) continue;
        const bool counted = id == "expect_leap_compensation";
        check(c.reg
                  .add(info.value(),
                       [id, counted](const gen::StrategyInput& in, RandomStream& rs) -> Result<std::vector<Note>> {
                           // the plan's own input only (its 100 BPM): the hint of MG-3790 measures the engine's limits on a catalogue song
                           if (counted && std::abs(in.ctx.timeMap.bpmAt(0) - 100.0) < 0.01) ++c.runs;
                           return gen::GeneratorRegistry::builtin().run(id, in, rs, false);
                       })
                  .ok(),
              "registry add " + id);
    }
    const auto doc = load(fx, "short_section.mgl");
    auto runOnce = [&](std::optional<bool> classify) {
        mgl::CompileOptions o;
        o.registry = &c.reg;
        if (classify) o.classifyRefusals = *classify;
        c.runs = 0;
        auto r = mgl::compile(doc, o);
        return std::make_pair(c.runs, r);
    };
    const auto [defRuns, def] = runOnce(std::nullopt);
    const auto [offRuns, off] = runOnce(false);
    const auto [onRuns, on] = runOnce(true);
    std::printf("default_unchanged: engine runs default %d, off %d, on %d\n", defRuns, offRuns, onRuns);
    check(defRuns == 1 && offRuns == 1, "default_unchanged: the default compile runs the engine once (no classification)");
    check(onRuns == 3, "default_unchanged: classification adds exactly two runs");
    check(def.ok() && off.ok() && on.ok() && def.composition->tracks == off.composition->tracks && on.composition->tracks == off.composition->tracks,
          "default_unchanged: the song is the same with classification default, off and on");
    for (const auto& f : def.familyCounts.fallbacks) check(f.cause.empty(), "default_unchanged: no cause without classification");
}

void caseTiming(const std::string& fx) {
    double on = 0, off = 0;
    for (const char* name : {"short_section.mgl", "fixed_section.mgl", "hostile_chords.mgl", "fixed_chords.mgl"}) {
        const auto doc = load(fx, name);
        for (bool classify : {true, false}) {
            mgl::CompileOptions o;
            o.engineFallback = true;
            o.classifyRefusals = classify;
            const auto t0 = std::chrono::steady_clock::now();
            (void)mgl::compile(doc, o);
            (classify ? on : off) += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        }
    }
    std::printf("timing: classification on %.3f s, off %.3f s\n", on, off);
    check(on - off < 2.0, "timing: the classification adds under 2 s on the four fixtures");
}
}  // namespace

MG_TEST_MAIN_ARGS(lint_engine_limits_context_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: lint_engine_limits_context_check <tests/fixtures/mgl/mg1976> [case]\n");
        return 2;
    }
    const std::string fx = argv[1], only = argc > 2 ? argv[2] : "";
    const std::pair<const char*, void (*)(const std::string&)> cases[] = {
        {"section_length", caseSectionLength}, {"chords", caseChords}, {"default_unchanged", caseDefaultUnchanged}, {"timing", caseTiming}};
    for (const auto& [name, fn] : cases) {
        if (!only.empty() && only != name) continue;
        const int before = failures;
        fn(fx);
        if (failures == before) std::printf("lint_engine_limits_context_check %s: OK\n", name);
    }
    if (failures) return 1;
    std::printf("lint_engine_limits_context_check: OK\n");
    return 0;
}
