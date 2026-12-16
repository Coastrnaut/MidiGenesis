// MG-1550 / MG-1493: drum rules 2 (opt-in `rules` parameter of every drums_* engine; rules 1 stays the default, so
// every stored song keeps its notes). Specs: specs/1550-mg-1550-*, specs/1493-mg-1493-*.
// Two parts (argument), one per ledger test:
//   collision (backlog.cap_0186.ac01_techno_hihat_no_collision, MG-1550):
//     1. every drums_* engine declares `rules` [1, 2], default 1, integer, opt-in;
//     2. rules 1 is what it was: four_on_floor (the techno strategy) at energy 0.7 still has the collision;
//     3. through the registry, drums_four_on_floor with rules 2 at energy 0.7 and 0.9: no closed and open hat on the
//        same tick, open hats still present;
//     4. rules 2, every style, energies 0.05..1: no step has both hats;
//     5. rules 2 at energy >= 0.5 (no ghost notes): the onsets are rules 1's minus the closed hats under open hats;
//     5b. rules 1.5 is refused (registry.param_integer), never played as 2.
//   density (backlog.cap_0161.ac02_drum_density_below_half_energy, MG-1493):
//     6. rules 2, every style, no ghost notes, no fill: hits at energy 0 < 0.25 < 0.5, and never more at a lower
//        energy across 0, 0.1, 0.25, 0.3, 0.45, 0.5; rules 1 plays the same onsets at 0, 0.25 and 0.5 (the defect);
//     7. rules 2 under 0.2 has no ghost notes even with ghostNotes 1.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: drum_rules_check [part].
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/math.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

std::vector<Note> drums(const Context& ctx, const std::string& style, double energy, int rules, double ghost, bool fill) {
    DrumSpec s;
    s.style = style;
    s.startBar = 0;
    s.bars = 4;
    s.energy = energy;
    s.rules = rules;
    s.ghostNotes = ghost;
    s.fillAtEnd = fill;
    RandomStream rng(7);
    auto r = generateDrums(s, ctx, rng);
    return r ? r.value() : std::vector<Note>{};
}

std::multiset<std::pair<Tick, int>> onsets(const std::vector<Note>& v) {
    std::multiset<std::pair<Tick, int>> out;
    for (const auto& n : v) out.insert({n.start, n.pitch});
    return out;
}

bool bothHats(const std::vector<Note>& v) {
    std::map<Tick, int> seen;  // bit 1 closed, bit 2 open
    for (const auto& n : v) {
        if (n.pitch == gm::ClosedHat) seen[n.start] |= 1;
        if (n.pitch == gm::OpenHat) seen[n.start] |= 2;
    }
    return std::any_of(seen.begin(), seen.end(), [](const auto& kv) { return kv.second == 3; });
}

int partCollision() {
    Context ctx = catalogFixtureContext();
    for (const auto& style : drumStyles()) {
        auto info = GeneratorRegistry::builtin().info("drums_" + style);
        CHECK(info.ok());
        const auto& ps = info.value().params;
        auto it = std::find_if(ps.begin(), ps.end(), [](const ParamSpec& p) { return p.name == "rules"; });
        CHECK(it != ps.end());
        CHECK(it->min == 1.0 && it->max == 2.0 && it->def == 1.0 && it->integer && it->optIn);
    }
    CHECK(bothHats(drums(ctx, "four_on_floor", 0.7, 1, 0.2, true)));
    for (double e : {0.7, 0.9}) {
        StrategyInput in;
        in.ctx = ctx;
        in.role = TrackRole::Drums;
        in.startBar = 0;
        in.bars = 8;
        in.params["energy"] = e;
        in.params["rules"] = 2.0;
        auto r = GeneratorRegistry::builtin().run("drums_four_on_floor", in, RandomStream(5));
        CHECK(r.ok());
        CHECK(!bothHats(r.value()));
        CHECK(std::any_of(r.value().begin(), r.value().end(), [](const Note& n) { return n.pitch == gm::OpenHat; }));
    }
    {  // lead 22:57: a fractional value is refused, never played as 2
        StrategyInput in;
        in.ctx = ctx;
        in.role = TrackRole::Drums;
        in.bars = 2;
        in.params["rules"] = 1.5;
        auto r = GeneratorRegistry::builtin().run("drums_four_on_floor", in, RandomStream(5));
        CHECK(!r.ok() && r.error().code == "registry.param_integer");
    }
    for (const auto& style : drumStyles())
        for (double e : {0.05, 0.15, 0.3, 0.45, 0.55, 0.7, 0.85, 1.0}) {
            if (bothHats(drums(ctx, style, e, 2, 0.2, true))) std::fprintf(stderr, "%s at %.2f: closed and open hat together\n", style.c_str(), e);
            CHECK(!bothHats(drums(ctx, style, e, 2, 0.2, true)));
        }
    for (const auto& style : drumStyles())
        for (double e : {0.5, 0.7, 0.9}) {
            const auto one = drums(ctx, style, e, 1, 0.0, true);
            const auto two = drums(ctx, style, e, 2, 0.0, true);
            std::set<Tick> openAt;
            for (const auto& n : one)
                if (n.pitch == gm::OpenHat) openAt.insert(n.start);
            auto want = onsets(one);
            for (auto it = want.begin(); it != want.end();)
                it = it->second == gm::ClosedHat && openAt.count(it->first) ? want.erase(it) : std::next(it);
            CHECK(onsets(two) == want);
        }
    return 0;
}

int partDensity() {
    Context ctx = catalogFixtureContext();
    for (const auto& style : drumStyles()) {
        std::vector<std::size_t> n;
        for (double e : {0.0, 0.1, 0.25, 0.3, 0.45, 0.5}) n.push_back(drums(ctx, style, e, 2, 0.0, false).size());
        bool ok = n[0] < n[2] && n[2] < n[5];
        for (std::size_t i = 1; i < n.size(); ++i) ok = ok && n[i - 1] <= n[i];
        if (!ok) std::fprintf(stderr, "%s: %zu %zu %zu %zu %zu %zu\n", style.c_str(), n[0], n[1], n[2], n[3], n[4], n[5]);
        CHECK(ok);
        CHECK(onsets(drums(ctx, style, 0.0, 1, 0.0, false)) == onsets(drums(ctx, style, 0.25, 1, 0.0, false)));
        CHECK(onsets(drums(ctx, style, 0.25, 1, 0.0, false)) == onsets(drums(ctx, style, 0.5, 1, 0.0, false)));
        const auto v = drums(ctx, style, 0.1, 2, 1.0, false);
        CHECK(std::none_of(v.begin(), v.end(), [](const Note& x) { return x.pitch == gm::Snare && x.velocity < 50; }));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(drum_rules_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "collision") && partCollision() != 0) return 1;
    if ((which.empty() || which == "density") && partDensity() != 0) return 1;
    std::printf("drum_rules_check: OK\n");
    return 0;
}
