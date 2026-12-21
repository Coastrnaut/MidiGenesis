// MG-2605 backlog.r8_332.ac01_validation_and_compiler_codes_separate: a per-section fallback keeps the original refusal
// code, message and stage ("validation" for the registry's input checks, "engine" for the engine's own precondition),
// separate from the compiler's announcement code, whether the fallback writes the section or leaves it silent
// (contract specs/2605-mg-2605-extends-mg-636-engine-robustness-per-section/contracts/fallback-record.md). Steps:
//   1. the stage rule on sample codes (registry.* -> validation; engine codes and the empty code -> engine);
//   2. engine precondition: ra_reversible_palindrome on one bar -> automata.infeasible, stage engine, fallback writes;
//   3. validation: zipf_melody with rhythm 5 (registry.param_range) and an unknown engine (registry.unknown) -> stage
//      validation, fallback writes, code and message kept;
//   4. no fallback record when the requested engine writes the section;
//   5. silent: a register with low >= high is refused by every engine -> no notes, code and stage still kept;
//   6. MGL compile of a plan whose lead engine refuses its one-bar intro: one mgl.compile.engine_fallback warning and one
//      fallback row with the engine's code and stage "engine"; the two codes differ; the announcement text still names
//      the refusal code (unchanged).
// Usage: fallback_stage_check.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

}  // namespace

MG_TEST_MAIN(fallback_stage_check) {
    const auto& reg = gen::GeneratorRegistry::builtin();

    // 1. the rule
    for (const char* c : {"registry.unknown", "registry.disabled", "registry.unknown_param", "registry.param_range", "registry.bad_input"})
        check(gen::refusalStage(c) == "validation", std::string(c) + " is a validation refusal");
    for (const char* c : {"automata.infeasible", "test.fail", "", "registryx.other"})
        check(gen::refusalStage(c) == "engine", std::string("'") + c + "' is an engine refusal");

    // 2. engine precondition, fallback writes
    const auto pal = reg.info("ra_reversible_palindrome").value();
    auto oneBar = gen::catalogFixtureInput(pal);
    oneBar.bars = 1;
    auto direct = reg.run("ra_reversible_palindrome", oneBar, RandomStream(gen::kCatalogFixtureSeed));
    check(!direct.ok(), "the palindrome refuses one bar");
    auto e = gen::runWithFallback(reg, "ra_reversible_palindrome", oneBar, RandomStream(gen::kCatalogFixtureSeed));
    check(e.fallback.has_value(), "engine refusal: fallback record");
    if (e.fallback) {
        check(!e.fallback->used.empty() && !e.notes.empty(), "engine refusal: a fallback engine writes the section");
        check(!direct.ok() && e.fallback->code == direct.error().code && e.fallback->message == direct.error().message,
              "engine refusal: the original code and message are kept after the fallback succeeds");
        check(e.fallback->stage == "engine", "engine refusal: stage engine (got '" + e.fallback->stage + "')");
    }

    // 3. validation refusals, fallback writes
    const auto zipf = reg.info("zipf_melody").value();
    auto outOfRange = gen::catalogFixtureInput(zipf);
    outOfRange.params["rhythm"] = 5;
    auto v = gen::runWithFallback(reg, "zipf_melody", outOfRange, RandomStream(gen::kCatalogFixtureSeed));
    check(v.fallback && v.fallback->code == "registry.param_range" && v.fallback->stage == "validation" && !v.fallback->message.empty(),
          "parameter out of range: code registry.param_range, stage validation, message kept");
    check(v.fallback && !v.fallback->used.empty() && !v.notes.empty(), "parameter out of range: a fallback engine writes the section");
    auto u = gen::runWithFallback(reg, "no_such_engine", gen::catalogFixtureInput(zipf), RandomStream(gen::kCatalogFixtureSeed));
    check(u.fallback && u.fallback->code == "registry.unknown" && u.fallback->stage == "validation" && !u.fallback->used.empty(),
          "unknown engine: code registry.unknown, stage validation, fallback writes");

    // 4. no record on success
    auto ok = gen::runWithFallback(reg, "zipf_melody", gen::catalogFixtureInput(zipf), RandomStream(gen::kCatalogFixtureSeed));
    check(!ok.fallback && !ok.notes.empty(), "the requested engine writes: no fallback record");

    // 5. silent
    auto flat = gen::catalogFixtureInput(zipf);
    flat.low = 60;
    flat.high = 60;
    auto s = gen::runWithFallback(reg, "zipf_melody", flat, RandomStream(gen::kCatalogFixtureSeed));
    check(s.fallback && s.fallback->used.empty() && s.notes.empty(), "every engine refuses: the section is left silent");
    check(s.fallback && s.fallback->code == "registry.bad_input" && s.fallback->stage == "validation" && !s.fallback->attempts.empty(),
          "silent: the original code and stage are kept with the attempts");

    // 6. compile: announcement code and refusal code recorded separately
    const std::string text = "MGL 1\nKEY D_MINOR\nTEMPO 120\nSECTION INTRO 1 BARS\nSECTION VERSE 8 BARS\nHARMONY { i | VI | III | VII }\n"
                             "TRACK LEAD { ENGINE ra_reversible_palindrome; ROLE lead }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
    auto parsed = mgl::parseText(text);
    check(parsed.ok(), "the plan parses");
    if (parsed.ok()) {
        auto r = mgl::compile(*parsed.document);
        check(r.ok(), "the plan compiles with the fallback");
        int warnings = 0;
        const mgl::Diagnostic* ann = nullptr;
        for (const auto& d : r.diagnostics)
            if (d.code == "mgl.compile.engine_fallback" && d.severity == mgl::Severity::Warning) { ++warnings; ann = &d; }
        check(warnings == 1, "one announcement (" + std::to_string(warnings) + ")");
        const auto& rows = r.familyCounts.fallbacks;
        check(rows.size() == 1, "one fallback row (" + std::to_string(rows.size()) + ")");
        if (rows.size() == 1 && ann) {
            const auto& row = rows[0];
            check(row.track == "LEAD" && row.section == "INTRO" && row.requested == "ra_reversible_palindrome" && !row.used.empty(),
                  "the row names track, section, requested and writing engine");
            check(row.code == "automata.infeasible" && row.stage == "engine", "the row keeps the engine's code and stage engine (" + row.code + ", " + row.stage + ")");
            check(row.code != ann->code, "the refusal code and the announcement code are recorded separately");
            check(ann->message.find("[" + row.code + "]") != std::string::npos, "the announcement text still names the refusal code");
        }
    }

    if (failures) {
        std::printf("fallback_stage_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("fallback_stage_check: OK\n");
    return 0;
}
