// MG-678 (R6-045): core.r6_requested_form. After a plan that ended normally the delivered song is compared with the
// brief on sections (count and bars per section), length (within one bar) and tempo (within 0.5 BPM) by the MG-668
// instrument's rules; an under-delivered form is flagged incomplete on exactly the planted fields; a plan that did not
// end normally is not_checked, never complete. Qt-free, offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"

using namespace mg;

#define RF_CHECK(x) do { if (!(x)) { std::printf("r6_requested_form_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
const char* kSong =
    "MGL 1\nCOMPOSITION \"Form\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
    "SECTION Intro 8 BARS { TYPE INTRO; ENERGY 0.3 }\nSECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.5 }\n"
    "SECTION Chorus 8 BARS { TYPE CHORUS; ENERGY 0.8 }\nSECTION Outro 8 BARS { TYPE OUTRO; ENERGY 0.3 }\n"
    "HARMONY main { C | F | G | C | Am | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";

analysis::AdherenceTargets brief(bool tempo = true) {
    analysis::AdherenceTargets t;
    t.source = "brief_targets";
    if (tempo) t.tempo = 100;
    t.lengthBars = 32;
    t.sections = std::vector<analysis::SectionTarget>{{"Intro", 8}, {"Verse", 8}, {"Chorus", 8}, {"Outro", 8}};
    return t;
}

std::string flagged(const analysis::RequestedForm& f) {
    std::string s;
    for (const auto& m : f.missing()) s += (s.empty() ? "" : ",") + m;
    return s;
}

void show(const char* name, const analysis::RequestedForm& f) {
    std::printf("%-12s %s\n", name, f.toJson().dump().c_str());
}
}  // namespace

MG_TEST_MAIN(r6_requested_form_check) {
    auto plan = analysis::instrumentPlanFromMgl(kSong);
    RF_CHECK(plan.ok());
    const Composition full = plan.value().realised;

    // US3.1: all four sections, 32 bars, 100 BPM: complete.
    {
        auto r = analysis::checkRequestedForm(brief(), full, true);
        RF_CHECK(r.ok());
        show("complete", r.value());
        RF_CHECK(r.value().status == "complete");
        RF_CHECK(r.value().fields.size() == 3);
        RF_CHECK(r.value().fields[0].field == "sections" && r.value().fields[1].field == "length" && r.value().fields[2].field == "tempo");
        for (const auto& f : r.value().fields) RF_CHECK(f.status == "delivered");
    }
    // US3.2: only the first two sections (16 bars): incomplete on sections and length.
    {
        Composition c = full;
        const Tick half = c.timeMap.barToTick(16);
        for (auto& t : c.tracks) {
            std::vector<Note> keep;
            for (const auto& n : t.notes)
                if (n.start + n.duration <= half) keep.push_back(n);
            t.notes = keep;
        }
        std::vector<Section> first;
        for (const auto& s : c.sections)
            if (s.startBar + s.bars <= 16) first.push_back(s);
        c.sections = first;
        auto r = analysis::checkRequestedForm(brief(), c, true);
        RF_CHECK(r.ok());
        show("two sections", r.value());
        RF_CHECK(r.value().status == "incomplete");
        RF_CHECK(flagged(r.value()) == "sections,length");
        RF_CHECK(r.value().fields[0].requested == "4" && r.value().fields[0].delivered == "2");
        RF_CHECK(r.value().fields[1].requested == "32" && r.value().fields[1].delivered == "16");
    }
    // US3.3: tempo 120 for a brief of 100: tempo flagged only.
    {
        Composition c = full;
        c.timeMap.setTempo(0, 120);
        auto r = analysis::checkRequestedForm(brief(), c, true);
        RF_CHECK(r.ok());
        show("tempo 120", r.value());
        RF_CHECK(r.value().status == "incomplete");
        RF_CHECK(flagged(r.value()) == "tempo");
    }
    // US3.4: a plan that did not end normally is not_checked with the stop reason, never complete.
    {
        auto r = analysis::checkRequestedForm(brief(), full, false, "budget.requests");
        RF_CHECK(r.ok());
        show("stopped", r.value());
        RF_CHECK(r.value().status == "not_checked");
        RF_CHECK(r.value().stopReason == "budget.requests");
        RF_CHECK(r.value().fields.empty());
    }
    // US3.5: no tempo in the brief: tempo not_stated, form complete.
    {
        Composition c = full;
        c.timeMap.setTempo(0, 140);
        auto r = analysis::checkRequestedForm(brief(false), c, true);
        RF_CHECK(r.ok());
        show("no tempo", r.value());
        RF_CHECK(r.value().status == "complete");
        RF_CHECK(r.value().fields[2].status == "not_stated" && r.value().fields[2].requested.empty());
    }
    // Edge: more sections than requested is incomplete on sections; length within one bar stays delivered.
    {
        Composition c = full;
        Section extra = c.sections.back();
        extra.label = "Tag";
        extra.startBar = 31;
        extra.bars = 1;
        c.sections.back().bars = 7;
        c.sections.push_back(extra);
        auto r = analysis::checkRequestedForm(brief(), c, true);
        RF_CHECK(r.ok());
        show("extra", r.value());
        RF_CHECK(flagged(r.value()) == "sections");
    }

    std::printf("r6_requested_form_check: OK\n");
    return 0;
}
