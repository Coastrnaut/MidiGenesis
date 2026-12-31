// MG-1457 part A (core.candidate.salvage_plan_on_arrangement_failure): when a compose stage after the plan fails and
// salvageOnStageFailure is on, the drafts written before it are kept and named (plan, then each completed stage), the
// report says which stage failed with its error, the review does not run, main is unchanged and the kept plan exports
// to a standard MIDI file. With salvage off the same failure returns the same error (old route).
// Planted failure F0 (real path, no test seam): the in-memory store turns read-only when the failing stage starts.
// F1: the kept-list check is run on a copy without the plan entry and must fail. F2: salvage off must return the error.
// Offline engine only; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <utility>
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
    // The store turns read-only when the stage starts, or (`afterParts`) as soon as the stage has written parts.
    void go(const std::string& failAt, bool salvage, bool afterParts = false) {
        svc.emplace(ws::WorkspaceService::create(store, "salvage").take());
        mainBefore = svc->snapshot("main").value().revision.id.str();
        FullSongOptions o;
        o.variant = WorkflowVariant::Offline;
        o.critiqueRounds = 1;
        o.salvageOnStageFailure = salvage;
        o.onStage = [this, failAt, afterParts](const StageProgress& p) {
            if (p.name == failAt) lastState = p.state;
            if (p.name != failAt || p.state != "running" || !atFailure.empty() || (afterParts && p.written == 0)) return;
            const auto drafts = svc->branches().value();
            for (const auto& b : drafts)
                if (b.head) atFailure[b.name] = bytes(b.name);
            store.setReadOnly(true);  // F0
        };
        result.emplace(runFullSongWorkflow(*svc, o));
        store.setReadOnly(false);
    }
    std::string bytes(const std::string& branch) { return toJson(svc->snapshot(branch).value().envelope.score).dump(); }
    std::string lastState;                         // of the stage that fails
    std::map<std::string, std::string> atFailure;  // branch -> song text when the stage began to fail
};

// Notes in the song, and notes read back from its MIDI file.
std::pair<std::size_t, std::size_t> exported(const Composition& c) {
    std::pair<std::size_t, std::size_t> n{0, 0};
    for (const auto& t : c.tracks) n.first += t.notes.size();
    auto back = midi::readSmf(midi::writeSmf(midi::compositionToSmf(c)));
    midi::ImportReport ir;
    if (!back.ok()) return n;
    if (auto comp = midi::smfToComposition(back.value(), ir); comp.ok())
        for (const auto& t : comp.value().tracks) n.second += t.notes.size();
    return n;
}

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
                check(f.text().find("stopped in the orchestration stage") != std::string::npos && f.text().find(f.kept.front().branch) != std::string::npos,
                      "the text names the stage and the kept drafts: " + f.text());
                for (const auto& d : f.kept)
                    check(r.atFailure.count(d.branch) && r.atFailure[d.branch] == r.bytes(d.branch), d.stage + " draft: byte-identical after the failure");
                bool reviewRan = false;
                for (const auto& s : rep.stages) reviewRan = reviewRan || (s.name == "review" && s.jobs > 0);
                check(!reviewRan && rep.roundsRun == 0, "no review after the failure");
                // Every kept draft exports to a standard MIDI file that reads back with its notes. The plan has sections and
                // chords and no notes yet; the last draft has notes, so an empty file cannot pass.
                for (const auto& d : f.kept) {
                    const auto n = exported(r.svc->snapshot(d.branch).value().envelope.score);
                    check(n.first == n.second, d.stage + " draft: " + std::to_string(n.first) + " notes, read back " + std::to_string(n.second));
                    if (d.stage != "plan") check(n.first > 0, d.stage + " draft has notes");
                }
            }
        }
        check(r.svc->snapshot("main").value().revision.id.str() == r.mainBefore, "main is unchanged");
    }
    // ---- the stage fails after its first group of parts was written: that draft is kept too, as unfinished ----
    {
        Run r;
        r.go("orchestration", true, true);
        const bool named = r.result->ok() && r.result->value().stageFailure;
        check(named && keptMatches(*r.svc, *r.result->value().stageFailure, {"plan", "foundation", "rhythm", "orchestration"}),
              "a half-written stage: its draft is kept last");
        if (named) {
            const FullSongReport& rep = r.result->value();
            const auto& kept = rep.stageFailure->kept;
            for (std::size_t i = 0; i < kept.size(); ++i) check(kept[i].unfinished == (i + 1 == kept.size()), kept[i].stage + ": unfinished only for the last one");
            check(rep.stageFailure->text().find("orchestration (unfinished): draft branch " + kept.back().branch) != std::string::npos, "the text calls it unfinished");
            check(rep.finalRevision == kept.back().revision && songOutcome(rep) == SongOutcome::Incomplete, "the song is that draft, and not complete");
            // What the report calls missing is what the song lacks, and only that. The group that failed reads as failed.
            const auto song = r.svc->snapshot(rep.finalBranch).value().envelope.score;
            const auto reference = offlineReference().take();
            std::size_t failedParts = 0, notAsked = 0;
            for (const auto& w : studyWindows(reference)) {
                if (windowPatch(reference, w).add.empty()) continue;
                const MissingPart* m = nullptr;
                for (const auto& p : rep.missing)
                    if (p.key == w.key) m = &p;
                check((m != nullptr) == windowPatch(song, w).add.empty(), w.key + ": missing exactly when the song has no notes there");
                if (m && m->reason == missing::kFailed) ++failedParts, check(m->code == rep.stageFailure->code, w.key + ": names the error");
                if (m && m->reason == missing::kNotAsked) ++notAsked;
                check(!m || m->reason == missing::kFailed || m->reason == missing::kNotAsked, w.key + ": failed or not asked (" + (m ? m->reason : "") + ")");
            }
            check(r.lastState == "failed", "the stage ends as failed, not as done (" + r.lastState + ")");
            check(failedParts > 0, "the group that failed is listed as failed (" + std::to_string(failedParts) + ", not asked " + std::to_string(notAsked) + ")");
        }
    }
    // ---- failure at the rhythm stage keeps plan and foundation only ----
    {
        Run r;
        r.go("rhythm", true);
        check(r.result->ok() && r.result->value().stageFailure && r.result->value().stageFailure->stage == "rhythm" &&
                  keptMatches(*r.svc, *r.result->value().stageFailure, {"plan", "foundation"}),
              "rhythm failure: kept plan and foundation only");
    }
    // ---- the plan stage itself fails: an error, salvage or not (FR-004) ----
    for (const bool salvage : {true, false}) {
        Run r;
        r.go("plan", salvage);
        check(!r.result->ok() && readOnlyCode(r.result->error().code), std::string("plan stage failure, salvage ") + (salvage ? "on" : "off") + ": the error");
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
