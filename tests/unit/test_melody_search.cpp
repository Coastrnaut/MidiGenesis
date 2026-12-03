// MG-222 acceptance: seven constrained melody search strategies with a feasibility oracle, impossible
// constraints, seed tests, key/meter/range compliance and semantic signature properties. Written before the
// implementation (red phase); the brute-force oracle below is independent of src/generators/melody_search.cpp.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/melody_search.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ms = mg::gen::search;

namespace {

const std::vector<std::string> kIds = {"search_dp_smooth", "search_forward_check", "search_bidirectional_phrase", "search_cadence_target",
                                       "search_exact_endpoint", "search_interval_budget", "search_rhythm_conditioned"};

// ---------------- independent brute-force oracle ----------------
bool pairOk(const ms::MelodyProblem& p, std::size_t i, int a, int b) {
    int d = std::abs(b - a);
    if (d > p.maxLeap) return false;
    if (!p.allowRepeats && d == 0) return false;
    if ((p.cells[i].stepOut || p.cells[i + 1].stepIn) && d > 2) return false;
    return true;
}
void enumerate(const ms::MelodyProblem& p, const std::function<void(const std::vector<int>&)>& visit) {
    std::vector<int> cur;
    std::function<void(std::size_t)> rec = [&](std::size_t i) {
        if (i == p.cells.size()) { visit(cur); return; }
        for (int x : p.cells[i].allowed) {
            if (i > 0 && !pairOk(p, i - 1, cur.back(), x)) continue;
            cur.push_back(x);
            rec(i + 1);
            cur.pop_back();
        }
    };
    rec(0);
}
bool bruteSatisfies(const ms::MelodyProblem& p, const std::vector<int>& v) {
    if (v.size() != p.cells.size()) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (std::find(p.cells[i].allowed.begin(), p.cells[i].allowed.end(), v[i]) == p.cells[i].allowed.end()) return false;
        if (i > 0 && !pairOk(p, i - 1, v[i - 1], v[i])) return false;
    }
    return true;
}
int motion(const std::vector<int>& v, std::size_t from = 0, std::size_t to = SIZE_MAX) {
    int m = 0;
    for (std::size_t i = from + 1; i < std::min(to, v.size()); ++i) m += std::abs(v[i] - v[i - 1]);
    return m;
}
// History rules of the forward-checking solver, checked independently.
bool historyOk(const std::vector<int>& v, const ms::ForwardCheckOptions& o) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        int iv = v[i] - v[i - 1];
        if (std::abs(iv) >= o.leapThreshold) {
            if (i + 1 >= v.size()) return false;
            int nx = v[i + 1] - v[i];
            if (!(std::abs(nx) >= 1 && std::abs(nx) <= 2 && (nx > 0) != (iv > 0))) return false;
        }
        if (i >= static_cast<std::size_t>(o.maxRepeats)) {
            bool all = true;
            for (int k = 1; k <= o.maxRepeats; ++k) all = all && v[i - static_cast<std::size_t>(k) + 1] == v[i - static_cast<std::size_t>(k)];
            if (all) return false;
        }
    }
    return true;
}

ms::MelodyProblem randomProblem(RandomStream& rng) {
    ms::MelodyProblem p;
    int n = rng.range(1, 5);
    for (int i = 0; i < n; ++i) {
        ms::SearchSlot s;
        s.start = i * 480; s.duration = 480;
        for (int x = 60; x <= 67; ++x) if (rng.chance(0.45)) s.allowed.push_back(x);
        s.stepIn = rng.chance(0.2); s.stepOut = rng.chance(0.2);
        p.cells.push_back(s);
    }
    p.maxLeap = rng.range(0, 5);
    p.allowRepeats = rng.chance(0.6);
    return p;
}

// ---------------- signature properties (fixture context) ----------------
bool allStrongChordTones(const StrategyInput& in, const std::vector<Note>& n, bool skipFirst = false, bool skipLast = false) {
    for (std::size_t i = 0; i < n.size(); ++i) {
        if ((skipFirst && i == 0) || (skipLast && i + 1 == n.size())) continue;
        if (strongAt(in, n[i].start) && !chordTone(in, n[i].start, n[i].pitch)) return false;
    }
    return true;
}
std::vector<std::vector<Note>> phrases(const StrategyInput& in, const std::vector<Note>& n, int phraseBars) {
    std::vector<std::vector<Note>> out(static_cast<std::size_t>((in.bars + phraseBars - 1) / phraseBars));
    for (const auto& x : n) out[static_cast<std::size_t>((barOf(in, x.start) - in.startBar) / phraseBars)].push_back(x);
    return out;
}
int degreeOf(const StrategyInput& in, int pitch) {
    auto s = in.ctx.scale();
    int oct = static_cast<int>(std::floor((pitch - in.ctx.key.tonic) / 12.0));
    int d = theory::degreeOf(pitch, in.ctx.key.tonic, s);
    return oct * static_cast<int>(s.intervals.size()) + d;
}
int lowestTonic(const StrategyInput& in) { int p = in.low; while (theory::pc(p) != in.ctx.key.tonic) ++p; return p; }

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> signatures() {
    std::map<std::string, Prop> m;
    m["search_dp_smooth"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto iv = intervals(n);
        double mean = 0; for (int x : iv) { if (x == 0) return false; mean += std::abs(x); }
        mean /= std::max<std::size_t>(1, iv.size());
        return allStrongChordTones(in, n) && mean <= 2.5;
    };
    m["search_forward_check"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        std::vector<int> v; for (auto& x : n) v.push_back(x.pitch);
        ms::ForwardCheckOptions o;
        if (!historyOk(v, o)) return false;
        for (const auto& ph : phrases(in, n, 2)) {
            if (ph.size() < 4) continue;
            bool leap = false;
            for (std::size_t i = 1; i < ph.size(); ++i) leap = leap || std::abs(ph[i].pitch - ph[i - 1].pitch) >= 5;
            if (!leap) return false;
        }
        return true;
    };
    m["search_bidirectional_phrase"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        std::vector<int> ref;
        for (const auto& ph : phrases(in, n, 2)) {
            if (ph.size() < 6) continue;
            std::vector<int> fig = {degreeOf(in, ph[1].pitch) - degreeOf(in, ph[0].pitch), degreeOf(in, ph[2].pitch) - degreeOf(in, ph[1].pitch)};
            if (ref.empty()) ref = fig; else if (fig != ref) return false;
            int last = ph.back().pitch, pen = ph[ph.size() - 2].pitch;
            if (theory::pc(last) != in.ctx.key.tonic || std::abs(last - pen) < 1 || std::abs(last - pen) > 2) return false;
        }
        return !ref.empty();
    };
    m["search_cadence_target"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto ph = phrases(in, n, 2);
        int dom = theory::pc(in.ctx.key.tonic + in.ctx.scale().intervals[4]);
        for (std::size_t k = 0; k < ph.size(); ++k) {
            if (ph[k].empty()) return false;
            const Note& c = ph[k].back();
            bool final = k + 1 == ph.size();
            int want = (final || k % 2 == 1) ? in.ctx.key.tonic : dom;
            if (theory::pc(c.pitch) != want) return false;
            if (c.duration <= in.ctx.beatTicks()) return false;
        }
        return true;
    };
    m["search_exact_endpoint"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        int start = lowestTonic(in);
        int end = theory::degreeToPitch(7, start, in.ctx.scale());
        return n.front().pitch == start && n.back().pitch == end;
    };
    m["search_interval_budget"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        for (const auto& ph : phrases(in, n, 2)) {
            if (ph.size() < 2) continue;
            int hi = static_cast<int>(std::floor(3.0 * double(ph.size() - 1))), lo = hi / 2;
            std::vector<int> v; for (auto& x : ph) v.push_back(x.pitch);
            int mv = motion(v);
            if (mv < lo || mv > hi) return false;
        }
        return true;
    };
    m["search_rhythm_conditioned"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        std::set<Tick> durs;
        Tick beat = in.ctx.beatTicks();
        for (std::size_t i = 0; i < n.size(); ++i) {
            durs.insert(n[i].duration);
            if (n[i].duration < beat) {
                if (i > 0 && std::abs(n[i].pitch - n[i - 1].pitch) > 2) return false;
                if (i + 1 < n.size() && std::abs(n[i + 1].pitch - n[i].pitch) > 2) return false;
            } else if (strongAt(in, n[i].start) && i + 1 < n.size() && !chordTone(in, n[i].start, n[i].pitch)) {
                return false;
            }
        }
        return durs.size() >= 3;
    };
    return m;
}

}  // namespace

class TestMelodySearch : public QObject {
    Q_OBJECT
private slots:
    void oracleAgreesWithBruteForce() {
        RandomStream rng(222);
        int problems = 0, feasibleCount = 0;
        for (int k = 0; k < 400; ++k) {
            auto p = randomProblem(rng);
            long double count = 0; int best = INT_MAX;
            enumerate(p, [&](const std::vector<int>& v) { ++count; best = std::min(best, motion(v)); });
            bool exists = count > 0;
            QCOMPARE(ms::feasible(p), exists);
            QCOMPARE(double(ms::countSolutions(p)), double(count));
            RandomStream r2(static_cast<std::uint64_t>(k));
            auto mc = ms::solveMinCost(p, r2, 0.0);
            auto uni = ms::sampleUniform(p, r2);
            auto beam = ms::solveBeam(p, 4, r2);
            auto bi = ms::solveBidirectional(p, r2);
            QCOMPARE(mc.ok(), exists); QCOMPARE(uni.ok(), exists); QCOMPARE(beam.ok(), exists); QCOMPARE(bi.ok(), exists);
            if (exists) {
                ++feasibleCount;
                QVERIFY(bruteSatisfies(p, mc.value()) && ms::satisfies(p, mc.value()));
                QCOMPARE(motion(mc.value()), best);  // DP is optimal
                QVERIFY(bruteSatisfies(p, uni.value()));
                QVERIFY(bruteSatisfies(p, beam.value()));
                QVERIFY(bruteSatisfies(p, bi.value()));
            } else {
                QCOMPARE(mc.error().code, std::string("search.infeasible"));
            }
            // forward checking with history rules
            ms::ForwardCheckOptions o; o.leapThreshold = 3; o.maxRepeats = 1;
            bool histExists = false;
            enumerate(p, [&](const std::vector<int>& v) { histExists = histExists || historyOk(v, o); });
            auto fc = ms::solveForwardChecking(p, o, r2);
            QCOMPARE(fc.ok(), histExists);
            if (fc.ok()) QVERIFY(bruteSatisfies(p, fc.value()) && historyOk(fc.value(), o));
            // interval budget
            int lo = rng.range(0, 3), hi = lo + rng.range(0, 4);
            bool budgetExists = false;
            enumerate(p, [&](const std::vector<int>& v) { int m = motion(v); budgetExists = budgetExists || (m >= lo && m <= hi); });
            auto ib = ms::solveIntervalBudget(p, {0}, lo, hi, r2);
            QCOMPARE(ib.ok(), budgetExists);
            if (ib.ok()) { QVERIFY(bruteSatisfies(p, ib.value())); QVERIFY(motion(ib.value()) >= lo && motion(ib.value()) <= hi); }
            ++problems;
        }
        QVERIFY(problems >= 200);
        QVERIFY2(feasibleCount >= 60 && problems - feasibleCount >= 40, std::to_string(feasibleCount).c_str());  // family mixes both outcomes
    }

    void uniformSampling() {
        ms::MelodyProblem p;
        for (int i = 0; i < 4; ++i) p.cells.push_back({i * 480, 480, {60, 62, 64}, false, false, 80});
        p.maxLeap = 2;
        std::map<std::vector<int>, int> freq;
        long double total = 0;
        enumerate(p, [&](const std::vector<int>& v) { freq[v] = 0; ++total; });
        QCOMPARE(double(ms::countSolutions(p)), double(total));
        const int samples = 2000;
        for (int s = 0; s < samples; ++s) {
            RandomStream r(static_cast<std::uint64_t>(s) * 7919u + 1u);
            auto v = ms::sampleUniform(p, r);
            QVERIFY(v.ok());
            QVERIFY(freq.count(v.value()));
            freq[v.value()]++;
        }
        double mean = samples / double(total);
        for (auto& [v, c] : freq) QVERIFY2(c > 0.5 * mean && c < 1.5 * mean, std::to_string(c).c_str());
    }

    void impossibleConstraintsFailExplicitly() {
        ms::MelodyProblem empty;
        RandomStream r(1);
        QCOMPARE(ms::solveMinCost(empty, r).error().code, std::string("search.invalid"));
        ms::MelodyProblem neg; neg.cells.push_back({0, 480, {60}, false, false, 80}); neg.maxLeap = -1;
        QCOMPARE(ms::sampleUniform(neg, r).error().code, std::string("search.invalid"));
        ms::MelodyProblem zeroDur; zeroDur.cells.push_back({0, 0, {60}, false, false, 80});
        QCOMPARE(ms::solveBeam(zeroDur, 8, r).error().code, std::string("search.invalid"));
        ms::MelodyProblem noPitch; noPitch.cells.push_back({0, 480, {}, false, false, 80});
        QVERIFY(!ms::feasible(noPitch));
        QCOMPARE(ms::solveMinCost(noPitch, r).error().code, std::string("search.infeasible"));
        ms::MelodyProblem leap; leap.cells = {{0, 480, {60}, false, false, 80}, {480, 480, {67}, false, false, 80}}; leap.maxLeap = 5;
        QVERIFY(!ms::feasible(leap));
        QCOMPARE(ms::solveBidirectional(leap, r).error().code, std::string("search.infeasible"));
        QCOMPARE(ms::solveForwardChecking(leap, {}, r).error().code, std::string("search.infeasible"));
        ms::MelodyProblem budget; budget.cells = {{0, 480, {60}, false, false, 80}, {480, 480, {64}, false, false, 80}}; budget.maxLeap = 7;
        QCOMPARE(ms::solveIntervalBudget(budget, {0}, 0, 3, r).error().code, std::string("search.infeasible"));
        // backtracking budget: a long line whose only solutions need deep backtracking from a dead end
        ms::MelodyProblem deep;
        for (int i = 0; i < 14; ++i) deep.cells.push_back({i * 240, 240, {60, 61, 62, 63, 64, 65, 66, 67}, false, false, 80});
        deep.cells.back().allowed = {60};
        deep.maxLeap = 7;
        ms::ForwardCheckOptions tight; tight.nodeBudget = 3; tight.leapThreshold = 1; tight.maxRepeats = 1;
        auto fc = ms::solveForwardChecking(deep, tight, r);
        QVERIFY(!fc.ok());
        QCOMPARE(fc.error().code, std::string("search.budget_exhausted"));
        // strategy level: a register holding no tonic cannot end on the tonic
        StrategyInput in; in.ctx = catalogFixtureContext(); in.low = 60; in.high = 61; in.bars = 4;
        for (const auto& id : kIds) {
            auto res = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
            QVERIFY2(!res.ok(), id.c_str());
            QVERIFY2(res.error().code == "search.infeasible", (id + ": " + res.error().code).c_str());
        }
    }

    void sevenStrategiesRegisteredWithContracts() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& id : kIds) {
            auto info = reg.info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().version, 1);
            QCOMPARE(info.value().category, std::string("search"));
            QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
            QVERIFY(info.value().description.size() >= 40);
            QVERIFY(!info.value().roles.empty() && info.value().roles.front() == TrackRole::Lead);
        }
    }

    void rulesHoldAcrossSeedsKeysMetersAndRanges() {
        for (const auto& ni : standardInputs()) {
            for (const auto& id : kIds) {
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto n = run(id, ni.in, seed);
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    QVERIFY2(!n.empty(), tag.c_str());
                    auto bad = basicViolations(ni.in, n);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    for (int iv : intervals(n)) QVERIFY2(std::abs(iv) <= 12, tag.c_str());
                    QVERIFY2(theory::pc(n.back().pitch) == ni.in.ctx.key.tonic, (tag + ": does not end on tonic").c_str());
                    if (id == "search_dp_smooth" || id == "search_forward_check" || id == "search_interval_budget")
                        QVERIFY2(allStrongChordTones(ni.in, n), (tag + ": strong-beat non-chord tone").c_str());
                    if (id == "search_exact_endpoint") QVERIFY2(allStrongChordTones(ni.in, n, true, true), tag.c_str());
                    // determinism
                    QCOMPARE(run(id, ni.in, seed), n);
                }
            }
        }
    }

    void signaturePropertiesAreSemanticallyDistinct() {
        auto props = signatures();
        auto in = standardInputs().front().in;
        for (const auto& id : kIds) {
            const auto& prop = props.at(id);
            for (std::uint64_t seed = 1; seed <= 5; ++seed) QVERIFY2(prop(in, run(id, in, seed)), (id + " signature fails, seed " + std::to_string(seed)).c_str());
            int beamViolations = 0;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) beamViolations += prop(in, run("beam_search_melody", in, seed)) ? 0 : 1;
            QVERIFY2(beamViolations >= 1, (id + " signature also holds for beam_search_melody").c_str());
            // and each signature distinguishes the strategy from at least four of the other six new strategies
            int othersFailing = 0;
            for (const auto& other : kIds) {
                if (other == id) continue;
                bool anyFail = false;
                for (std::uint64_t seed = 1; seed <= 5 && !anyFail; ++seed) anyFail = !prop(in, run(other, in, seed));
                othersFailing += anyFail ? 1 : 0;
            }
            QVERIFY2(othersFailing >= 4, (id + " signature not distinctive: " + std::to_string(othersFailing)).c_str());
        }
    }

    void seedsProduceVariety() {
        auto in = standardInputs().front().in;
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) fps.insert(catalogFingerprint(run(id, in, seed)));
            QVERIFY2(fps.size() >= 4, (id + ": " + std::to_string(fps.size())).c_str());
        }
    }

    void boundedTime() {
        auto in = standardInputs().front().in;
        for (const auto& id : kIds) {
            QElapsedTimer t; t.start();
            auto n = run(id, in, 9);
            QVERIFY(!n.empty());
            QVERIFY2(t.elapsed() < 1000, (id + " took " + std::to_string(t.elapsed()) + " ms").c_str());
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_melody_search, TestMelodySearch)
#include "test_melody_search.moc"
