// MG-3024 backlog.mg_3024.ac01_flat_response_flagged and backlog.mg_3024.ac01_planted (CX011-0029): the strategy
// response flags a flat strategy. Modes:
//   flat        a test-only strategy that writes the same four notes for any setting and seed is "flat", every line
//               "unchanged"; a seed-independent copy is "flat" with its seed line "by_design"; a strategy with a single-
//               value setting is "flat" with that line "single_value"; the JSON names the schema and every line; a
//               strategy whose default run fails has the one line "default", failed with its code, and is "unknown"
//   responsive  the built-in contour_arch is "responsive" and at least one of its settings is "changed"
//   planted     four mutated reports are refused by validateStrategyResponse: a flat strategy called responsive, a
//               responsive one called flat, one setting line dropped, one invented line added
// Qt-free, offline, writes nothing. Usage: strategy_response_check flat|responsive|planted [...]
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/strategy_browser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
// A copy of the built-in registry with three test strategies that ignore every setting and the seed.
GeneratorRegistry withFlat() {
    GeneratorRegistry reg = GeneratorRegistry::builtin();
    const auto fixed = [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        std::vector<Note> v;
        const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
        for (int k = 0; k < 4; ++k) v.push_back({0, in.ctx.barTick(in.startBar) + k * beat, beat, 62 + 2 * k, 90});
        return v;
    };
    for (const char* id : {"toy_flat", "toy_flat_independent", "toy_flat_single"}) {
        StrategyInfo s;
        s.id = id;
        s.name = id;
        s.category = "melody";
        s.roles = {TrackRole::Lead};
        s.description = "The same four notes for any setting and seed (test only).";
        s.provenance = "test fixture";
        if (std::string(id) == "toy_flat_single") s.params = {{"fixed", 3, 3, 3, "a setting with one value", true}};
        else s.params = {{"density", 0, 1, 0.5, "ignored"}, {"steps", 1, 8, 4, "ignored", true}, {"accent", 0, 1, 0, "ignored", true, true}};
        if (!reg.add(s, fixed).ok()) std::fprintf(stderr, "could not add %s\n", id);
    }
    if (!reg.declareSeedPolicy("toy_flat_independent", SeedPolicy::Independent, "always the same notes (test only)").ok())
        std::fprintf(stderr, "could not declare the seed policy\n");
    StrategyInfo f;
    f.id = "toy_fails";
    f.name = f.id;
    f.category = "melody";
    f.roles = {TrackRole::Lead};
    f.description = "Always refuses (test only).";
    f.provenance = "test fixture";
    f.params = {{"density", 0, 1, 0.5, "never read"}};
    const auto refuses = [](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>::fail("toy.refused", "this strategy always refuses"); };
    if (!reg.add(f, refuses).ok()) std::fprintf(stderr, "could not add toy_fails\n");
    return reg;
}

const ResponseLine* lineOf(const StrategyResponse& r, const std::string& name) {
    for (const auto& l : r.lines) if (l.name == name) return &l;
    return nullptr;
}

int flat() {
    const GeneratorRegistry reg = withFlat();
    const Context ctx = catalogFixtureContext();
    auto r = strategyResponse("toy_flat", ctx, 8, reg);
    CHECK(r.ok());
    CHECK(r.value().verdict == "flat" && r.value().lines.size() == 4);  // three settings and the seed
    for (const auto& l : r.value().lines) CHECK(l.outcome == "unchanged");
    CHECK(lineOf(r.value(), "density")->tried == std::vector<double>({0, 1}));
    CHECK(lineOf(r.value(), "steps")->tried == std::vector<double>({1, 8}));
    CHECK(lineOf(r.value(), "accent")->tried == std::vector<double>({1}));  // opt-in: off (default) and on at its maximum
    CHECK(lineOf(r.value(), "seed")->tried == std::vector<double>({2, 3, 4}));
    CHECK(validateStrategyResponse(r.value(), reg).ok());
    const Json j = strategyResponseJson(r.value());
    CHECK(j["schema"].asString() == kStrategyResponseSchema && j["verdict"].asString() == "flat" && j["lines"].size() == 4);
    CHECK(j["strategy"].asString() == "toy_flat" && j["role"].asString() == roleName(TrackRole::Lead) && j["bars"].asInt() == 8);
    auto ind = strategyResponse("toy_flat_independent", ctx, 8, reg);
    CHECK(ind.ok() && ind.value().verdict == "flat" && lineOf(ind.value(), "seed")->outcome == "by_design");
    auto single = strategyResponse("toy_flat_single", ctx, 8, reg);
    CHECK(single.ok() && single.value().verdict == "flat" && lineOf(single.value(), "fixed")->outcome == "single_value");
    // The verdict rule itself: a failed line without a change is unknown; by_design and single_value are not counted.
    CHECK(strategyResponseVerdict({{"a", {1}, "failed", "x"}, {"seed", {2}, "unchanged", ""}}) == "unknown");
    CHECK(strategyResponseVerdict({{"a", {1}, "failed", "x"}, {"seed", {2}, "changed", ""}}) == "responsive");
    CHECK(strategyResponseVerdict({{"a", {}, "single_value", ""}, {"seed", {2}, "by_design", ""}}) == "flat");
    // The default run itself fails: one line "default" with the failure's code and no line for the settings or the seed.
    auto fails = strategyResponse("toy_fails", ctx, 8, reg);
    CHECK(fails.ok() && fails.value().verdict == "unknown" && fails.value().lines.size() == 1);
    CHECK(fails.value().lines[0].name == "default" && fails.value().lines[0].outcome == "failed" && !fails.value().lines[0].code.empty());
    std::printf("flat: toy_fails unknown, default failed with %s\n", fails.value().lines[0].code.c_str());
    CHECK(fails.value().role == TrackRole::Lead && validateStrategyResponse(fails.value(), reg).ok());
    const Json fj = strategyResponseJson(fails.value());
    CHECK(fj["verdict"].asString() == "unknown" && fj["lines"].size() == 1 && !fj["lines"].asArray()[0]["code"].asString().empty());
    // An unknown strategy is refused with the preview's error.
    CHECK(!strategyResponse("no_such_strategy", ctx, 8, reg).ok());
    std::printf("flat: toy_flat flat (4 lines unchanged), toy_flat_independent flat (seed by_design), toy_flat_single flat\n");
    return 0;
}

int responsive() {
    auto r = strategyResponse("contour_arch", catalogFixtureContext());
    CHECK(r.ok());
    std::string changed;
    for (const auto& l : r.value().lines)
        if (l.name != "seed" && l.outcome == "changed") changed += (changed.empty() ? "" : ", ") + l.name;
    std::printf("responsive: contour_arch %s; settings changed: %s\n", r.value().verdict.c_str(), changed.c_str());
    CHECK(r.value().verdict == "responsive");
    CHECK(!changed.empty());
    const auto info = GeneratorRegistry::builtin().info("contour_arch");
    CHECK(info.ok() && r.value().lines.size() == info.value().params.size() + 1);  // one line per setting and the seed
    CHECK(validateStrategyResponse(r.value()).ok());
    return 0;
}

int planted() {
    const GeneratorRegistry reg = withFlat();
    const Context ctx = catalogFixtureContext();
    auto flatR = strategyResponse("toy_flat", ctx, 8, reg);
    auto respR = strategyResponse("contour_arch", ctx, 8, reg);
    CHECK(flatR.ok() && respR.ok() && respR.value().verdict == "responsive");
    int rejected = 0;
    StrategyResponse a = flatR.value();  // (1) a flat strategy called responsive
    a.verdict = "responsive";
    a.lines[0].outcome = "changed";
    if (!validateStrategyResponse(a, reg).ok()) ++rejected;
    StrategyResponse b = respR.value();  // (2) a responsive strategy called flat
    b.verdict = "flat";
    for (auto& l : b.lines) if (l.outcome == "changed") l.outcome = "unchanged";
    if (!validateStrategyResponse(b, reg).ok()) ++rejected;
    StrategyResponse c = flatR.value();  // (3) one setting line dropped
    c.lines.erase(c.lines.begin());
    if (!validateStrategyResponse(c, reg).ok()) ++rejected;
    StrategyResponse d = flatR.value();  // (4) one invented setting line added after the measured ones
    d.lines.push_back(d.lines.back());
    d.lines.back().name = "invented";
    if (!validateStrategyResponse(d, reg).ok()) ++rejected;
    CHECK(rejected == 4);
    std::printf("strategy_response_check: OK planted (%d rejected)\n", rejected);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(strategy_response_check, int argc, char** argv) {
    std::string done;
    for (int i = 1; i < argc; ++i) {
        const std::string mode = argv[i];
        const int rc = mode == "flat" ? flat() : mode == "responsive" ? responsive() : mode == "planted" ? planted() : 2;
        if (rc) return rc;
        if (mode != "planted") done += " " + mode;
    }
    if (!done.empty()) std::printf("strategy_response_check: OK%s\n", done.c_str());
    return argc > 1 ? 0 : 2;
}
