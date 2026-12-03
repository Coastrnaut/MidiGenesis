// Qt-free MG-370 pause and resume check (mg_core only; every preset including core-only): pause waits for the running
// task, cancels pending jobs and settles with a checkpoint; resume after a simulated crash keeps completed work,
// requeues interrupted tasks and resends nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/pause_resume.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

MG_TEST_MAIN(pause_resume_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "pause", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    PauseControl pause(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = pause.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated); };

    CHECK(move("form@song", TaskState::Ready).ok() && move("form@song", TaskState::Running).ok());
    CHECK(move("rhythm@s01", TaskState::Ready).ok());
    auto req = pause.requestPause(sid, TaskActor::user(), "break");
    CHECK(req.ok() && req.value().requeued.size() == 1 && req.value().state.phase == PausePhase::Pausing);
    CHECK(!move("rhythm@s01", TaskState::Ready).ok());
    CHECK(move("form@song", TaskState::Succeeded).ok());  // the running task finishes; the pause settles
    CHECK(pause.state(sid).take().phase == PausePhase::Paused);
    CHECK(song.latestCheckpoint("draft-1").take().has_value());
    auto rep = pause.resume(sid, TaskActor::user());
    CHECK(rep.ok() && rep.value().kept == 1);
    // Crash with a running task: recovery interrupts it; resume requeues it and sends nothing.
    CHECK(move("rhythm@s01", TaskState::Ready).ok() && move("rhythm@s01", TaskState::Running).ok());
    CHECK(sessions.recoverAfterRestart(sid).ok());
    const auto attempts = store.read().take()->attemptsForSession(sid).take().size();
    auto again = pause.resume(sid, TaskActor::user());
    CHECK(again.ok() && again.value().requeued.size() == 1);
    CHECK(store.read().take()->attemptsForSession(sid).take().size() == attempts);
    CHECK(sessions.load(sid).take().task("form@song")->state == TaskState::Succeeded);
    std::printf("pause_resume_check: OK\n");
    return 0;
}
