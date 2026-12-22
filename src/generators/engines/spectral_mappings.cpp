// MG-242 spectral and acoustic mapping strategies (see spectral_mappings.h). Original implementation of idealised,
// published physics; fixed evaluation order so every value is reproducible.
#include "midigenesis/generators/spectral_mappings.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::sac {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

double noteFrequency(double note) { return 440.0 * pmath::exp2((note - 69.0) / 12.0); }

Quantized quantize(double hz) {
    double m = 69.0 + 12.0 * pmath::log2(hz / 440.0);
    int note = static_cast<int>(std::floor(m + 0.5));
    return {note, 100.0 * (m - note)};
}

double partialFrequency(double f0, int n, double B) { return n * f0 * pmath::sqrt(1.0 + B * n * n); }

std::vector<Partial> admissiblePartials(double f0, double B, int low, int high) {
    std::vector<Partial> v;
    std::set<int> seen;
    for (int n = 1; n <= kMaxPartial; ++n) {
        double hz = partialFrequency(f0, n, B);
        auto q = quantize(hz);
        if (q.note < low || q.note > high || std::abs(q.cents) > kToleranceCents || seen.count(q.note)) continue;
        seen.insert(q.note);
        v.push_back({n, hz, q.note, q.cents});
    }
    return v;
}

int virtualFundamental(int rootPc, int low) {
    int best = -1;
    for (int p = 0; p <= low - 24; ++p) if (theory::pc(p) == theory::pc(rootPc)) best = p;
    return best;
}

double modeShape(int n, double x) { return pmath::sin(n * kPi * x); }
double beatFrequency(double f1, double f2) { return std::abs(f1 - f2); }

const std::vector<double>& stiffnessFixture() { static const std::vector<double> v = {0.0004, 0.0008, 0.0016}; return v; }
const std::vector<std::pair<int, int>>& periodPairs() {
    static const std::vector<std::pair<int, int>> v = {{2, 3}, {3, 4}, {3, 5}, {2, 5}, {4, 5}};
    return v;
}
const std::vector<int>& detuningCents() { static const std::vector<int> v = {3, 5, 8}; return v; }
const std::vector<double>& initialPhases() { static const std::vector<double> v = {0.0, 0.25, 0.5, 0.75}; return v; }

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, t1 = 0;
    int N = 0, steps = 0;
    Tick at(int k) const { return t0 + k * h; }
};
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
int rootPc(const Grid& g, Tick t) { return chordPcs(g.in, t)[0]; }
// In-register note with pitch class pcl nearest (low + high) / 2, ties to the lower note.
int nearMiddle(const Grid& g, int pcl) {
    int best = -1;
    double mid = (g.in.low + g.in.high) / 2.0;
    for (int p = g.in.low; p <= g.in.high; ++p)
        if (theory::pc(p) == theory::pc(pcl) && (best < 0 || std::abs(p - mid) < std::abs(best - mid))) best = p;
    return best;
}
Result<std::vector<Partial>> barPartials(const Grid& g, int b, double B, std::size_t minCount) {
    using R = Result<std::vector<Partial>>;
    int p0 = virtualFundamental(rootPc(g, g.at(b * g.N)), g.in.low);
    if (p0 < 0) return R::fail("spectral.infeasible", "the register is too low for a virtual fundamental two octaves below it");
    auto a = admissiblePartials(noteFrequency(p0), B, g.in.low, g.in.high);
    if (a.size() < minCount) return R::fail("spectral.infeasible", "too few admissible partials in the register");
    return a;
}

// Each bar cycles through the first c partials in rank order (amplitude 1/n), velocity proportional to amplitude.
RV partialRanking(const Grid& g, RandomStream& rng) {
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        auto a = barPartials(g, b, 0.0, 3);
        if (!a) return a.error();
        const auto& A = a.value();
        int c = 3 + pick(rng, static_cast<std::size_t>(std::min<int>(8, static_cast<int>(A.size())) - 2));
        for (int j = 0; j < g.N; ++j) {
            const Partial& p = A[static_cast<std::size_t>(j % c)];
            out.push_back(mk(g.at(b * g.N + j), g.h, p.note, 40 + static_cast<int>(std::lround(80.0 * A[0].n / p.n))));
        }
    }
    return out;
}

// One stiffness per run; each bar sweeps cyclically upward through all admissible stiff-string partials.
RV inharmonicPartials(const Grid& g, RandomStream& rng) {
    double B = stiffnessFixture()[static_cast<std::size_t>(pick(rng, stiffnessFixture().size()))];
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        auto a = barPartials(g, b, B, 2);
        if (!a) return a.error();
        const auto& A = a.value();
        int L = static_cast<int>(A.size()), o = pick(rng, A.size());
        for (int j = 0; j < g.N; ++j) {
            int idx = (o + j) % L;
            out.push_back(mk(g.at(b * g.N + j), g.h, A[static_cast<std::size_t>(idx)].note, idx == 0 ? 84 : 70));
        }
    }
    return out;
}

// Standing wave: mode shape sampled at slot centres times cos(2 pi (b + 1/2) / 8), rounded to scale positions.
RV modalContour(const Grid& g, RandomStream& rng) {
    auto sp = scalePitches(g.in);
    int P = static_cast<int>(sp.size()), mid = (P - 1) / 2, A = std::min(mid, P - 1 - mid);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        int n = 1 + pick(rng, 3);
        double tf = pmath::cos(2.0 * kPi * (b + 0.5) / 8.0);
        for (int j = 0; j < g.N; ++j) {
            double u = modeShape(n, (j + 0.5) / g.N) * tf;
            int r = mid + static_cast<int>(std::lround(A * u));
            out.push_back(mk(g.at(b * g.N + j), g.h, sp[static_cast<std::size_t>(r)], 50 + static_cast<int>(std::lround(60.0 * std::abs(u)))));
        }
    }
    return out;
}

// Union of two pulse trains with coprime periods; coincidences sound the root, single onsets the other chord tones.
RV interferenceRhythm(const Grid& g, RandomStream& rng) {
    auto [a, b] = periodPairs()[static_cast<std::size_t>(pick(rng, periodPairs().size()))];
    std::vector<int> on;
    for (int k = 0; k < g.steps; ++k) if (k % a == 0 || k % b == 0) on.push_back(k);
    Notes out;
    for (std::size_t i = 0; i < on.size(); ++i) {
        int k = on[i];
        Tick t = g.at(k), e = i + 1 < on.size() ? g.at(on[i + 1]) : g.t1;
        auto pcs = chordPcs(g.in, t);
        bool A = k % a == 0, Bq = k % b == 0;
        std::size_t role = A && Bq ? 0 : (A ? 1 : 2);
        out.push_back(mk(t, e - t, nearMiddle(g, pcs[role % pcs.size()]), A && Bq ? 110 : (A ? 80 : 72)));
    }
    return out;
}

// Velocity follows the beating envelope |cos(pi phi)| of the root and its copy detuned by c cents.
RV beatAccents(const Grid& g, RandomStream& rng) {
    int c = detuningCents()[static_cast<std::size_t>(pick(rng, detuningCents().size()))];
    double phi = initialPhases()[static_cast<std::size_t>(pick(rng, initialPhases().size()))];
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        Tick t = g.at(k);
        int p = nearMiddle(g, rootPc(g, t));
        out.push_back(mk(t, g.h, p, 30 + static_cast<int>(std::lround(90.0 * std::abs(pmath::cos(kPi * phi))))));
        double f = noteFrequency(p);
        double df = beatFrequency(f * pmath::exp2(c / 1200.0), f);
        double secs = static_cast<double>(g.h) / g.in.ctx.timeMap.ppq() * 60.0 / g.in.ctx.timeMap.bpmAt(t);
        phi += df * secs;
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"sa_partial_ranking", partialRanking},         {"sa_inharmonic_partials", inharmonicPartials},
        {"sa_modal_contour", modalContour},             {"sa_interference_rhythm", interferenceRhythm},
        {"sa_beat_accents", beatAccents},
    };
    return m;
}
}  // namespace

RV spectralMappingStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("spectral.unknown_strategy", "no spectral mapping strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("spectral.infeasible", "spectral mapping strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("spectral.infeasible", "spectral mapping strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    if ((g.t1 - g.t0) / g.h > kMaxSteps) return RV::fail("spectral.budget", "spectral mapping strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.h);
    g.steps = static_cast<int>((g.t1 - g.t0) / g.h);
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerSpectralMappingStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"sa_partial_ranking", "Harmonic partial ranking",
         "Each bar cycles through the strongest admissible harmonic partials of the chord root (1/n amplitude, within 30 cents of equal temperament), louder for stronger partials.",
         "harmonic series and equal-temperament quantization (Fletcher and Rossing 1998)"},
        {"sa_inharmonic_partials", "Inharmonic partial sweep",
         "Each bar sweeps upward through the stretched partials of an ideal stiff string (one stiffness per run), quantized within 30 cents.",
         "stiff-string partials f_n = n f0 sqrt(1 + B n^2) (Fletcher 1964)"},
        {"sa_modal_contour", "Modal vibration contour",
         "Contours follow the standing-wave shape of string modes 1-3, whose sign alternates over an eight-bar period, rounded to scale positions.",
         "ideal string mode shapes (Fletcher and Rossing 1998)"},
        {"sa_interference_rhythm", "Interference rhythm",
         "The resultant rhythm of two pulse trains with coprime periods; coincidences are accented on the chord root.",
         "superposition of periodic pulse trains"},
        {"sa_beat_accents", "Beat-frequency accents",
         "Dynamics follow the beating envelope of the chord root and a copy detuned by a few cents, at the actual tempo.",
         "beats of two close tones (Fletcher and Rossing 1998)"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "spectral", {TrackRole::Lead}, d.desc, std::string(d.src) + "; original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return spectralMappingStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::sac
