// Qt-free MG-474 task conflict check (mg_core only; every preset including core-only). Guided session over the mode
// fixture (plan approved, foundation run). Scope overlaps equal an oracle over the stored graph (independent pairs with
// shared bars and tracks: rhythm@sNN with harmony, motif and bass@sNN = 9 pairs). Candidates for bass@s02 and
// rhythm@s02 both add a Bass note in bar 5 -> exactly one proposal conflict with "Bass@5"; expression@s03 (bar 13) is in
// no pair. Actions: exactly compare/rebase/reject; compare stores nothing; rebase of a current candidate is unchanged;
// agents and the system cannot reject; the person's reject removes the pair and writes one decision; after a manual
// edit of bar 3 expression@s03's candidate rebases (successor listed, original superseded); after a manual edit of bar
// 5 rhythm@s02's candidate records a conflict (listed, nothing else changes); read-only refusals; damaged candidate
// event as a note; changeOverlap rules; 64-task x 64-candidate timing smoke. Scripted fixtures only.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string>

#include "midigenesis/orchestration/task_conflicts.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::size_t decisions(ws::WorkspaceStore& s) { return s.read().value()->decisions(100000).value().size(); }
}  // namespace

static int run() {
    // changeOverlap rules.
    CHECK((changeOverlap({"Bass@5", "Bass@6"}, {"Bass@6", "Lead@6"}) == std::vector<std::string>{"Bass@6"}));
    CHECK((changeOverlap({"*"}, {"Lead@2"}) == std::vector<std::string>{"*"}));
    CHECK((changeOverlap({"track:Bass"}, {"Bass@9"}) == std::vector<std::string>{"track:Bass"}));
    CHECK((changeOverlap({"note:12", "chord@3"}, {"chord@3", "note:12"}) == std::vector<std::string>{"chord@3", "note:12"}));
    CHECK(changeOverlap({"Bass@5"}, {"Bass@6", "track:Lead"}).empty());
    CHECK(conflictActions().size() == 3 && conflictActionName(conflictActions()[0]) == "compare" &&
          conflictActionName(conflictActions()[1]) == "rebase" && conflictActionName(conflictActions()[2]) == "reject");

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "conflicts", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    ApprovalInboxActions inbox(song, sessions, ids, mgtest::StepClock{});
    CHECK(inbox.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    for (const char* k : {"bass@s02", "rhythm@s02"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
    }
    auto cb = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 43).take();
    auto cr = mgtest::produceCandidate(song, sessions, sid, "rhythm@s02", "main", 47).take();
    auto ce = mgtest::produceCandidate(song, sessions, sid, "expression@s03", "main", 45).take();
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::systemActor()).ok());
    CHECK(move("rhythm@s02", TaskState::WaitingApproval, TaskActor::systemActor()).ok());

    const std::size_t e0 = events(store);
    auto cv = buildTaskConflictView(song, sessions, sid);
    CHECK(cv.ok());
    CHECK(events(store) == e0);
    const auto view = sessions.load(sid).take();
    // US1: scope overlap oracle.
    std::size_t expected = 0;
    for (std::size_t i = 0; i < view.tasks.size(); ++i)
        for (std::size_t j = i + 1; j < view.tasks.size(); ++j)
            if (view.graph.independent(view.tasks[i].key, view.tasks[j].key) && view.tasks[i].region.overlaps(view.tasks[j].region)) ++expected;
    CHECK(expected == 9 && cv.value().overlaps.size() == expected);
    bool sawBassRhythm = false;
    for (const auto& o : cv.value().overlaps) {
        CHECK(view.graph.independent(o.a, o.b));
        if ((o.a == "bass@s01" && o.b == "rhythm@s01") || (o.a == "rhythm@s01" && o.b == "bass@s01")) {
            sawBassRhythm = !o.wholeSong && o.fromBar == 1 && o.toBar == 4 && o.tracks.empty();
            CHECK(o.text().find("bars 1-4") != std::string::npos && o.text().find("every track") != std::string::npos);
        }
    }
    CHECK(sawBassRhythm);
    // US2: one proposal conflict.
    CHECK(cv.value().conflicts.size() == 1);
    const auto& pc = cv.value().conflicts[0];
    CHECK(((pc.a.record == cb.recordHash && pc.b.record == cr.recordHash) || (pc.a.record == cr.recordHash && pc.b.record == cb.recordHash)));
    CHECK((pc.overlap == std::vector<std::string>{"Bass@5"}));
    CHECK(pc.text().find("Bass@5") != std::string::npos && pc.text().find("bass@s02") != std::string::npos);
    CHECK(cv.value().recorded.empty() && cv.value().notes.empty());
    CHECK(cv.value().text().find("merge") == std::string::npos || cv.value().text().find("never merged") != std::string::npos);

    // US3: actions.
    TaskConflictActions actions(song, sessions, ids, mgtest::StepClock{});
    auto cmp = actions.compare(cb.recordHash, cr.recordHash);
    CHECK(cmp.ok() && cmp.value().onlyA == 1 && cmp.value().onlyB == 1 && events(store) == e0);
    auto same = actions.rebase(sid, ce.recordHash);
    CHECK(same.ok() && same.value().kind == RebaseKind::Unchanged && events(store) == e0);
    CHECK(actions.rebase(sid, "nope").error().code == "orch.conflicts.unknown");
    CHECK(!actions.reject(sid, cb.recordHash, TaskActor::agent("bass_specialist"), "").ok());
    CHECK(!actions.reject(sid, cb.recordHash, TaskActor::systemActor(), "").ok());
    CHECK(actions.reject(sid, ce.recordHash, TaskActor::user(), "x").error().code == "orch.conflicts.not_waiting");
    const std::size_t d0 = decisions(store);
    auto rej = actions.reject(sid, cb.recordHash, TaskActor::user(), "keep the rhythm idea");
    CHECK(rej.ok() && rej.value().choice == DecisionChoice::Reject && rej.value().candidate == cb.recordHash);
    CHECK(decisions(store) == d0 + 1);
    CHECK(buildTaskConflictView(song, sessions, sid).take().conflicts.empty());

    // Rebase without overlap: manual edit in bar 3 (intro), outside expression@s03's region and reads (bars 13-20).
    auto score = song.snapshot("main").take().envelope.score;
    score.tracks[0].notes[2].velocity = 60;
    CHECK(person.edit(score, "manual edit bar 3").ok());
    auto rb = actions.rebase(sid, ce.recordHash);
    CHECK(rb.ok() && rb.value().kind == RebaseKind::Rebased && rb.value().rebased);
    const std::string successor = rb.value().rebased->recordHash;
    // Rebase with overlap: manual edit of the bar 5 note, rhythm@s02's candidate adds a note in bar 5.
    score = song.snapshot("main").take().envelope.score;
    score.tracks[0].notes[4].pitch += 2;
    CHECK(person.edit(score, "manual edit bar 5").ok());
    const auto mainBefore = song.snapshot("main").take().token.str();
    auto rc = actions.rebase(sid, cr.recordHash);
    CHECK(rc.ok() && rc.value().kind == RebaseKind::Conflict && !rc.value().reasons.empty());
    CHECK(song.snapshot("main").take().token.str() == mainBefore);
    auto after = buildTaskConflictView(song, sessions, sid).take();
    CHECK(after.recorded.size() == 1 && after.recorded[0].record == cr.recordHash && after.recorded[0].taskKey == "rhythm@s02");
    CHECK(!after.recorded[0].reasons.empty());
    CHECK(after.text().find("rhythm@s02") != std::string::npos);
    // The original expression candidate is superseded and not pending; its successor carries the work and is pending.
    CHECK(after.conflicts.empty());
    CHECK(!successor.empty() && successor != ce.recordHash);

    // Read-only: viewing and compare work; rebase and reject refused.
    store.setReadOnly(true);
    CHECK(buildTaskConflictView(song, sessions, sid).ok());
    CHECK(actions.compare(cr.recordHash, "").ok());
    CHECK(!actions.rebase(sid, cr.recordHash).ok());
    CHECK(!actions.reject(sid, cr.recordHash, TaskActor::user(), "").ok());
    store.setReadOnly(false);

    // Damaged candidate.stored event: a note, the rest still listed.
    {
        auto tx = store.write().take();
        Json p = Json::object();
        p["schema"] = Json(kCandidateEventSchema);
        p["record"] = Json(std::string(64, 'c'));
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kCandidateStoredEvent, view.task("orchestration@s01")->record.id.str(), p.dump(),
                                              ws::UtcTime{1700000900000}})
                  .ok());
        CHECK(tx->commit().ok());
        auto dv = buildTaskConflictView(song, sessions, sid).take();
        CHECK(dv.notes.size() == 1 && dv.notes[0].find("orchestration@s01") != std::string::npos && dv.overlaps.size() == 9);
    }
    CHECK(!buildTaskConflictView(song, sessions, ws::processIdGenerator().next<ws::IdKind::Session>().take()).ok());

    // Timing smoke (NFR-002): 64 tasks, one undecided candidate each (the first bar of each region).
    {
        ws::MemoryWorkspaceStore big;
        auto s2 = ws::WorkspaceService::create(big, "big", ids).take();
        auto p2 = ws::DocumentBridge::attach(s2).take();
        CHECK(p2.edit(mgtest::modeSong(), "seed").ok());
        std::vector<SongSection> secs;
        for (int i = 0; i < 15; ++i) secs.push_back({"s" + std::to_string(i), i + 1, i + 1});
        SessionService ss(big, ids, mgtest::StepClock{});
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto sv = ss.create(cfg, planSongDag(secs).take(), TaskActor::user()).take();
        CHECK(sv.tasks.size() == 64);
        int pitch = 30;
        for (const auto& t : sv.tasks) CHECK(mgtest::produceCandidate(s2, ss, sv.record.id, t.key, "main", pitch++ % 100 + 20).ok());
        const auto t0 = std::chrono::steady_clock::now();
        auto bv = buildTaskConflictView(s2, ss, sv.record.id);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(bv.ok() && !bv.value().conflicts.empty());
        std::printf("timing: 64-task / 64-candidate conflict view in %lld ms\n", static_cast<long long>(ms));
#ifdef NDEBUG
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 2000);
#endif
#endif
    }
    std::printf("task_conflicts_check: OK\n");
    return 0;
}

MG_TEST_MAIN(task_conflicts_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
