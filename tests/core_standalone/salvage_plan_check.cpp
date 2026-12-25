// MG-1457 part A (core.candidate.salvage_plan_on_arrangement_failure): when a compose stage after the plan fails and
// salvageOnStageFailure is on, the drafts written before it are kept and named (plan, then each completed stage), the
// report says which stage failed with its error, the review does not run, main is unchanged and the kept plan exports
// to a standard MIDI file. With salvage off the same failure returns the same error (old route).
// Planted failure F0 (real path, no test seam): the in-memory store turns read-only when the failing stage starts.
// F1: the kept-list check is run on a copy without the plan entry and must fail. F2: salvage off must return the error.
// Offline engine only; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/full_song_workflow.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Run {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::string mainBefore;
    std::optional<Result<FullSongReport>> result;
    void go(const std::string& failAt, bool salvage) {
        svc.emplace(ws::WorkspaceService::create(store, "salvage").take());
        mainBefore = svc->snapshot("main").value().revision.id.str();
        FullSongOptions o;
        o.variant = WorkflowVariant::Offline;
        o.critiqueRounds = 1;
        o.salvageOnStageFailure = salvage;
        o.onStage = [this, failAt](const StageProgress& p) {
            if (p.name == failAt && p.state == "running") store.setReadOnly(true);  // F0
        };
        result.emplace(runFullSongWorkflow(*svc, o));
        store.setReadOnly(false);
    }
};

bool readOnlyCode(const std::string& code) { return code == "ws.service.read_only" || code == "ws.store.read_only"; }

// The report's kept list names exactly `stages`, in order, each branch existing with the named version as its head.
bool keptMatches(ws::WorkspaceService& svc, const StageFailure& f, const std::vector<std::string>& stages) {
    if (f.kept.size() != stages.size()) return false;
    for (std::size_t i = 0; i < stages.size(); ++i) {
        if (f.kept[i].stage != stages[i]) return false;
        auto snap = svc.snapshot(f.kept[i].branch);
        if (!snap.ok() || snap.value().revision.id.str() != f.kept[i].revision) return false;
    }
    return true;
}
}  // namespace

MG_TEST_MAIN(salvage_plan_check) {
    // ---- failure in the orchestration stage, salvage on ----
    {
        Run r;
        r.go("orchestration", true);
        check(r.result->ok(), "orchestration failure, salvage on: a report, not an error (" +
                                  (r.result->ok() ? std::string() : r.result->error().code + " " + r.result->error().message) + ")");
        if (r.result->ok()) {
            const FullSongReport& rep = r.result->value();
            check(rep.stageFailure.has_value(), "the report names a stage failure");
            if (rep.stageFailure) {
                const StageFailure& f = *rep.stageFailure;
                check(f.stage == "orchestration", "failed stage is orchestration (" + f.stage + ")");
                check(readOnlyCode(f.code), "the read-only refusal is named (" + f.code + ")");
                check(keptMatches(*r.svc, f, {"plan", "foundation", "rhythm"}), "kept: plan, foundation, rhythm drafts, each at its named version");
                StageFailure noPlan = f;  // F1: a report that dropped the plan must not pass the check
                noPlan.kept.erase(noPlan.kept.begin());
                check(!keptMatches(*r.svc, noPlan, {"plan", "foundation", "rhythm"}), "F1: a kept list without the plan is caught");
                check(rep.finalBranch == f.kept.back().branch && rep.finalRevision == f.kept.back().revision, "the final draft is the last kept draft");
                const Json j = rep.toJson();
                check(j["stage_failure"]["stage"].asString() == "orchestration" && j["stage_failure"]["kept"].asArray().size() == 3,
                      "JSON stage_failure names the stage and the 3 kept drafts");
                bool reviewRan = false;
                for (const auto& s : rep.stages) reviewRan = reviewRan || (s.name == "review" && s.jobs > 0);
                check(!reviewRan && rep.roundsRun == 0, "no review after the failure");
                // The kept plan exports to a standard MIDI file and reads back with the same notes.
                auto plan = r.svc->snapshot(f.kept.front().branch);
                check(plan.ok(), "the kept plan reads");
                if (plan.ok()) {
                    const Composition& c = plan.value().envelope.score;
                    std::size_t notes = 0;
                    for (const auto& t : c.tracks) notes += t.notes.size();
                    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
                    auto back = midi::readSmf(bytes);
                    std::size_t read = 0;
                    if (back.ok()) {
                        midi::ImportReport ir;
                        auto comp = midi::smfToComposition(back.value(), ir);
                        if (comp.ok())
                            for (const auto& t : comp.value().tracks) read += t.notes.size();
                    }
                    check(!bytes.empty() && back.ok() && read == notes, "the kept plan exports to MIDI and reads back with " + std::to_string(notes) +
                                                                            " notes (" + std::to_string(read) + ")");
                }
            }
        }
        check(r.svc->snapshot("main").value().revision.id.str() == r.mainBefore, "main is unchanged");
    }
    // ---- failure at the rhythm stage keeps plan and foundation only ----
    {
        Run r;
        r.go("rhythm", true);
        check(r.result->ok() && r.result->value().stageFailure && r.result->value().stageFailure->stage == "rhythm" &&
                  keptMatches(*r.svc, *r.result->value().stageFailure, {"plan", "foundation"}),
              "rhythm failure: kept plan and foundation only");
    }
    // ---- F2: salvage off returns the same read-only error (old route) ----
    {
        Run r;
        r.go("orchestration", false);
        check(!r.result->ok() && readOnlyCode(r.result->error().code),
              "F2: salvage off returns the read-only error (" + (r.result->ok() ? std::string("a report") : r.result->error().code) + ")");
    }
    // ---- no failure: no stage_failure key ----
    {
        Run r;
        r.go("never", true);
        check(r.result->ok() && !r.result->value().stageFailure && !r.result->value().toJson().contains("stage_failure"),
              "no failure: the report has no stage_failure");
    }
    if (failures) {
        std::printf("salvage_plan_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("salvage_plan_check: OK\n");
    return 0;
}
