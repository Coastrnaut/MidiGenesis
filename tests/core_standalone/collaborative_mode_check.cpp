// Qt-free MG-368 collaborative mode check (mg_core only; every preset including core-only): a full collaborative
// session with two milestones stages every safe candidate on the draft, main's version token is identical after every
// step until the person's merge, and the merge is the only new version of main.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/collaborative_mode.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

MG_TEST_MAIN(collaborative_mode_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "collab", ids).take();
    auto mainPerson = ws::DocumentBridge::attach(song).take();
    CHECK(mainPerson.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    const auto mainToken = song.snapshot("main").take().token.str();
    auto mainUnchanged = [&] { return song.snapshot("main").take().token.str() == mainToken; };
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = collab.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated); };

    CHECK(collab.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
    std::vector<Milestone> ms = {{"Foundation", {"form@song", "harmony@song", "motif@song"}}, {"Rest", {}}};
    const auto planned = sessions.load(sid).take();
    for (const auto& t : planned.tasks)
        if (t.key != "form@song" && t.key != "harmony@song" && t.key != "motif@song") ms[1].tasks.push_back(t.key);
    CHECK(collab.defineMilestones(sid, ms, TaskActor::user()).ok());
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok() && move(k, TaskState::Succeeded).ok());
        CHECK(mainUnchanged());
    }
    CHECK(!move("bass@s01", TaskState::Ready).ok());  // "Rest" is locked until "Foundation" is approved
    CHECK(collab.decideMilestone(sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
    int pitch = 43;
    std::size_t staged = 0;
    for (const auto& k : ms[1].tasks) {
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok());
        const bool musical = k.rfind("bass@", 0) == 0 || k.rfind("rhythm@", 0) == 0;
        if (musical) {
            auto c = mgtest::produceCandidate(song, sessions, sid, k, "draft-1", pitch++);
            CHECK(c.ok());
            auto s = collab.stage(sid, c.value().recordHash);
            CHECK(s.ok() && s.value().outcome == StagingOutcome::Staged);
            ++staged;
        } else {
            CHECK(move(k, TaskState::Succeeded).ok());
        }
        CHECK(mainUnchanged());
    }
    CHECK(collab.status(sid).take().staged.size() == staged);
    CHECK(!collab.promote(sid, mainPerson, TaskActor::user(), "").ok());  // "Rest" not approved
    CHECK(collab.decideMilestone(sid, "Rest", DecisionChoice::Approve, TaskActor::user(), "").ok());
    CHECK(!collab.promote(sid, mainPerson, TaskActor::systemActor(), "").ok());
    CHECK(mainUnchanged());
    auto merged = collab.promote(sid, mainPerson, TaskActor::user(), "merge");
    CHECK(merged.ok());
    CHECK(song.history("main", 10).take()[1].token.str() == mainToken);
    CHECK(song.snapshot("main").take().revision.envelopeHash == song.snapshot("draft-1").take().revision.envelopeHash);
    std::printf("collaborative_mode_check: OK\n");
    return 0;
}
