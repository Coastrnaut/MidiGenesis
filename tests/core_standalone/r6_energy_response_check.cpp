// MG-653 (R6-015) Qt-free check core.r6_energy_response: every catalogue drum engine responds to `energy` over the
// whole range (no dead zone on the grid 0.0, 0.1, ..., 1.0; 0.1 and 0.4 differ; louder with more energy), the default
// energy 0.7 keeps its pinned pre-feature fingerprint, the engines are version 2 with a described velocity response,
// and the opt-in `velocity` parameter scales loudness only. Catalogue fixture song, 4 bars, register 35..81, seed 7.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"

namespace {
using namespace mg;
using gen::GeneratorRegistry;
using gen::StrategyInput;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}

const char* const kStyles[] = {"four_on_floor", "breakbeat", "half_time", "rock", "broken_beat", "ambient_pulse"};

// Default-energy fingerprints recorded from the build before MG-653 (T001); the default output must not change.
const std::map<std::string, std::string>& pinnedDefaults() {
    static const std::map<std::string, std::string> m = {
        {"drums_four_on_floor", "PIN"}, {"drums_breakbeat", "PIN"}, {"drums_half_time", "PIN"},
        {"drums_rock", "PIN"},          {"drums_broken_beat", "PIN"}, {"drums_ambient_pulse", "PIN"},
    };
    return m;
}

StrategyInput input(std::map<std::string, double> params) {
    StrategyInput in;
    in.ctx = gen::catalogFixtureContext();
    in.role = TrackRole::Drums;
    in.startBar = 0;
    in.bars = 4;
    in.low = 35;
    in.high = 81;
    in.params = std::move(params);
    return in;
}

struct Run { bool ok = false; std::string code; std::vector<Note> notes; };
Run run(const std::string& id, std::map<std::string, double> params) {
    Run r;
    auto out = GeneratorRegistry::builtin().run(id, input(std::move(params)), RandomStream(7));
    r.ok = out.ok();
    if (r.ok) r.notes = out.value();
    else r.code = out.error().code;
    return r;
}
double meanVelocity(const std::vector<Note>& v) {
    if (v.empty()) return 0.0;
    double s = 0.0;
    for (const auto& n : v) s += n.velocity;
    return s / static_cast<double>(v.size());
}
std::vector<std::pair<Tick, int>> onsetsAndKeys(const std::vector<Note>& v) {
    std::vector<std::pair<Tick, int>> o;
    for (const auto& n : v) o.push_back({n.start, n.pitch});
    return o;
}
}  // namespace

MG_TEST_MAIN(r6_energy_response_check) {
    int pairs = 0, distinctPairs = 0;
    for (const char* style : kStyles) {
        const std::string id = std::string("drums_") + style;
        // US1-AS1/AS2/AS3: grid sweep
        std::vector<std::string> fps;
        std::vector<double> means;
        for (int k = 0; k <= 10; ++k) {
            Run r = run(id, {{"energy", k / 10.0}});
            check(r.ok && !r.notes.empty(), id + " energy run " + std::to_string(k));
            fps.push_back(gen::catalogFingerprint(r.notes));
            means.push_back(meanVelocity(r.notes));
            for (const auto& n : r.notes) check(n.velocity >= 1 && n.velocity <= 127, id + " velocity range");
        }
        for (int k = 0; k < 10; ++k) {
            ++pairs;
            const bool differ = fps[static_cast<std::size_t>(k)] != fps[static_cast<std::size_t>(k) + 1];
            distinctPairs += differ ? 1 : 0;
            check(differ, id + " dead zone between energy " + std::to_string(k) + "/10 and " + std::to_string(k + 1) + "/10");
            check(means[static_cast<std::size_t>(k) + 1] >= means[static_cast<std::size_t>(k)], id + " mean velocity falls at " + std::to_string(k + 1) + "/10");
        }
        check(fps[1] != fps[4], id + " energy 0.1 and 0.4 identical");
        check(means[10] > means[0], id + " energy 1.0 not louder than 0.0");
        std::printf("%s: mean velocity %.2f at 0.0, %.2f at 0.7, %.2f at 1.0\n", id.c_str(), means[0], means[7], means[10]);
        // US1-AS4: default unchanged (pinned) and equal to explicit 0.7
        Run def = run(id, {});
        check(def.ok, id + " default run");
        const std::string fpDef = gen::catalogFingerprint(def.notes);
        std::printf("%s default fingerprint %s\n", id.c_str(), fpDef.c_str());
        check(fpDef == pinnedDefaults().at(id), id + " default fingerprint changed");
        check(fpDef == fps[7], id + " explicit energy 0.7 differs from the default");
        // US1-AS5: version and description
        auto info = GeneratorRegistry::builtin().info(id);
        check(info.ok() && info.value().version == 2, id + " version is not 2");
        bool described = false, velocityOptIn = false, velocityDeclared = false;
        if (info.ok())
            for (const auto& p : info.value().params) {
                if (p.name == "energy") described = p.description.find("scales hit velocities continuously") != std::string::npos;
                if (p.name == "velocity") {
                    velocityDeclared = p.min == 0.25 && p.max == 1.5 && p.def == 1.0 && !p.integer;
                    velocityOptIn = p.optIn;
                }
            }
        check(described, id + " energy description lacks the velocity response");
        // US2: velocity parameter
        check(velocityDeclared, id + " velocity parameter not declared 0.25..1.5 default 1");
        check(velocityOptIn, id + " velocity parameter is not opt-in");
        Run soft = run(id, {{"velocity", 0.5}}), loud = run(id, {{"velocity", 1.5}}), one = run(id, {{"velocity", 1.0}});
        check(soft.ok && loud.ok && one.ok, id + " velocity runs");
        check(onsetsAndKeys(soft.notes) == onsetsAndKeys(loud.notes), id + " velocity changed onsets or keys");
        check(meanVelocity(loud.notes) > meanVelocity(soft.notes), id + " velocity 1.5 not louder than 0.5");
        check(gen::catalogFingerprint(one.notes) == fpDef, id + " velocity 1.0 differs from absent");
        Run bad = run(id, {{"velocity", 3.0}});
        check(!bad.ok && bad.code == "registry.param_range", id + " velocity 3.0 not refused with registry.param_range");
    }
    std::printf("energy grid: %d of %d adjacent pairs differ\n", distinctPairs, pairs);
    check(pairs == 60 && distinctPairs == 60, "60 of 60 adjacent pairs must differ");
    if (failures) {
        std::printf("r6_energy_response_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_energy_response_check: OK\n");
    return 0;
}
