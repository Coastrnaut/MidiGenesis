// MG-1438 backlog.cap_0125.ac01_inspect_energy_section (Qt-free): inspecting one section of the energy curve shows the
// section's per-bar values, the mean's denominator (bars with material of bars) and the scale denominator (the busiest
// bar and its raw value). Planted song (4/4, 1920 ticks a bar): bar 2 has four notes at velocity 64, bar 3 is empty,
// bar 6 has eight notes at 127 (raw 2.00, the busiest), bar 8 two notes at 127, every other bar to 8 four notes at 127;
// sections A (bars 1-4), B (5-8), C (8-9, overlapping B at bar 8) and D (11-12, no material).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/core/project.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick kBar = 1920;

Composition planted() {
    Composition c;
    const char* labels[] = {"A", "B", "C", "D"};
    const int starts[] = {0, 4, 7, 10};
    const int lens[] = {4, 4, 2, 2};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = starts[i];
        s.bars = lens[i];
        s.energy = 0.5;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    auto put = [&](int bar, int count, int velocity) {
        for (int k = 0; k < count; ++k)
            t.notes.push_back({c.allocateId(), Tick(bar) * kBar + Tick(k) * (kBar / count), kBar / count / 2, 60 + k, velocity});
    };
    put(0, 4, 127);
    put(1, 4, 64);
    put(3, 4, 127);
    put(4, 4, 127);
    put(5, 8, 127);
    put(6, 4, 127);
    put(7, 2, 127);
    c.tracks.push_back(t);
    return c;
}

bool has(const std::string& text, const std::string& part) {
    if (text.find(part) != std::string::npos) return true;
    std::fprintf(stderr, "missing '%s' in:\n%s\n", part.c_str(), text.c_str());
    return false;
}

}  // namespace

MG_TEST_MAIN(energy_section_inspect_check) {
    const Composition song = planted();
    auto curve = buildEnergyCurve(song);
    CHECK(curve.ok());
    CHECK(curve->scaleBar && *curve->scaleBar == 5);
    CHECK(curve->scaleRaw > 1.995 && curve->scaleRaw < 2.005);

    // Section A: four bars, bar 3 without material; mean over 3 of 4.
    auto a = inspectEnergySection(curve.value(), 0);
    CHECK(a.ok());
    CHECK(a->rows.size() == 4 && a->barsWithMaterial == 3);
    CHECK(!a->rows[2].measured);
    const std::string ta = a->text();
    CHECK(has(ta, "A (section 1, bars 1-4): target 0.50"));
    CHECK(has(ta, "over 3 of 4 bars with material"));
    CHECK(has(ta, "bar 1: 0.50\n"));
    CHECK(has(ta, "bar 2: 0.25\n"));
    CHECK(has(ta, "bar 3: no material\n"));
    CHECK(has(ta, "bar 4: 0.50\n"));
    CHECK(has(ta, "mean 0.42 "));  // (0.50 + 0.252 + 0.50) / 3
    CHECK(has(ta, "scale: values are fractions of bar 6, the busiest bar of the song (raw 2.00 = onsets per quarter note x mean velocity / 127)"));

    // Section B: the busiest bar is 1.00; bar 8 overlaps section C.
    const std::string tb = inspectEnergySection(curve.value(), 1)->text();
    CHECK(has(tb, "bar 6: 1.00\n"));
    CHECK(has(tb, "bar 8: 0.25 (sections overlap)\n"));
    CHECK(has(tb, "over 4 of 4 bars"));

    // Section C reaches past the last note: bar 9 has no material.
    const std::string tc = inspectEnergySection(curve.value(), 2)->text();
    CHECK(has(tc, "bar 9: no material\n") && has(tc, "over 1 of 2 bars"));

    // Section D has no material at all.
    const std::string td = inspectEnergySection(curve.value(), 3)->text();
    CHECK(has(td, "mean: not measured (0 of 2 bars with material)"));
    CHECK(has(td, "bar 11: no material\nbar 12: no material\n"));

    // Out of range is refused.
    auto bad = inspectEnergySection(curve.value(), 4);
    CHECK(!bad.ok() && bad.error().code == "energy.bad_section");

    // A song with no notes: the scale denominator is undefined, never a number.
    Composition empty = planted();
    empty.tracks.clear();
    auto ec = buildEnergyCurve(empty);
    CHECK(ec.ok() && !ec->scaleBar);
    CHECK(has(inspectEnergySection(ec.value(), 0)->text(), "scale: undefined (the song has no material)"));

    // Read-only: the existing section descriptions are unchanged.
    CHECK(curve->sections[0].description == "A: target 0.50, measured 0.42, 0.08 below target");
    std::printf("energy_section_inspect_check: OK\n");
    return 0;
}
