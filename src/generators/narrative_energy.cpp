// MG-245 narrative energy planning strategies (see narrative_energy.h). Original implementation; energy is modelled
// through density, dynamics and register only.
#include "midigenesis/generators/narrative_energy.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>

#include "strategy_support.h"

namespace mg::gen::ne {

double barPosition(int b, int bars) { return (b + 0.5) / bars; }

double piecewiseLinear(const std::vector<double>& xs, const std::vector<double>& ys, double x) {
    if (x <= xs.front()) return ys.front();
    for (std::size_t i = 1; i < xs.size(); ++i)
        if (x <= xs[i]) return ys[i - 1] + (ys[i] - ys[i - 1]) * (x - xs[i - 1]) / (xs[i] - xs[i - 1]);
    return ys.back();
}

int onsetsFor(double t, int n) { return std::clamp(static_cast<int>(std::lround(t * n)), 1, n); }
int velocityFor(double t) { return 40 + static_cast<int>(std::lround(80.0 * t)); }
int highestRankFor(double t, int positions) { return static_cast<int>(std::lround(t * (positions - 1))); }
double realisationBound(int n, int positions) { return (1.0 / n + 1.0 / 160.0 + 1.0 / (2.0 * (positions - 1))) / 3.0; }

namespace {
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Target same(double t) { return {t, t, t}; }
}  // namespace

Result<std::vector<Target>> targetCurve(const std::string& id, int bars, RandomStream& rng) {
    using R = Result<std::vector<Target>>;
    std::vector<Target> v;
    if (id == "ne_piecewise_target") {
        static const double levels[4] = {0.2, 0.4, 0.6, 0.8};
        std::vector<double> ys;
        for (int i = 0; i < 4; ++i) ys.push_back(levels[pick(rng, 4)]);
        for (int b = 0; b < bars; ++b) v.push_back(same(piecewiseLinear({0.0, 1.0 / 3.0, 2.0 / 3.0, 1.0}, ys, barPosition(b, bars))));
    } else if (id == "ne_density_staging") {
        int stages = 3 + pick(rng, 2);
        for (int b = 0; b < bars; ++b) v.push_back({static_cast<double>((b * stages) / bars + 1) / stages, 0.5, 0.5});
    } else if (id == "ne_delayed_climax") {
        static const double peaks[3] = {0.75, 0.8, 0.85};
        double xp = peaks[pick(rng, 3)];
        for (int b = 0; b < bars; ++b) v.push_back(same(piecewiseLinear({0.0, xp, 1.0}, {0.2, 1.0, 0.3}, barPosition(b, bars))));
    } else if (id == "ne_multiple_climaxes") {
        int m = 2 + pick(rng, 2);
        for (int b = 0; b < bars; ++b) {
            double x = barPosition(b, bars), t = 0.3;
            for (int i = 0; i < m; ++i) t = std::max(t, 0.8 + 0.2 * i / (m - 1) - m * std::abs(x - (i + 0.5) / m));
            v.push_back(same(t));
        }
    } else if (id == "ne_controlled_release") {
        static const double starts[3] = {0.25, 0.4, 0.5};
        double xr = starts[pick(rng, 3)];
        for (int b = 0; b < bars; ++b) v.push_back(same(piecewiseLinear({0.0, xr, 1.0}, {0.9, 0.9, 0.1}, barPosition(b, bars))));
    } else {
        return R::fail("energy.unknown_strategy", "no narrative energy strategy '" + id + "'");
    }
    return v;
}

Result<std::vector<Note>> narrativeEnergyStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    using RV = Result<std::vector<Note>>;
    using namespace mg::gen::detail;
    auto targets = targetCurve(id, std::max(in.bars, 1), rng);
    if (!targets) return targets.error();
    // MG-673 (R6-013) position-in-form cue: a declared section TENSION shifts every per-bar component target by
    // (tension - 0.5), clamped to 0..1, after the seeded plan choices (same random draws; no cue: unchanged).
    if (in.form.tension && std::isfinite(*in.form.tension) && *in.form.tension != 0.5) {
        const double d = std::clamp(*in.form.tension, 0.0, 1.0) - 0.5;
        for (auto& t : targets.value()) {
            t.density = std::clamp(t.density + d, 0.0, 1.0);
            t.dynamics = std::clamp(t.dynamics + d, 0.0, 1.0);
            t.reg = std::clamp(t.reg + d, 0.0, 1.0);
        }
    }
    if (in.bars < kMinBars) return RV::fail("energy.infeasible", "narrative energy strategies need at least four bars");
    if (in.high - in.low < kMinSpan) return RV::fail("energy.infeasible", "narrative energy strategies need a register of at least 12 semitones");
    Tick h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2, t0 = spanStart(in), t1 = spanEnd(in);
    if ((t1 - t0) / h > kMaxSteps) return RV::fail("energy.budget", "narrative energy strategies render at most 8192 half-beat steps");
    int N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - t0) / h);
    auto sp = scalePitches(in);
    int P = static_cast<int>(sp.size());
    std::vector<Note> out;
    for (int b = 0; b < in.bars; ++b) {
        const Target& t = targets.value()[static_cast<std::size_t>(b)];
        int k = onsetsFor(t.density, N), vel = velocityFor(t.dynamics), top = highestRankFor(t.reg, P);
        Tick bar = in.ctx.barTick(in.startBar + b);
        for (int j = 0; j < k; ++j) {
            int s0 = (j * N) / k, s1 = ((j + 1) * N) / k;
            int lo = std::max(0, top - 4);
            int r = j == 0 ? top : lo + pick(rng, static_cast<std::size_t>(top - lo + 1));
            out.push_back({0, bar + s0 * h, (s1 - s0) * h, sp[static_cast<std::size_t>(r)], vel});
        }
    }
    return out;
}

void registerNarrativeEnergyStrategies(GeneratorRegistry& r) {
    using namespace mg::gen::detail;
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"ne_piecewise_target", "Piecewise energy target",
         "Density, dynamics and register follow a piecewise-linear energy target through four seeded levels."},
        {"ne_density_staging", "Density staging",
         "Three or four equal stages of rising note density at constant dynamics and register."},
        {"ne_delayed_climax", "Delayed climax",
         "Energy rises slowly to a single peak at 75-85 % of the span, then falls quickly."},
        {"ne_multiple_climaxes", "Multiple climaxes",
         "Two or three energy peaks separated by dips, each peak higher than the previous one. With three peaks over 4 to 8 or 10 bars, or two over 4, "
         "a dip or a step up can be missing."},
        {"ne_controlled_release", "Controlled release",
         "High energy held, then released linearly to a quiet, sparse, low ending."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "energy", {TrackRole::Lead}, d.desc,
                                "composite energy of density, dynamics and register against a target curve (cf. Farbood 2012; Braga et al. 2025); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> { return narrativeEnergyStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::ne
