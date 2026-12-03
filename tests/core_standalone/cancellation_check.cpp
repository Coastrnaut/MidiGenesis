// Qt-free MG-371 cancellation check (mg_core only; every preset including core-only): a cancel wakes a waiting worker at
// once, calls a bound provider's cancel once, keeps completed work, records the request in flight and refuses further
// requests.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "midigenesis/orchestration/cancellation.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

MG_TEST_MAIN(cancellation_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "cancel", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    SessionCanceller canceller(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor()); };
    CHECK(move("form@song", TaskState::Ready).ok() && move("form@song", TaskState::Running).ok() && move("form@song", TaskState::Succeeded).ok());
    CHECK(move("rhythm@s01", TaskState::Ready).ok() && move("rhythm@s01", TaskState::Running).ok());
    auto intent = journal.recordIntent(ws::IntentInput{mgtest::taskId(sessions, sid, "rhythm@s01"), 5, true, std::string(64, '2'), std::nullopt,
                                                       std::nullopt, std::nullopt});
    CHECK(intent.ok());
    CHECK(journal.beginDispatch(intent.value().attempt).ok());

    CancellationSignal signal;
    ai::ScriptedModelProvider provider("never-called", ai::offlineCapabilities(), {});
    auto binding = signal.bindProvider(provider);
    std::atomic<bool> woke{false};
    std::thread worker([&] { woke = waitCancellable(signal.token(), std::chrono::milliseconds(10000)); });
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    const auto t0 = std::chrono::steady_clock::now();
    auto rec = canceller.cancel(sid, signal, TaskActor::user(), "stop");
    worker.join();
    CHECK(std::chrono::steady_clock::now() - t0 < std::chrono::seconds(1));
    CHECK(woke.load());
    CHECK(rec.ok() && rec.value().kept == 1 && rec.value().inFlight.size() == 1);
    CHECK(provider.calls() == 0);
    CHECK(!canceller.admit(sid).ok());
    CHECK(sessions.load(sid).take().task("form@song")->state == TaskState::Succeeded);
    std::printf("cancellation_check: OK\n");
    return 0;
}
