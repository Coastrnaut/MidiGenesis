// MG-441 energy curve (see include/midigenesis/arrange/energy_curve.h). Qt-free.
#include "midigenesis/arrange/energy_curve.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "midigenesis/analysis/evaluation_view.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {

std::string fixed2(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return buf;
}

double round2(double v) { return std::round(v * 100.0) / 100.0; }

}  // namespace

Result<EnergyCurve> buildEnergyCurve(const Composition& song) {
    auto view = analysis::buildEvaluationView(song, {});  // the curve reads no per-track metric
    if (!view) return view.error();
    EnergyCurve curve;
    curve.fingerprint = tl::songFingerprint(song);
    curve.note = kEnergyMeasurementNote;
    curve.scaleRaw = view->energyScaleRaw;  // MG-1438
    curve.scaleBar = view->energyScaleBar;
    // MG-276 reports 0.0 for bars without onsets; the curve shows those as "no material" instead of a measured zero.
    std::vector<bool> material(static_cast<std::size_t>(std::max(view->bars, 0)), false);
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            const int b = song.timeMap.tickToBar(n.start).bar;
            if (b >= 0 && b < view->bars) material[static_cast<std::size_t>(b)] = true;
        }
    int bars = view->bars;
    for (const auto& s : song.sections) bars = std::max(bars, s.startBar + s.bars);
    for (int b = 0; b < bars; ++b) {
        EnergyPoint p;
        p.bar = b;
        if (b < static_cast<int>(view->energy.size()) && material[static_cast<std::size_t>(b)]) p.measured = view->energy[static_cast<std::size_t>(b)].value;
        int covering = 0;
        for (std::size_t i = 0; i < song.sections.size(); ++i) {
            const Section& s = song.sections[i];
            if (b < s.startBar || b >= s.startBar + s.bars) continue;
            if (++covering == 1) {
                p.section = static_cast<int>(i);
                p.target = s.energy;
            }
        }
        p.overlap = covering > 1;
        curve.points.push_back(p);
    }
    if (std::none_of(curve.points.begin(), curve.points.end(), [](const EnergyPoint& p) { return p.measured.has_value(); }))
        curve.note += " The song has no material yet, so the relative scale is undefined.";
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& s = song.sections[i];
        SectionEnergy se;
        se.index = i;
        se.label = s.label;
        se.startBar = s.startBar;
        se.bars = s.bars;
        se.target = s.energy;
        se.locked = s.locked;
        double sum = 0.0;
        int n = 0;
        for (int b = s.startBar; b < s.startBar + s.bars && b < static_cast<int>(curve.points.size()); ++b)
            if (b >= 0 && curve.points[static_cast<std::size_t>(b)].measured) {
                sum += *curve.points[static_cast<std::size_t>(b)].measured;
                ++n;
            }
        se.barsWithMaterial = n;  // MG-1438
        se.description = s.label + ": target " + fixed2(s.energy);
        if (n > 0) {
            se.measuredMean = sum / n;
            se.difference = *se.measuredMean - s.energy;
            const double d = *se.difference;
            se.description += ", measured " + fixed2(*se.measuredMean) + ", " +
                              (std::fabs(d) < 0.005 ? std::string("on target") : fixed2(std::fabs(d)) + (d < 0 ? " below target" : " above target"));
        } else {
            se.description += ", measured: no material";
        }
        if (se.locked) se.description += " (locked)";
        curve.sections.push_back(std::move(se));
    }
    return curve;
}

std::string EnergyCurve::text() const {
    std::string t = note + "\n";
    if (sections.empty()) t += "Sections: no plan targets\n";
    for (const auto& s : sections) t += s.description + "\n";
    for (const auto& p : points) {
        t += "bar " + std::to_string(p.bar + 1) + ": target " + (p.target ? fixed2(*p.target) : std::string("none")) + ", measured " +
             (p.measured ? fixed2(*p.measured) : std::string("no material"));
        if (p.overlap) t += " (sections overlap)";
        t += "\n";
    }
    return t;
}

Result<SectionInspection> inspectEnergySection(const EnergyCurve& curve, std::size_t section) {
    using R = Result<SectionInspection>;
    if (section >= curve.sections.size()) return R::fail("energy.bad_section", "section " + std::to_string(section + 1) + " does not exist");
    const SectionEnergy& s = curve.sections[section];
    SectionInspection in;
    in.index = s.index;
    in.label = s.label;
    in.startBar = s.startBar;
    in.bars = s.bars;
    in.target = s.target;
    in.measuredMean = s.measuredMean;
    in.barsWithMaterial = s.barsWithMaterial;
    in.scaleBar = curve.scaleBar;
    in.scaleRaw = curve.scaleRaw;
    for (int b = s.startBar; b < s.startBar + s.bars; ++b) {
        SectionInspectionRow r;
        r.bar = b;
        if (b >= 0 && b < static_cast<int>(curve.points.size())) {
            r.measured = curve.points[static_cast<std::size_t>(b)].measured;
            r.overlap = curve.points[static_cast<std::size_t>(b)].overlap;
        }
        in.rows.push_back(r);
    }
    return in;
}

std::string SectionInspection::text() const {
    std::string t = label + " (section " + std::to_string(index + 1) + ", bars " + std::to_string(startBar + 1) + "-" +
                    std::to_string(startBar + bars) + "): target " + fixed2(target) + "\n";
    if (measuredMean)
        t += "mean " + fixed2(*measuredMean) + " over " + std::to_string(barsWithMaterial) + " of " + std::to_string(bars) +
             " bars with material (bars without material are left out of the mean)\n";
    else
        t += "mean: not measured (0 of " + std::to_string(bars) + " bars with material)\n";
    for (const auto& r : rows) {
        t += "bar " + std::to_string(r.bar + 1) + ": " + (r.measured ? fixed2(*r.measured) : std::string("no material"));
        if (r.overlap) t += " (sections overlap)";
        t += "\n";
    }
    if (scaleBar)
        t += "scale: values are fractions of bar " + std::to_string(*scaleBar + 1) + ", the busiest bar of the song (raw " + fixed2(scaleRaw) +
             " = onsets per quarter note x mean velocity / 127)\n";
    else
        t += "scale: undefined (the song has no material)\n";
    return t;
}

Status setEnergyTarget(Composition& song, std::size_t section, double value) {
    if (section >= song.sections.size()) return Status::fail("energy.bad_section", "section " + std::to_string(section + 1) + " does not exist");
    Section& s = song.sections[section];
    if (s.locked) return Status::fail("energy.locked", "section '" + s.label + "' is locked; unlock it to change its energy target");
    if (!std::isfinite(value) || value < 0.0 || value > 1.0) return Status::fail("energy.bad_value", "an energy target must be between 0 and 1");
    const double v = round2(value);
    if (v == round2(s.energy) && v == s.energy) return Status::fail("energy.no_change", "the section already has that energy target");
    s.energy = v;
    return okStatus();
}

Result<EnergyGenerationRequest> requestEnergyGeneration(const Composition& song, std::size_t section) {
    using R = Result<EnergyGenerationRequest>;
    if (section >= song.sections.size()) return R::fail("energy.bad_section", "section " + std::to_string(section + 1) + " does not exist");
    const Section& s = song.sections[section];
    if (s.locked) return R::fail("energy.locked", "section '" + s.label + "' is locked; its music cannot be regenerated");
    EnergyGenerationRequest r;
    r.section = section;
    r.label = s.label;
    r.startBar = s.startBar;
    r.endBar = s.startBar + s.bars;
    r.target = s.energy;
    r.fingerprint = tl::songFingerprint(song);
    return r;
}

}  // namespace mg::arrange
