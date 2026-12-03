// Qt-free composer workbench check (MG-293): links only mg_core and runs in every preset including the core-only one.
// Load an inline original plan, lock a track, generate offline proposals, preview each without mutation, approve one
// and confirm the lock digest is unchanged and the approved piece equals the previewed candidate.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/workbench.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
const char* kPlan = "MGL 1\nCOMPOSITION \"Workbench core check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G | F | C; LOCK BAR 2 }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
}  // namespace

MG_TEST_MAIN(composer_workbench_core_check) {
    namespace wb = mg::orch::wb;
    auto loaded = wb::loadPlan(kPlan, 3);
    CHECK(loaded.ok());
    mg::Composition c = *loaded.composition;
    for (auto& t : c.tracks)
        if (t.name == "BASS") t.locked = true;
    const std::string before = mg::toJson(c).dump();
    const std::string locks = wb::lockDigest(c);
    auto set = wb::offlineProposals(c, 1);
    CHECK(!set.proposals.empty());
    CHECK(mg::toJson(c).dump() == before);
    std::optional<wb::Preview> chosen;
    const wb::Proposal* chosenP = nullptr;
    for (const auto& p : set.proposals) {
        CHECK(p.provenance.source == mg::orch::ProvenanceSource::Offline);
        auto pv = wb::preview(c, p, false);
        CHECK(pv.ok);
        CHECK(mg::toJson(c).dump() == before);
        CHECK(wb::lockDigest(*pv.candidate) == locks);
        if (!chosen) { chosen = pv; chosenP = &p; }
    }
    CHECK(!wb::approvedComposition(c, *chosenP, std::nullopt).ok());
    auto ap = wb::approvedComposition(c, *chosenP, chosen);
    CHECK(ap.ok());
    CHECK(mg::toJson(ap.value()).dump() == mg::toJson(*chosen->candidate).dump());
    CHECK(wb::lockDigest(ap.value()) == locks);
    CHECK(wb::fingerprint(ap.value()) == chosen->afterRevision);
    std::printf("composer_workbench_check: OK (%zu proposals)\n", set.proposals.size());
    return 0;
}
