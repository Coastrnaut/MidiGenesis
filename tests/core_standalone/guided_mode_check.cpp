// Qt-free MG-367 guided mode check (mg_core only; every preset including core-only): starts are refused before the
// person approves the plan, a stored candidate is approved only by the person and becomes the only new version of
// the target branch, and the guided controls never create a dispatch intent or a request-journal attempt (they take no
// provider at all).
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/guided_mode.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

MG_TEST_MAIN(guided_mode_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "guided", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };

    auto early = move("form@song", TaskState::Ready, TaskActor::systemActor());
    CHECK(!early.ok() && early.error().code == "orch.guided.plan_pending");
    CHECK(!guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::systemActor(), "").ok());
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    CHECK(move("bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    const auto base = song.snapshot("main").take();
    auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main");
    CHECK(cand.ok());
    auto complete = move("bass@s01", TaskState::Succeeded, TaskActor::agent("bass_specialist"));
    CHECK(!complete.ok() && complete.error().code == "orch.guided.approval_required");
    CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    CHECK(song.snapshot("main").take().token.str() == base.token.str());
    CHECK(!guided.decidePatch(sid, person, cand.value().recordHash, DecisionChoice::Approve, TaskActor::agent("reviewer"), "").ok());
    auto d = guided.decidePatch(sid, person, cand.value().recordHash, DecisionChoice::Approve, TaskActor::user(), "yes");
    CHECK(d.ok() && d.value().resultRevision.has_value());
    const auto head = song.snapshot("main").take();
    CHECK(head.revision.envelopeHash == cand.value().record.candidateHash);
    CHECK(song.history("main", 10).take()[1].token.str() == base.token.str());

    // No provider work was ever recorded: no dispatch intents, no request attempts.
    auto view = sessions.load(sid).take();
    for (const auto& t : view.tasks) CHECK(!t.dispatchIntent);
    auto reader = store.read().take();
    CHECK(reader->attemptsForSession(sid).take().empty());
    auto st = guided.status(sid).take();
    CHECK(st.planApproved && st.decisions.size() == 2);
    std::printf("guided_mode_check: OK\n");
    return 0;
}
