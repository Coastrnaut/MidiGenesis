// Qt-free energy curve check (MG-441): links only mg_core and runs in every preset incl. core-only.
// Per-bar measured values equal the MG-276 evaluation view; per-bar targets equal the covering section; section means
// and differences; overlap, no sections, no notes; a target edit changes exactly one Section::energy (JSON identical
// after restoring it) and undo is exact; refusals; generation requests describe the section and never change the song.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

#include "midigenesis/analysis/evaluation_view.h"
#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/core/project.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick kBar = 1920;
std::string dump(const Composition& c) { return toJson(c).dump(); }

Composition fixture() {
    Composition c;
    const char* labels[] = {"intro", "verse", "chorus"};
    const double targets[] = {0.2, 0.5, 0.8};
    for (int i = 0; i < 3; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 2;
        s.bars = 2;
        s.energy = targets[i];
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    // Bar b has (b + 1) quarter-note onsets at velocity 60 + 10 b; bar 3 is empty.
    for (int b = 0; b < 6; ++b) {
        if (b == 3) continue;
        for (int q = 0; q <= b && q < 4; ++q) t.notes.push_back({c.allocateId(), b * kBar + q * 480, 240, 60 + b, 60 + 10 * b});
    }
    c.tracks.push_back(t);
    return c;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-12; }

int checkCurve() {
    const Composition c = fixture();
    const std::string before = dump(c);
    auto curve = buildEnergyCurve(c);
    CHECK(curve.ok() && dump(c) == before);
    auto view = analysis::buildEvaluationView(c);
    CHECK(view.ok());
    CHECK(curve->points.size() == 6);
    for (const auto& p : curve->points) {
        const auto& m = view->energy[static_cast<std::size_t>(p.bar)];
        CHECK(m.bar == p.bar && m.value.has_value());
        if (p.bar == 3) CHECK(!p.measured);  // no onsets: "no material" instead of MG-276's 0.0
        else CHECK(p.measured && near(*m.value, *p.measured));
        CHECK(p.section == p.bar / 2 && p.target && near(*p.target, c.sections[p.section].energy) && !p.overlap);
    }
    CHECK(!curve->points[3].measured);  // empty bar: no material
    // Section means over bars with material.
    for (const auto& s : curve->sections) {
        double sum = 0;
        int n = 0;
        for (int b = s.startBar; b < s.startBar + s.bars; ++b)
            if (b != 3) sum += *view->energy[static_cast<std::size_t>(b)].value, ++n;
        CHECK(s.measuredMean && near(*s.measuredMean, sum / n) && near(*s.difference, sum / n - s.target));
    }
    CHECK(curve->sections[2].description.find("chorus: target 0.80, measured ") == 0);
    CHECK(curve->note == kEnergyMeasurementNote && curve->text().find("relative to the busiest bar") != std::string::npos);
    CHECK(buildEnergyCurve(c)->text() == curve->text());  // deterministic

    // Overlap: the first section in song order wins and the bar is flagged.
    Composition ov = c;
    ov.sections[1].bars = 3;  // verse covers bar 4 too
    auto oc = buildEnergyCurve(ov);
    CHECK(oc.ok() && oc->points[4].section == 1 && oc->points[4].overlap && near(*oc->points[4].target, 0.5));

    // No sections: measured only, no targets.
    Composition ns = c;
    ns.sections.clear();
    auto nc = buildEnergyCurve(ns);
    CHECK(nc.ok() && nc->sections.empty() && !nc->points.empty() && !nc->points[0].target);
    CHECK(nc->text().find("no plan targets") != std::string::npos);

    // No notes: targets only, no material anywhere.
    Composition nn = c;
    nn.tracks[0].notes.clear();
    auto ncurve = buildEnergyCurve(nn);
    CHECK(ncurve.ok() && ncurve->points.size() == 6);
    for (const auto& p : ncurve->points) CHECK(!p.measured && p.target);
    CHECK(!ncurve->sections[0].measuredMean && ncurve->text().find("no material") != std::string::npos);
    CHECK(ncurve->note.find("relative scale is undefined") != std::string::npos);
    CHECK(curve->note.find("undefined") == std::string::npos);
    return 0;
}

int checkEdits() {
    const Composition c = fixture();
    Composition work = c;
    UndoHistory h;
    h.push(work, "start");
    CHECK(setEnergyTarget(work, 2, 0.6549).ok());
    CHECK(near(work.sections[2].energy, 0.65));
    h.push(work, "target");
    // Only that value changed: restoring it gives the original bytes.
    Composition restored = work;
    restored.sections[2].energy = c.sections[2].energy;
    CHECK(dump(restored) == dump(c));
    CHECK(work.tracks == c.tracks && work.chords == c.chords && work.motifs == c.motifs);
    CHECK(dump(*h.undo()) == dump(c));

    auto refused = [&](std::size_t s, double v, const char* code) {
        Composition w = c;
        auto st = setEnergyTarget(w, s, v);
        return !st.ok() && st.error().code == code && dump(w) == dump(c);
    };
    CHECK(refused(9, 0.5, "energy.bad_section"));
    CHECK(refused(0, -0.01, "energy.bad_value"));
    CHECK(refused(0, 1.01, "energy.bad_value"));
    CHECK(refused(0, std::numeric_limits<double>::quiet_NaN(), "energy.bad_value"));
    CHECK(refused(1, 0.5, "energy.no_change"));
    CHECK(refused(1, 0.501, "energy.no_change"));  // rounds to the current value
    Composition locked = c;
    locked.sections[1].locked = true;
    Composition lw = locked;
    CHECK(!setEnergyTarget(lw, 1, 0.9).ok() && dump(lw) == dump(locked));
    CHECK(setEnergyTarget(lw, 0, 1.0).ok() && near(lw.sections[0].energy, 1.0));  // other sections stay editable
    return 0;
}

int checkRequests() {
    const Composition c = fixture();
    const std::string before = dump(c);
    auto r = requestEnergyGeneration(c, 2);
    CHECK(r.ok() && r->section == 2 && r->label == "chorus" && r->startBar == 4 && r->endBar == 6 && near(r->target, 0.8));
    CHECK(r->fingerprint == tl::songFingerprint(c) && dump(c) == before);
    CHECK(!requestEnergyGeneration(c, 7).ok());
    Composition locked = c;
    locked.sections[2].locked = true;
    auto lr = requestEnergyGeneration(locked, 2);
    CHECK(!lr.ok() && lr.error().code == "energy.locked");
    return 0;
}

}  // namespace

MG_TEST_MAIN(energy_curve_check) {
    CHECK(checkCurve() == 0);
    CHECK(checkEdits() == 0);
    CHECK(checkRequests() == 0);
    std::printf("energy_curve_check: OK\n");
    return 0;
}
