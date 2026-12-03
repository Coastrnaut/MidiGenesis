// MG-241 acceptance: five stochastic phrase strategies on original fixtures (no corpus). The samplers are checked
// against exact oracles written here (a forward-backward reachability check, impossible constraints that must fail with
// a typed error, the finite grammar language and its exact string probabilities, the declared interval and duration
// weights, the walk's persistence rate) and each strategy's notes must satisfy an exact structural property over seeds
// and metres that fails for the other strategies and for existing stochastic and walk strategies. Written before the
// implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "midigenesis/generators/stochastic_phrases.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace sph = mg::gen::sph;
using Row = std::vector<int>;
using Mask = std::vector<std::vector<bool>>;

namespace {

const std::vector<std::string> kIds = {"sp_constrained_first_order", "sp_renewal_rhythm", "sp_correlated_walk",
                                       "sp_weighted_grammar", "sp_duration_conditioned"};
const std::vector<std::string> kExisting = {"random_walk_melody", "markov_order1", "poisson_onsets", "brownian_bridge_melody",
                                            "chord_tone_weighted", "is_prime_gap_rhythm"};
// The finite languages of the grammar and the exact string probabilities (products of normalised rule weights).
const std::map<std::string, double> kSProb = {{"uudd", 3.0 / 4 * 2 / 3 * 2 / 3}, {"uurd", 3.0 / 4 * 2 / 3 * 1 / 3},
                                              {"urdd", 3.0 / 4 * 1 / 3 * 2 / 3}, {"urrd", 3.0 / 4 * 1 / 3 * 1 / 3}, {"uddu", 1.0 / 4}};
const std::map<std::string, double> kRProb = {{"ud", 0.5}, {"rr", 0.5}};

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const Row& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
Row monoRanks(const StrategyInput& in, const std::vector<Note>& v) {
    auto sp = scaleIn(in);
    Tick h = halfBeat(in);
    int S = perBar(in) * in.bars;
    if (static_cast<int>(v.size()) != S) return {};
    Row r;
    for (int k = 0; k < S; ++k) {
        const Note& n = v[static_cast<std::size_t>(k)];
        if (n.start != barStart(in, 0) + k * h || n.duration != h) return {};
        int x = rankOf(sp, n.pitch);
        if (x < 0) return {};
        r.push_back(x);
    }
    return r;
}
int middleChordTone(const StrategyInput& in, const Row& sp, Tick t) {
    int best = -1, P = static_cast<int>(sp.size());
    for (int i = 0; i < P; ++i)
        if (chordTone(in, t, sp[static_cast<std::size_t>(i)]) && (best < 0 || std::abs(i - P / 2) < std::abs(best - P / 2))) best = i;
    return best;
}
// Legato line covering the whole span (each note starts where the previous ended).
bool legatoCover(const StrategyInput& in, const std::vector<Note>& v) {
    Tick t = barStart(in, 0);
    for (const auto& n : v) { if (n.start != t || n.duration <= 0) return false; t = n.end(); }
    return t == barStart(in, in.bars);
}
bool isBarLine(const StrategyInput& in, Tick t) {
    for (int b = 0; b <= in.bars; ++b) if (barStart(in, b) == t) return true;
    return false;
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfBeat(in);
    Tick prevEnd = t0;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-beat grid";
        if (n.start < prevEnd) return "overlap (not monophonic)";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        prevEnd = n.end();
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["sp_constrained_first_order"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.empty()) return false;
        auto sp = scaleIn(in);
        int N = perBar(in);
        if (r[0] != middleChordTone(in, sp, barStart(in, 0))) return false;
        for (std::size_t k = 1; k < r.size(); ++k) { int d = std::abs(r[k] - r[k - 1]); if (d < 1 || d > 2) return false; }
        for (std::size_t k = 0; k < r.size(); k += static_cast<std::size_t>(N)) if (!chordTone(in, v[k].start, v[k].pitch)) return false;
        return theory::pc(v.back().pitch) == theory::pc(in.ctx.key.tonic);
    };
    m["sp_renewal_rhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!legatoCover(in, v)) return false;
        Tick h = halfBeat(in);
        std::set<int> iois;
        for (std::size_t i = 0; i < v.size(); ++i) {
            Row ct;
            for (int p = in.low; p <= in.high; ++p) if (chordTone(in, v[i].start, p)) ct.push_back(p);
            if (v[i].pitch != ct[i % ct.size()]) return false;  // chord-tone cycle by event index
            if (v[i].duration % h != 0) return false;
            int q = static_cast<int>(v[i].duration / h);
            if (i + 1 < v.size()) { if (q < 1 || q > 4) return false; iois.insert(q); }
            else if (q > 4) return false;  // last interval may be cut
        }
        for (const auto& w : sph::renewalDistributions()) {  // all intervals in the support of one fixture distribution
            bool ok = true;
            for (int q : iois) ok = ok && w[static_cast<std::size_t>(q - 1)] > 0;
            if (ok) return true;
        }
        return false;
    };
    m["sp_correlated_walk"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.size() < 2) return false;
        for (std::size_t k = 1; k < r.size(); ++k) if (std::abs(r[k] - r[k - 1]) != 1) return false;
        return true;
    };
    m["sp_weighted_grammar"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.empty()) return false;
        auto sp = scaleIn(in);
        int P = static_cast<int>(sp.size()), N = perBar(in), anchor = std::clamp(P / 2, 3, P - 5);
        for (int b = 0; b < in.bars; ++b) {
            std::string tok;
            int prev = anchor;
            for (int k = 0; k < N; ++k) {
                int x = r[static_cast<std::size_t>(b * N + k)], d = x - prev;
                if (d < -1 || d > 1) return false;
                tok += d == 1 ? 'u' : (d == -1 ? 'd' : 'r');
                prev = x;
            }
            std::size_t pos = 0;
            for (int s = 0; s < N / 4; ++s, pos += 4) if (!kSProb.count(tok.substr(pos, 4))) return false;
            if (N % 4 >= 2 && !kRProb.count(tok.substr(pos, 2))) return false;
        }
        return true;
    };
    m["sp_duration_conditioned"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!legatoCover(in, v)) return false;
        auto sp = scaleIn(in);
        Tick h = halfBeat(in);
        if (rankOf(sp, v[0].pitch) != middleChordTone(in, sp, barStart(in, 0))) return false;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const Note& n = v[i];
            int x = rankOf(sp, n.pitch);
            if (chordTone(in, n.start, n.pitch)) {
                bool full = n.duration == 2 * h || n.duration == 3 * h || n.duration == 4 * h;
                bool cut = n.duration < 4 * h && isBarLine(in, n.end());
                if (!full && !cut) return false;
            } else {  // non-chord tone: one half beat, approached and left by step, resolving to a chord tone
                if (n.duration != h || i == 0 || i + 1 == v.size()) return false;
                if (std::abs(rankOf(sp, v[i - 1].pitch) - x) != 1 || !chordTone(in, v[i - 1].start, v[i - 1].pitch)) return false;
                if (std::abs(rankOf(sp, v[i + 1].pitch) - x) != 1 || !chordTone(in, v[i + 1].start, v[i + 1].pitch)) return false;
            }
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

class TestStochasticPhrases : public QObject {
    Q_OBJECT
private slots:
    void backwardFeasibilityOracle();
    void impossibleConstraintsFail();
    void grammarLanguageAndProbabilities();
    void declaredWeightsAndPersistence();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

// Hand-made instance: 5 states, steps of 1 or 2, 4 steps, state 0 allowed at step 2 only, target {4}.
void TestStochasticPhrases::backwardFeasibilityOracle() {
    auto m = sph::stepModel(5);
    QCOMPARE(m.next[0], (Row{1, 2}));
    QCOMPARE(m.next[2], (Row{0, 1, 3, 4}));
    Mask allowed(4, std::vector<bool>(5, true));
    allowed[2] = {true, false, false, false, false};  // must pass through state 0 at step 2
    std::vector<bool> target = {false, false, false, false, true};
    auto f = sph::backwardFeasible(m, allowed, target);
    // by hand: step 3 {4}; step 2: 0 -> {1, 2}, no 4 -> nothing feasible; so nothing earlier either
    for (int k = 0; k < 4; ++k) for (int s = 0; s < 5; ++s) QCOMPARE(bool(f[static_cast<std::size_t>(k)][static_cast<std::size_t>(s)]), k == 3 && s == 4);
    allowed[2] = {false, false, true, false, false};  // pass through 2 instead: step 2 {2}, step 1 {0, 1, 3, 4}, step 0 all
    f = sph::backwardFeasible(m, allowed, target);
    QCOMPARE(f[1], (std::vector<bool>{true, true, false, true, true}));
    QCOMPARE(f[0], (std::vector<bool>{true, true, true, true, true}));
    // independent brute force: every sampled path satisfies the constraints, and the feasible set equals the set of
    // starts from which some path exists (enumeration of all 4^3 successor sequences)
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        RandomStream rng(seed);
        auto p = sph::sampleConstrained(m, allowed, target, static_cast<int>(seed % 5), rng);
        QVERIFY(p.ok());
        QCOMPARE(p.value().size(), std::size_t(4));
        QCOMPARE(p.value()[2], 2);
        QCOMPARE(p.value()[3], 4);
        for (std::size_t k = 1; k < 4; ++k) { int d = std::abs(p.value()[k] - p.value()[k - 1]); QVERIFY(d == 1 || d == 2); }
    }
    for (int s = 0; s < 5; ++s) {
        bool any = false;
        std::function<void(int, int)> dfs = [&](int k, int x) {
            if (!allowed[static_cast<std::size_t>(k)][static_cast<std::size_t>(x)]) return;
            if (k == 3) { any = any || target[static_cast<std::size_t>(x)]; return; }
            for (int n : m.next[static_cast<std::size_t>(x)]) dfs(k + 1, n);
        };
        dfs(0, s);
        QCOMPARE(bool(f[0][static_cast<std::size_t>(s)]), any);
    }
}

void TestStochasticPhrases::impossibleConstraintsFail() {
    auto m = sph::stepModel(5);
    Mask allowed(3, std::vector<bool>(5, true));
    std::vector<bool> target = {false, false, false, false, true};
    RandomStream rng(1);
    // from state 0, two steps of at most 2 reach at most 4: possible; from 0 in one step: impossible
    QVERIFY(sph::sampleConstrained(m, allowed, target, 0, rng).ok());
    Mask two(2, std::vector<bool>(5, true));
    auto r = sph::sampleConstrained(m, two, target, 0, rng);
    QVERIFY(!r.ok() && r.error().code == "stochastic.infeasible");
    auto none = sph::sampleConstrained(m, allowed, std::vector<bool>(5, false), 2, rng);
    QVERIFY(!none.ok() && none.error().code == "stochastic.infeasible");
}

void TestStochasticPhrases::grammarLanguageAndProbabilities() {
    RandomStream rng(42);
    std::map<std::string, int> s, rr;
    const int n = 20000;
    for (int i = 0; i < n; ++i) { s[sph::sampleGrammar('S', rng)]++; rr[sph::sampleGrammar('R', rng)]++; }
    for (const auto& [str, c] : s) QVERIFY2(kSProb.count(str), str.c_str());  // only strings of the finite language
    for (const auto& [str, c] : rr) QVERIFY2(kRProb.count(str), str.c_str());
    double total = 0;
    for (const auto& [str, p] : kSProb) { total += p; QVERIFY2(std::abs(s[str] / double(n) - p) < 0.02, str.c_str()); }
    QVERIFY(std::abs(total - 1.0) < 1e-12);
    for (const auto& [str, p] : kRProb) QVERIFY(std::abs(rr[str] / double(n) - p) < 0.02);
}

void TestStochasticPhrases::declaredWeightsAndPersistence() {
    RandomStream rng(7);
    const int n = 20000;
    for (const auto& w : sph::renewalDistributions()) {
        Row c(w.size(), 0);
        for (int i = 0; i < n; ++i) c[static_cast<std::size_t>(sph::sampleWeighted(w, rng))]++;
        double sum = std::accumulate(w.begin(), w.end(), 0.0);
        for (std::size_t i = 0; i < w.size(); ++i) {
            QVERIFY(std::abs(c[i] / double(n) - w[i] / sum) < 0.02);
            if (w[i] == 0) QCOMPARE(c[i], 0);
        }
    }
    Row dc(3, 0);
    for (int i = 0; i < n; ++i) dc[static_cast<std::size_t>(sph::sampleWeighted(sph::chordToneDurationWeights(), rng))]++;
    QCOMPARE(sph::chordToneDurations(), (Row{2, 3, 4}));
    for (std::size_t i = 0; i < 3; ++i) QVERIFY(std::abs(dc[i] / double(n) - sph::chordToneDurationWeights()[i] / 6.0) < 0.02);
    // persistence: unforced steps keep direction with probability 3/4 (large state space, few boundary hits)
    auto w = sph::correlatedWalk(100000, 50000, 1, n, rng);
    int keep = 0, total = 0;
    for (std::size_t k = 2; k < w.size(); ++k) {
        QCOMPARE(std::abs(w[k] - w[k - 1]), 1);
        ++total;
        keep += (w[k] - w[k - 1]) == (w[k - 1] - w[k - 2]) ? 1 : 0;
    }
    QVERIFY(std::abs(keep / double(total) - 0.75) < 0.02);
    auto edge = sph::correlatedWalk(3, 0, -1, 50, rng);  // forced reflection keeps the walk inside
    for (int x : edge) QVERIFY(x >= 0 && x <= 2);
}

void TestStochasticPhrases::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("stochastic"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestStochasticPhrases::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestStochasticPhrases::propertiesHoldAcrossSeedsAndContexts() {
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

void TestStochasticPhrases::propertyMatrixSeparatesStrategies() {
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

void TestStochasticPhrases::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("stochastic.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("stochastic.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("stochastic.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    // D minor 61..73 holds seven scale pitches (62, 64, 65, 67, 69, 70, 72): too few for the grammar's anchor range
    auto seven = mkInput(catalogFixtureContext(), 61, 73);
    QCOMPARE(static_cast<int>(scaleIn(seven).size()), 7);
    for (const auto& id : kIds) QCOMPARE(err(id, seven), std::string(id == "sp_weighted_grammar" ? "stochastic.infeasible" : "ok"));
    RandomStream rng(1);
    auto u = sph::stochasticPhraseStrategy("sp_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "stochastic.unknown_strategy");
}

void TestStochasticPhrases::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(sph::stochasticPhraseStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestStochasticPhrases::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_stochastic_phrases, TestStochasticPhrases)
#include "test_stochastic_phrases.moc"
