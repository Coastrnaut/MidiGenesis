// MG-225 acceptance: an explainable expectancy score with hand-computed references and invariants, five
// expectancy-driven variants with signature properties, a signature matrix against each other and existing
// melody strategies, error paths and baseline preservation. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/melodic_expectation.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ex = mg::gen::expect;

namespace {

const std::vector<std::string> kIds = {"expect_implication_realization", "expect_leap_compensation", "expect_phrase_arch",
                                       "expect_controlled_surprise", "expect_repetition_avoidance"};

std::vector<int> pitchesOf(const std::vector<Note>& n) { std::vector<int> v; for (auto& x : n) v.push_back(x.pitch); return v; }
std::vector<std::vector<std::size_t>> phraseIndices(const StrategyInput& in, const std::vector<Note>& n) {
    std::vector<std::vector<std::size_t>> out(static_cast<std::size_t>((in.bars + 1) / 2));
    for (std::size_t i = 0; i < n.size(); ++i) out[static_cast<std::size_t>((barOf(in, n[i].start) - in.startBar) / 2)].push_back(i);
    return out;
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> signatures() {
    std::map<std::string, Prop> m;
    m["expect_implication_realization"] = [](const StrategyInput&, const std::vector<Note>& n) {
        auto e = ex::lineExpectancy(pitchesOf(n));
        double sum = 0; int cnt = 0;
        for (std::size_t i = 1; i + 2 < e.size(); ++i) { if (e[i] < ex::kRealizationThreshold) return false; sum += e[i]; ++cnt; }
        return cnt > 0 && sum / cnt >= ex::kRealizationMean;
    };
    m["expect_leap_compensation"] = [](const StrategyInput&, const std::vector<Note>& n) {
        auto p = pitchesOf(n);
        int leaps = 0;
        for (std::size_t i = 1; i < p.size(); ++i) {
            int L = p[i] - p[i - 1];
            if (std::abs(L) < 5) continue;
            ++leaps;
            int recovered = 0;
            for (std::size_t j = i + 1; j < p.size() && j <= i + 3; ++j) {
                int iv = p[j] - p[j - 1];
                if (iv == 0 || (iv > 0) == (L > 0)) break;
                recovered += std::abs(iv);
            }
            if (2 * recovered < std::abs(L)) return false;
        }
        return leaps >= 2;
    };
    m["expect_phrase_arch"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        for (const auto& ph : phraseIndices(in, n)) {
            if (ph.size() < 4) continue;
            int mx = -1; std::size_t at = 0; int count = 0;
            for (std::size_t k = 0; k < ph.size(); ++k) {
                int p = n[ph[k]].pitch;
                if (p > mx) { mx = p; at = k; count = 1; } else if (p == mx) ++count;
            }
            double pos = double(at) / double(ph.size() - 1);
            if (count != 1 || pos < 0.3 || pos > 0.9 || n[ph.front()].pitch >= mx || n[ph.back()].pitch >= mx) return false;
        }
        return true;
    };
    m["expect_controlled_surprise"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto e = ex::lineExpectancy(pitchesOf(n));
        for (const auto& ph : phraseIndices(in, n)) {
            if (ph.size() < 6) continue;
            int low = 0;
            for (auto i : ph) if (i >= 1 && i + 2 < n.size() && e[i] < ex::kSurpriseThreshold) ++low;
            if (low != 1) return false;
        }
        return true;
    };
    m["expect_repetition_avoidance"] = [](const StrategyInput&, const std::vector<Note>& n) {
        auto p = pitchesOf(n);
        std::size_t limit = p.size() >= 2 ? p.size() - 2 : 0;  // the tonic close is exempt
        for (std::size_t i = 1; i < limit; ++i)
            for (std::size_t k = 1; k <= 3 && k <= i; ++k) if (p[i] == p[i - k]) return false;
        std::vector<std::tuple<int, int, int>> tri;
        for (std::size_t i = 3; i < limit; ++i) tri.emplace_back(p[i - 2] - p[i - 3], p[i - 1] - p[i - 2], p[i] - p[i - 1]);
        for (std::size_t a = 0; a < tri.size(); ++a)
            for (std::size_t b = a + 1; b < tri.size() && b < a + 32; ++b) if (tri[a] == tri[b]) return false;
        return true;
    };
    return m;
}

}  // namespace

class TestMelodicExpectation : public QObject {
    Q_OBJECT
private slots:
    void referenceScores() {
        auto near = [](double a, double b) { return std::abs(a - b) < 1e-9; };
        QVERIFY(near(ex::expectancy(60, 62, 64), 0.4 * (10.0 / 12.0) + 0.25 + 0.2));
        QVERIFY(near(ex::expectancy(60, 62, 71), 0.4 * 0.25 + 0.25));
        QVERIFY(near(ex::expectancy(60, 67, 65), 0.4 * (10.0 / 12.0) + 0.25 + 0.2));  // large leap, reversing step
        QVERIFY(near(ex::expectancy(60, 67, 71), 0.4 * (8.0 / 12.0) + 0.2));         // large leap, continuing
        QVERIFY(ex::expectancy(60, 67, 65) > ex::expectancy(60, 67, 71));
        QVERIFY(near(ex::expectancy(-1, 60, 63), 0.75));
        QVERIFY(near(ex::expectancy(60, 62, 62), 0.4 + 0.125 + 0.2 + 0.15));
        QVERIFY(near(ex::expectancy(62, 62, 64), 0.4 * (10.0 / 12.0) + 0.125 + 0.2 + 0.15));
        QVERIFY(ex::expectancy(60, 62, 64) > ex::expectancy(60, 62, 71));
        auto b = ex::breakdown(60, 67, 65);
        QVERIFY(near(b.registralDirection, 1.0) && near(b.intervallicDifference, 1.0) && near(b.registralReturn, 0.0));
        QVERIFY(near(b.total, ex::expectancy(60, 67, 65)));
        auto le = ex::lineExpectancy({60, 62, 64});
        QCOMPARE(le.size(), std::size_t(3));
        QVERIFY(near(le[0], 1.0) && near(le[1], ex::expectancy(-1, 60, 62)) && near(le[2], ex::expectancy(60, 62, 64)));
    }

    void invariants() {
        RandomStream r(225);
        for (int k = 0; k < 1000; ++k) {
            int p2 = r.range(40, 90), p1 = r.range(40, 90), c = r.range(40, 90), t = r.range(-12, 12);
            double s = ex::expectancy(p2, p1, c);
            QVERIFY(s >= 0.0 && s <= 1.0);
            QVERIFY(std::abs(s - ex::expectancy(p2 + t, p1 + t, c + t)) < 1e-12);  // transposition invariant
            // proximity component is monotone: a nearer candidate in the same direction never loses on proximity
            auto b1 = ex::breakdown(p2, p1, c), b2 = ex::breakdown(p2, p1, p1 + (c - p1) * 2);
            if (std::abs(c - p1) > 0) QVERIFY(b1.proximity >= b2.proximity);
        }
    }

    void registryContractsAndErrors() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("expectation"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            StrategyInput in; in.ctx = catalogFixtureContext(); in.low = 60; in.high = 61; in.bars = 4;
            auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(4));
            QVERIFY2(!r.ok() && r.error().code == "expect.infeasible", id.c_str());
        }
    }

    void validAcrossSeedsKeysMetersRanges() {
        for (const auto& ni : standardInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto n = run(id, ni.in, seed);
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    QVERIFY2(!n.empty(), tag.c_str());
                    auto bad = basicViolations(ni.in, n);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    QVERIFY2(theory::pc(n.back().pitch) == ni.in.ctx.key.tonic, (tag + ": no tonic close").c_str());
                    QVERIFY2(n.size() >= 2 && std::abs(n.back().pitch - n[n.size() - 2].pitch) <= 2, (tag + ": close not stepwise").c_str());
                    for (int iv : intervals(n)) QVERIFY2(std::abs(iv) <= 12, tag.c_str());
                    QCOMPARE(run(id, ni.in, seed), n);
                    fps.insert(catalogFingerprint(n));
                }
                QVERIFY2(fps.size() >= 4, (id + " @ " + ni.name).c_str());
            }
        }
    }

    void signaturesHoldInAllContexts() {
        auto props = signatures();
        for (const auto& ni : standardInputs()) {
            if (ni.name == "narrow_60_72") continue;  // one octave limits leaps and arches; validity is covered above
            for (const auto& id : kIds)
                for (std::uint64_t seed = 1; seed <= 5; ++seed)
                    QVERIFY2(props.at(id)(ni.in, run(id, ni.in, seed)), (id + " signature fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
        }
    }

    void surpriseCountFollowsParameter() {
        auto in = standardInputs().front().in;
        for (int k : {0, 2}) {
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                auto n = run("expect_controlled_surprise", in, seed, {{"surprises", double(k)}});
                auto e = ex::lineExpectancy(pitchesOf(n));
                for (const auto& ph : phraseIndices(in, n)) {
                    if (ph.size() < 8) continue;
                    int low = 0;
                    for (auto i : ph) if (i >= 1 && i + 2 < n.size() && e[i] < ex::kSurpriseThreshold) ++low;
                    QCOMPARE(low, k);
                }
                for (std::size_t i = 1; i + 3 < n.size(); ++i)  // every surprise is resolved by a high-expectancy note
                    if (e[i] < ex::kSurpriseThreshold) QVERIFY(e[i + 1] >= ex::kRealizationThreshold);
            }
        }
    }

    // Review follow-up: parameters actually steer the rules.
    void parametersSteerRules() {
        auto in = standardInputs().front().in;
        for (double pos : {0.4, 0.8}) {
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                auto n = run("expect_phrase_arch", in, seed, {{"focal_position", pos}});
                for (const auto& ph : phraseIndices(in, n)) {
                    if (ph.size() < 4) continue;
                    std::size_t at = 0;
                    for (std::size_t k = 1; k < ph.size(); ++k) if (n[ph[k]].pitch > n[ph[at]].pitch) at = k;
                    QVERIFY2(std::abs(double(at) / double(ph.size() - 1) - pos) <= 0.2, ("focal position off for " + std::to_string(pos)).c_str());
                }
            }
        }
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            auto p = pitchesOf(run("expect_repetition_avoidance", in, seed, {{"window", 8}}));
            for (std::size_t i = 3; i + 2 < p.size(); ++i)
                for (std::size_t j = i + 1; j + 2 < p.size() && j < i + 8; ++j) {
                    auto a = std::make_tuple(p[i - 2] - p[i - 3], p[i - 1] - p[i - 2], p[i] - p[i - 1]);
                    if (j < 3) continue;
                    QVERIFY(a != std::make_tuple(p[j - 2] - p[j - 3], p[j - 1] - p[j - 2], p[j] - p[j - 1]));
                }
            auto q = pitchesOf(run("expect_implication_realization", in, seed));
            for (std::size_t i = 2; i + 2 < q.size(); ++i) QVERIFY(!(q[i] == q[i - 1] && q[i - 1] == q[i - 2]));
        }
    }

    void signatureMatrixIsDiagonal() {
        auto props = signatures();
        auto in = standardInputs().front().in;
        std::vector<std::string> outs = kIds;
        for (const char* old : {"beam_search_melody", "contour_arch", "markov_order1"}) outs.push_back(old);
        for (const auto& id : kIds) {
            for (const auto& o : outs) {
                if (o == id) continue;
                int holds = 0;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) holds += props.at(id)(in, run(o, in, seed)) ? 1 : 0;
                QVERIFY2(holds < 5, (id + " signature also holds for " + o).c_str());
            }
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_melodic_expectation, TestMelodicExpectation)
#include "test_melodic_expectation.moc"
