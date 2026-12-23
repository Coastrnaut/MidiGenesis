// MG-1717 (CAP-0261 AC-3): a PARAM set for one section of one track (`IN B { PARAM rest = 0.4 }`) changes only that
// section: every note of every track that starts in sections A and C is identical to the plan without it, and the lead's
// notes in B differ. Planted fault: the same PARAM at track level must change a note outside B, so the comparison is
// shown to see such a change. Offline, mg_core only.
//   mg_core_tests mgl_section_param_mg1717_check
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

namespace {

const std::string kHead =
    "MGL 1\n"
    "COMPOSITION \"Section parameter\"\n"
    "KEY C_MAJOR\n"
    "TEMPO 100\n"
    "METER 4/4\n"
    "SECTION A 4 BARS { TYPE VERSE; HARMONY h }\n"
    "SECTION B 4 BARS { TYPE CHORUS; HARMONY h }\n"
    "SECTION C 4 BARS { TYPE VERSE; HARMONY h }\n"
    "HARMONY h { C | Am | F | G }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";

std::optional<Composition> build(const std::string& leadLine) {
    const auto parsed = mgl::parseText(kHead + leadLine);
    if (!parsed.document) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 7;
    auto r = mgl::compile(*parsed.document, o);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::printf("  %s\n", mgl::formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return r.composition;
}

// Notes of `track` that start in [from, to).
std::vector<Note> notesIn(const Composition& c, const std::string& track, Tick from, Tick to) {
    std::vector<Note> out;
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) {
                    Note k = n;
                    k.id = 0;  // ids are not musical content
                    out.push_back(k);
                }
    return out;
}

struct Diff {
    int outside = 0;    // tracks x sections A/C whose notes differ
    bool leadB = false; // the lead's notes in B differ
};

Diff compare(const Composition& base, const Composition& changed) {
    Diff d;
    const Tick a0 = base.timeMap.barToTick(0), b0 = base.timeMap.barToTick(4), c0 = base.timeMap.barToTick(8),
               end = base.timeMap.barToTick(12);
    for (const char* track : {"BASS", "LEAD"}) {
        if (notesIn(base, track, a0, b0) != notesIn(changed, track, a0, b0)) ++d.outside;
        if (notesIn(base, track, c0, end) != notesIn(changed, track, c0, end)) ++d.outside;
    }
    d.leadB = notesIn(base, "LEAD", b0, c0) != notesIn(changed, "LEAD", b0, c0);
    return d;
}

}  // namespace

MG_TEST_MAIN(mgl_section_param_mg1717_check) {
    const auto base = build("TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6 }\n");
    const auto local = build("TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN B { PARAM rest = 0.4 } }\n");
    const auto whole = build("TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; PARAM rest = 0.4 }\n");
    if (!base || !local || !whole) {
        std::printf("mgl_section_param_mg1717_check: a plan did not compile\n");
        return 1;
    }
    const Diff d = compare(*base, *local);
    const Diff planted = compare(*base, *whole);
    int failures = 0;
    if (d.outside != 0) {
        std::printf("FAIL: %d track-section cells outside B changed\n", d.outside);
        ++failures;
    }
    if (!d.leadB) {
        std::printf("FAIL: the PARAM in B changed nothing in B (the test would prove nothing)\n");
        ++failures;
    }
    if (planted.outside == 0) {
        std::printf("FAIL: planted fault (track-level PARAM) changed nothing outside B; the comparison is blind\n");
        ++failures;
    }
    if (failures) return 1;
    std::printf("mgl_section_param_mg1717_check: OK (0 of 4 cells outside B changed; B changed; planted track-level PARAM caught in %d cells)\n",
                planted.outside);
    return 0;
}
