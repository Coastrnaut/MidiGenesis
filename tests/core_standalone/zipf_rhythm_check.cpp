// MG-3787 backlog.cap_0504.ac03_zipf_melody_rhythm_choice: the Zipf melody engine has a rhythm choice, and different
// choices give different onset-interval histograms (contract specs/3787-mg-3787-zipf-melody-rhythm-choice/contracts/
// rhythm-choice.md). On the catalogue fixture input and seed:
//   1. the parameter is listed: rhythm, 0..2, default 0, whole number, opt-in;
//   2. no setting and rhythm 0 give the same notes, every onset interval 240 ticks;
//   3. the three choices give three pairwise different onset-interval histograms;
//   4. rhythm 2 alternates one beat and half a beat; rhythm 1 has the eighth most often and at least three values;
//   5. the pitch sequence is the same for every choice (position by position over the shorter render);
//   6. refusals: 3 and -1 (registry.param_range), 0.5 (params.integer from the shared parameter check).
// Usage: zipf_rhythm_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"

using namespace mg;
using namespace mg::gen;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::map<Tick, int> histogram(const std::vector<Note>& v) {
    std::map<Tick, int> h;
    for (std::size_t i = 1; i < v.size(); ++i) ++h[v[i].start - v[i - 1].start];
    return h;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(zipf_rhythm_check) {
    const auto& reg = GeneratorRegistry::builtin();
    auto info = reg.info("zipf_melody");
    check(info.ok(), "zipf_melody is registered");
    if (!info.ok()) return 1;
    const ParamSpec* spec = nullptr;
    for (const auto& p : info.value().params) if (p.name == "rhythm") spec = &p;
    check(spec && spec->min == 0 && spec->max == 2 && spec->def == 0 && spec->integer && spec->optIn, "rhythm 0..2, default 0, whole number, opt-in");
    check(info.value().version == 1, "engine version stays 1");
    if (!spec) return 1;

    const StrategyInput base = catalogFixtureInput(info.value());
    const Tick beat = base.ctx.beatTicks(base.startBar);
    auto render = [&](int rhythm) {
        StrategyInput in = base;
        if (rhythm >= 0) in.params["rhythm"] = rhythm;
        auto r = reg.run("zipf_melody", in, RandomStream(kCatalogFixtureSeed));
        check(r.ok(), "rhythm " + std::to_string(rhythm) + " renders");
        return r.ok() ? r.value() : std::vector<Note>{};
    };
    const auto none = render(-1), r0 = render(0), r1 = render(1), r2 = render(2);
    check(!r0.empty() && !r1.empty() && !r2.empty(), "every choice gives notes");

    check(sameNotes(none, r0), "no setting equals rhythm 0");
    const auto h0 = histogram(r0), h1 = histogram(r1), h2 = histogram(r2);
    check(h0.size() == 1 && h0.begin()->first == 240, "rhythm 0: steady 240-tick eighths");
    check(h0 != h1, "histograms differ: rhythm 0 vs 1");
    check(h0 != h2, "histograms differ: rhythm 0 vs 2");
    check(h1 != h2, "histograms differ: rhythm 1 vs 2");

    bool alternates = r2.size() >= 3;
    for (std::size_t i = 1; i < r2.size(); ++i) alternates = alternates && r2[i].start - r2[i - 1].start == ((i - 1) % 2 == 0 ? beat : beat / 2);
    check(alternates, "rhythm 2 alternates one beat and half a beat");
    Tick most = 0;
    int mostCount = 0;
    for (const auto& [iv, n] : h1) if (n > mostCount) { most = iv; mostCount = n; }
    check(most == beat / 2, "rhythm 1: the eighth is the most frequent interval");
    check(h1.size() >= 3, "rhythm 1: at least three note values (" + std::to_string(h1.size()) + ")");

    for (const auto* v : {&r1, &r2}) {
        const std::size_t n = std::min(r0.size(), v->size());
        bool same = n > 0;
        for (std::size_t i = 0; i < n; ++i) same = same && (*v)[i].pitch == r0[i].pitch;
        check(same, "the pitch sequence does not depend on the rhythm choice");
    }

    for (double bad : {3.0, -1.0}) {
        StrategyInput in = base;
        in.params["rhythm"] = bad;
        auto r = reg.run("zipf_melody", in, RandomStream(kCatalogFixtureSeed));
        check(!r.ok() && r.error().code == "registry.param_range", "rhythm " + std::to_string(bad) + " refused with registry.param_range");
    }
    auto frac = checkStrategyParam(info.value(), "rhythm", 0.5);
    check(!frac.ok() && frac.error().code == "params.integer", "rhythm 0.5 refused as not a whole number");

    if (failures) {
        std::printf("zipf_rhythm_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("zipf_rhythm_check: OK\n");
    return 0;
}
