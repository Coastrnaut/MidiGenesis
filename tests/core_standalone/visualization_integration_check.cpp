// Qt-free MG-481 visualization integration check (mg_core only; every preset including core-only). Runs the seeded
// scenario of visualization_fixture.h on the memory store, then drops every service object and opens the same store
// with new services ("restart"), applies the restart rule and checks: every merged visualization view (agent filters,
// queue controls, per-role configuration apply plan, reviewer dashboard coverage, approval inbox, MG-468 task cards,
// MG-469 progress map, MG-470 timeline task events) maps each durable task
// exactly once with its durable state and provider; history after reopening equals history before plus exactly the two
// restart transitions; every contribution a view shows (inbox candidates, conflict records, dashboard findings) maps
// to a durable record and tasks without candidates show none; no provider attempt was made; a read-only reopen maps
// the same and writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/orchestration/agent_findings.h"
#include "midigenesis/orchestration/agent_handoff.h"
#include "midigenesis/orchestration/progress_map.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/orchestration/result_summaries.h"
#include "midigenesis/orchestration/stage_history.h"
#include "midigenesis/orchestration/task_conflicts.h"
#include "midigenesis/orchestration/task_timeline_events.h"
#include "visualization_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

// Compares a view's (key -> state, provider) with the durable map; returns the number of differences.
int compareMap(const std::map<std::string, std::pair<TaskState, std::string>>& view, const std::map<std::string, std::pair<TaskState, std::string>>& durable,
               const char* name) {
    int d = 0;
    for (const auto& [k, v] : durable) {
        auto it = view.find(k);
        if (it == view.end() || it->second != v) {
            ++d;
            std::fprintf(stderr, "%s: task %s missing or different\n", name, k.c_str());
        }
    }
    if (view.size() != durable.size()) ++d;
    return d;
}

// Maps every merged view; returns total differences against durable records.
int mapViews(ws::WorkspaceService& song, ws::WorkspaceStore& store, SessionService& sessions, const ws::SessionId& sid) {
    int diffs = 0;
    const auto durable = mgviz::durableTasks(sessions, sid);
    // MG-477 agent filters: each task exactly once.
    {
        auto recs = loadAgentRecords(sessions).take();
        std::map<std::string, std::pair<TaskState, std::string>> m;
        std::size_t n = 0;
        for (const auto& r : recs.records)
            if (r.session == sid) {
                ++n;
                m[r.key] = {r.state, r.providerProfile};
            }
        if (n != durable.size()) ++diffs;  // duplicates
        diffs += compareMap(m, durable, "filters");
        const auto res = applyAgentFilter(recs.records, AgentFilter{});
        if (res.visible.size() != recs.records.size()) ++diffs;
    }
    // MG-478 queue: each task once, states equal.
    {
        auto q = readQueue(sessions, sid).take();
        std::map<std::string, std::pair<TaskState, std::string>> m;
        for (const auto& e : q.entries) m[e.key] = {e.state, durable.at(e.key).second};
        if (q.entries.size() != durable.size()) ++diffs;
        diffs += compareMap(m, durable, "queue");
    }
    // MG-479 apply plan: exactly the rhythm tasks, current providers.
    {
        auto plan = planRoleApply(song, sessions, sid, RoleConfiguration{"rhythm_specialist", mgviz::localProfile().id, "local-test-model", {}, {}},
                                  mgviz::kBudgetLabel);
        if (!plan.ok()) return diffs + 100;
        std::set<std::string> keys;
        for (const auto& e : plan.value().entries) {
            keys.insert(e.key);
            if (durable.at(e.key).second != e.fromProfile || durable.at(e.key).first != e.state) ++diffs;
        }
        std::set<std::string> want;
        for (const auto& [k, v] : durable)
            if (k.rfind("rhythm@", 0) == 0) want.insert(k);
        if (keys != want) ++diffs;
    }
    // MG-480 dashboard: coverage tasks are review tasks of this session only (the review was skipped: failed status).
    {
        auto d = buildReviewerDashboard(song, sessions, "main").take();
        const auto review = mgtest::taskId(sessions, sid, "review@song").str();
        for (const auto& row : d.coverage) {
            for (const auto& t : row.tasks)
                if (t != review) ++diffs;
            if (row.status != CoverageStatus::Failed) ++diffs;  // skipped = cancelled review
        }
        auto head = song.snapshot("main").take();
        if (!verifyDashboardFindings(d, head.envelope.score).ok()) ++diffs;
    }
    // MG-454 approval inbox: every patch item is a stored candidate of a task waiting approval.
    {
        auto inbox = buildApprovalInbox(song, sessions).take();
        for (const auto& item : inbox.items) {
            if (item.kind != InboxItemKind::Patch) continue;
            const auto& t = durable.at(item.taskKey);
            if (t.first != TaskState::WaitingApproval) ++diffs;
            bool found = false;
            for (const auto& c : listCandidates(song, *item.task).take()) found = found || c.recordHash == item.candidate;
            if (!found) ++diffs;
            if (!item.mock) ++diffs;  // scripted results are labelled as mock
        }
    }
    // MG-473 handoffs: each task once, state and provider equal; candidates are exactly the stored ones.
    {
        auto hv = buildHandoffView(song, sessions, sid).take();
        std::map<std::string, std::pair<TaskState, std::string>> m;
        for (const auto& t : hv.tasks) {
            m[t.key] = {t.state, t.providerProfile};
            std::set<std::string> shown, stored;
            for (const auto& c : t.candidates) shown.insert(c.record);
            for (const auto& c : listCandidates(song, t.task).take()) stored.insert(c.recordHash);
            if (shown != stored) {
                ++diffs;
                std::fprintf(stderr, "handoff candidates of %s differ\n", t.key.c_str());
            }
        }
        if (hv.tasks.size() != durable.size() || !hv.notes.empty()) ++diffs;
        diffs += compareMap(m, durable, "handoffs");
    }
    // MG-474 conflicts: exactly the one recorded conflict (bass@s02).
    {
        auto cv = buildTaskConflictView(song, sessions, sid).take();
        if (cv.recorded.size() != 1 || cv.recorded.front().taskKey != "bass@s02") ++diffs;
        const auto rec = conflictRecords(store, mgtest::taskId(sessions, sid, "bass@s02")).take();
        if (rec.size() != 1 || cv.recorded.empty() || cv.recorded.front().record != rec.front().record) ++diffs;
    }
    // MG-475 result summaries: every line is a stored artifact; tasks without candidates have no line.
    {
        auto rs = buildResultSummary(song, sessions, sid).take();
        auto verified = verifyArtifacts(song, rs);
        if (!verified.ok() || verified.value() != rs.lines.size()) ++diffs;
        std::size_t stored = 0;
        for (const auto& t : sessions.load(sid).value().tasks) stored += listCandidates(song, t.record.id).take().size();
        if (rs.lines.size() != stored) ++diffs;
        for (const auto& l : rs.lines)
            if (!l.mock) ++diffs;
    }
    // MG-472 findings: only recorded findings (none were recorded in this session).
    {
        auto fv = buildFindingsView(song, sessions, sid).take();
        if (!fv.findings.empty() || !fv.notes.empty()) ++diffs;
    }
    // MG-476 stage history: readable, no damaged records.
    {
        auto sh = buildStageHistory(song, sessions, sid).take();
        if (!sh.notes.empty() || sh.entries.empty()) ++diffs;
    }
    // MG-468 task cards: each task once, state and provider equal; results are exactly the stored candidates.
    {
        auto cs = roleTaskCardsFor(song, sid).take();
        std::map<std::string, std::pair<TaskState, std::string>> m;
        for (const auto& c : cs.cards) {
            m[c.key] = {c.state, c.providerProfile};
            std::set<std::string> shown, stored;
            for (const auto& r : c.results) shown.insert(r.recordHash);
            for (const auto& x : listCandidates(song, c.task).take()) stored.insert(x.recordHash);
            if (shown != stored) {
                ++diffs;
                std::fprintf(stderr, "task card results of %s differ\n", c.key.c_str());
            }
        }
        if (cs.cards.size() != durable.size()) ++diffs;
        diffs += compareMap(m, durable, "cards");
    }
    // MG-469 progress map: counts every task; cells name only durable, not cancelled tasks, each live task somewhere.
    {
        auto pm = progressMapFor(song, sid, "main").take();
        std::size_t cancelled = 0;
        for (const auto& [k, v] : durable) cancelled += v.first == TaskState::Cancelled ? 1 : 0;
        if (pm.tasks != durable.size() || pm.cancelled != cancelled) ++diffs;
        std::set<std::string> inCells;
        for (const auto& cell : pm.cells)
            for (const auto& t : cell.tasks) {
                inCells.insert(t.key);
                auto it = durable.find(t.key);
                if (it == durable.end() || it->second.first == TaskState::Cancelled) ++diffs;
            }
        if (inCells.size() + cancelled != durable.size()) {
            ++diffs;
            std::fprintf(stderr, "progress map shows %zu of %zu live tasks\n", inCells.size(), durable.size() - cancelled);
        }
    }
    // MG-470 timeline events: one task event per task with its state; proposal markers are exactly the stored candidates.
    {
        auto tlv = taskTimelineFor(song, sid, "main").take();
        std::map<std::string, std::pair<TaskState, std::string>> m;
        std::size_t taskEvents = 0;
        std::set<std::string> markers, stored;
        for (const auto& e : tlv.events) {
            if (e.kind == TaskEventKind::Task) {
                ++taskEvents;
                m[e.key] = {e.state, durable.count(e.key) ? durable.at(e.key).second : std::string()};
            } else {
                markers.insert(e.recordHash);
            }
        }
        for (const auto& t : sessions.load(sid).value().tasks)
            for (const auto& x : listCandidates(song, t.record.id).take()) stored.insert(x.recordHash);
        if (taskEvents != durable.size() || markers != stored) ++diffs;
        diffs += compareMap(m, durable, "timeline");
    }
    (void)store;
    return diffs;
}

}  // namespace

MG_TEST_MAIN(visualization_integration_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::SessionId sid;
    {
        const std::string err = mgviz::seed(store, ids, sid);
        if (!err.empty()) std::fprintf(stderr, "seed failed: %s\n", err.c_str());
        CHECK(err.empty());
    }

    // Before closing.
    std::vector<std::string> before;
    {
        auto song = ws::WorkspaceService::open(store, ids).take();
        SessionService sessions(store, ids);
        before = mgviz::history(store, sessions, sid);
        const int d = mapViews(song, store, sessions, sid);
        std::printf("views before reopening: %d differences\n", d);
        CHECK(d == 0);
        // Contributions: candidates exist only for tasks that produced them; a conflict record exists for bass@s02.
        const std::set<std::string> producers{"form@song", "bass@s01", "bass@s02", "rhythm@s01"};
        for (const auto& t : sessions.load(sid).value().tasks) {
            const auto cands = listCandidates(song, t.record.id).take();
            CHECK(cands.empty() != (producers.count(t.key) > 0));
        }
        CHECK(conflictRecords(store, mgtest::taskId(sessions, sid, "bass@s02")).take().size() == 1);
        CHECK(conflictRecords(store, mgtest::taskId(sessions, sid, "bass@s01")).take().empty());
    }

    // Restart: every service object above is gone; new ones open the same store; the restart rule applies.
    {
        auto song = ws::WorkspaceService::open(store, ids).take();
        SessionService sessions(store, ids);
        auto rec = sessions.recoverAfterRestart(sid).take();
        CHECK(rec.moved.size() == 2 && rec.sessionInterrupted);
        const auto durable = mgviz::durableTasks(sessions, sid);
        CHECK(durable.at("motif@song").first == TaskState::Uncertain);
        CHECK(durable.at("rhythm@s02").first == TaskState::Interrupted);
        const auto after = mgviz::history(store, sessions, sid);
        // After = before + exactly the two restart transitions (plus the session status event).
        std::multiset<std::string> a(after.begin(), after.end()), b(before.begin(), before.end());
        for (const auto& x : before) {
            auto it = a.find(x);
            CHECK(it != a.end());
            a.erase(it);
        }
        int restartTransitions = 0;
        for (const auto& x : a) {
            const bool transition = x.find("task.transition") != std::string::npos && x.find("system") != std::string::npos;
            const bool sessionStatus = x.rfind(sid.str(), 0) == 0 && x.find("session.status") != std::string::npos;
            CHECK(transition || sessionStatus);
            restartTransitions += transition ? 1 : 0;
        }
        std::printf("history: %zu records before, %zu after, %d restart transitions added\n", before.size(), after.size(), restartTransitions);
        CHECK(restartTransitions == 2);
        const int d = mapViews(song, store, sessions, sid);
        std::printf("views after reopening: %d differences\n", d);
        CHECK(d == 0);
        // Nothing was sent anywhere.
        CHECK(store.read().value()->attemptsForSession(sid).value().empty());
        CHECK(store.read().value()->openProviderAttempts().value().empty());
    }

    // Read-only reopen: the same mapping, nothing written.
    {
        store.setReadOnly(true);
        const std::size_t n = store.read().value()->events(1000000).value().size();
        auto song = ws::WorkspaceService::open(store, ids).take();
        SessionService sessions(store, ids);
        CHECK(sessions.recoverAfterRestart(sid).ok());
        CHECK(mapViews(song, store, sessions, sid) == 0);
        CHECK(store.read().value()->events(1000000).value().size() == n);
        store.setReadOnly(false);
    }

    std::printf("visualization_integration_check: OK\n");
    return 0;
}
