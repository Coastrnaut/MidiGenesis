// MG-245 acceptance: five arrangement strategies realising per-bar energy targets through density, dynamics and
// register only. The energy model is recomputed here from the notes (onsets per bar / N, (velocity - 40) / 80, highest
// rank / (P - 1), averaged); every strategy's target curve must equal one of its declared parameterisations, computed
// independently here; each bar's components must equal the declared quantisation of the target and the energy must be
// within the stated bound of the target; target shapes (rise to a late peak, several rising peaks, monotone release,
// rising stages) are checked; each rule fails for the other strategies and for existing contour and transition
// strategies. No harmonic tension between chord and melody is used. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/narrative_energy.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ne = mg::gen::ne;

namespace {

const std::vector<std::string> kIds = {"ne_piecewise_target", "ne_density_staging", "ne_delayed_climax",
                                       "ne_multiple_climaxes", "ne_controlled_release"};
const std::vector<std::string> kExisting = {"riser_build", "contour_arch", "expect_phrase_arch", "rg_alternating_density",
                                            "drums_ambient_pulse", "pad_evolving_sparse"};

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }

// ---- independent target parameterisations ----
double lerp3(double x0, double y0, double x1, double y1, double x) { return y0 + (y1 - y0) * (x - x0) / (x1 - x0); }
double pl(const std::vector<double>& xs, const std::vector<double>& ys, double x) {
    if (x <= xs.front()) return ys.front();
    for (std::size_t i = 1; i < xs.size(); ++i) if (x <= xs[i]) return lerp3(xs[i - 1], ys[i - 1], xs[i], ys[i], x);
    return ys.back();
}
struct T3 { double d, v, r; };
std::vector<std::vector<T3>> candidates(const std::string& id, int K) {
    std::vector<std::vector<T3>> out;
    auto x = [K](int b) { return (b + 0.5) / K; };
    auto same = [](double t) { return T3{t, t, t}; };
    if (id == "ne_piecewise_target") {
        const double L[4] = {0.2, 0.4, 0.6, 0.8};
        for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b) for (int c = 0; c < 4; ++c) for (int d = 0; d < 4; ++d) {
            std::vector<T3> v;
            for (int i = 0; i < K; ++i) v.push_back(same(pl({0.0, 1.0 / 3.0, 2.0 / 3.0, 1.0}, {L[a], L[b], L[c], L[d]}, x(i))));
            out.push_back(v);
        }
    } else if (id == "ne_density_staging") {
        for (int S : {3, 4}) {
            std::vector<T3> v;
            for (int i = 0; i < K; ++i) v.push_back({static_cast<double>(i * S / K + 1) / S, 0.5, 0.5});
            out.push_back(v);
        }
    } else if (id == "ne_delayed_climax") {
        for (double xp : {0.75, 0.8, 0.85}) {
            std::vector<T3> v;
            for (int i = 0; i < K; ++i) v.push_back(same(pl({0.0, xp, 1.0}, {0.2, 1.0, 0.3}, x(i))));
            out.push_back(v);
        }
    } else if (id == "ne_multiple_climaxes") {
        for (int m : {2, 3}) {
            std::vector<T3> v;
            for (int i = 0; i < K; ++i) {
                double t = 0.3;
                for (int p = 0; p < m; ++p) t = std::max(t, 0.8 + 0.2 * p / (m - 1) - m * std::abs(x(i) - (p + 0.5) / m));
                v.push_back(same(t));
            }
            out.push_back(v);
        }
    } else if (id == "ne_controlled_release") {
        for (double xr : {0.25, 0.4, 0.5}) {
            std::vector<T3> v;
            for (int i = 0; i < K; ++i) v.push_back(same(pl({0.0, xr, 1.0}, {0.9, 0.9, 0.1}, x(i))));
            out.push_back(v);
        }
    }
    return out;
}

struct BarEnergy { int onsets; int velocity; int top; double e; };
// Per-bar energy read from the notes; empty when a bar is not a legato monophonic cover with one velocity.
std::vector<BarEnergy> readEnergy(const StrategyInput& in, const std::vector<Note>& v) {
    auto sp = scaleIn(in);
    int P = static_cast<int>(sp.size()), N = perBar(in);
    std::vector<BarEnergy> e(static_cast<std::size_t>(in.bars), {0, -1, -1, 0});
    std::vector<Tick> next(static_cast<std::size_t>(in.bars));
    for (int b = 0; b < in.bars; ++b) next[static_cast<std::size_t>(b)] = barStart(in, b);
    for (const auto& n : v) {
        int b = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
        if (b < 0 || b >= in.bars) return {};
        auto& x = e[static_cast<std::size_t>(b)];
        if (n.start != next[static_cast<std::size_t>(b)] || (x.velocity >= 0 && x.velocity != n.velocity)) return {};
        next[static_cast<std::size_t>(b)] = n.end();
        x.onsets++;
        x.velocity = n.velocity;
        x.top = std::max(x.top, rankOf(sp, n.pitch));
    }
    for (int b = 0; b < in.bars; ++b) {
        auto& x = e[static_cast<std::size_t>(b)];
        if (next[static_cast<std::size_t>(b)] != barStart(in, b + 1) || x.onsets == 0) return {};
        x.e = (static_cast<double>(x.onsets) / N + (x.velocity - 40) / 80.0 + static_cast<double>(x.top) / (P - 1)) / 3.0;
    }
    return e;
}

// The realised energy matches the strategy's target (one of its declared parameterisations) component by component.
bool matchesTarget(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    auto e = readEnergy(in, v);
    if (e.empty()) return false;
    int N = perBar(in), P = static_cast<int>(scaleIn(in).size());
    double bound = (1.0 / N + 1.0 / 160.0 + 1.0 / (2.0 * (P - 1))) / 3.0;
    for (const auto& c : candidates(id, in.bars)) {
        bool ok = true;
        for (int b = 0; b < in.bars && ok; ++b) {
            const auto& t = c[static_cast<std::size_t>(b)];
            const auto& x = e[static_cast<std::size_t>(b)];
            int k = std::clamp(static_cast<int>(std::lround(t.d * N)), 1, N);
            ok = x.onsets == k && x.velocity == 40 + static_cast<int>(std::lround(80.0 * t.v)) &&
                 x.top == static_cast<int>(std::lround(t.r * (P - 1))) && std::abs(x.e - (t.d + t.v + t.r) / 3.0) <= bound + 1e-12;
            // onsets evenly spread: onset j at slot floor(j N / k)
        }
        if (ok) return true;
    }
    return false;
}
bool evenOnsets(const StrategyInput& in, const std::vector<Note>& v) {
    auto e = readEnergy(in, v);
    if (e.empty()) return false;
    int N = perBar(in);
    Tick h = halfBeat(in);
    std::map<int, int> seen;
    for (const auto& n : v) {
        int b = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
        int k = e[static_cast<std::size_t>(b)].onsets, j = seen[b]++;
        if (n.start != barStart(in, b) + ((j * N) / k) * h) return false;
    }
    return true;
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
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), prevEnd = t0;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.start < prevEnd) return "overlap (not monophonic)";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        prevEnd = n.end();
    }
    return prevEnd == t1 ? std::string() : std::string("does not end at the span end");
}

}  // namespace

class TestNarrativeEnergy : public QObject {
    Q_OBJECT
private slots:
    void realisationArithmetic();
    void targetCurvesMatchDeclaredShapes();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestNarrativeEnergy::realisationArithmetic() {
    QCOMPARE(ne::onsetsFor(0.0, 8), 1);   // at least one onset per bar
    QCOMPARE(ne::onsetsFor(0.5, 8), 4);
    QCOMPARE(ne::onsetsFor(1.0, 8), 8);
    QCOMPARE(ne::onsetsFor(0.3, 6), 2);   // round(1.8)
    QCOMPARE(ne::velocityFor(0.0), 40);
    QCOMPARE(ne::velocityFor(1.0), 120);
    QCOMPARE(ne::velocityFor(0.5), 80);
    QCOMPARE(ne::highestRankFor(0.5, 19), 9);
    QCOMPARE(ne::highestRankFor(1.0, 8), 7);
    QVERIFY(std::abs(ne::realisationBound(8, 19) - (1.0 / 8 + 1.0 / 160 + 1.0 / 36) / 3) < 1e-15);
    QCOMPARE(ne::barPosition(0, 8), 0.0625);
    QCOMPARE(ne::piecewiseLinear({0.0, 0.5, 1.0}, {0.0, 1.0, 0.0}, 0.25), 0.5);
    QCOMPARE(ne::piecewiseLinear({0.0, 0.5, 1.0}, {0.0, 1.0, 0.0}, 0.75), 0.5);
    QCOMPARE(ne::piecewiseLinear({0.2, 1.0}, {0.3, 0.9}, 0.0), 0.3);  // clamped
    // the bound holds for every target value: worst case over a fine sweep
    for (int N : {6, 8, 12})
        for (int P : {8, 18, 19})
            for (int i = 0; i <= 1000; ++i) {
                double t = i / 1000.0;
                double e = (static_cast<double>(ne::onsetsFor(t, N)) / N + (ne::velocityFor(t) - 40) / 80.0 + static_cast<double>(ne::highestRankFor(t, P)) / (P - 1)) / 3.0;
                QVERIFY(std::abs(e - t) <= ne::realisationBound(N, P) + 1e-12);
            }
}

void TestNarrativeEnergy::targetCurvesMatchDeclaredShapes() {
    for (const auto& id : kIds)
        for (int K : {8, 24})
            for (std::uint64_t seed = 1; seed <= 10; ++seed) {
                RandomStream rng(seed);
                auto c = ne::targetCurve(id, K, rng);
                QVERIFY(c.ok());
                const auto& t = c.value();
                QCOMPARE(static_cast<int>(t.size()), K);
                bool found = false;
                for (const auto& cand : candidates(id, K)) {
                    bool eq = true;
                    for (int b = 0; b < K; ++b) {
                        const auto& a = t[static_cast<std::size_t>(b)];
                        const auto& x = cand[static_cast<std::size_t>(b)];
                        eq = eq && std::abs(a.density - x.d) < 1e-12 && std::abs(a.dynamics - x.v) < 1e-12 && std::abs(a.reg - x.r) < 1e-12;
                    }
                    found = found || eq;
                }
                QVERIFY2(found, (id + " target is not a declared parameterisation").c_str());
                std::vector<double> e;
                for (const auto& x : t) e.push_back(x.energy());
                int peak = static_cast<int>(std::max_element(e.begin(), e.end()) - e.begin());
                if (id == "ne_delayed_climax") {  // late single peak: rises to it, falls after it
                    QVERIFY(peak >= (K * 3) / 5);
                    for (int b = 1; b <= peak; ++b) QVERIFY(e[static_cast<std::size_t>(b)] >= e[static_cast<std::size_t>(b - 1)]);
                    for (int b = peak + 1; b < K; ++b) QVERIFY(e[static_cast<std::size_t>(b)] <= e[static_cast<std::size_t>(b - 1)]);
                }
                if (id == "ne_controlled_release") {  // high hold, then monotone release to a low end
                    QVERIFY(e.front() >= 0.85);
                    for (int b = 1; b < K; ++b) QVERIFY(e[static_cast<std::size_t>(b)] <= e[static_cast<std::size_t>(b - 1)] + 1e-12);
                    QVERIFY(e.back() <= 0.25);
                }
                if (id == "ne_density_staging") {  // stages: density non-decreasing, constant dynamics and register
                    for (int b = 1; b < K; ++b) QVERIFY(t[static_cast<std::size_t>(b)].density >= t[static_cast<std::size_t>(b - 1)].density);
                    for (const auto& x : t) { QCOMPARE(x.dynamics, 0.5); QCOMPARE(x.reg, 0.5); }
                    QCOMPARE(t.back().density, 1.0);
                }
                if (id == "ne_multiple_climaxes" && K == 24) {  // at least two local maxima, each later peak higher
                    std::vector<double> peaks;
                    for (int b = 1; b + 1 < K; ++b)
                        if (e[static_cast<std::size_t>(b)] > e[static_cast<std::size_t>(b - 1)] && e[static_cast<std::size_t>(b)] >= e[static_cast<std::size_t>(b + 1)])
                            peaks.push_back(e[static_cast<std::size_t>(b)]);
                    QVERIFY(peaks.size() >= 2);
                    for (std::size_t i = 1; i < peaks.size(); ++i) QVERIFY(peaks[i] > peaks[i - 1]);
                }
            }
    // MG-5340: every span from 4 to 64 bars. The target is read at the middle of each bar, so in a short span a dip or a
    // step up can be missing; the description names these spans, and there are no others. A top of equal bars is one peak.
    const auto peaksOf = [](std::uint64_t seed, int bars) {
        RandomStream r(seed);
        const auto curve = ne::targetCurve("ne_multiple_climaxes", bars, r);
        std::vector<double> e, peaks;
        if (curve.ok())
            for (const auto& x : curve.value()) e.push_back(x.energy());
        for (std::size_t b = 0; b < e.size(); ++b) {
            const std::size_t first = b;
            while (b + 1 < e.size() && std::abs(e[b + 1] - e[first]) <= 1e-9) ++b;
            if ((first == 0 || e[first - 1] < e[first]) && (b + 1 == e.size() || e[b + 1] < e[first])) peaks.push_back(e[first]);
        }
        return peaks;
    };
    const std::map<std::size_t, std::set<int>> named = {{2, {4}}, {3, {4, 5, 6, 7, 8, 10}}};
    std::set<std::size_t> counts;
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        const std::size_t count = peaksOf(seed, 64).size();  // the seed decides it first, so it is the same for every span
        QVERIFY(count == 2 || count == 3);
        counts.insert(count);
        for (int bars = 4; bars <= 64; ++bars) {
            const auto peaks = peaksOf(seed, bars);
            bool rises = peaks.size() == count;
            for (std::size_t i = 1; i < peaks.size(); ++i) rises = rises && peaks[i] > peaks[i - 1] + 1e-9;
            QVERIFY2(rises != (named.at(count).count(bars) > 0), qPrintable(QString("%1 bars, seed %2").arg(bars).arg(seed)));
        }
    }
    QCOMPARE(counts.size(), std::size_t{2});  // seeds with two and with three peaks were both seen
    QCOMPARE(GeneratorRegistry::builtin().info("ne_multiple_climaxes").value().description,
             std::string("Two or three energy peaks separated by dips, each peak higher than the previous one. With three peaks over 4 to 8 or "
                         "10 bars, or two over 4, a dip or a step up can be missing."));
    RandomStream rng(1);
    auto u = ne::targetCurve("ne_unknown", 8, rng);
    QVERIFY(!u.ok() && u.error().code == "energy.unknown_strategy");
}

void TestNarrativeEnergy::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("energy"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestNarrativeEnergy::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestNarrativeEnergy::propertiesHoldAcrossSeedsAndContexts() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                QVERIFY2(matchesTarget(id, ni.in, v) && evenOnsets(ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                // the curve realised is exactly the stream's target (same substream as the registry)
                RandomStream sub = RandomStream(seed).substream(id);
                auto target = ne::targetCurve(id, ni.in.bars, sub).value();
                auto e = readEnergy(ni.in, v);
                int P = static_cast<int>(scaleIn(ni.in).size()), N = perBar(ni.in);
                for (int b = 0; b < ni.in.bars; ++b)
                    QVERIFY(std::abs(e[static_cast<std::size_t>(b)].e - target[static_cast<std::size_t>(b)].energy()) <= ne::realisationBound(N, P) + 1e-12);
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
    // Convergence T016: the shapes hold for the energy read from the notes (each component is a monotone function
    // of its target, so monotone targets give monotone realised energy).
    for (const auto& ni : validInputs())
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            int K = ni.in.bars, P = static_cast<int>(scaleIn(ni.in).size()), N = perBar(ni.in);
            double bound = ne::realisationBound(N, P);
            auto climax = readEnergy(ni.in, run("ne_delayed_climax", ni.in, seed));
            QVERIFY(!climax.empty());
            int peak = 0;
            for (int b = 1; b < K; ++b) if (climax[static_cast<std::size_t>(b)].e > climax[static_cast<std::size_t>(peak)].e) peak = b;
            QVERIFY2(peak >= (K * 3) / 5, ni.name.c_str());
            for (int b = 1; b <= peak; ++b) QVERIFY(climax[static_cast<std::size_t>(b)].e >= climax[static_cast<std::size_t>(b - 1)].e - 1e-12);
            for (int b = peak + 1; b < K; ++b) QVERIFY(climax[static_cast<std::size_t>(b)].e <= climax[static_cast<std::size_t>(b - 1)].e + 1e-12);
            auto rel = readEnergy(ni.in, run("ne_controlled_release", ni.in, seed));
            QVERIFY(!rel.empty());
            QVERIFY2(rel.front().e >= 0.85 - bound && rel.back().e <= 0.25 + bound, ni.name.c_str());
            for (int b = 1; b < K; ++b) QVERIFY(rel[static_cast<std::size_t>(b)].e <= rel[static_cast<std::size_t>(b - 1)].e + 1e-12);
        }
}

void TestNarrativeEnergy::propertyMatrixSeparatesStrategies() {
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) {
                    auto v = run(o, ni.in, seed);
                    holds += matchesTarget(id, ni.in, v) && evenOnsets(ni.in, v) ? 1 : 0;
                }
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestNarrativeEnergy::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 3)), std::string("energy.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("energy.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("energy.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 4)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = ne::narrativeEnergyStrategy("ne_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "energy.unknown_strategy");
}

void TestNarrativeEnergy::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ne::narrativeEnergyStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestNarrativeEnergy::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_narrative_energy, TestNarrativeEnergy)
#include "test_narrative_energy.moc"
