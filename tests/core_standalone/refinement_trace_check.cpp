// Qt-free refinement trace and rule contract check (MG-2312, extends MG-091; contract
// specs/2312-mg-2312-extends-mg-091-refinement-orchestration/contracts/refinement-trace.md).
// Mode `trace` (backlog.r8_039.ac01): every trace entry against an independent note diff of the bests before and after it
// (recovered by re-running the same seed for fewer generations), the operations against the new best's lineage, the same
// seeded run twice, an empty trace when nothing improves, and a planted delta counted against the first song caught.
// Mode `rules` (backlog.r8_039.ac02): a repairable pitch-ceiling rule and an unrepairable note-count rule; the counts of
// verified, repaired and rejected songs against an independent recount, the final best passing both rules, an always-passing
// rule leaving the run unchanged, and a planted run that ignores the rules caught. Offline; no provider.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iterator>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/evolution/evolution.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace evo = mg::evo;

gen::ComposeRequest request() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = 1;
    return r;
}
// Prefers lead notes near pitch 72 (the MG-091 test landscape).
double landscape(const Composition& c) {
    double s = 0; int n = 0;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Lead)
            for (const auto& x : t.notes) { s += 1.0 - std::min(1.0, std::abs(x.pitch - 72) / 24.0); ++n; }
    return n ? s / n : 0.0;
}
// A rugged deterministic landscape (a hash of every note), so the best changes several times in a short run.
double rugged(const Composition& c) {
    std::uint64_t h = 1469598103934665603ULL;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            for (std::uint64_t v : {static_cast<std::uint64_t>(n.pitch), static_cast<std::uint64_t>(n.start), static_cast<std::uint64_t>(n.duration)}) {
                h ^= v;
                h *= 1099511628211ULL;
            }
    return static_cast<double>(h % 1000003ULL) / 1000003.0;
}
evo::EvolutionConfig config(int generations) {
    evo::EvolutionConfig cfg;
    cfg.population = 12;
    cfg.generations = generations;
    cfg.stagnationLimit = 100;
    cfg.seed = 3;
    return cfg;
}

// Independent diff: every note as (id, track, note) rows, compared by id with sorted vectors.
struct Row { StableId id; std::string track; Note note; };
std::vector<Row> rows(const Composition& c) {
    std::vector<Row> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.push_back({n.id, t.name, n});
    std::sort(out.begin(), out.end(), [](const Row& a, const Row& b) { return a.id < b.id; });
    return out;
}
struct Counts { int added = 0, removed = 0, changed = 0; std::map<std::string, std::tuple<int, int, int>> per; };
Counts diff(const Composition& before, const Composition& after) {
    const auto a = rows(before), b = rows(after);
    Counts c;
    std::size_t i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        if (j == b.size() || (i < a.size() && a[i].id < b[j].id)) { ++c.removed; ++std::get<1>(c.per[a[i].track]); ++i; }
        else if (i == a.size() || b[j].id < a[i].id) { ++c.added; ++std::get<0>(c.per[b[j].track]); ++j; }
        else {
            if (!(a[i].note == b[j].note) || a[i].track != b[j].track) { ++c.changed; ++std::get<2>(c.per[b[j].track]); }
            ++i; ++j;
        }
    }
    return c;
}
bool same(const evo::NoteDelta& d, const Counts& c) {
    if (d.added != c.added || d.removed != c.removed || d.changed != c.changed) return false;
    std::map<std::string, std::tuple<int, int, int>> per;
    for (const auto& t : d.perTrack) per[t.name] = {t.added, t.removed, t.changed};
    for (auto it = per.begin(); it != per.end();)  // tracks with only zero counts carry no information
        it = it->second == std::tuple<int, int, int>{0, 0, 0} ? per.erase(it) : std::next(it);
    return per == c.per;
}

int checkTrace() {
    const int G = 16;
    const auto rep = evo::evolve(request(), config(G), rugged);
    // trace entries are exactly the generations whose best improved
    std::vector<int> improvedAt;
    for (std::size_t g = 1; g < rep.bestPerGeneration.size(); ++g)
        if (rep.bestPerGeneration[g] > rep.bestPerGeneration[g - 1] + 1e-12) improvedAt.push_back(static_cast<int>(g));
    CHECK(!improvedAt.empty());
    CHECK(rep.trace.size() == improvedAt.size());
    std::printf("trace: %zu entries over %d generations\n", rep.trace.size(), rep.generationsRun);
    CHECK(rep.trace.size() >= 2);  // needed by the planted delta below
    const auto first = evo::evolve(request(), config(0), rugged).best;
    bool plantCaught = false;
    for (std::size_t k = 0; k < rep.trace.size(); ++k) {
        const auto& e = rep.trace[k];
        CHECK(e.generation == improvedAt[k]);
        const auto before = evo::evolve(request(), config(e.generation - 1), rugged).best;
        const auto after = evo::evolve(request(), config(e.generation), rugged).best;
        CHECK(e.from == before.id);
        CHECK(e.to == after.id);
        CHECK(e.operations == after.lineage);
        CHECK(e.scoreBefore == before.score);
        CHECK(e.scoreAfter == after.score);
        CHECK(e.scoreAfter > e.scoreBefore);
        CHECK(same(e.delta, diff(before.comp, after.comp)));
        CHECK(e.delta.added + e.delta.removed + e.delta.changed > 0);
        int a = 0, r = 0, c = 0;
        for (const auto& t : e.delta.perTrack) { a += t.added; r += t.removed; c += t.changed; }
        CHECK(a == e.delta.added && r == e.delta.removed && c == e.delta.changed);
        // planted: a trace that counts the delta against the first song instead of the previous best
        if (k > 0 && !same(e.delta, diff(first.comp, after.comp))) plantCaught = true;
    }
    CHECK(plantCaught);
    CHECK(rep.trace.back().to == rep.best.id);
    // the same seeded run twice: same best, scores, stop reason, log and trace ids
    const auto again = evo::evolve(request(), config(G), rugged);
    CHECK(again.best.id == rep.best.id && again.bestPerGeneration == rep.bestPerGeneration);
    CHECK(again.stopReason == rep.stopReason && again.lineageLog == rep.lineageLog);
    CHECK(again.trace.size() == rep.trace.size());
    for (std::size_t k = 0; k < rep.trace.size(); ++k) CHECK(again.trace[k].to == rep.trace[k].to);
    // no improvement: empty trace
    auto flatCfg = config(G);
    flatCfg.stagnationLimit = 3;
    const auto flat = evo::evolve(request(), flatCfg, [](const Composition&) { return 0.5; });
    CHECK(flat.trace.empty() && !flat.improved && flat.stopReason == "stagnation");
    // noteDelta of a song with itself is empty
    const auto self = evo::noteDelta(rep.best.comp, rep.best.comp);
    CHECK(self.added == 0 && self.removed == 0 && self.changed == 0);
    return 0;
}

// Test rules. The ceiling is set from the no-rules best so that run is known to break it.
int maxPitch(const Composition& c) {
    int m = 0;
    for (const auto& t : c.tracks) for (const auto& n : t.notes) m = std::max(m, n.pitch);
    return m;
}
std::size_t noteCount(const Composition& c) {
    std::size_t k = 0;
    for (const auto& t : c.tracks) k += t.notes.size();
    return k;
}
bool underCeiling(const Composition& c, int ceiling) { return maxPitch(c) <= ceiling; }
bool evenCount(const Composition& c) { return noteCount(c) % 2 == 0; }

int checkRules() {
    const int G = 5;
    const auto plain = evo::evolve(request(), config(G), landscape);
    CHECK(plain.verified == 0 && plain.repaired == 0 && plain.rejected == 0 && plain.bestPassesRules);
    const int ceiling = maxPitch(plain.best.comp) - 1;
    // planted: a run that ignores the rules ends on a best that breaks the ceiling
    CHECK(!underCeiling(plain.best.comp, ceiling));

    int checks = 0, repairsPassing = 0;
    evo::RuleContract ceilingRule;
    ceilingRule.id = "pitch-ceiling";
    ceilingRule.statement = "no note above the ceiling";
    ceilingRule.check = [&](const Composition& c) {
        ++checks;
        std::vector<evo::Counterexample> out;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (n.pitch > ceiling)
                    out.push_back({c.timeMap.tickToBar(n.start).bar + 1, t.name, n.id, "pitch " + std::to_string(n.pitch) + " above " + std::to_string(ceiling)});
        return out;
    };
    ceilingRule.repair = [&](Composition& c) {
        bool changed = false;
        for (auto& t : c.tracks)
            for (auto& n : t.notes)
                if (n.pitch > ceiling && !n.locked) { n.pitch -= 12; changed = true; }
        if (changed && underCeiling(c, ceiling) && evenCount(c)) ++repairsPassing;
        return changed;
    };
    evo::RuleContract evenRule;
    evenRule.id = "even-count";
    evenRule.statement = "the song has an even number of notes (test rule, no repair)";
    evenRule.check = [](const Composition& c) {
        std::vector<evo::Counterexample> out;
        if (!evenCount(c)) out.push_back({1, "", 0, "odd note count " + std::to_string(noteCount(c))});
        return out;
    };
    auto cfg = config(G);
    cfg.rules = {ceilingRule, evenRule};
    const auto rep = evo::evolve(request(), cfg, landscape);

    // independent recount
    int children = 0, rejectedLines = 0;
    for (const auto& line : rep.lineageLog) {
        if (line.find(" <- ") != std::string::npos) ++children;
        if (line.find(" rejected: rule ") != std::string::npos) ++rejectedLines;
    }
    CHECK(rep.verified == cfg.population + children);
    CHECK(rep.rejected == rejectedLines);
    CHECK(rep.rejected > 0);
    CHECK(rep.repaired == repairsPassing);
    CHECK(rep.repaired > 0);
    CHECK(checks >= rep.verified);
    // the final best passes both rules (a passing song exists, so no rejected song is best)
    CHECK(rep.bestPassesRules);
    CHECK(underCeiling(rep.best.comp, ceiling) && evenCount(rep.best.comp));
    for (const auto& op : rep.best.lineage) CHECK(op.rfind("rejected by rule", 0) != 0);
    // counterexample wording
    bool worded = false;
    for (const auto& line : rep.lineageLog)
        if (line.find(" rejected: rule even-count: bar 1, track , note 0: odd note count ") != std::string::npos ||
            line.find(" rejected: rule pitch-ceiling: bar ") != std::string::npos) worded = true;
    CHECK(worded);

    // an always-passing rule leaves the run unchanged (no draws added, same scores and log)
    evo::RuleContract pass;
    pass.id = "always";
    pass.statement = "always passes";
    pass.check = [](const Composition&) { return std::vector<evo::Counterexample>{}; };
    auto passCfg = config(G);
    passCfg.rules = {pass};
    const auto passing = evo::evolve(request(), passCfg, landscape);
    CHECK(passing.best.id == plain.best.id && passing.bestPerGeneration == plain.bestPerGeneration);
    CHECK(passing.stopReason == plain.stopReason && passing.lineageLog == plain.lineageLog);
    CHECK(passing.best.lineage == plain.best.lineage);
    CHECK(passing.rejected == 0 && passing.repaired == 0 && passing.verified == static_cast<int>(plain.lineageLog.size()) + cfg.population);

    // every song fails: the report says the best does not pass
    evo::RuleContract never;
    never.id = "never";
    never.statement = "never passes";
    never.check = [](const Composition&) { return std::vector<evo::Counterexample>{{2, "Lead", 7, "always wrong"}}; };
    auto neverCfg = config(2);
    neverCfg.rules = {never};
    const auto failing = evo::evolve(request(), neverCfg, landscape);
    CHECK(!failing.bestPassesRules);
    CHECK(failing.rejected == failing.verified);
    bool exact = false;
    for (const auto& line : failing.lineageLog)
        if (line.find(" rejected: rule never: bar 2, track Lead, note 7: always wrong") != std::string::npos) exact = true;
    CHECK(exact);

    // every song fails and no elite is kept (T009): the run still goes on to its last generation
    auto noEliteCfg = config(3);
    noEliteCfg.rules = {never};
    noEliteCfg.selection.elites = 0;
    const auto noElite = evo::evolve(request(), noEliteCfg, landscape);
    CHECK(!noElite.bestPassesRules);
    CHECK(noElite.generationsRun == 3);
    CHECK(noElite.rejected == noElite.verified && noElite.verified == noEliteCfg.population + 3 * (noEliteCfg.population - 1));  // one parent carries on
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(refinement_trace_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "trace") {
            if (checkTrace()) return 1;
        } else if (mode == "rules") {
            if (checkRules()) return 1;
        } else {
            std::fprintf(stderr, "usage: refinement_trace_check trace|rules\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("refinement_trace_check: OK\n");
    return 0;
}
