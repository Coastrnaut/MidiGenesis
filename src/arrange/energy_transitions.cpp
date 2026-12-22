// MG-2503 section transition report (see include/midigenesis/arrange/energy_transitions.h). Built on the MG-441 curve;
// never changes it. Qt-free.
#include "midigenesis/arrange/energy_transitions.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/arrange/energy_curve.h"

namespace mg::arrange {

namespace {

std::string fixed2(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return buf;
}
std::string signed2(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%+.2f", v);
    return buf;
}

std::string direction(double d) {
    if (d > kEnergyDirectionStep + 1e-12) return "rise";
    if (d < -kEnergyDirectionStep - 1e-12) return "drop";
    return "hold";
}

// One bar `kEnergyOutlierStep` above (sign +1) or below (sign -1) the mean of the others, the others steady.
bool outlier(const std::vector<double>& v, int sign) {
    int found = 0;
    for (std::size_t i = 0; i < v.size(); ++i) {
        double sum = 0.0, lo = 1e300, hi = -1e300;
        for (std::size_t j = 0; j < v.size(); ++j)
            if (j != i) {
                sum += v[j];
                lo = std::min(lo, v[j]);
                hi = std::max(hi, v[j]);
            }
        const double mean = sum / double(v.size() - 1);
        if (sign * (v[i] - mean) >= kEnergyOutlierStep - 1e-12 && hi - lo <= kEnergySteadyRange + 1e-12) ++found;
    }
    return found == 1;
}

std::string shapeOf(const std::vector<double>& v) {
    if (v.size() < 2) return "unknown";
    const auto [lo, hi] = std::minmax_element(v.begin(), v.end());
    if (*hi - *lo < kEnergySteadyRange - 1e-12) return "steady";
    bool up = true, down = true;
    for (std::size_t i = 1; i < v.size(); ++i) {
        up = up && v[i] >= v[i - 1] - 1e-12;
        down = down && v[i] <= v[i - 1] + 1e-12;
    }
    if (up) return "build";
    if (down) return "fade";
    if (outlier(v, +1)) return "spike";
    if (outlier(v, -1)) return "dip";
    return "uneven";
}

bool chordHas(const ChordEvent& ch, int pitch) {
    const int pc = ((pitch % 12) + 12) % 12;
    if (ch.pitchClasses.empty()) return ((ch.root % 12) + 12) % 12 == pc;
    return std::find(ch.pitchClasses.begin(), ch.pitchClasses.end(), pc) != ch.pitchClasses.end();
}

}  // namespace

std::vector<const EnergyBoundary*> EnergyTransitionReport::contradictions() const {
    std::vector<const EnergyBoundary*> out;
    for (const auto& b : boundaries)
        if (b.contradiction) out.push_back(&b);
    return out;
}

std::string EnergyTransitionReport::text() const {
    std::string t = proxyNote + "\n";
    for (const auto& s : shapes) {
        t += s.label + ": shape " + s.shape + ", target " + fixed2(s.target) + ", measured mean " +
             (s.measuredMean ? fixed2(*s.measuredMean) : std::string("no material"));
        if (s.averageHides) t += "; average hides: " + s.note;
        t += "\n";
    }
    for (const auto& b : boundaries) {
        t += b.fromLabel + " -> " + b.toLabel + " at bar " + std::to_string(b.bar + 1) + ": planned " + b.planned + " (" +
             signed2(b.plannedChange) + "), measured " + b.measured +
             (b.measuredChange ? " (" + signed2(*b.measuredChange) + ")" : std::string()) + ", " + (b.matches ? "matches" : "does not match");
        if (b.contradiction) t += "; CONTRADICTION: planned " + b.planned + ", measured " + b.measured;
        t += "\n";
    }
    for (const auto& a : arrivals) {
        t += a.label + " arrives on " + a.outcome;
        if (a.pitch) t += " (bar " + std::to_string(a.bar + 1) + ", pitch " + std::to_string(*a.pitch) + (a.chord.empty() ? std::string() : " over " + a.chord) + ")";
        t += "\n";
    }
    return t;
}

Result<EnergyTransitionReport> buildEnergyTransitions(const Composition& song) {
    auto curve = buildEnergyCurve(song);
    if (!curve) return curve.error();
    EnergyTransitionReport r;
    r.measurementKind = kEnergyMeasurementKind;
    r.proxyNote = kEnergyProxyNote;

    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < song.sections.size(); ++i)
        if (song.sections[i].bars > 0) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });

    auto measuredAt = [&](int bar) -> std::optional<double> {
        if (bar < 0 || bar >= int(curve->points.size())) return std::nullopt;
        return curve->points[std::size_t(bar)].measured;
    };

    // Shapes (AC-1) and "average hides" (AC-5).
    for (std::size_t i : order) {
        const Section& s = song.sections[i];
        SectionShape sh;
        sh.section = i;
        sh.label = s.label;
        sh.startBar = s.startBar;
        sh.bars = s.bars;
        sh.target = s.energy;
        for (int b = s.startBar; b < s.startBar + s.bars; ++b)
            if (auto m = measuredAt(b)) sh.measured.push_back(*m);
        if (i < curve->sections.size()) sh.measuredMean = curve->sections[i].measuredMean;
        sh.shape = shapeOf(sh.measured);
        if (sh.measuredMean && sh.shape != "steady" && sh.shape != "unknown" && std::fabs(*sh.measuredMean - s.energy) <= kEnergyAverageMatch + 1e-12) {
            sh.averageHides = true;
            sh.note = "the measured mean " + fixed2(*sh.measuredMean) + " matches the target " + fixed2(s.energy) +
                      ", but the bars form a " + sh.shape + " shape that the section average cannot show";
        }
        r.shapes.push_back(std::move(sh));
    }

    // Boundaries (AC-1) and contradictions (AC-7).
    for (std::size_t k = 1; k < order.size(); ++k) {
        const Section& a = song.sections[order[k - 1]];
        const Section& b = song.sections[order[k]];
        EnergyBoundary bd;
        bd.from = order[k - 1];
        bd.to = order[k];
        bd.fromLabel = a.label;
        bd.toLabel = b.label;
        bd.bar = b.startBar;
        bd.plannedChange = b.energy - a.energy;
        bd.planned = direction(bd.plannedChange);
        const auto last = measuredAt(a.startBar + a.bars - 1), first = measuredAt(b.startBar);
        if (last && first) {
            bd.measuredChange = *first - *last;
            bd.measured = direction(*bd.measuredChange);
        }
        bd.matches = bd.measured == bd.planned;
        bd.contradiction = (bd.planned == "rise" && bd.measured == "drop") || (bd.planned == "drop" && bd.measured == "rise");
        r.boundaries.push_back(std::move(bd));
    }

    // Arrivals (AC-6).
    const auto line = analysis::melodyNotes(song);
    for (std::size_t i : order) {
        const Section& s = song.sections[i];
        SectionArrival ar;
        ar.section = i;
        ar.label = s.label;
        ar.bar = s.startBar;
        const Tick from = song.timeMap.barToTick(s.startBar), to = song.timeMap.barToTick(s.startBar + 1);
        const Note* first = nullptr;
        for (const auto& n : line)
            if (n.start >= from && n.start < to && (!first || n.start < first->start)) first = &n;
        if (first) {
            ar.pitch = first->pitch;
            const ChordEvent* chord = nullptr;
            for (const auto& ch : song.chords)
                if (ch.start <= first->start && first->start < ch.start + ch.duration) {
                    chord = &ch;
                    break;
                }
            if (!chord) ar.outcome = "no_chord";
            else {
                ar.chord = chord->symbol;
                ar.outcome = chordHas(*chord, first->pitch) ? "chord_tone" : "non_chord_tone";
            }
        }
        r.arrivals.push_back(std::move(ar));
    }
    return r;
}

}  // namespace mg::arrange
