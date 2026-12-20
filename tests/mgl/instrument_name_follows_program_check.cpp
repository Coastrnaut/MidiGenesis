// MG-1981 mgl.instrument_name_follows_program: when an adjust_track transaction (what every proposal uses) changes a
// track's program, the plan's INSTRUMENT is updated in the same transaction, and the orchestrator's review resolves the
// track by the new name. With no catalogue instrument for the new program the old name is removed (never kept) and the
// role is written so it does not change. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/orchestrator.h"

using namespace mg;

#define IN_CHECK(x) do { if (!(x)) { std::printf("instrument_name_follows_program_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const std::string kPlan =
    "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { HARMONY main }\nHARMONY main { C | F | G | C }\n"
    "TRACK KEYS { ENGINE comp_block; INSTRUMENT acoustic_piano }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE bass; INSTRUMENT electric_bass }\n"
    "TRACK LEAD { ENGINE contour_flat; ROLE lead }\n";

std::optional<mgl::Project> project() {
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.document) return std::nullopt;
    auto r = mgl::compile(*parsed.document);
    if (!r.ok()) return std::nullopt;
    return mgl::Project{*parsed.document, *r.composition};
}

const mgl::TrackStmt* planTrack(const mgl::Project& p, const std::string& name) {
    for (const auto& t : p.plan.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* scoreTrack(const mgl::Project& p, const std::string& name) {
    for (const auto& t : p.score.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

mgl::Transaction programTx(const mgl::Project& p, const std::string& track, int program) {
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::AdjustTrack;
    op.track = track;
    op.program = program;
    mgl::Transaction tx;
    tx.baseRevision = mgl::revisionOf(p);
    tx.ops.push_back(op);
    return tx;
}

bool diffNames(const mgl::TxReceipt& r, const std::string& part) {
    return std::any_of(r.diff.planPaths.begin(), r.diff.planPaths.end(), [&](const std::string& s) { return s.find(part) != std::string::npos; });
}

}  // namespace

MG_TEST_MAIN(instrument_name_follows_program_check) {
    auto base = project();
    IN_CHECK(base.has_value());
    IN_CHECK(scoreTrack(*base, "KEYS")->role == TrackRole::Piano && scoreTrack(*base, "KEYS")->program == 0);

    // US1: program 4 on the acoustic_piano track names electric_piano in the same transaction.
    {
        mgl::Project p = *base;
        auto receipt = mgl::applyTransaction(p, programTx(p, "KEYS", 4));
        IN_CHECK(receipt.ok);
        const auto* t = planTrack(p, "KEYS");
        IN_CHECK(t->instrument == std::optional<std::string>("electric_piano") && t->program == std::optional<int>(4));
        IN_CHECK(diffNames(receipt, "/instrument"));
        // The review resolves the track by its plan name.
        const auto a = orch::resolveInstrument(p.plan, *scoreTrack(p, "KEYS"));
        IN_CHECK(a.instrument == "electric_piano" && a.source == "plan" && a.program == 4);
        // Undo restores the old name.
        auto undone = mgl::undoTransaction(p, receipt);
        IN_CHECK(undone.ok && planTrack(p, "KEYS")->instrument == std::optional<std::string>("acoustic_piano"));
    }
    // All-or-nothing: a later failing operation leaves the name and the program as they were.
    {
        mgl::Project p = *base;
        auto tx = programTx(p, "KEYS", 4);
        tx.ops.push_back(programTx(p, "NO_SUCH_TRACK", 4).ops.front());
        IN_CHECK(!mgl::applyTransaction(p, tx).ok);
        IN_CHECK(planTrack(p, "KEYS")->instrument == std::optional<std::string>("acoustic_piano") && !planTrack(p, "KEYS")->program);
    }
    // US2: no piano with program 5 in the catalogue: the old name goes, the role stays piano.
    {
        mgl::Project p = *base;
        IN_CHECK(mgl::applyTransaction(p, programTx(p, "KEYS", 5)).ok);
        const auto* t = planTrack(p, "KEYS");
        IN_CHECK(!t->instrument && t->role == std::optional<std::string>("piano") && t->program == std::optional<int>(5));
        auto again = mgl::compile(p.plan);
        IN_CHECK(again.ok());
        const Track* k = nullptr;
        for (const auto& tr : again.composition->tracks)
            if (tr.name == "KEYS") k = &tr;
        IN_CHECK(k && k->role == TrackRole::Piano && k->program == 5);
    }
    // No-op cases: the named instrument's own program keeps the name; a track without INSTRUMENT gets none.
    {
        mgl::Project p = *base;
        IN_CHECK(mgl::applyTransaction(p, programTx(p, "BASS", 33)).ok);
        IN_CHECK(planTrack(p, "BASS")->instrument == std::optional<std::string>("electric_bass"));
        IN_CHECK(mgl::applyTransaction(p, programTx(p, "LEAD", 80)).ok);
        IN_CHECK(!planTrack(p, "LEAD")->instrument);
        // Another bass program in the catalogue: the name follows (synth_bass is program 38).
        IN_CHECK(mgl::applyTransaction(p, programTx(p, "BASS", 38)).ok);
        IN_CHECK(planTrack(p, "BASS")->instrument == std::optional<std::string>("synth_bass"));
    }

    std::printf("instrument_name_follows_program_check: OK\n");
    return 0;
}
