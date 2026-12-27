// Qt-free check of MG-1370: a request that the AI service declines ends the song, with no retry and no further request.
// Cases: the refusal as stop reason, as failure kind and inside a tool conversation; a refusal on a retry; four workers;
// and, planted, what must not stop a song: an unreadable answer (retried), a refusing text and another failure.
// Scripted mock provider only, nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "song_outcome_mocks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace song_outcome_mocks;

const std::string kDeclined = "lead@1-8";

Script declines(ai::StructuredResponse refusal, int onAttempt = 0) {
    return [refusal, onAttempt](const StudyWindow& w, int attempt) -> std::optional<ai::StructuredResponse> {
        if (w.key != kDeclined) return std::nullopt;
        if (attempt < onAttempt) return answer("not a result");
        return refusal;
    };
}

int checkStopped(const Song& song, Run& run, const FullSongReport& r, const std::string& code) {
    CHECK(songOutcome(r) == SongOutcome::Stopped && songOutcomeName(songOutcome(r)) == "stopped");
    CHECK(r.stop && r.stop->key == kDeclined && r.stop->track == "Lead" && r.stop->fromBar == 1 && r.stop->toBar == 8 && r.stop->code == code);
    CHECK(songOutcomeSentence(r).find("declined the request for Lead, bars 1-8") != std::string::npos);
    CHECK(run.mainUnchanged() && r.critiqueStop.empty());
    // The harmony written before stays; every other planned range is listed, and only one of them is the declined one.
    const auto draft = run.svc->snapshot(r.finalBranch).take().envelope.score;
    CHECK(notesOf(draft, "Piano") > 0 && notesOf(draft, "Bass") == 0 && notesOf(draft, "Drums") == 0);
    int refused = 0;
    for (const auto& w : song.windows) {
        const MissingPart* listed = nullptr;
        for (const auto& p : r.missing)
            if (p.key == w.key) listed = &p;
        CHECK((listed != nullptr) == windowPatch(draft, w).add.empty());
        if (!listed) continue;
        refused += listed->reason == "refused" ? 1 : 0;
        CHECK(listed->reason == (w.key == kDeclined ? "refused" : "not_asked"));
    }
    CHECK(refused == 1);
    const Json j = r.toJson();
    CHECK(j["outcome"].asString() == "stopped" && !j["complete"].asBool() && j["stopped_at"]["track"].asString() == "Lead" &&
          j["stopped_at"]["code"].asString() == code);
    return 0;
}

// One worker: the declined request is the last one.
int caseForms() {
    const Song song;
    struct Form {
        const char* name;
        ai::StructuredResponse refusal;
        std::string code;
        int attempt;
        bool tools;
    };
    const Form forms[] = {
        {"stop reason", answer("", ai::StopReason::Refusal), "refusal", 0, false},
        {"failure kind", failure(ai::FailureKind::Refusal, "provider.refusal"), "provider.refusal", 0, false},
        {"tool conversation", answer("", ai::StopReason::Refusal), "refusal", 0, true},
        {"on a retry", answer("", ai::StopReason::Refusal), "refusal", 1, false},
    };
    for (const auto& f : forms) {
        std::printf("form: %s\n", f.name);
        Run run(song, declines(f.refusal, f.attempt));
        run.options.critiqueRounds = 1;  // the review must not run either
        if (f.tools) run.options.variant = WorkflowVariant::ToolUse;
        auto r = run.go();
        CHECK(r.ok());
        CHECK(run.sent->asked.back() == kDeclined + "#" + std::to_string(f.attempt));
        if (checkStopped(song, run, r.value(), f.code)) return 1;
    }
    return 0;
}

int caseWorkers() {
    const Song song;
    Run run(song, declines(answer("", ai::StopReason::Refusal)));
    run.options.workers = 4;
    auto r = run.go();
    CHECK(r.ok() && r->stop && songOutcome(r.value()) == SongOutcome::Stopped);
    // The lead batch holds two ranges; whatever was already being sent may finish, no later batch is asked.
    for (const auto& key : run.sent->asked) CHECK(key.rfind("piano@", 0) == 0 || key == "lead@1-8#0" || key == "lead@17-24#0");
    return 0;
}

int casePlanted() {
    const Song song;
    {  // an unreadable answer is retried and the song goes on
        Run run(song, declines(answer(roleResultDocument("fine", {}, windowPatch(song.reference, *song.find(kDeclined))).dump()), 1));
        auto r = run.go();
        CHECK(r.ok() && !r->stop && songOutcome(r.value()) == SongOutcome::Complete && r->repairTurns == 1);
        CHECK(run.sent->count() == song.windows.size() + 1);
    }
    {  // the words of an answer never stop a song
        Run run(song, declines(answer("I cannot help with this request. Refusal.")));
        auto r = run.go();
        CHECK(r.ok() && !r->stop && songOutcome(r.value()) == SongOutcome::Incomplete && r->repairTurns == run.options.maxRepairs);
    }
    {  // another failure neither stops the song nor counts as a refusal
        Run run(song, declines(failure(ai::FailureKind::Timeout, "net.timeout")));
        auto r = run.go();
        CHECK(r.ok() && !r->stop && r->missing.size() == 1 && r->missing[0].reason == "failed");
        CHECK(run.sent->count() == song.windows.size());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(refusal_stop_check) {
    if (caseForms() || caseWorkers() || casePlanted()) return 1;
    std::printf("refusal_stop_check: OK (a declined request is the last one; unreadable answers are still retried)\n");
    return 0;
}
