// Qt-free MG-478 task queue controls check (mg_core only; every preset including core-only), on the shared 20-bar mode
// fixture (default 3-section plan, 16 tasks). Skip preview equals an oracle written here from the MG-358 graph for every
// task, and skip succeeds exactly when it is empty; moves are compared with an oracle (nearest pending neighbour, new
// order must keep every prerequisite earlier) over a sweep of every task in both directions; stored moves survive
// reloading, keep readiness in the new order and leave one task.queue_move event each; retry covers failed,
// interrupted and uncertain (acknowledgement required); agents, the system, stale versions, closed sessions and a
// read-only store are refused with nothing stored; no attempt or song version is created; a 512-task view is timed.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/queue_controls.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::size_t eventsOfKind(ws::WorkspaceStore& s, const std::string& kind) {
    std::size_t n = 0;
    for (const auto& e : s.read().value()->events(100000).value()) n += e.kind == kind ? 1 : 0;
    return n;
}
std::uint64_t sequence(ws::WorkspaceStore& s) { return s.read().value()->maxSequence().value(); }
std::vector<std::string> order(const SessionView& v) {
    std::vector<std::string> o;
    for (const auto& t : v.tasks) o.push_back(t.key);
    return o;
}
bool pendingState(TaskState s) { return s == TaskState::Queued || s == TaskState::Ready; }

// Oracle: unfinished tasks that depend on `key`, queue order.
std::vector<std::string> oracleDependents(const SessionView& v, const std::string& key) {
    std::vector<std::string> out;
    for (const auto& t : v.tasks)
        if (t.key != key && v.graph.dependsOn(t.key, key) && t.state != TaskState::Succeeded && t.state != TaskState::Cancelled) out.push_back(t.key);
    return out;
}

// Oracle for a move: "" = ok (and the expected new order in `next`), else the expected error code.
std::string oracleMove(const SessionView& v, const std::string& key, QueueMove dir, std::vector<std::string>& next) {
    auto o = order(v);
    const auto* t = v.task(key);
    if (!pendingState(t->state)) return "orch.queue.not_pending";
    const auto i = static_cast<long>(std::find(o.begin(), o.end(), key) - o.begin());
    long j = i;
    const long step = dir == QueueMove::Earlier ? -1 : 1;
    for (j = i + step; j >= 0 && j < static_cast<long>(o.size()); j += step)
        if (pendingState(v.task(o[static_cast<std::size_t>(j)])->state)) break;
    if (j < 0 || j >= static_cast<long>(o.size())) return "orch.queue.edge";
    std::swap(o[static_cast<std::size_t>(i)], o[static_cast<std::size_t>(j)]);
    for (std::size_t a = 0; a < o.size(); ++a)
        for (std::size_t b = a + 1; b < o.size(); ++b)
            if (v.graph.dependsOn(o[a], o[b])) return "orch.queue.dependency";
    next = o;
    return "";
}

}  // namespace

MG_TEST_MAIN(queue_controls_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "queue", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    QueueControls controls(store, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const std::uint64_t seqBefore = sequence(store);

    auto q = readQueue(sessions, sid).take();
    CHECK(q.entries.size() == 16 && q.version.size() == 64);
    CHECK(q.entries.front().key == "form@song" && !q.entries.front().canEarlier && !q.entries.front().earlierReason.empty());
    CHECK(q.entries.front().text().find("form@song") != std::string::npos);
    CHECK(q.entry("bass@s01") && !q.entry("nope"));

    // Skip oracle for every task of the plan.
    {
        const auto v = sessions.load(sid).take();
        int diffs = 0;
        for (const auto& t : v.tasks) {
            const auto want = oracleDependents(v, t.key);
            if (unfinishedDependents(v, t.key) != want) ++diffs;
            const auto* e = q.entry(t.key);
            if (e->unfinishedDependents != want || e->canSkip != want.empty()) ++diffs;
        }
        std::printf("skip oracle: %zu tasks, %d differences\n", v.tasks.size(), diffs);
        CHECK(diffs == 0);
    }

    // Common refusals store nothing.
    const std::size_t e0 = events(store);
    CHECK(controls.move(sid, "bass@s03", QueueMove::Earlier, q.version, TaskActor::agent("bass_specialist")).error().code == "orch.queue.actor");
    CHECK(controls.move(sid, "bass@s03", QueueMove::Earlier, q.version, TaskActor::systemActor()).error().code == "orch.queue.actor");
    CHECK(controls.move(sid, "bass@s03", QueueMove::Earlier, "stale", TaskActor::user()).error().code == "orch.queue.stale");
    CHECK(controls.move(sid, "nope", QueueMove::Earlier, q.version, TaskActor::user()).error().code == "orch.queue.unknown");
    CHECK(controls.move(sid, "form@song", QueueMove::Earlier, q.version, TaskActor::user()).error().code == "orch.queue.edge");
    CHECK(controls.skip(sid, "harmony@song", q.version, TaskActor::user()).error().code == "orch.queue.hard_prerequisite");
    {
        auto err = controls.skip(sid, "harmony@song", q.version, TaskActor::user()).error();
        CHECK(err.message.find("bass@s01") != std::string::npos && err.message.find("review@song") != std::string::npos);
    }
    CHECK(controls.retry(sid, "form@song", q.version, TaskActor::user(), false).error().code == "orch.queue.not_retryable");
    CHECK(events(store) == e0);

    // Reorder: chorus bass first, durable.
    auto moved = controls.move(sid, "bass@s03", QueueMove::Earlier, q.version, TaskActor::user());
    CHECK(moved.ok());
    moved = controls.move(sid, "bass@s03", QueueMove::Earlier, moved.value().version, TaskActor::user());
    CHECK(moved.ok());
    {
        const auto v = sessions.load(sid).take();
        const auto o = order(v);
        const auto b3 = std::find(o.begin(), o.end(), "bass@s03");
        CHECK(b3 + 1 != o.end() && *(b3 + 1) == "bass@s01" && *(b3 + 2) == "bass@s02");
        CHECK(eventsOfKind(store, kQueueMoveEvent) == 2);
        auto evs = store.read().value()->eventsFor(sid.str()).value();
        bool found = false;
        for (const auto& e : evs)
            if (e.kind == kQueueMoveEvent) {
                const auto j = Json::parse(e.payload).take();
                found = j["schema"].asString() == kQueueMoveSchema && j["actor"].asString() == "user" && j["key"].asString() == "bass@s03" &&
                        j["from"].isInt() && j["to"].isInt() && !j["swappedKey"].asString().empty();
            }
        CHECK(found);
        // Readiness follows the stored order once the foundation succeeded.
        std::map<std::string, TaskState, std::less<>> states;
        for (const auto& t : v.tasks) states[t.key] = t.state;
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) states[k] = TaskState::Succeeded;
        const auto ready = readyTasks(v.graph, states).ready;
        CHECK(!ready.empty() && ready.front() == "bass@s03");
    }
    // A stale version after the move is refused.
    CHECK(controls.move(sid, "bass@s01", QueueMove::Later, q.version, TaskActor::user()).error().code == "orch.queue.stale");

    // Move sweep against the oracle (every task, both directions).
    {
        int diffs = 0, ok = 0, refused = 0;
        for (int pass = 0; pass < 2; ++pass)
            for (const auto dir : {QueueMove::Earlier, QueueMove::Later}) {
                const auto keys = order(sessions.load(sid).take());
                for (const auto& k : keys) {
                    const auto v = sessions.load(sid).take();
                    std::vector<std::string> next;
                    const std::string want = oracleMove(v, k, dir, next);
                    const auto cur = readQueue(sessions, sid).take();
                    const auto* e = cur.entry(k);
                    const bool avail = dir == QueueMove::Earlier ? e->canEarlier : e->canLater;
                    if (avail != want.empty()) ++diffs;
                    auto r = controls.move(sid, k, dir, cur.version, TaskActor::user());
                    if (want.empty()) {
                        if (!r.ok() || order(sessions.load(sid).take()) != next) ++diffs;
                        ++ok;
                    } else {
                        if (r.ok() || r.error().code != want) {
                            ++diffs;
                            std::fprintf(stderr, "move %s: want %s got %s\n", k.c_str(), want.c_str(), r.ok() ? "ok" : r.error().code.c_str());
                        }
                        ++refused;
                    }
                }
            }
        std::printf("move oracle: %d accepted, %d refused, %d differences\n", ok, refused, diffs);
        CHECK(diffs == 0 && ok > 0 && refused > 0);
    }

    // Skip: leaves first.
    q = readQueue(sessions, sid).take();
    CHECK(controls.skip(sid, "expression@s01", q.version, TaskActor::user()).error().code == "orch.queue.hard_prerequisite");
    auto sk = controls.skip(sid, "review@song", q.version, TaskActor::user(), "no review this time");
    CHECK(sk.ok() && sk.value().to == TaskState::Cancelled && sk.value().actor == "user" && sk.value().reason == "skipped by the person: no review this time");
    q = readQueue(sessions, sid).take();
    CHECK(q.entry("expression@s01")->canSkip);
    sk = controls.skip(sid, "expression@s01", q.version, TaskActor::user());
    CHECK(sk.ok() && sk.value().reason == kSkipReason);
    q = readQueue(sessions, sid).take();
    CHECK(!q.entry("review@song")->canSkip && !q.entry("review@song")->canEarlier);

    // Retry: failed, interrupted, uncertain.
    CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
    q = readQueue(sessions, sid).take();
    CHECK(controls.skip(sid, "form@song", q.version, TaskActor::user()).error().code == "orch.queue.not_skippable");
    CHECK(controls.move(sid, "form@song", QueueMove::Later, q.version, TaskActor::user()).error().code == "orch.queue.not_pending");
    CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Failed, TaskActor::systemActor()).ok());
    q = readQueue(sessions, sid).take();
    CHECK(q.entry("form@song")->canRetry && !q.entry("form@song")->retryNeedsAcknowledgement);
    CHECK(controls.retry(sid, "form@song", q.version, TaskActor::agent("form_specialist"), false).error().code == "orch.queue.actor");
    auto rt = controls.retry(sid, "form@song", q.version, TaskActor::user(), false);
    CHECK(rt.ok() && rt.value().from == TaskState::Failed && rt.value().to == TaskState::Queued && rt.value().actor == "user");
    for (const char* k : {"form@song", "harmony@song"}) {
        CHECK(mgtest::moveTask(sessions, sid, k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(mgtest::moveTask(sessions, sid, k, TaskState::Running, TaskActor::systemActor()).ok());
    }
    {
        const auto v = sessions.load(sid).take();
        CHECK(sessions.markDispatchIntent(v.task("harmony@song")->record.id, v.task("harmony@song")->transitionCount()).ok());
    }
    CHECK(sessions.recoverAfterRestart(sid).ok());
    q = readQueue(sessions, sid).take();
    CHECK(q.entry("form@song")->state == TaskState::Interrupted && q.entry("harmony@song")->state == TaskState::Uncertain);
    CHECK(q.entry("harmony@song")->canRetry && q.entry("harmony@song")->retryNeedsAcknowledgement);
    rt = controls.retry(sid, "form@song", q.version, TaskActor::user(), false);
    CHECK(rt.ok() && rt.value().from == TaskState::Interrupted && rt.value().to == TaskState::Queued);
    q = readQueue(sessions, sid).take();
    const std::size_t e1 = events(store);
    CHECK(controls.retry(sid, "harmony@song", q.version, TaskActor::user(), false).error().code == "orch.queue.ack");
    CHECK(events(store) == e1);
    rt = controls.retry(sid, "harmony@song", q.version, TaskActor::user(), true, "I accept a possible second charge");
    CHECK(rt.ok() && rt.value().from == TaskState::Uncertain && rt.value().to == TaskState::Queued);

    // Read-only store: shown, every change refused, nothing written.
    q = readQueue(sessions, sid).take();
    store.setReadOnly(true);
    const std::size_t e2 = events(store);
    CHECK(readQueue(sessions, sid).ok());
    CHECK(controls.move(sid, "bass@s02", QueueMove::Later, q.version, TaskActor::user()).error().code == "ws.store.read_only");
    CHECK(controls.skip(sid, "rhythm@s01", q.version, TaskActor::user()).error().code == "ws.store.read_only");
    CHECK(controls.retry(sid, "form@song", q.version, TaskActor::user(), true).error().code == "ws.store.read_only");
    store.setReadOnly(false);
    CHECK(events(store) == e2);

    // Closed session.
    const auto cid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    CHECK(sessions.cancel(cid, TaskActor::user(), "done").ok());
    const auto cq = readQueue(sessions, cid).take();
    CHECK(!cq.entries.front().canLater && cq.entries.front().laterReason.find("cancelled") != std::string::npos);
    CHECK(controls.move(cid, "bass@s01", QueueMove::Later, cq.version, TaskActor::user()).error().code == "orch.queue.closed");

    // Over-long skip reason (T014) and a damaged session (T013): refused, nothing stored.
    {
        const auto q2 = readQueue(sessions, sid).take();
        const std::size_t e3 = events(store);
        CHECK(controls.skip(sid, "rhythm@s01", q2.version, TaskActor::user(), std::string(2100, 'x')).error().code == "orch.task.reason");
        CHECK(events(store) == e3);
        const auto did = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const auto dq = readQueue(sessions, did).take();
        {
            auto rd = store.read().take();
            auto rows = rd->tasks(did).take();
            rd.reset();
            auto tx = store.write().take();
            auto row = rows.front();
            row.scope = "{}";
            CHECK(tx->updateTask(row).ok());
            CHECK(tx->commit().ok());
        }
        const std::size_t e4 = events(store);
        CHECK(readQueue(sessions, did).error().code == "orch.session.corrupt");
        CHECK(controls.move(did, "bass@s02", QueueMove::Later, dq.version, TaskActor::user()).error().code == "orch.session.corrupt");
        CHECK(controls.skip(did, "review@song", dq.version, TaskActor::user()).error().code == "orch.session.corrupt");
        CHECK(controls.retry(did, "form@song", dq.version, TaskActor::user(), true).error().code == "orch.session.corrupt");
        CHECK(events(store) == e4);
    }

    // No attempts, no song versions.
    CHECK(store.read().value()->attemptsForSession(sid).value().empty());
    CHECK(sequence(store) == seqBefore);

    // 512-task queue view.
    {
        TaskGraph g;
        for (int i = 0; i < 512; ++i) {
            PlannedTask t;
            t.key = "t" + std::to_string(i);
            t.kind = i % 2 ? TaskKind::Bass : TaskKind::Rhythm;
            t.region = TaskRegion::section("s" + std::to_string(i % 16), 1 + (i % 16), 1 + (i % 16));
            t.role = std::string(roleForTaskKind(t.kind));
            if (i >= 16) t.prerequisites = {"t" + std::to_string(i - 16)};
            CHECK(g.addTask(t).ok());
        }
        DurableSessionConfig cfg;
        cfg.branch = "main";
        const auto big = sessions.create(cfg, g, TaskActor::user()).take();
        const auto t0 = std::chrono::steady_clock::now();
        const auto bq = readQueue(sessions, big.record.id).take();
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("timing: 512-task queue view %.1f ms\n", ms);
        CHECK(bq.entries.size() == 512);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 200.0);
#endif
        CHECK(bq.entry("t0")->unfinishedDependents.size() == 31);
    }

    std::printf("queue_controls_check: OK\n");
    return 0;
}
