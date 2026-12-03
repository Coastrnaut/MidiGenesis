// MG-243 acceptance: five process transformations (additive, subtractive, gradual phase shift, rhythmic permutation,
// register accumulation) with bounded phase cycles. Each strategy's notes must satisfy an exact process rule checked
// here independently (stage structure reconstructed from the notes, phase offsets and their period, lexicographic
// successor permutations computed with the standard library, nested removal sets, layer counts), over seeds and
// metres; each rule fails for the other strategies and for existing process and rhythm strategies. Generic process
// techniques only; cells are seeded and original. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/minimalism_phase.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace mph = mg::gen::mph;
using Row = std::vector<int>;

namespace {

const std::vector<std::string> kIds = {"mp_additive_process", "mp_subtractive_process", "mp_phase_shift",
                                       "mp_rhythmic_permutation", "mp_register_accumulation"};
const std::vector<std::string> kExisting = {"additive_process", "phasing_process", "isorhythm", "rg_additive_grouping",
                                            "motif_rhythm_rotation", "ax_phase_shift"};

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const Row& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
int slotOf(const StrategyInput& in, Tick t) { return static_cast<int>((t - barStart(in, barIndex(in, t))) / halfBeat(in)); }
// Notes grouped by bar, in order.
std::vector<std::vector<Note>> byBar(const StrategyInput& in, const std::vector<Note>& v) {
    std::vector<std::vector<Note>> g(static_cast<std::size_t>(in.bars));
    for (const auto& n : v) {
        int b = barIndex(in, n.start);
        if (b < 0 || b >= in.bars) return {};
        g[static_cast<std::size_t>(b)].push_back(n);
    }
    return g;
}
bool onGrid(const StrategyInput& in, const Note& n) { return (n.start - barStart(in, 0)) % halfBeat(in) == 0; }

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    std::set<std::pair<Tick, int>> seen;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate note";
    }
    return {};
}
// Monophonic one-note-per-half-beat line as scale ranks (empty when not such a line).
Row monoRanks(const StrategyInput& in, const std::vector<Note>& v) {
    auto sp = scaleIn(in);
    Tick h = halfBeat(in);
    int S = perBar(in) * in.bars;
    if (static_cast<int>(v.size()) != S) return {};
    Row r;
    for (int k = 0; k < S; ++k) {
        const Note& n = v[static_cast<std::size_t>(k)];
        if (n.start != barStart(in, 0) + k * h || n.duration != h) return {};
        r.push_back(rankOf(sp, n.pitch));
    }
    return r;
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    // Stages k = 1..L each played twice (cell prefix of length k), then the full cell repeats.
    m["mp_additive_process"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.empty()) return false;
        for (int L : {4, 5, 6}) {
            Row cell;
            for (int k = 1; k <= L; ++k) {
                std::size_t at = static_cast<std::size_t>(k * (k - 1) + k - 1);
                cell.push_back(at < r.size() ? r[at] : -1);
            }
            Row want;
            std::vector<bool> accent;
            for (int k = 1; k <= L; ++k)
                for (int rep = 0; rep < mph::kAdditiveRepeats; ++rep)
                    for (int i = 0; i < k; ++i) { want.push_back(cell[static_cast<std::size_t>(i)]); accent.push_back(i == 0); }
            while (want.size() < r.size())
                for (int i = 0; i < L; ++i) { want.push_back(cell[static_cast<std::size_t>(i)]); accent.push_back(i == 0); }
            bool ok = true;
            for (std::size_t k = 0; k < r.size() && ok; ++k)
                ok = r[k] == want[k] && v[k].velocity == (accent[k] ? 92 : 76);
            if (ok) return true;
        }
        return false;
    };
    // Bar b sounds N - (b mod N) slots of a fixed cell; sets nested within each cycle of N bars, full at its start.
    m["mp_subtractive_process"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto g = byBar(in, v);
        if (g.empty()) return false;
        int N = perBar(in);
        std::map<int, int> cell;
        std::set<int> prev;
        for (int b = 0; b < in.bars; ++b) {
            std::set<int> sounding;
            for (const auto& n : g[static_cast<std::size_t>(b)]) {
                if (!onGrid(in, n) || n.duration != halfBeat(in) || n.velocity != 80) return false;
                int s = slotOf(in, n.start);
                if (!sounding.insert(s).second) return false;
                auto it = cell.find(s);
                if (it == cell.end()) cell[s] = n.pitch;
                else if (it->second != n.pitch) return false;
            }
            if (static_cast<int>(sounding.size()) != N - b % N) return false;
            if (b % N != 0 && !std::includes(prev.begin(), prev.end(), sounding.begin(), sounding.end())) return false;
            prev = sounding;
        }
        return true;
    };
    // Voice A (even ranks) plays the cell every bar; voice B (odd ranks) plays it one rank higher, locked at offset d in
    // even bars and drifting ahead by one slot (N + 1 notes in the bar) in odd bars; d = floor(b / 2) mod N.
    m["mp_phase_shift"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto g = byBar(in, v);
        if (g.empty()) return false;
        auto sp = scaleIn(in);
        int N = perBar(in);
        Tick h = halfBeat(in);
        Row cell;
        for (int b = 0; b < in.bars; ++b) {
            std::vector<Note> A, B;
            for (const auto& n : g[static_cast<std::size_t>(b)]) (rankOf(sp, n.pitch) % 2 == 0 ? A : B).push_back(n);
            if (static_cast<int>(A.size()) != N) return false;
            for (int j = 0; j < N; ++j) {
                const Note& n = A[static_cast<std::size_t>(j)];
                if (n.start != barStart(in, b) + j * h || n.duration != h || n.velocity != 88) return false;
                if (b == 0) cell.push_back(rankOf(sp, n.pitch));
                else if (rankOf(sp, n.pitch) != cell[static_cast<std::size_t>(j)]) return false;
            }
            int d = (b / 2) % N;
            bool drift = b % 2 == 1;
            int cnt = drift ? N + 1 : N;
            if (static_cast<int>(B.size()) != cnt) return false;
            Tick bar = barStart(in, b), len = barStart(in, b + 1) - bar;
            for (int j = 0; j < cnt; ++j) {
                const Note& n = B[static_cast<std::size_t>(j)];
                Tick on = drift ? bar + (j * len) / (N + 1) : bar + j * h;
                Tick next = drift ? (j + 1 < cnt ? bar + ((j + 1) * len) / (N + 1) : bar + len) : on + h;
                if (n.start != on || n.end() != next || n.velocity != 70) return false;
                if (rankOf(sp, n.pitch) != cell[static_cast<std::size_t>((j + d) % N)] + 1) return false;
            }
        }
        return true;
    };
    // Each bar: the same pitch sequence with durations permuted; bar 0 sorted ascending, then the lexicographic
    // successor (wrapping to sorted after the last permutation).
    m["mp_rhythmic_permutation"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto g = byBar(in, v);
        if (g.empty()) return false;
        Tick h = halfBeat(in);
        Row pitches, durs;
        for (int b = 0; b < in.bars; ++b) {
            const auto& bn = g[static_cast<std::size_t>(b)];
            Row p, d;
            Tick t = barStart(in, b);
            for (std::size_t i = 0; i < bn.size(); ++i) {
                const Note& n = bn[i];
                if (n.start != t || n.duration % h != 0 || n.velocity != (i == 0 ? 90 : 74)) return false;
                p.push_back(n.pitch);
                d.push_back(static_cast<int>(n.duration / h));
                t = n.end();
            }
            if (t != barStart(in, b + 1) || p.size() < 2) return false;
            if (b == 0) {
                if (!std::is_sorted(d.begin(), d.end()) || std::set<int>(d.begin(), d.end()).size() < 2) return false;
                pitches = p;
            } else {
                Row want = durs;
                std::next_permutation(want.begin(), want.end());
                if (p != pitches || d != want) return false;
            }
            durs = d;
        }
        return true;
    };
    // At each half beat the sounding ranks are r, r + 2, ..., r + 2 (n_b - 1), n_b = min(1 + b, J + 1); base line fixed.
    m["mp_register_accumulation"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto sp = scaleIn(in);
        int P = static_cast<int>(sp.size()), J = std::min(3, (P - 1) / 2 - 1), N = perBar(in);
        Tick h = halfBeat(in);
        std::map<Tick, Row> at;
        for (const auto& n : v) {
            if (!onGrid(in, n) || n.duration != h) return false;
            at[n.start].push_back(rankOf(sp, n.pitch));
        }
        if (static_cast<int>(at.size()) != N * in.bars) return false;
        Row base;
        for (auto& [t, ranks] : at) {
            std::sort(ranks.begin(), ranks.end());
            int b = barIndex(in, t), j = slotOf(in, t), nb = std::min(1 + b, J + 1);
            if (static_cast<int>(ranks.size()) != nb) return false;
            for (int i = 0; i < nb; ++i) if (ranks[static_cast<std::size_t>(i)] != ranks[0] + 2 * i) return false;
            if (b == 0) base.push_back(ranks[0]);
            else if (ranks[0] != base[static_cast<std::size_t>(j)]) return false;
        }
        for (const auto& n : v) {
            int r = rankOf(sp, n.pitch);
            bool isBase = r == at[n.start].front();
            if (n.velocity != (isBase ? 84 : 66)) return false;
        }
        return true;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_60_72", mkInput(catalogFixtureContext(), 60, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestMinimalismPhase : public QObject {
    Q_OBJECT
private slots:
    void phaseCycleIsBounded();
    void permutationSuccessorMatchesStandardLibrary();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestMinimalismPhase::phaseCycleIsBounded() {
    for (int N : {4, 6, 8, 12}) {
        QCOMPARE(mph::phaseCycleBars(N), 2 * N);
        for (int b = 0; b < 4 * N; ++b) {
            QCOMPARE(mph::phaseOffset(b, N), (b / 2) % N);
            QCOMPARE(mph::phaseOffset(b + mph::phaseCycleBars(N), N), mph::phaseOffset(b, N));  // period 2N bars
        }
        std::set<int> offsets;
        for (int b = 0; b < mph::phaseCycleBars(N); ++b) offsets.insert(mph::phaseOffset(b, N));
        QCOMPARE(static_cast<int>(offsets.size()), N);  // every offset visited once per cycle
    }
    // Convergence T015: a rendered full cycle returns in phase; bar 2N repeats bar 0 exactly (shifted by 2N bars).
    auto props = properties();
    for (auto [num, den] : std::vector<std::pair<int, int>>{{4, 4}, {3, 4}}) {
        StrategyInput in;
        in.ctx = makeContext(2, "minor", num, den, {"i"}, 32);
        in.role = TrackRole::Lead; in.startBar = 0; in.low = 60; in.high = 91;
        int N = 2 * num;
        in.bars = 2 * N + 2;
        auto v = run("mp_phase_shift", in, 4);
        QVERIFY(props.at("mp_phase_shift")(in, v));
        Tick shift = barStart(in, 2 * N) - barStart(in, 0);
        std::vector<std::pair<Tick, int>> first, cycled;
        for (const auto& n : v) {
            int b = barIndex(in, n.start);
            if (b == 0) first.push_back({n.start, n.pitch});
            if (b == 2 * N) cycled.push_back({n.start - shift, n.pitch});
        }
        QVERIFY(!first.empty());
        QCOMPARE(cycled, first);
    }
}

void TestMinimalismPhase::permutationSuccessorMatchesStandardLibrary() {
    Row d = {1, 2, 2, 3};
    std::set<Row> seen;
    Row x = d;
    for (int i = 0; i < 12; ++i) {
        seen.insert(x);
        Row want = x;
        std::next_permutation(want.begin(), want.end());
        x = mph::nextPermutation(x);
        QCOMPARE(x, want);
    }
    QCOMPARE(static_cast<int>(seen.size()), 12);  // 4! / 2! distinct permutations
    QCOMPARE(x, d);                               // the cycle wraps back to the sorted order
    QCOMPARE(mph::permutationCycleLength(d), 12);
    QCOMPARE(mph::permutationCycleLength({1, 2, 3}), 6);
    for (int N : {3, 4, 6, 8, 12})
        for (std::uint64_t s = 1; s <= 20; ++s) {
            RandomStream rng(s);
            auto parts = mph::durationParts(N, rng);
            int sum = 0;
            for (int p : parts) { sum += p; QVERIFY(p >= 1 && p <= 3); }
            QCOMPARE(sum, N);
            QVERIFY(std::is_sorted(parts.begin(), parts.end()));
            QVERIFY(std::count(parts.begin(), parts.end(), 1) >= 1 && std::count(parts.begin(), parts.end(), 2) >= 1);
        }
}

void TestMinimalismPhase::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("minimalism"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestMinimalismPhase::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestMinimalismPhase::propertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                QVERIFY2(props.at(id)(ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestMinimalismPhase::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestMinimalismPhase::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("minimalism.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("minimalism.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("minimalism.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
        QCOMPARE(err(id, mkInput(makeContext(2, "minor", 1, 4, {"i"}))), std::string("minimalism.infeasible"));  // 2 half beats per bar
    }
    RandomStream rng(1);
    auto u = mph::minimalismPhaseStrategy("mp_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "minimalism.unknown_strategy");
}

void TestMinimalismPhase::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(mph::minimalismPhaseStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestMinimalismPhase::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_minimalism_phase, TestMinimalismPhase)
#include "test_minimalism_phase.moc"
