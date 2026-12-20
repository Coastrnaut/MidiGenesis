// MG-1967: mute, entry and density overrides on a section produce the planned track activity in the compiled song
// (specs/1967-mg-1967-mgl-plan-and-diagnostics-system-guard-part-2-of-2). Planted plans only; Qt-free, offline.
// Fails when a muted track still sounds.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/section_activity.h"

using namespace mg;
using namespace mg::mgl;

#define SO_CHECK(x) do { if (!(x)) { std::printf("section_overrides_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const ActivityCell* cellOf(const ActivityReport& r, const std::string& track, std::size_t section) {
    for (const auto& c : r.cells)
        if (c.track == track && c.sectionIndex == section) return &c;
    return nullptr;
}

// A: everything plays. B: LEAD muted, KEYS thinned to half, BASS thinned to nothing. HATS enter in B (SECTIONS).
const char* kPlan =
    "MGL 1\n"
    "COMPOSITION \"Overrides\"\n"
    "KEY C_MAJOR\n"
    "TEMPO 100\n"
    "SECTION A 4 BARS\n"
    "SECTION B 4 BARS\n"
    "HARMONY main { I | IV | V | I }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; SECTIONS B }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; IN B { DENSITY 0 } }\n"
    "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6; IN B { DENSITY 0.5 } }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; IN B { MUTE } }\n";

// ARRANGE ENERGY: LEAD enters only from energy 0.6 (PARAM energy_entry); the pad rests below 0.4 by its role.
const char* kEnergyPlan =
    "MGL 1\n"
    "COMPOSITION \"Entry\"\n"
    "ARRANGE ENERGY\n"
    "KEY C_MAJOR\n"
    "TEMPO 100\n"
    "SECTION LOW 4 BARS { ENERGY 0.2 }\n"
    "SECTION HIGH 4 BARS { ENERGY 0.8 }\n"
    "HARMONY main { I | IV | V | I }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; PARAM energy_entry = 0.6 }\n";

}  // namespace

MG_TEST_MAIN(section_overrides_check) {
    {
        auto parsed = parseText(kPlan);
        SO_CHECK(parsed.document.has_value());
        const ActivityReport r = sectionActivity(*parsed.document, 3);
        SO_CHECK(r.ok && r.cells.size() == 8);
        // mute
        const ActivityCell* lead = cellOf(r, "LEAD", 1);
        SO_CHECK(lead && lead->planned == kActivitySilent && lead->reason == kActivityMuted && lead->notes == 0 && lead->violation.empty());
        SO_CHECK(cellOf(r, "LEAD", 0)->planned == kActivityPlaying && cellOf(r, "LEAD", 0)->notes > 0);
        // entry by SECTIONS
        const ActivityCell* drumsA = cellOf(r, "DRUMS", 0);
        SO_CHECK(drumsA && drumsA->planned == kActivitySilent && drumsA->reason == kActivityNotInSections && drumsA->notes == 0);
        SO_CHECK(cellOf(r, "DRUMS", 1)->planned == kActivityPlaying && cellOf(r, "DRUMS", 1)->notes > 0);
        // density
        const ActivityCell* keys = cellOf(r, "KEYS", 1);
        SO_CHECK(keys && keys->planned == kActivityPlaying && keys->density == 0.5 && keys->unthinnedNotes);
        SO_CHECK(*keys->unthinnedNotes >= 2 && keys->notes < *keys->unthinnedNotes && keys->notes > 0 && keys->violation.empty());
        const ActivityCell* bass = cellOf(r, "BASS", 1);
        SO_CHECK(bass && bass->density == 0.0 && bass->notes == 0 && bass->violation.empty());
        SO_CHECK(r.violations() == 0);
        SO_CHECK(sectionActivityText(r).find("no violations") != std::string::npos);
        const Json j = sectionActivityJson(r);
        SO_CHECK(j["schema"].asString() == kSectionActivitySchema && j["violations"].asInt() == 0 && j["cells"].size() == 8);

        // The fail case: a muted track that still sounds is named.
        ActivityReport planted = r;
        for (auto& c : planted.cells)
            if (c.track == "LEAD" && c.sectionIndex == 1) c.notes = 3;
        checkSectionActivity(planted);
        SO_CHECK(planted.violations() == 1 && cellOf(planted, "LEAD", 1)->violation == kActivitySilentSounds);
        SO_CHECK(sectionActivityText(planted).find("LEAD in B#2: silent_cell_sounds") != std::string::npos);
        // A density that did not thin, and density 0 that sounds.
        for (auto& c : planted.cells) {
            if (c.track == "KEYS" && c.sectionIndex == 1) c.notes = *c.unthinnedNotes;
            if (c.track == "BASS" && c.sectionIndex == 1) c.notes = 1;
        }
        checkSectionActivity(planted);
        SO_CHECK(cellOf(planted, "KEYS", 1)->violation == kActivityDensityNotThinned);
        SO_CHECK(cellOf(planted, "BASS", 1)->violation == kActivityDensityZeroSounds);
        // Deterministic for a plan and a seed.
        SO_CHECK(sectionActivityJson(sectionActivity(*parsed.document, 3)).dump() == j.dump());
    }
    {
        auto parsed = parseText(kEnergyPlan);
        SO_CHECK(parsed.document.has_value());
        const ActivityReport r = sectionActivity(*parsed.document, 1);
        SO_CHECK(r.ok);
        const ActivityCell* lead = cellOf(r, "LEAD", 0);
        SO_CHECK(lead && lead->planned == kActivitySilent && lead->reason == kActivityBelowEnergyEntry && lead->notes == 0);
        SO_CHECK(cellOf(r, "LEAD", 1)->planned == kActivityPlaying && cellOf(r, "LEAD", 1)->notes > 0);
        const ActivityCell* pad = cellOf(r, "PAD", 0);
        SO_CHECK(pad && pad->reason == kActivityBelowEnergyEntry && pad->notes == 0);
        SO_CHECK(cellOf(r, "BASS", 0)->planned == kActivityPlaying);
        SO_CHECK(r.violations() == 0);
    }
    {
        auto parsed = parseText("MGL 1\nTEMPO 100\nSECTION A 4 BARS { HARMONY nope }\nTRACK X { ENGINE contour_arch; ROLE LEAD }\n");
        if (parsed.document) {
            const ActivityReport r = sectionActivity(*parsed.document, 1);
            SO_CHECK(!r.ok && r.cells.empty() && !r.diagnostics.empty());
        }
    }
    std::printf("section_overrides_check: OK\n");
    return 0;
}
