// MG-262 tonal tension descriptors: a tonal tension PROXY, not perceived tension or emotion. Concepts:
// tension grows with distance from the tonic in pitch space and with surface dispersion (Lerdahl 2001, S008;
// Lerdahl & Krumhansl 2007, S007); cloud diameter / momentum / tensile strain (Herremans & Chew 2016, S010).
// Re-derived independently on the unit circle of fifths (no spiral array, no published parameters, no
// third-party code). Tension also depends on dynamics, tempo and register (Farbood 2012, S009), which this
// family deliberately ignores. Analysis only: no generation path. Qt-free.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
constexpr double kPi = 3.14159265358979323846;
struct Pt { double x; double y; };
Pt fifthsPoint(int pc) {
    double a = 2.0 * kPi * double((7 * pc) % 12) / 12.0;
    return {std::cos(a), std::sin(a)};
}
bool minorType(const std::string& scale) {
    static const std::set<std::string> m = {"minor", "aeolian", "harmonic_minor", "melodic_minor", "dorian", "phrygian", "locrian"};
    return m.count(scale) > 0;
}
KeySignature keyAtBar(const Composition& c, int bar) {
    KeySignature k = c.key;
    std::vector<KeyChange> ks = c.keyChanges;
    std::stable_sort(ks.begin(), ks.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    for (const auto& kc : ks) if (kc.bar <= bar) k = kc.key;
    return k;
}

MetricSpec tensionSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                       std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Harmony;
    s.family = "tension";
    s.version = 1;
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_tension.cpp known chord examples, cadence in 12 keys, planned-curve and resolution fixtures; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
const std::string kWin =
    "windows = bars of the meter map with sounding pitched notes; pitch classes weighted by overlap time, placed on the unit circle of fifths (angle 2pi((7pc) mod 12)/12); c = weighted centroid";
const std::string kProxy = "tonal tension proxy T = (|c - k| / 2 + (1 - |c|)) / 2, k = tonic-triad centroid of the key in effect (minor third for minor-type scales)";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }
}  // namespace

std::vector<TensionWindow> tonalTensionCurve(const Composition& c) {
    std::vector<const Note*> notes;
    Tick lastEnd = 0;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0) { notes.push_back(&n); lastEnd = std::max(lastEnd, n.end()); }
    std::vector<TensionWindow> out;
    Tick start = 0;
    for (int bar = 0; start < lastEnd; ++bar) {
        const Tick end = start + c.timeMap.ticksPerBar(bar);
        std::map<int, double> w;
        double tot = 0;
        for (auto* n : notes) {
            Tick ov = std::min(end, n->end()) - std::max(start, n->start);
            if (ov <= 0) continue;
            w[theory::pc(n->pitch)] += double(ov);
            tot += double(ov);
        }
        if (tot > 0) {
            TensionWindow x;
            x.bar = bar;
            x.start = start;
            x.end = end;
            x.soundingTicks = tot;
            for (auto [pc, v] : w) { auto p = fifthsPoint(pc); x.cx += v * p.x; x.cy += v * p.y; }
            x.cx /= tot;
            x.cy /= tot;
            KeySignature k = keyAtBar(c, bar);
            int third = minorType(k.scale) ? 3 : 4;
            Pt a = fifthsPoint(theory::pc(k.tonic)), b = fifthsPoint(theory::pc(k.tonic + third)), d = fifthsPoint(theory::pc(k.tonic + 7));
            double kx = (a.x + b.x + d.x) / 3.0, ky = (a.y + b.y + d.y) / 3.0;
            x.dispersion = 1.0 - std::hypot(x.cx, x.cy);
            x.keyDistance = std::hypot(x.cx - kx, x.cy - ky);
            x.tension = (x.keyDistance / 2.0 + x.dispersion) / 2.0;
            out.push_back(x);
        }
        if (end <= start) break;  // defensive: malformed meter
        start = end;
    }
    return out;
}

namespace detail {

std::vector<MetricSpec> tensionSpecs() {
    return {
        tensionSpec("tension.pc_dispersion", kWin + "; per window dispersion = 1 - |c|; raw = mean over windows", "1 - resultant length (0..1)",
                    "pitch classes spread more evenly around the circle of fifths (tonal tension proxy component, cloud-diameter concept)", 0.2, 0.6, "bar windows (all pitched tracks)",
                    "min(1, windows / 32)", "no bar with sounding pitched notes", "shared-input: pitch.class_entropy_weighted"),
        tensionSpec("tension.centroid_motion", kWin + "; raw = mean |c(w+1) - c(w)| over consecutive windows; normalized = raw / 2",
                    "circle-of-fifths distance per window change (0..2)", "tonal centre moves further between successive bars (tonal tension proxy component, cloud-momentum concept)", 0.02, 0.25,
                    "bar windows (all pitched tracks)", "min(1, window changes / 32)", "fewer than two bars with sounding pitched notes", "independent"),
        tensionSpec("tension.key_distance", kWin + "; raw = mean |c - k| over windows, k = centroid of the tonic triad of the key in effect at the bar (minor third for minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian); normalized = raw / 2",
                    "circle-of-fifths distance (0..2)", "tonal centre further from the local tonic triad (tonal tension proxy component, tensile-strain concept)", 0.05, 0.35,
                    "bar windows x key map", "min(1, windows / 32)", "no bar with sounding pitched notes", "shared-input: harmony.scale_alignment"),
        tensionSpec("tension.curve_correlation",
                    kWin + "; " + kProxy + "; per section with windows (startBar <= bar < startBar + bars): mean T; raw = Pearson(section planned tension, mean T); normalized = (raw + 1) / 2",
                    "correlation -1..1", "the measured tonal tension proxy follows the planned section tension more closely", 0.6, 1.0, "section",
                    "min(1, sections / 6)", "fewer than three sections with sounding bars, or zero variance in planned or measured values",
                    "shared-input: longform.tension_resolution, longform.energy_arc_fit"),
        tensionSpec("tension.resolution_lag",
                    kWin + "; " + kProxy + "; per section with >= 2 windows and peak - min > 1e-12: p = first window with maximal T; lag = bars from p to the first later window with T <= (peak + min) / 2 (tolerance 1e-12), else bars from p to the section end (censored, counted unresolved); raw = mean lag; normalized = min(1, raw / 8)",
                    "bars", "the tonal tension proxy takes longer to fall back after its section peak", 0.0, 0.4, "section", "min(1, sections / 6)",
                    "no section with at least two sounding bars and a non-flat proxy curve", "shared-input: longform.tension_resolution"),
    };
}

std::vector<MetricValue> computeTensionMetrics(const Composition& c) {
    if (core::guardMetricFamily("tension")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = tensionSpecs();
    const auto w = tonalTensionCurve(c);
    const std::size_t n = w.size();
    if (n == 0) {
        for (std::size_t i = 0; i < specs.size(); ++i) out.push_back(unknownValue(specs[i], "no bar with sounding pitched notes"));
        return out;
    }
    double disp = 0, kd = 0;
    for (const auto& x : w) { disp += x.dispersion; kd += x.keyDistance; }
    disp /= double(n);
    kd /= double(n);
    out.push_back(knownValue(specs[0], disp, disp, confidenceFor(n, 32), "mean circle-of-fifths dispersion " + fmt(disp) + " over " + std::to_string(n) + " bars"));
    if (n < 2) out.push_back(unknownValue(specs[1], "fewer than two bars with sounding pitched notes"));
    else {
        double mv = 0;
        for (std::size_t i = 1; i < n; ++i) mv += std::hypot(w[i].cx - w[i - 1].cx, w[i].cy - w[i - 1].cy);
        mv /= double(n - 1);
        out.push_back(knownValue(specs[1], mv, mv / 2.0, confidenceFor(n - 1, 32), "mean centroid motion " + fmt(mv) + " per bar change over " + std::to_string(n - 1) + " changes"));
    }
    out.push_back(knownValue(specs[2], kd, kd / 2.0, confidenceFor(n, 32), "mean distance from the tonic-triad centroid " + fmt(kd) + " over " + std::to_string(n) + " bars"));

    std::vector<double> planned, measured, lags;
    std::size_t unresolved = 0;
    for (const auto& s : c.sections) {
        const int lo = s.startBar, hi = s.startBar + s.bars;
        std::vector<const TensionWindow*> ws;
        for (const auto& x : w) if (x.bar >= lo && x.bar < hi) ws.push_back(&x);
        if (ws.empty()) continue;
        double sum = 0;
        for (auto* x : ws) sum += x->tension;
        planned.push_back(s.tension);
        measured.push_back(sum / double(ws.size()));
        if (ws.size() < 2) continue;
        std::size_t p = 0;
        double mn = ws[0]->tension;
        for (std::size_t i = 1; i < ws.size(); ++i) {
            if (ws[i]->tension > ws[p]->tension) p = i;
            mn = std::min(mn, ws[i]->tension);
        }
        const double peak = ws[p]->tension;
        if (peak - mn <= 1e-12) continue;
        const double thr = peak - 0.5 * (peak - mn);
        bool resolved = false;
        for (std::size_t i = p + 1; i < ws.size(); ++i)
            if (ws[i]->tension <= thr + 1e-12) { lags.push_back(double(ws[i]->bar - ws[p]->bar)); resolved = true; break; }
        if (!resolved) { lags.push_back(double(hi - ws[p]->bar)); ++unresolved; }
    }
    if (planned.size() < 3) out.push_back(unknownValue(specs[3], "fewer than three sections with sounding bars"));
    else {
        double mp = 0, mm = 0;
        for (std::size_t i = 0; i < planned.size(); ++i) { mp += planned[i]; mm += measured[i]; }
        mp /= double(planned.size());
        mm /= double(planned.size());
        double sxy = 0, sxx = 0, syy = 0;
        for (std::size_t i = 0; i < planned.size(); ++i) {
            sxy += (planned[i] - mp) * (measured[i] - mm);
            sxx += (planned[i] - mp) * (planned[i] - mp);
            syy += (measured[i] - mm) * (measured[i] - mm);
        }
        if (sxx <= 1e-12 || syy <= 1e-12) out.push_back(unknownValue(specs[3], sxx <= 1e-12 ? "planned section tension is flat" : "measured tension proxy is flat across sections"));
        else {
            double r = sxy / std::sqrt(sxx * syy);
            out.push_back(knownValue(specs[3], r, (r + 1.0) / 2.0, confidenceFor(planned.size(), 6),
                                     "Pearson " + fmt(r) + " between planned section tension and the tonal tension proxy over " + std::to_string(planned.size()) + " sections"));
        }
    }
    if (lags.empty()) out.push_back(unknownValue(specs[4], "no section with at least two sounding bars and a non-flat proxy curve"));
    else {
        double sum = 0;
        for (double l : lags) sum += l;
        double lag = sum / double(lags.size());
        out.push_back(knownValue(specs[4], lag, lag / 8.0, confidenceFor(lags.size(), 6),
                                 "mean resolution lag " + fmt(lag) + " bars over " + std::to_string(lags.size()) + " sections (" + std::to_string(unresolved) + " unresolved within the section)"));
    }
    return out;
}

}  // namespace detail

}  // namespace mg::analysis
