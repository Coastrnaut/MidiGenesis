// Qt-free composer workbench check (MG-293): links only mg_core and runs in every preset including the core-only one.
// Load an inline original plan, lock a track, generate offline proposals, preview each without mutation, approve one
// and confirm the lock digest is unchanged and the approved piece equals the previewed candidate.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/orchestration/lock_check.h"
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
    // MG-3933: a region lock on bar 2 of the bass. The plan keeps the lock, and a proposal that softens the bass is refused.
    mg::Composition region = *loaded.composition;
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = 4 * 96;
    lock.end = 8 * 96;
    lock.reason = "approved riff";
    for (const auto& t : region.tracks)
        if (t.name == "BASS") lock.tracks = {t.id};
    CHECK(mg::setRegionLocks(region, {lock}).ok());
    auto again = wb::loadPlan(kPlan, 3, &region);
    CHECK(again.ok() && mg::regionLocksOf(*again.composition).value().size() == 1);
    CHECK(mg::orch::checkLocksBeforeSaving(region, *again.composition, mg::orch::ControllerSource::PlanOnly).ok());
    std::string shorter = kPlan;  // a plan that ends before the locked bars
    shorter.replace(shorter.find("2 BARS"), 6, "1 BARS");
    shorter.replace(shorter.find("C | G | F | C; LOCK BAR 2"), 25, "C");
    auto cut = wb::loadPlan(shorter, 3, &region);
    CHECK(!cut.ok() || !mg::orch::checkLocksBeforeSaving(region, *cut.composition, mg::orch::ControllerSource::PlanOnly).ok());
    wb::Proposal softer;
    softer.id = "p1";
    softer.transaction.baseRevision = wb::fingerprint(region);
    mg::mgl::TxOp op;
    op.kind = mg::mgl::TxOpKind::AdjustTrack;
    op.track = "BASS";
    op.velocityOffset = -8;
    softer.transaction.ops = {op};
    const auto refused = wb::preview(region, softer, false);
    CHECK(!refused.ok && refused.diagnostics.size() == 1);
    CHECK(refused.diagnostics[0].message.find("region lock rl1") != std::string::npos);
    for (const auto& p : wb::offlineProposals(region, 1).proposals) CHECK(wb::preview(region, p, false).ok);

    // MG-1518 FR-008: the comparison of a proposal that makes a region of a chord track again says once that the rest of the
    // song keeps its old chords, when the song was saved before VOICING was heard; a song with the mark says nothing.
    auto voiced = wb::loadPlan("MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G; VOICING DROP2 }\n"
                               "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }\n", 1);
    CHECK(voiced.ok());
    for (const bool saved : {false, true}) {
        mg::Composition piece = *voiced.composition;
        if (saved) CHECK(piece.metadata.erase(mg::mgl::kVoicingMetadataKey) == 1);
        wb::Proposal anew;
        anew.id = "p1";
        anew.transaction.baseRevision = wb::fingerprint(piece);
        mg::mgl::TxOp make;
        make.kind = mg::mgl::TxOpKind::RegeneratePhrase;
        make.track = "PAD";
        make.section = "A";
        make.seed = 7;
        anew.transaction.ops = {make};
        const auto compared = wb::preview(piece, anew, false);
        CHECK(compared.ok);
        int notes = 0;
        for (const auto& d : compared.diagnostics) notes += d.code == "mgl.tx.voicing_region";
        CHECK(notes == (saved ? 1 : 0));
    }

    std::printf("composer_workbench_check: OK (%zu proposals)\n", set.proposals.size());
    return 0;
}
