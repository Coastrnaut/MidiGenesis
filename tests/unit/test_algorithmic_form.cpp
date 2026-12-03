// MG-244 acceptance: six form strategies with exact theme return and exact duration. The transformations are checked
// against hand-computed examples; each strategy's notes are decoded bar by bar into (slot, length, rank) lines written
// independently here, and the form rule (which bars repeat, mirror, transpose or vary which) must hold over seeds and
// metres while every voice covers the span exactly; each rule fails for the other strategies and for existing phrase,
// motif, bass and graph-form strategies. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/algorithmic_form.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace af = mg::gen::af;

namespace {

const std::vector<std::string> kIds = {"af_rondo", "af_variation_set", "af_arch", "af_sonata", "af_passacaglia", "af_ground_bass"};
const std::vector<std::string> kExisting = {"phrase_rounded", "motif_repetition", "motif_sequence_down", "call_response",
                                            "bass_pedal", "gc_spanning_tree_form"};

struct Ev { int slot, len, rank; bool operator==(const Ev&) const = default; };
using L = std::vector<Ev>;

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
int b0Of(const StrategyInput& in) { return std::max(0, (static_cast<int>(scaleIn(in).size()) - 8) / 2); }

// Decodes the notes selected by `keep` into one line per bar; empty when a voice is not a legato cover of each bar on the
// half-beat grid (exact duration).
std::vector<L> decode(const StrategyInput& in, const std::vector<Note>& v, const std::function<bool(int)>& keep) {
    auto sp = scaleIn(in);
    Tick h = halfBeat(in);
    std::vector<L> bars(static_cast<std::size_t>(in.bars));
    std::vector<int> next(static_cast<std::size_t>(in.bars), 0);
    for (const auto& n : v) {
        int r = rankOf(sp, n.pitch);
        if (r < 0 || !keep(r)) continue;
        int b = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
        if (b < 0 || b >= in.bars) return {};
        Tick off = n.start - barStart(in, b);
        if (off % h != 0 || n.duration % h != 0) return {};
        int slot = static_cast<int>(off / h), len = static_cast<int>(n.duration / h);
        if (slot != next[static_cast<std::size_t>(b)]) return {};
        next[static_cast<std::size_t>(b)] = slot + len;
        bars[static_cast<std::size_t>(b)].push_back({slot, len, r});
    }
    for (int x : next) if (x != perBar(in)) return {};
    return bars;
}
std::vector<L> decodeAll(const StrategyInput& in, const std::vector<Note>& v) { return decode(in, v, [](int) { return true; }); }

// Independent transformations (written here, not taken from the library).
L tr(L l, int k) { for (auto& e : l) e.rank += k; return l; }
L inv(L l, int b0) { for (auto& e : l) e.rank = 2 * b0 + 3 - e.rank; return l; }
L retro(const L& l) { L r; int s = 0; for (int i = static_cast<int>(l.size()) - 1; i >= 0; --i) { r.push_back({s, l[static_cast<std::size_t>(i)].len, l[static_cast<std::size_t>(i)].rank}); s += l[static_cast<std::size_t>(i)].len; } return r; }
L orn(const L& l) { L r; for (const auto& e : l) { if (e.len >= 2) { r.push_back({e.slot, 1, e.rank + 1}); r.push_back({e.slot + 1, e.len - 1, e.rank}); } else r.push_back(e); } return r; }
L halfTwice(const L& l, int n) {
    L f;
    for (const auto& e : l) if (e.slot < n / 2) f.push_back({e.slot, std::min(e.len, n / 2 - e.slot), e.rank});
    L r = f;
    for (const auto& e : f) r.push_back({e.slot + n / 2, e.len, e.rank});
    return r;
}
L div(const L& l, int level) {
    L r;
    for (const auto& e : l) {
        int m = std::min(e.len, level + 1);
        for (int i = 0; i < m; ++i) r.push_back({e.slot + i, i + 1 < m ? 1 : e.len - (m - 1), e.rank + i % 2});
    }
    return r;
}
int maxRank(const L& l) { int m = -1; for (const auto& e : l) m = std::max(m, e.rank); return m; }
int minRank(const L& l) { int m = 1 << 20; for (const auto& e : l) m = std::min(m, e.rank); return m; }

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["af_rondo"] = [](const StrategyInput& in, const std::vector<Note>& v) {  // A B A C A B ... A, episodes above A
        auto b = decodeAll(in, v);
        int K = in.bars;
        if (b.empty()) return false;
        for (int i = 0; i < K; ++i) {
            bool A = i % 2 == 0 || i == K - 1;
            const L& ref = A ? b[0] : (((i - 1) / 2) % 2 == 0 ? b[1] : b[3]);
            if (b[static_cast<std::size_t>(i)] != ref) return false;
        }
        return minRank(b[1]) > maxRank(b[0]) && minRank(b[3]) > maxRank(b[0]);
    };
    m["af_variation_set"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto b = decodeAll(in, v);
        if (b.empty()) return false;
        const L& t = b[0];
        int b0 = b0Of(in), K = in.bars;
        const L var[4] = {inv(t, b0), retro(t), tr(t, 4), orn(t)};
        for (int i = 1; i < K; ++i)
            if (b[static_cast<std::size_t>(i)] != (i == K - 1 ? t : var[(i - 1) % 4])) return false;
        return true;
    };
    m["af_arch"] = [](const StrategyInput& in, const std::vector<Note>& v) {  // mirror; inner sections above the frame
        auto b = decodeAll(in, v);
        int K = in.bars;
        if (b.empty()) return false;
        for (int i = 0; i < K; ++i) if (b[static_cast<std::size_t>(i)] != b[static_cast<std::size_t>(K - 1 - i)]) return false;
        for (int i = 1; i < K - 1; ++i) if (minRank(b[static_cast<std::size_t>(i)]) <= maxRank(b[0])) return false;
        return true;
    };
    m["af_sonata"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto b = decodeAll(in, v);
        int K = in.bars, N = perBar(in);
        if (b.empty()) return false;
        if (b[static_cast<std::size_t>(K - 2)] != b[0] || b[1] != tr(b[static_cast<std::size_t>(K - 1)], 4)) return false;
        for (int i = 2; i < K - 2; ++i)
            if (b[static_cast<std::size_t>(i)] != tr(halfTwice(b[0], N), 4 - (i - 2) % 4)) return false;
        return true;
    };
    m["af_passacaglia"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto lo = decode(in, v, [](int r) { return r <= 2; }), hi = decode(in, v, [](int r) { return r >= 4; });
        int K = in.bars, N = perBar(in);
        if (lo.empty() || hi.empty()) return false;
        for (const auto& n : v) { int r = rankOf(scaleIn(in), n.pitch); if (r == 3) return false; }
        for (int i = 0; i < K; ++i) {
            if (lo[static_cast<std::size_t>(i)] != lo[0]) return false;  // the ground repeats exactly
            const L& u = hi[static_cast<std::size_t>(i)];
            int c = i == K - 1 ? 1 : std::min(N, i + 1);
            if (static_cast<int>(u.size()) != c) return false;
            for (int j = 0; j < c; ++j) if (u[static_cast<std::size_t>(j)].slot != (j * N) / c) return false;
        }
        for (const auto& e : lo[0]) if (e.len < 2) return false;
        return hi[static_cast<std::size_t>(K - 1)] == hi[0];
    };
    m["af_ground_bass"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto b = decodeAll(in, v);
        int K = in.bars;
        if (b.empty()) return false;
        for (const auto& e : b[0]) if (e.len < 2 || e.len > 4) return false;
        for (int i = 1; i < K; ++i)
            if (b[static_cast<std::size_t>(i)] != div(b[0], i == K - 1 ? 0 : std::min(i, 3))) return false;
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
std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    std::set<std::pair<Tick, int>> seen;
    Tick lastEnd = t0;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate note";
        lastEnd = std::max(lastEnd, n.end());
    }
    return lastEnd == t1 ? std::string() : std::string("does not end at the span end");
}

}  // namespace

class TestAlgorithmicForm : public QObject {
    Q_OBJECT
private slots:
    void transformationsByHand();
    void formPlans();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestAlgorithmicForm::transformationsByHand() {
    const af::Line t = {{0, 2, 1}, {2, 1, 3}, {3, 3, 0}, {6, 2, 2}};  // 8 half beats in band 0..3
    auto same = [](const af::Line& a, const L& b) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i) if (a[i].slot != b[i].slot || a[i].len != b[i].len || a[i].rank != b[i].rank) return false;
        return true;
    };
    QVERIFY(same(af::transpose(t, 4), {{0, 2, 5}, {2, 1, 7}, {3, 3, 4}, {6, 2, 6}}));
    QVERIFY(same(af::invert(t, 0), {{0, 2, 2}, {2, 1, 0}, {3, 3, 3}, {6, 2, 1}}));
    QVERIFY(same(af::retrograde(t), {{0, 2, 2}, {2, 3, 0}, {5, 1, 3}, {6, 2, 1}}));
    QVERIFY(same(af::ornament(t), {{0, 1, 2}, {1, 1, 1}, {2, 1, 3}, {3, 1, 1}, {4, 2, 0}, {6, 1, 3}, {7, 1, 2}}));
    QVERIFY(same(af::firstHalfTwice(t, 8), {{0, 2, 1}, {2, 1, 3}, {3, 1, 0}, {4, 2, 1}, {6, 1, 3}, {7, 1, 0}}));
    QVERIFY(same(af::divide(t, 0), {{0, 2, 1}, {2, 1, 3}, {3, 3, 0}, {6, 2, 2}}));
    QVERIFY(same(af::divide(t, 2), {{0, 1, 1}, {1, 1, 2}, {2, 1, 3}, {3, 1, 0}, {4, 1, 1}, {5, 1, 0}, {6, 1, 2}, {7, 1, 3}}));
    QVERIFY(same(af::invert(af::invert(t, 0), 0), {{0, 2, 1}, {2, 1, 3}, {3, 3, 0}, {6, 2, 2}}));  // involution
    QVERIFY(same(af::retrograde(af::retrograde(t)), {{0, 2, 1}, {2, 1, 3}, {3, 3, 0}, {6, 2, 2}}));
    QCOMPARE(af::bandBase(8), 0);
    QCOMPARE(af::bandBase(19), 5);
}

void TestAlgorithmicForm::formPlans() {
    QCOMPARE(af::formPlan("af_rondo", 8), std::string("ABACABAA"));
    QCOMPARE(af::formPlan("af_rondo", 7), std::string("ABACABA"));
    QCOMPARE(af::formPlan("af_variation_set", 8), std::string("T123412T"));
    QCOMPARE(af::formPlan("af_arch", 8), std::string("ABCDDCBA"));
    QCOMPARE(af::formPlan("af_arch", 7), std::string("ABCDCBA"));
    QCOMPARE(af::formPlan("af_sonata", 8), std::string("PSDDDDPt"));
    QCOMPARE(af::formPlan("af_sonata", 5), std::string("PSDPt"));
    QCOMPARE(af::formPlan("af_passacaglia", 8), std::string("abcdefga"));
    QCOMPARE(af::formPlan("af_ground_bass", 8), std::string("01233330"));
    for (const auto& id : kIds) {  // the first section returns at the end of every form except the sonata's second theme
        for (int K = 5; K <= 40; ++K) {
            auto p = af::formPlan(id, K);
            QCOMPARE(static_cast<int>(p.size()), K);
            if (id != "af_sonata") QCOMPARE(p.back(), p.front());
            else QCOMPARE(p[static_cast<std::size_t>(K - 2)], p.front());
        }
    }
}

void TestAlgorithmicForm::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("form"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == (id == "af_ground_bass" ? TrackRole::Bass : TrackRole::Lead));
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
    // Convergence T015: the ground-bass rule also holds in the register of its own (Bass) role.
    auto props = properties();
    auto info = GeneratorRegistry::builtin().info("af_ground_bass").value();
    auto in = catalogFixtureInput(info);
    QVERIFY(in.role == TrackRole::Bass);
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        auto v = run("af_ground_bass", in, seed);
        QVERIFY2(genericViolation(in, v).empty() && props.at("af_ground_bass")(in, v), ("bass register seed " + std::to_string(seed)).c_str());
    }
}

void TestAlgorithmicForm::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestAlgorithmicForm::propertiesHoldAcrossSeedsAndContexts() {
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
    // exact duration for other bar counts too
    auto props2 = properties();
    for (int K : {5, 6, 7, 13})
        for (const auto& id : kIds) {
            auto in = mkInput(catalogFixtureContext(), 60, 91, K);
            auto v = run(id, in, 9);
            QVERIFY2(genericViolation(in, v).empty() && props2.at(id)(in, v), (id + " @ bars " + std::to_string(K)).c_str());
        }
}

void TestAlgorithmicForm::propertyMatrixSeparatesStrategies() {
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

void TestAlgorithmicForm::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 4)), std::string("form.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("form.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("form.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 61, 73)), std::string("form.infeasible"));    // seven scale pitches
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 5)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = af::algorithmicFormStrategy("af_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "form.unknown_strategy");
}

void TestAlgorithmicForm::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(af::algorithmicFormStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestAlgorithmicForm::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_algorithmic_form, TestAlgorithmicForm)
#include "test_algorithmic_form.moc"
