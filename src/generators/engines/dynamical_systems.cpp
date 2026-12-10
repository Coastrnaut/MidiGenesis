// MG-238 dynamical-system strategies (see dynamical_systems.h). Original implementation from the published equations.
#include "midigenesis/generators/dynamical_systems.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "midigenesis/core/portable_math.h"
#include "../strategy_support.h"

namespace mg::gen::dyn {

namespace {
constexpr double kTwoPi = 6.283185307179586476925286766559;
constexpr int kStride = 10;

V3 axpy(V3 s, V3 k, double h) { return {s.x + h * k.x, s.y + h * k.y, s.z + h * k.z}; }
template <class F>
V3 rk4(V3 s, double dt, F f) {
    V3 k1 = f(s), k2 = f(axpy(s, k1, dt / 2)), k3 = f(axpy(s, k2, dt / 2)), k4 = f(axpy(s, k3, dt));
    return {s.x + dt / 6 * (k1.x + 2 * k2.x + 2 * k3.x + k4.x), s.y + dt / 6 * (k1.y + 2 * k2.y + 2 * k3.y + k4.y),
            s.z + dt / 6 * (k1.z + 2 * k2.z + 2 * k3.z + k4.z)};
}
template <class F>
std::vector<V3> sampleFlow(V3 s, double dt, int transient, int count, F f) {
    std::vector<V3> v;
    v.reserve(static_cast<std::size_t>(std::max(count, 0)));
    for (int i = 0; i < transient; ++i) s = rk4(s, dt, f);
    for (int k = 0; k < count; ++k) {
        v.push_back(s);
        for (int i = 0; i < kStride; ++i) s = rk4(s, dt, f);
    }
    return v;
}
double wrap(double v) {
    v = std::fmod(v, kTwoPi);
    return v < 0 ? v + kTwoPi : v;
}
}  // namespace

int quantise(double v, double lo, double hi, int levels) {
    v = std::min(std::max(v, lo), hi);
    return std::min(levels - 1, static_cast<int>(std::floor(levels * (v - lo) / (hi - lo))));
}

V3 rosslerDerivative(V3 s) { return {-s.y - s.z, s.x + 0.2 * s.y, 0.2 + s.z * (s.x - 5.7)}; }
V3 thomasDerivative(V3 s) {
    const double b = 0.208186;
    return {pmath::sin(s.y) - b * s.x, pmath::sin(s.z) - b * s.y, pmath::sin(s.x) - b * s.z};
}
std::vector<V3> rosslerSamples(V3 init, int count) { return sampleFlow(init, 0.02, 500, count, rosslerDerivative); }
std::vector<V3> thomasSamples(V3 init, int count) { return sampleFlow(init, 0.05, 400, count, thomasDerivative); }

V2 ikedaStep(V2 s) {
    const double u = 0.9;
    double t = 0.4 - 6.0 / (1.0 + s.x * s.x + s.y * s.y), c = pmath::cos(t), sn = pmath::sin(t);
    return {1.0 + u * (s.x * c - s.y * sn), u * (s.x * sn + s.y * c)};
}
std::vector<V2> ikedaOrbit(V2 s, int count) {
    for (int i = 0; i < 100; ++i) s = ikedaStep(s);
    std::vector<V2> v;
    for (int k = 0; k < count; ++k) { v.push_back(s); s = ikedaStep(s); }
    return v;
}

std::vector<int> tentOrbit(int q, int p, int count) {
    std::vector<int> v;
    for (int k = 0; k < count; ++k) { v.push_back(p); p = q - std::abs(q - 2 * p); }
    return v;
}

std::vector<double> circleLift(double theta, double omega, double k, int count) {
    std::vector<double> v{theta};
    for (int i = 0; i < count; ++i) { theta = theta + omega - k / kTwoPi * pmath::sin(kTwoPi * theta); v.push_back(theta); }
    return v;
}

V2 standardStep(V2 s, double k) {
    double p = wrap(s.y + k * pmath::sin(s.x));
    return {wrap(s.x + p), p};
}
std::vector<V2> standardOrbit(V2 s, double k, int count) {
    std::vector<V2> v{s};
    for (int i = 0; i < count; ++i) { s = standardStep(s, k); v.push_back(s); }
    return v;
}

V3 rosslerInit(int i) { return {1.0 + i / 8.0, 1.0, 0.0}; }
V3 thomasInit(int i) { return {0.1 + 0.1 * i, -0.2, 0.3}; }
V2 ikedaInit(int i) { return {0.05 * i, 0.1}; }
V2 standardInit(int i) { return {kTwoPi * (i + 0.5) / 16.0, kTwoPi * ((5 * i) % 16 + 0.5) / 16.0}; }
const std::vector<int>& tentDenominators() { static const std::vector<int> v = {11, 13, 19, 23, 25, 27, 29, 31}; return v; }
const std::vector<double>& circleOmegas() { static const std::vector<double> v = {0.30, 0.38, 0.42, 0.50, 0.58, 0.62}; return v; }
const std::vector<double>& standardKs() { static const std::vector<double> v = {0.6, 0.97, 1.5}; return v; }

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, t1 = 0;
    int steps = 0, mid = 0;
    Tick at(int k) const { return t0 + k * h; }
};

std::vector<int> scaleIn(const StrategyInput& in, int lo, int hi) {
    std::vector<int> v;
    for (int p : scalePitches(in)) if (p >= lo && p <= hi) v.push_back(p);
    return v;
}
std::vector<int> tonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    auto pcs = chordPcs(in, t);
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
template <class T> T at(const std::vector<T>& v, int i) { return v[static_cast<std::size_t>(i)]; }
bool finite(const V3& s) { return std::isfinite(s.x) && std::isfinite(s.y) && std::isfinite(s.z); }
bool finite(const V2& s) { return std::isfinite(s.x) && std::isfinite(s.y); }

// Lower zone: scale rank of quantised x; spikes (z > 1): upper-zone chord tone at the quantised z rank.
RV rosslerSpikes(const Grid& g, RandomStream& rng) {
    auto s = rosslerSamples(rosslerInit(pick(rng, 16)), g.steps);
    auto low = scaleIn(g.in, g.in.low, g.mid - 1);
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        const V3& p = at(s, k);
        if (!finite(p)) return RV::fail("dynamical.diverged", "Rossler orbit is not finite");
        Tick t = g.at(k);
        out.push_back(mk(t, g.h, at(low, quantise(p.x, -12, 12, static_cast<int>(low.size()))), 84));
        if (p.z > 1.0) {
            auto up = tonesIn(g.in, t, g.mid, g.in.high);
            if (!up.empty()) out.push_back(mk(t, g.h, at(up, quantise(p.z, 1, 25, static_cast<int>(up.size()))), 100));
        }
    }
    return out;
}

// Register thirds; the largest coordinate chooses the third, its quantised value the scale rank inside it.
RV thomasRotation(const Grid& g, RandomStream& rng) {
    auto s = thomasSamples(thomasInit(pick(rng, 16)), g.steps);
    int span1 = g.in.high - g.in.low + 1, b1 = g.in.low + span1 / 3, b2 = g.in.low + 2 * span1 / 3;
    const std::vector<int> zones[3] = {scaleIn(g.in, g.in.low, b1 - 1), scaleIn(g.in, b1, b2 - 1), scaleIn(g.in, b2, g.in.high)};
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        const V3& p = at(s, k);
        if (!finite(p)) return RV::fail("dynamical.diverged", "Thomas orbit is not finite");
        const double c[3] = {p.x, p.y, p.z};
        int j = 0;
        for (int q = 1; q < 3; ++q) if (c[q] > c[j]) j = q;
        const auto& z = zones[j];
        out.push_back(mk(g.at(k), g.h, at(z, quantise(c[j], -5, 5, static_cast<int>(z.size()))), 76 + 8 * j));
    }
    return out;
}

// Pitch rank from x, velocity 50 + quantised y (64 levels).
RV ikedaDynamics(const Grid& g, RandomStream& rng) {
    auto o = ikedaOrbit(ikedaInit(pick(rng, 16)), g.steps);
    auto sp = scalePitches(g.in);
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        const V2& p = at(o, k);
        if (!finite(p)) return RV::fail("dynamical.diverged", "Ikeda orbit is not finite");
        out.push_back(mk(g.at(k), g.h, at(sp, quantise(p.x, -0.6, 1.9, static_cast<int>(sp.size()))), 50 + quantise(p.y, -2.5, 1.0, 64)));
    }
    return out;
}

// Exact rational tent orbit: IOI 1 + floor(4p / q) half beats, scale rank floor(p |S| / q); legato, last note cut.
RV tentRationalRhythm(const Grid& g, RandomStream& rng) {
    int q = at(tentDenominators(), pick(rng, tentDenominators().size()));
    int p0 = 1 + pick(rng, static_cast<std::size_t>(q - 1));
    auto orbit = tentOrbit(q, p0, g.steps);  // at most one note per step, so g.steps terms suffice
    auto sp = scalePitches(g.in);
    int P = static_cast<int>(sp.size());
    Notes out;
    Tick t = g.t0;
    for (int k = 0; t < g.t1 && k < g.steps; ++k) {
        int p = at(orbit, k);
        Tick ioi = (1 + 4 * p / q) * g.h;
        out.push_back(mk(t, std::min(ioi, g.t1 - t), at(sp, p * P / q), (t - g.t0) % (2 * g.h) == 0 ? 92 : 80));
        t += ioi;
    }
    return out;
}

// A note on step k when the lift passes an integer between k and k + 1; upward chord-tone cycle.
RV circleMapLock(const Grid& g, RandomStream& rng) {
    double omega = at(circleOmegas(), pick(rng, circleOmegas().size()));
    auto th = circleLift(pick(rng, 16) / 16.0, omega, 0.95, g.steps);
    Notes out;
    int c = 0;
    for (int k = 0; k < g.steps; ++k) {
        double a = th[static_cast<std::size_t>(k)], b = th[static_cast<std::size_t>(k) + 1];
        if (!std::isfinite(b)) return RV::fail("dynamical.diverged", "circle-map orbit is not finite");
        if (std::floor(b) > std::floor(a)) {
            auto ct = tonesIn(g.in, g.at(k), g.in.low, g.in.high);
            out.push_back(mk(g.at(k), g.h, ct[static_cast<std::size_t>(c++) % ct.size()], 90));
        }
    }
    return out;
}

// Dyads: lower-zone scale rank from the angle, upper-zone scale rank from the momentum.
RV standardMapTwoVoice(const Grid& g, RandomStream& rng) {
    double K = at(standardKs(), pick(rng, standardKs().size()));
    auto o = standardOrbit(standardInit(pick(rng, 16)), K, g.steps);
    auto low = scaleIn(g.in, g.in.low, g.mid - 1), up = scaleIn(g.in, g.mid, g.in.high);
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        const V2& p = at(o, k);
        if (!finite(p)) return RV::fail("dynamical.diverged", "standard-map orbit is not finite");
        out.push_back(mk(g.at(k), g.h, at(low, quantise(p.x, 0, kTwoPi, static_cast<int>(low.size()))), 82));
        out.push_back(mk(g.at(k), g.h, at(up, quantise(p.y, 0, kTwoPi, static_cast<int>(up.size()))), 72));
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"ds_rossler_spikes", rosslerSpikes},         {"ds_thomas_rotation", thomasRotation},
        {"ds_ikeda_dynamics", ikedaDynamics},         {"ds_tent_rational_rhythm", tentRationalRhythm},
        {"ds_circle_map_lock", circleMapLock},        {"ds_standard_map_two_voice", standardMapTwoVoice},
    };
    return m;
}
}  // namespace

RV dynamicalStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("dynamical.unknown_strategy", "no dynamical-system strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("dynamical.infeasible", "dynamical-system strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("dynamical.infeasible", "dynamical-system strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    if ((g.t1 - g.t0) / g.h > kMaxSteps) return RV::fail("dynamical.budget", "dynamical-system strategies render at most 8192 half-beat steps");
    g.steps = static_cast<int>((g.t1 - g.t0) / g.h);
    g.mid = in.low + (in.high - in.low) / 2;
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerDynamicalSystemStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"ds_rossler_spikes", "Rossler spikes",
         "Rossler x as a lower scale line; the attractor's z spikes add upper chord-tone accents.", "Rossler (1976) flow, RK4"},
        {"ds_thomas_rotation", "Thomas rotation",
         "The largest coordinate of Thomas' cyclically symmetric flow picks one of three register thirds.", "Thomas (1999) cyclically symmetric flow, RK4"},
        {"ds_ikeda_dynamics", "Ikeda dynamics",
         "Ikeda map x sets the scale pitch and y the velocity of a steady line.", "Ikeda (1979) ring-cavity map, planar form (Hammel, Jones, Moloney 1985)"},
        {"ds_tent_rational_rhythm", "Tent rational rhythm",
         "Exact rational tent-map orbit sets inter-onset times (1-4 half beats) and pitch: an eventually periodic rhythm.", "tent map on exact rationals (one-dimensional maps, May 1976)"},
        {"ds_circle_map_lock", "Circle-map lock",
         "Onsets where the sine circle map's lift passes an integer: mode-locked rhythms on chord tones.", "sine circle map, mode locking (Jensen, Bak, Bohr 1983)"},
        {"ds_standard_map_two_voice", "Standard-map two voice",
         "Dyads from the Chirikov standard map: angle in the lower voice, momentum in the upper voice.", "Chirikov (1979) standard map"},
    };
    // RP-179 (C20): the Thomas, Ikeda, circle-map and standard-map engines use mg::pmath sin/cos (bit-identical on every
    // conforming platform) instead of the C library. Only ds_ikeda_dynamics changed its catalog fixture output, so it is
    // version 2 (v1 fixture sha256 ad63fb7e62844daa7e5c3556f96e282d2effde2cb5d7568a515c5a45a2dc434c, computed with the
    // MSVC UCRT std::sin/std::cos); the other three kept their fixture bytes and stay version 1.
    for (const auto& d : defs) {
        std::string id = d.id;
        StrategyInfo info = makeInfo(d.id, d.name, "chaos", {TrackRole::Lead}, d.desc, std::string(d.src) + "; original implementation");
        if (id == "ds_ikeda_dynamics") info.version = 2;
        addStrategy(r, std::move(info),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return dynamicalStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::dyn
