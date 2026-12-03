// Qt-free MG-476 stage history check (mg_core only; every preset including core-only). One deterministic clock for the
// song, sessions and decisions. Guided session: created, manual checkpoint on main (and one on another branch, excluded),
// plan approved, system moves plan -> foundation (stage checkpoint) -> sections, foundation tasks succeed (no stage
// completion from tasks), the person jumps sections -> review (arrangement skipped), pause and resume. Oracle: entry
// kinds, times, actors and details equal the stored events in order; stage rows completed / skipped / current / not
// reached with recorded times and actors; a session without stage changes shows plan current only; malformed event
// note; reopen byte-identical; read-only works; unknown session refused; 1000-entry timing smoke.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <memory>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/stage_history.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

static int run() {
    auto counter = std::make_shared<std::int64_t>(1700000000000);
    auto clock = [counter] {
        *counter += 1000;
        return ws::UtcTime{*counter};
    };
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "history", ids, clock).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, clock);
    GuidedMode guided(song, sessions, ids, clock);
    CHECK(song.checkpoint("main", ws::CheckpointReason::Manual, std::nullopt, ws::Actor::user()).ok());  // before the session: excluded
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto created = sessions.load(sid).take().record.createdAt;
    auto cpManual = song.checkpoint("main", ws::CheckpointReason::Manual, std::nullopt, ws::Actor::user()).take();
    CHECK(song.checkpoint("other", ws::CheckpointReason::Manual, std::nullopt, ws::Actor::user()).ok());  // another branch: excluded
    ApprovalInboxActions inbox(song, sessions, ids, clock);
    CHECK(inbox.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    CHECK(sessions.setStage(sid, DurableSessionStage::Foundation, TaskActor::systemActor()).ok());
    auto cpStage = song.checkpoint("main", ws::CheckpointReason::Stage, std::nullopt, ws::Actor::system()).take();
    CHECK(sessions.setStage(sid, DurableSessionStage::Sections, TaskActor::systemActor()).ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(mgtest::moveTask(sessions, sid, k, s, TaskActor::systemActor(), gated).ok());
    CHECK(sessions.setStage(sid, DurableSessionStage::Review, TaskActor::user()).ok());
    CHECK(sessions.pause(sid, TaskActor::user()).ok());
    CHECK(sessions.resume(sid, TaskActor::user()).ok());

    const std::size_t e0 = store.read().value()->events(100000).value().size();
    auto sh = buildStageHistory(song, sessions, sid);
    CHECK(sh.ok());
    CHECK(store.read().value()->events(100000).value().size() == e0);
    const auto& h = sh.value();
    CHECK(h.session == sid && h.branch == "main" && h.created == created && h.notes.empty());
    const std::vector<TimelineKind> kinds{TimelineKind::Created,  TimelineKind::Checkpoint, TimelineKind::Decision, TimelineKind::Stage, TimelineKind::Checkpoint,
                                          TimelineKind::Stage,    TimelineKind::Stage,      TimelineKind::Status,   TimelineKind::Status};
    CHECK(h.entries.size() == kinds.size());
    for (std::size_t i = 0; i < kinds.size(); ++i) CHECK(h.entries[i].kind == kinds[i]);
    for (std::size_t i = 1; i < h.entries.size(); ++i) CHECK(h.entries[i - 1].at <= h.entries[i].at);
    // Every entry equals a stored event.
    {
        auto rd = store.read().take();
        auto all = rd->events(100000).take();
        for (const auto& e : h.entries) {
            bool found = false;
            for (const auto& ev : all)
                if (ev.id.str() == e.event) found = ev.kind == e.eventKind && ev.createdAt == e.at;
            CHECK(found);
        }
    }
    CHECK(h.entries[1].at == cpManual.createdAt && h.entries[1].detail.find("manual") != std::string::npos && h.entries[1].actor == "user");
    CHECK(h.entries[2].actor == "user" && h.entries[2].detail.find("plan") != std::string::npos && h.entries[2].detail.find("approve") != std::string::npos &&
          h.entries[2].detail.find("plan ok") != std::string::npos);
    CHECK(h.entries[3].detail == "plan -> foundation" && h.entries[3].actor == "system");
    CHECK(h.entries[4].at == cpStage.createdAt && h.entries[4].detail.find("stage") != std::string::npos);
    CHECK(h.entries[6].detail == "sections -> review" && h.entries[6].actor == "user");
    CHECK(h.entries[7].detail == "active -> paused" && h.entries[8].detail == "paused -> active");
    // Stage rows.
    CHECK(h.stages.size() == 7);
    CHECK(h.stages[0].stage == DurableSessionStage::Plan && h.stages[0].status == StageStatus::Completed && h.stages[0].started &&
          h.stages[0].started->at == created && h.stages[0].completed && h.stages[0].completed->at == h.entries[3].at && h.stages[0].completed->actor == "system");
    CHECK(h.stages[1].status == StageStatus::Completed && h.stages[1].started->at == h.entries[3].at && h.stages[1].completed->at == h.entries[5].at);
    CHECK(h.stages[2].status == StageStatus::Completed && h.stages[2].completed->at == h.entries[6].at && h.stages[2].completed->actor == "user");
    CHECK(h.stages[3].stage == DurableSessionStage::Arrangement && h.stages[3].status == StageStatus::Skipped && !h.stages[3].started);
    CHECK(h.stages[4].status == StageStatus::Current && h.stages[4].started->at == h.entries[6].at && !h.stages[4].completed);
    CHECK(h.stages[5].status == StageStatus::NotReached && h.stages[6].status == StageStatus::NotReached && !h.stages[6].started);
    const std::string text = h.text();
    CHECK(text.find(ws::formatUtc(created)) != std::string::npos);
    for (const char* bad : {"about ", "estimated", " ago"}) CHECK(text.find(bad) == std::string::npos);

    // A session without stage changes (foundation tasks done elsewhere do not complete anything).
    {
        auto other = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto oh = buildStageHistory(song, sessions, other).take();
        CHECK(oh.stages[0].status == StageStatus::Current && oh.stages[0].started && !oh.stages[0].completed);
        for (std::size_t i = 1; i < 7; ++i) CHECK(oh.stages[i].status == StageStatus::NotReached);
        CHECK(oh.entries.size() == 1 && oh.entries[0].kind == TimelineKind::Created);
    }
    // Reopen: byte-identical.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids);
        CHECK(buildStageHistory(reopened, again, sid).take().text() == text);
    }
    store.setReadOnly(true);
    CHECK(buildStageHistory(song, sessions, sid).ok());
    store.setReadOnly(false);
    CHECK(!buildStageHistory(song, sessions, ws::processIdGenerator().next<ws::IdKind::Session>().take()).ok());
    // Malformed session event: a note, the rest unchanged.
    {
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), "session.stage", sid.str(), "{bad", clock()}).ok());
        CHECK(tx->commit().ok());
        auto mh = buildStageHistory(song, sessions, sid).take();
        CHECK(mh.notes.size() == 1 && mh.entries.size() == kinds.size() && mh.stages[4].status == StageStatus::Current);
    }
    // Timing smoke (NFR-002): 1000 further session records.
    {
        auto tx = store.write().take();
        for (int i = 0; i < 1000; ++i)
            CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), "session.note", sid.str(), "{\"actor\":\"system\"}", clock()}).ok());
        CHECK(tx->commit().ok());
        const auto t0 = std::chrono::steady_clock::now();
        auto big = buildStageHistory(song, sessions, sid);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(big.ok() && big.value().entries.size() == kinds.size() + 1000 && big.value().entries.back().kind == TimelineKind::Other);
        std::printf("timing: %zu-entry history in %lld ms\n", big.value().entries.size(), static_cast<long long>(ms));
#ifdef NDEBUG
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 1000);
#endif
#endif
    }
    std::printf("stage_history_check: OK\n");
    return 0;
}

MG_TEST_MAIN(stage_history_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
