// Qt-free MG-369 autonomous mode check (mg_core only; every preset including core-only): explicit start, a request
// limit enforced from journal rows, safe results staged on the draft with checkpoints, main unchanged until the
// person's promotion.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

// MG-4704 T007: the autonomous way of promoting also leaves out, and names, what is locked in main.
static int checkPartialPromotion() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "auto", ids).take();
    CHECK(ws::DocumentBridge::attach(song).take().edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").take();
    auto draft = ws::DocumentBridge::attach(song, "draft-auto").take();
    Composition c = draft.score();
    c.tracks[0].notes[2].pitch = 50;
    c.tracks[0].notes[5].pitch = 52;
    CHECK(draft.edit(c, "two notes").ok());
    auto mainPerson = ws::DocumentBridge::attach(song).take();
    c = mainPerson.score();
    const int kept = c.tracks[0].notes[2].pitch;
    c.tracks[0].notes[2].locked = true;
    CHECK(mainPerson.edit(c, "lock").ok());
    PromotionSummary sum;
    CHECK(autonomy.promote(sid, mainPerson, TaskActor::user(), "accept the draft", &sum).ok());
    const auto head = song.snapshot("main").take();
    CHECK(head.revision.parents.size() == 1 && sum.partial && sum.leftOut.size() == 1);
    CHECK(sum.leftOut[0].find(" (Bass) bar 3, 1 change (locked)") != std::string::npos);
    CHECK(head.envelope.score.tracks[0].notes[2].pitch == kept && head.envelope.score.tracks[0].notes[5].pitch == 52);
    return 0;
}

MG_TEST_MAIN(autonomous_mode_check) {
    CHECK(checkPartialPromotion() == 0);
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "auto", ids).take();
    auto mainPerson = ws::DocumentBridge::attach(song).take();
    CHECK(mainPerson.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").take();
    const auto mainToken = song.snapshot("main").take().token.str();
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = autonomy.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated); };

    CHECK(!move("form@song", TaskState::Ready).ok());
    CHECK(autonomy.start(sid, {2, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "go").ok());
    for (int i = 0; i < 2; ++i) {
        CHECK(autonomy.admit(sid, 0).ok());
        std::string digest(64, '1');
        digest[63] = static_cast<char>('0' + i);
        CHECK(journal.recordIntent(ws::IntentInput{mgtest::taskId(sessions, sid, "form@song"), 0, true, digest, std::nullopt, std::nullopt,
                                                   std::nullopt})
                  .ok());
    }
    CHECK(!autonomy.admit(sid, 0).ok());
    CHECK(autonomy.usage(sid).take().stopped == AutonomyStop::Calls);
    CHECK(autonomy.start(sid, {50, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "more").ok());
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok() && move(k, TaskState::Succeeded).ok());
    int pitch = 43;
    for (const char* k : {"bass@s01", "bass@s02", "bass@s03"}) {
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok());
        auto c = mgtest::produceCandidate(song, sessions, sid, k, "draft-auto", pitch++);
        CHECK(c.ok());
        auto s = autonomy.stage(sid, c.value().recordHash);
        CHECK(s.ok() && s.value().outcome == StagingOutcome::Staged);
        CHECK(song.snapshot("main").take().token.str() == mainToken);
    }
    CHECK(song.latestCheckpoint("draft-auto").take().has_value());
    CHECK(!autonomy.promote(sid, mainPerson, TaskActor::agent("lead_composer"), "").ok());
    CHECK(autonomy.promote(sid, mainPerson, TaskActor::user(), "accept the draft").ok());
    CHECK(song.history("main", 10).take()[1].token.str() == mainToken);
    std::printf("autonomous_mode_check: OK\n");
    return 0;
}
