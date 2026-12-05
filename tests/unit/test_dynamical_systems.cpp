// MG-238 acceptance: six finite, bounded, deterministic dynamical-system strategies. Each system is checked against an
// independent numeric reference written here (a second integrator at a tenth of the step, a complex-number
// formulation, analytic special cases and exact identities). Each strategy's mapping is then re-derived from the
// exposed system, must hold over seeds and metres, and must fail for the other strategies and for the existing chaos
// and stochastic strategies it could be confused with. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <complex>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/dynamical_systems.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ds = mg::gen::dyn;

namespace {

const double kTwoPi = 6.283185307179586476925286766559;
const std::vector<std::string> kIds = {"ds_rossler_spikes", "ds_thomas_rotation", "ds_ikeda_dynamics",
                                       "ds_tent_rational_rhythm", "ds_circle_map_lock", "ds_standard_map_two_voice"};
const std::vector<std::string> kExisting = {"rossler_melody", "lorenz_two_voice", "logistic_melody",
                                            "tent_map_rhythm", "henon_melody", "poisson_onsets"};

// ---- independent references ----
using F3 = std::function<ds::V3(const ds::V3&)>;
ds::V3 refRk4(ds::V3 s, double dt, const F3& f) {  // written independently of the generator
    auto add = [](ds::V3 a, ds::V3 b, double k) { return ds::V3{a.x + k * b.x, a.y + k * b.y, a.z + k * b.z}; };
    ds::V3 k1 = f(s), k2 = f(add(s, k1, dt / 2)), k3 = f(add(s, k2, dt / 2)), k4 = f(add(s, k3, dt));
    return {s.x + dt / 6 * (k1.x + 2 * k2.x + 2 * k3.x + k4.x), s.y + dt / 6 * (k1.y + 2 * k2.y + 2 * k3.y + k4.y),
            s.z + dt / 6 * (k1.z + 2 * k2.z + 2 * k3.z + k4.z)};
}
ds::V3 refRossler(const ds::V3& s) { return {-s.y - s.z, s.x + 0.2 * s.y, 0.2 + s.z * (s.x - 5.7)}; }
ds::V3 refThomas(const ds::V3& s) { const double b = 0.208186; return {std::sin(s.y) - b * s.x, std::sin(s.z) - b * s.y, std::sin(s.x) - b * s.z}; }
// Samples at the generator's times (transient T steps of dt, then every `stride` steps), integrated at dt / 10.
std::vector<ds::V3> refFlow(ds::V3 s, double dt, int transient, int stride, int count, const F3& f) {
    std::vector<ds::V3> v;
    double h = dt / 10;
    for (int i = 0; i < transient * 10; ++i) s = refRk4(s, h, f);
    for (int k = 0; k < count; ++k) {
        v.push_back(s);
        for (int i = 0; i < stride * 10; ++i) s = refRk4(s, h, f);
    }
    return v;
}
std::complex<double> refIkeda(std::complex<double> z) {
    double t = 0.4 - 6.0 / (1.0 + std::norm(z));
    return 1.0 + 0.9 * z * std::exp(std::complex<double>(0.0, t));
}
double wrapDiff(double d) {  // difference on the circle, in (-pi, pi]
    while (d > kTwoPi / 2) d -= kTwoPi;
    while (d <= -kTwoPi / 2) d += kTwoPi;
    return d;
}
int quant(double v, double lo, double hi, int levels) {
    v = std::min(std::max(v, lo), hi);
    return std::min(levels - 1, static_cast<int>(std::floor(levels * (v - lo) / (hi - lo))));
}

// ---- musical helpers ----
Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int totalSteps(const StrategyInput& in) { return static_cast<int>((barStart(in, in.bars) - barStart(in, 0)) / halfBeat(in)); }
int midOf(const StrategyInput& in) { return in.low + (in.high - in.low) / 2; }
std::vector<int> scaleIn(const StrategyInput& in, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
std::vector<int> tonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (chordTone(in, t, p)) v.push_back(p);
    return v;
}
using Key = std::tuple<Tick, Tick, int, int>;  // start, duration, pitch, velocity (-1 = not compared)
std::vector<Key> keys(const std::vector<Note>& v, bool withVelocity) {
    std::vector<Key> k;
    for (const auto& n : v) k.emplace_back(n.start, n.duration, n.pitch, withVelocity ? n.velocity : -1);
    std::sort(k.begin(), k.end());
    return k;
}
bool same(std::vector<Key> expected, const std::vector<Note>& v, bool withVelocity = false) {
    std::sort(expected.begin(), expected.end());
    return expected == keys(v, withVelocity);
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfBeat(in);
    std::set<std::pair<Tick, int>> seen;
    std::map<Tick, int> perOnset;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-beat grid at " + std::to_string(n.start);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch at an onset";
        if (++perOnset[n.start] > 2) return "more than two notes at an onset";
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["ds_rossler_spikes"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in), mid = midOf(in);
        Tick h = halfBeat(in);
        auto low = scaleIn(in, in.low, mid - 1);
        for (int i = 0; i < 16; ++i) {
            auto s = ds::rosslerSamples(ds::rosslerInit(i), S);
            std::vector<Key> e;
            for (int k = 0; k < S; ++k) {
                Tick t = barStart(in, 0) + k * h;
                e.emplace_back(t, h, low[static_cast<std::size_t>(quant(s[static_cast<std::size_t>(k)].x, -12, 12, static_cast<int>(low.size())))], -1);
                if (s[static_cast<std::size_t>(k)].z > 1.0) {
                    auto up = tonesIn(in, t, mid, in.high);
                    e.emplace_back(t, h, up[static_cast<std::size_t>(quant(s[static_cast<std::size_t>(k)].z, 1, 25, static_cast<int>(up.size())))], -1);
                }
            }
            if (same(e, v)) return true;
        }
        return false;
    };
    m["ds_thomas_rotation"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in), span1 = in.high - in.low + 1;
        int b1 = in.low + span1 / 3, b2 = in.low + 2 * span1 / 3;
        std::vector<std::vector<int>> zones = {scaleIn(in, in.low, b1 - 1), scaleIn(in, b1, b2 - 1), scaleIn(in, b2, in.high)};
        Tick h = halfBeat(in);
        for (int i = 0; i < 16; ++i) {
            auto s = ds::thomasSamples(ds::thomasInit(i), S);
            std::vector<Key> e;
            for (int k = 0; k < S; ++k) {
                const auto& p = s[static_cast<std::size_t>(k)];
                double c[3] = {p.x, p.y, p.z};
                int j = 0;
                for (int q = 1; q < 3; ++q) if (c[q] > c[j]) j = q;
                const auto& z = zones[static_cast<std::size_t>(j)];
                e.emplace_back(barStart(in, 0) + k * h, h, z[static_cast<std::size_t>(quant(c[j], -5, 5, static_cast<int>(z.size())))], -1);
            }
            if (same(e, v)) return true;
        }
        return false;
    };
    m["ds_ikeda_dynamics"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in);
        Tick h = halfBeat(in);
        auto sp = scaleIn(in, in.low, in.high);
        for (int i = 0; i < 16; ++i) {
            auto o = ds::ikedaOrbit(ds::ikedaInit(i), S);
            std::vector<Key> e;
            for (int k = 0; k < S; ++k) {
                const auto& p = o[static_cast<std::size_t>(k)];
                e.emplace_back(barStart(in, 0) + k * h, h, sp[static_cast<std::size_t>(quant(p.x, -0.6, 1.9, static_cast<int>(sp.size())))], 50 + quant(p.y, -2.5, 1.0, 64));
            }
            if (same(e, v, true)) return true;
        }
        return false;
    };
    m["ds_tent_rational_rhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in);
        Tick h = halfBeat(in), t1 = barStart(in, in.bars);
        auto sp = scaleIn(in, in.low, in.high);
        int P = static_cast<int>(sp.size());
        for (int q : {11, 13, 19, 23, 25, 27, 29, 31})
            for (int p0 = 1; p0 < q; ++p0) {
                std::vector<Key> e;
                int p = p0;
                for (Tick t = barStart(in, 0); t < t1;) {
                    Tick ioi = (1 + 4 * p / q) * h;
                    e.emplace_back(t, std::min(ioi, t1 - t), sp[static_cast<std::size_t>(p * P / q)], -1);
                    t += ioi;
                    p = 2 * p <= q ? 2 * p : 2 * q - 2 * p;  // independent piecewise form
                    if (static_cast<int>(e.size()) > S) break;
                }
                if (same(e, v)) return true;
            }
        return false;
    };
    m["ds_circle_map_lock"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in);
        Tick h = halfBeat(in);
        for (double omega : {0.30, 0.38, 0.42, 0.50, 0.58, 0.62})
            for (int i = 0; i < 16; ++i) {
                auto th = ds::circleLift(i / 16.0, omega, 0.95, S);
                std::vector<Key> e;
                int c = 0;
                for (int k = 0; k < S; ++k)
                    if (std::floor(th[static_cast<std::size_t>(k) + 1]) > std::floor(th[static_cast<std::size_t>(k)])) {
                        Tick t = barStart(in, 0) + k * h;
                        auto ct = tonesIn(in, t, in.low, in.high);
                        e.emplace_back(t, h, ct[static_cast<std::size_t>(c++) % ct.size()], -1);
                    }
                if (c != static_cast<int>(std::floor(th.back()) - std::floor(th.front()))) return false;  // exact crossing count
                if (same(e, v)) return true;
            }
        return false;
    };
    m["ds_standard_map_two_voice"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int S = totalSteps(in), mid = midOf(in);
        Tick h = halfBeat(in);
        auto low = scaleIn(in, in.low, mid - 1), up = scaleIn(in, mid, in.high);
        for (double K : {0.6, 0.97, 1.5})
            for (int i = 0; i < 16; ++i) {
                auto o = ds::standardOrbit(ds::standardInit(i), K, S);
                std::vector<Key> e;
                for (int k = 0; k < S; ++k) {
                    const auto& p = o[static_cast<std::size_t>(k)];
                    Tick t = barStart(in, 0) + k * h;
                    e.emplace_back(t, h, low[static_cast<std::size_t>(quant(p.x, 0, kTwoPi, static_cast<int>(low.size())))], -1);
                    e.emplace_back(t, h, up[static_cast<std::size_t>(quant(p.y, 0, kTwoPi, static_cast<int>(up.size())))], -1);
                }
                if (same(e, v)) return true;
            }
        return false;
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
double maxDiff(const ds::V3& a, const ds::V3& b) { return std::max({std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)}); }

}  // namespace

class TestDynamicalSystems : public QObject {
    Q_OBJECT
private slots:
    void quantiserBoundaries();
    void flowsMatchFineStepReference();
    void thomasCyclicSymmetryIsExact();
    void rosslerEquilibriumStays();
    void ikedaMatchesComplexFormAndContractsArea();
    void tentMapIsExactRational();
    void circleMapReferences();
    void standardMapReferences();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestDynamicalSystems::quantiserBoundaries() {
    QCOMPARE(ds::quantise(-1.0, 0.0, 1.0, 4), 0);
    QCOMPARE(ds::quantise(0.0, 0.0, 1.0, 4), 0);
    QCOMPARE(ds::quantise(0.25, 0.0, 1.0, 4), 1);
    QCOMPARE(ds::quantise(0.7499, 0.0, 1.0, 4), 2);
    QCOMPARE(ds::quantise(1.0, 0.0, 1.0, 4), 3);
    QCOMPARE(ds::quantise(9.0, 0.0, 1.0, 4), 3);
    for (double v = -3; v <= 3; v += 0.01) QCOMPARE(ds::quantise(v, -2.0, 2.0, 7), quant(v, -2.0, 2.0, 7));
}

void TestDynamicalSystems::flowsMatchFineStepReference() {
    for (int i : {0, 7, 15}) {
        auto a = ds::rosslerSamples(ds::rosslerInit(i), 40);
        auto r = refFlow(ds::rosslerInit(i), 0.02, 500, 10, 40, refRossler);
        for (int k = 0; k < 40; ++k)
            QVERIFY2(maxDiff(a[static_cast<std::size_t>(k)], r[static_cast<std::size_t>(k)]) <= 1e-4, ("rossler sample " + std::to_string(k)).c_str());
        auto b = ds::thomasSamples(ds::thomasInit(i), 40);
        auto t = refFlow(ds::thomasInit(i), 0.05, 400, 10, 40, refThomas);
        for (int k = 0; k < 40; ++k)
            QVERIFY2(maxDiff(b[static_cast<std::size_t>(k)], t[static_cast<std::size_t>(k)]) <= 1e-4, ("thomas sample " + std::to_string(k)).c_str());
    }
    // the exposed derivatives are the published vector fields
    ds::V3 p{0.3, -1.2, 2.5};
    QVERIFY(maxDiff(ds::rosslerDerivative(p), refRossler(p)) < 1e-15);
    QVERIFY(maxDiff(ds::thomasDerivative(p), refThomas(p)) < 1e-15);
}

void TestDynamicalSystems::thomasCyclicSymmetryIsExact() {
    for (int i = 0; i < 16; ++i) {
        ds::V3 s = ds::thomasInit(i);
        auto a = ds::thomasSamples(s, 64);
        auto b = ds::thomasSamples({s.y, s.z, s.x}, 64);
        for (std::size_t k = 0; k < a.size(); ++k) {
            QCOMPARE(b[k].x, a[k].y);
            QCOMPARE(b[k].y, a[k].z);
            QCOMPARE(b[k].z, a[k].x);
        }
    }
}

void TestDynamicalSystems::rosslerEquilibriumStays() {
    const double a = 0.2, b = 0.2, c = 5.7;
    double x = (c - std::sqrt(c * c - 4 * a * b)) / 2;
    ds::V3 eq{x, -x / a, x / a};
    QVERIFY(maxDiff(refRossler(eq), {0, 0, 0}) < 1e-12);
    for (const auto& s : ds::rosslerSamples(eq, 5)) QVERIFY(maxDiff(s, eq) < 1e-9);
}

void TestDynamicalSystems::ikedaMatchesComplexFormAndContractsArea() {
    for (int i = 0; i < 16; ++i) {
        ds::V2 s = ds::ikedaInit(i);
        std::complex<double> z(s.x, s.y);
        for (int k = 0; k < 20; ++k) {
            s = ds::ikedaStep(s);
            z = refIkeda(z);
            QVERIFY2(std::abs(s.x - z.real()) <= 1e-9 && std::abs(s.y - z.imag()) <= 1e-9, ("ikeda iterate " + std::to_string(k)).c_str());
        }
    }
    // Jacobian determinant = u^2 = 0.81 everywhere (central differences)
    const double e = 1e-6;
    for (double x = -0.5; x <= 1.8; x += 0.23)
        for (double y = -2.3; y <= 0.8; y += 0.31) {
            auto fx1 = ds::ikedaStep({x + e, y}), fx0 = ds::ikedaStep({x - e, y}), fy1 = ds::ikedaStep({x, y + e}), fy0 = ds::ikedaStep({x, y - e});
            double a = (fx1.x - fx0.x) / (2 * e), b = (fy1.x - fy0.x) / (2 * e), c = (fx1.y - fx0.y) / (2 * e), d = (fy1.y - fy0.y) / (2 * e);
            QVERIFY2(std::abs(a * d - b * c - 0.81) <= 1e-5, "ikeda area contraction");
        }
    // the orbit after the transient is the 100-step iterate
    ds::V2 s = ds::ikedaInit(3);
    for (int k = 0; k < 100; ++k) s = ds::ikedaStep(s);
    auto o = ds::ikedaOrbit(ds::ikedaInit(3), 4);
    QCOMPARE(o.front().x, s.x);
    QCOMPARE(o.front().y, s.y);
}

void TestDynamicalSystems::tentMapIsExactRational() {
    QCOMPARE(ds::tentOrbit(5, 2, 5), (std::vector<int>{2, 4, 2, 4, 2}));
    QCOMPARE(ds::tentOrbit(7, 2, 6), (std::vector<int>{2, 4, 6, 2, 4, 6}));
    for (int q : {11, 13, 19, 23, 25, 27, 29, 31})
        for (int p0 = 1; p0 < q; ++p0) {
            auto o = ds::tentOrbit(q, p0, 200);
            QCOMPARE(o.front(), p0);
            double x = static_cast<double>(p0) / q;
            for (std::size_t k = 0; k + 1 < o.size(); ++k) {
                int p = o[k];
                QVERIFY(p >= 1 && p <= q - 1);
                QCOMPARE(o[k + 1], 2 * p <= q ? 2 * p : 2 * q - 2 * p);
                if (k < 20) { QVERIFY(std::abs(x * q - p) <= 1e-6); x = x < 0.5 ? 2 * x : 2 - 2 * x; }
            }
            // eventually periodic: with q - 1 states, some value repeats within the first q terms
            std::set<int> seen(o.begin(), o.begin() + q);
            QVERIFY(static_cast<int>(seen.size()) < q);
        }
}

void TestDynamicalSystems::circleMapReferences() {
    auto r = ds::circleLift(0.3, 0.42, 0.0, 50);  // K = 0: rigid rotation
    QCOMPARE(static_cast<int>(r.size()), 51);
    for (int k = 0; k <= 50; ++k) QVERIFY(std::abs(r[static_cast<std::size_t>(k)] - (0.3 + k * 0.42)) <= 1e-9);
    for (double omega : {0.30, 0.38, 0.42, 0.50, 0.58, 0.62})
        for (int i = 0; i < 16; ++i) {
            auto th = ds::circleLift(i / 16.0, omega, 0.95, 400);
            for (std::size_t k = 0; k + 1 < th.size(); ++k) {
                QVERIFY(th[k + 1] > th[k]);        // strictly increasing lift (K < 1)
                QVERIFY(th[k + 1] - th[k] < 1.0);  // at most one integer crossing per step
            }
        }
    auto lock = ds::circleLift(0.0, 0.5, 0.95, 50);  // period-2 lock from theta = 0
    for (int k = 0; k <= 50; ++k) QVERIFY(std::abs(lock[static_cast<std::size_t>(k)] - 0.5 * k) <= 1e-9);
}

void TestDynamicalSystems::standardMapReferences() {
    auto o = ds::standardOrbit({1.0, 0.7}, 0.0, 30);  // K = 0: constant momentum, angle advances by it
    for (int k = 0; k <= 30; ++k) {
        QVERIFY(std::abs(o[static_cast<std::size_t>(k)].y - 0.7) <= 1e-9);
        QVERIFY(std::abs(wrapDiff(o[static_cast<std::size_t>(k)].x - (1.0 + 0.7 * k))) <= 1e-9);
    }
    for (double K : {0.6, 0.97, 1.5})
        for (int i = 0; i < 16; ++i) {  // independent implementation
            ds::V2 s = ds::standardInit(i);
            auto orb = ds::standardOrbit(s, K, 20);
            double th = s.x, p = s.y;
            for (int k = 0; k <= 20; ++k) {
                QVERIFY(std::abs(wrapDiff(orb[static_cast<std::size_t>(k)].x - th)) <= 1e-9 && std::abs(wrapDiff(orb[static_cast<std::size_t>(k)].y - p)) <= 1e-9);
                QVERIFY(orb[static_cast<std::size_t>(k)].x >= 0 && orb[static_cast<std::size_t>(k)].x < kTwoPi && orb[static_cast<std::size_t>(k)].y >= 0 && orb[static_cast<std::size_t>(k)].y < kTwoPi);
                p = std::fmod(p + K * std::sin(th), kTwoPi); if (p < 0) p += kTwoPi;
                th = std::fmod(th + p, kTwoPi); if (th < 0) th += kTwoPi;
            }
            // area preservation: Jacobian determinant 1 (central differences on the circle)
            const double e = 1e-6;
            auto f = [&](double a, double b) { return ds::standardStep({a, b}, K); };
            double x = 0.4 + 0.33 * i, y = 0.2 + 0.37 * i;
            x = std::fmod(x, kTwoPi); y = std::fmod(y, kTwoPi);
            auto ax = f(x + e, y), bx = f(x - e, y), ay = f(x, y + e), by = f(x, y - e);
            double j11 = wrapDiff(ax.x - bx.x) / (2 * e), j12 = wrapDiff(ay.x - by.x) / (2 * e);
            double j21 = wrapDiff(ax.y - bx.y) / (2 * e), j22 = wrapDiff(ay.y - by.y) / (2 * e);
            QVERIFY2(std::abs(j11 * j22 - j12 * j21 - 1.0) <= 1e-5, "standard map area preservation");
        }
}

void TestDynamicalSystems::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("chaos"));
        // RP-179 (C20): ds_ikeda_dynamics is version 2 (portable sin/cos changed its fixture output).
        QCOMPARE(info.value().version, id == "ds_ikeda_dynamics" ? 2 : 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestDynamicalSystems::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestDynamicalSystems::propertiesHoldAcrossSeedsAndContexts() {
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

void TestDynamicalSystems::propertyMatrixSeparatesStrategies() {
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

void TestDynamicalSystems::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("dynamical.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("dynamical.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("dynamical.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = ds::dynamicalStrategy("ds_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "dynamical.unknown_strategy");
}

void TestDynamicalSystems::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ds::dynamicalStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestDynamicalSystems::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_dynamical_systems, TestDynamicalSystems)
#include "test_dynamical_systems.moc"
