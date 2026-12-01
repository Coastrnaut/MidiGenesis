// Task queue controls (MG-478). Contract: specs/478-mg-478-task-queue-controls/contracts/queue-controls.md.
#include "midigenesis/orchestration/queue_controls.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Completed || s == ws::SessionStatus::Cancelled; }
bool pendingState(TaskState s) { return s == TaskState::Queued || s == TaskState::Ready; }
bool finishedState(TaskState s) { return s == TaskState::Succeeded || s == TaskState::Cancelled; }
bool skippableState(TaskState s) {
    return s == TaskState::Queued || s == TaskState::Ready || s == TaskState::Failed || s == TaskState::Interrupted;
}

std::string stateWords(TaskState s) {
    switch (s) {
        case TaskState::Queued: return "queued";
        case TaskState::Ready: return "ready";
        case TaskState::Running: return "running";
        case TaskState::WaitingApproval: return "waiting for approval";
        case TaskState::Succeeded: return "succeeded";
        case TaskState::Failed: return "failed";
        case TaskState::Cancelled: return "cancelled";
        case TaskState::Interrupted: return "interrupted";
        case TaskState::Uncertain: return "uncertain (a request may have been sent)";
    }
    return "queued";
}

std::string joinKeys(const std::vector<std::string>& keys) {
    std::string s;
    for (const auto& k : keys) s += (s.empty() ? "" : ", ") + k;
    return s;
}

// Direct dependents (task -> tasks that list it as a prerequisite).
std::map<std::string, std::vector<std::string>, std::less<>> dependentsMap(const SessionView& v) {
    std::map<std::string, std::vector<std::string>, std::less<>> m;
    for (const auto& t : v.tasks)
        for (const auto& p : t.prerequisites) m[p].push_back(t.key);
    return m;
}

std::vector<std::string> dependentsOf(const SessionView& v, const std::map<std::string, std::vector<std::string>, std::less<>>& m, std::string_view key) {
    std::set<std::string, std::less<>> seen;
    std::vector<std::string> stack{std::string(key)};
    while (!stack.empty()) {
        const std::string k = stack.back();
        stack.pop_back();
        auto it = m.find(k);
        if (it == m.end()) continue;
        for (const auto& d : it->second)
            if (seen.insert(d).second) stack.push_back(d);
    }
    std::vector<std::string> out;
    for (const auto& t : v.tasks)
        if (seen.count(t.key) && !finishedState(t.state)) out.push_back(t.key);
    return out;
}

struct PlannedMove {
    std::size_t from = 0, to = 0;
};

// The swap a move would make, or the reason it is refused (code + words).
Result<PlannedMove> planMove(const SessionView& v, std::string_view key, QueueMove dir) {
    std::size_t i = v.tasks.size();
    for (std::size_t k = 0; k < v.tasks.size(); ++k)
        if (v.tasks[k].key == key) i = k;
    if (i == v.tasks.size()) return fail("orch.queue.unknown", "no task '" + std::string(key) + "' in this session");
    const auto& t = v.tasks[i];
    if (!pendingState(t.state)) return fail("orch.queue.not_pending", "only queued or ready tasks can be moved; this task is " + stateWords(t.state));
    const long step = dir == QueueMove::Earlier ? -1 : 1;
    long j = static_cast<long>(i) + step;
    for (; j >= 0 && j < static_cast<long>(v.tasks.size()); j += step)
        if (pendingState(v.tasks[static_cast<std::size_t>(j)].state)) break;
    if (j < 0 || j >= static_cast<long>(v.tasks.size()))
        return fail("orch.queue.edge", dir == QueueMove::Earlier ? "already the first pending task" : "already the last pending task");
    const std::size_t a = std::min(i, static_cast<std::size_t>(j)), b = std::max(i, static_cast<std::size_t>(j));
    // After the swap, tasks a..b are: tasks[b], tasks[a+1..b-1], tasks[a]. Every prerequisite must stay earlier.
    std::vector<std::size_t> seg{b};
    for (std::size_t k = a + 1; k < b; ++k) seg.push_back(k);
    seg.push_back(a);
    for (std::size_t x = 0; x < seg.size(); ++x)
        for (std::size_t y = x + 1; y < seg.size(); ++y) {
            const auto& early = v.tasks[seg[x]];
            const auto& late = v.tasks[seg[y]];
            if (v.graph.dependsOn(early.key, late.key))
                return fail("orch.queue.dependency", "'" + early.key + "' depends on '" + late.key + "', so it cannot come before it");
        }
    return PlannedMove{i, static_cast<std::size_t>(j)};
}

Status commonChecks(const ws::WorkspaceStore& store, const SessionView& v, std::string_view expectedVersion, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.queue.actor", "only the person can change the queue");
    if (store.readOnly()) return fail("ws.store.read_only", "this song is open read-only in this window; the queue cannot be changed");
    if (closedStatus(v.record.status))
        return fail("orch.queue.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)) + "; its queue cannot be changed");
    if (queueVersion(v) != expectedVersion) return fail("orch.queue.stale", "the queue changed since it was shown; read it again");
    return okStatus();
}

const SessionTaskView* findTask(const SessionView& v, std::string_view key) { return v.task(key); }

}  // namespace

std::string QueueEntry::text() const {
    std::string region_ = region.song ? "whole song" : region.label + " bars " + std::to_string(region.fromBar) + "-" + std::to_string(region.toBar);
    std::string s = std::to_string(queue + 1) + ". " + key + " - " + role + " - " + region_ + " - " + stateWords(state);
    if (!prerequisites.empty()) s += " - waits for " + joinKeys(prerequisites);
    if (!unfinishedDependents.empty()) s += " - needed by " + std::to_string(unfinishedDependents.size()) + " unfinished task(s)";
    std::string can;
    if (canEarlier) can += " earlier,";
    if (canLater) can += " later,";
    if (canRetry) can += retryNeedsAcknowledgement ? " retry (charge acknowledgement needed)," : " retry,";
    if (canSkip) can += " skip,";
    if (!can.empty()) {
        can.pop_back();
        s += " - can:" + can;
    }
    return s;
}

const QueueEntry* QueueView::entry(std::string_view key) const {
    for (const auto& e : entries)
        if (e.key == key) return &e;
    return nullptr;
}

std::string queueVersion(const SessionView& v) {
    std::string s = "mg.queue/1\n";
    for (const auto& t : v.tasks)
        s += t.record.id.str() + "\t" + std::to_string(t.queue) + "\t" + std::string(taskStateName(t.state)) + "\t" + std::to_string(t.transitionCount()) + "\n";
    return sha256Hex(s);
}

std::vector<std::string> unfinishedDependents(const SessionView& v, std::string_view key) { return dependentsOf(v, dependentsMap(v), key); }

QueueView queueViewOf(const SessionView& v) {
    QueueView q;
    q.session = v.record.id;
    q.status = v.record.status;
    q.version = queueVersion(v);
    const auto deps = dependentsMap(v);
    const bool closed = closedStatus(v.record.status);
    const std::string closedWhy = "the session is " + std::string(ws::sessionStatusName(v.record.status));
    for (const auto& t : v.tasks) {
        QueueEntry e;
        e.task = t.record.id;
        e.key = t.key;
        e.role = t.record.role;
        e.region = t.region;
        e.state = t.state;
        e.queue = t.queue;
        e.transitions = t.transitionCount();
        e.prerequisites = t.prerequisites;
        e.unfinishedDependents = dependentsOf(v, deps, t.key);
        if (closed) {
            e.earlierReason = e.laterReason = e.retryReason = e.skipReason = closedWhy;
        } else {
            auto earlier = planMove(v, t.key, QueueMove::Earlier);
            e.canEarlier = earlier.ok();
            if (!earlier.ok()) e.earlierReason = earlier.error().message;
            auto later = planMove(v, t.key, QueueMove::Later);
            e.canLater = later.ok();
            if (!later.ok()) e.laterReason = later.error().message;
            if (t.state == TaskState::Failed || t.state == TaskState::Interrupted || t.state == TaskState::Uncertain) {
                e.canRetry = true;
                e.retryNeedsAcknowledgement = t.state == TaskState::Uncertain;
            } else {
                e.retryReason = "only failed, interrupted or uncertain tasks can be retried; this task is " + stateWords(t.state);
            }
            if (!skippableState(t.state)) e.skipReason = "a " + stateWords(t.state) + " task cannot be skipped";
            else if (!e.unfinishedDependents.empty()) e.skipReason = "needed first by: " + joinKeys(e.unfinishedDependents);
            else e.canSkip = true;
        }
        q.entries.push_back(std::move(e));
    }
    return q;
}

Result<QueueView> readQueue(SessionService& sessions, const ws::SessionId& session) {
    auto v = sessions.load(session);
    if (!v.ok()) return v.error();
    return queueViewOf(v.value());
}

QueueControls::QueueControls(ws::WorkspaceStore& store, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : store_(&store), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime QueueControls::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<QueueView> QueueControls::move(const ws::SessionId& session, std::string_view key, QueueMove direction, std::string_view expectedVersion,
                                      const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.queue.actor", "only the person can change the queue");
    if (store_->readOnly()) return fail("ws.store.read_only", "this song is open read-only in this window; the queue cannot be changed");
    {
        auto tx = store_->write();
        if (!tx.ok()) return tx.error();
        auto& t = *tx.value();
        auto view = loadSessionFrom(t, session);
        if (!view.ok()) return view.error();
        const SessionView& v = view.value();
        if (auto s = commonChecks(*store_, v, expectedVersion, actor); !s.ok()) return s.error();
        auto plan = planMove(v, key, direction);
        if (!plan.ok()) return plan.error();
        const ws::UtcTime at = now();
        const auto& a = v.tasks[plan.value().from];
        const auto& b = v.tasks[plan.value().to];
        auto rewrite = [&](const SessionTaskView& task, int queue) -> Status {
            auto scope = Json::parse(task.record.scope);
            if (!scope.ok()) return fail("orch.session.corrupt", "task scope is unreadable");
            Json j = scope.value();
            j["queue"] = Json(queue);
            ws::TaskRecord rec = task.record;
            rec.scope = j.dump();
            rec.updatedAt = at;
            return t.updateTask(rec);
        };
        if (auto s = rewrite(a, b.queue); !s.ok()) return s.error();
        if (auto s = rewrite(b, a.queue); !s.ok()) return s.error();
        Json p = Json::object();
        p["schema"] = Json(kQueueMoveSchema);
        p["actor"] = Json(actor.label());
        p["task"] = Json(a.record.id.str());
        p["key"] = Json(a.key);
        p["from"] = Json(a.queue);
        p["to"] = Json(b.queue);
        p["swappedTask"] = Json(b.record.id.str());
        p["swappedKey"] = Json(b.key);
        p["direction"] = Json(direction == QueueMove::Earlier ? "earlier" : "later");
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        if (auto s = t.appendEvent(ws::EventRecord{eid.value(), kQueueMoveEvent, session.str(), p.dump(), at}); !s.ok()) return s.error();
        if (auto s = t.commit(); !s.ok()) return s.error();
    }
    return readQueue(*sessions_, session);
}

Result<TaskTransition> QueueControls::retry(const ws::SessionId& session, std::string_view key, std::string_view expectedVersion, const TaskActor& actor,
                                            bool acknowledgeCharge, std::string reason) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (auto s = commonChecks(*store_, v, expectedVersion, actor); !s.ok()) return s.error();
    const auto* t = findTask(v, key);
    if (!t) return fail("orch.queue.unknown", "no task '" + std::string(key) + "' in this session");
    if (t->state != TaskState::Failed && t->state != TaskState::Interrupted && t->state != TaskState::Uncertain)
        return fail("orch.queue.not_retryable", "only failed, interrupted or uncertain tasks can be retried; this task is " + stateWords(t->state));
    if (t->state == TaskState::Uncertain && !acknowledgeCharge)
        return fail("orch.queue.ack", "a request for this task may already have been sent and charged; confirm that retrying may send and charge it again");
    std::string why = reason.empty() ? std::string("retried by the person") : "retried by the person: " + reason;
    if (t->state == TaskState::Uncertain) why += " (acknowledged a possible second charge)";
    return sessions_->transition(t->record.id, t->state, t->transitionCount(), TaskState::Queued, actor, why);
}

Result<TaskTransition> QueueControls::skip(const ws::SessionId& session, std::string_view key, std::string_view expectedVersion, const TaskActor& actor,
                                           std::string reason) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (auto s = commonChecks(*store_, v, expectedVersion, actor); !s.ok()) return s.error();
    const std::string why = reason.empty() ? std::string(kSkipReason) : std::string(kSkipReason) + ": " + reason;
    if (auto s = checkTransitionReason(why); !s.ok()) return s.error();
    const auto* t = findTask(v, key);
    if (!t) return fail("orch.queue.unknown", "no task '" + std::string(key) + "' in this session");
    if (!skippableState(t->state)) return fail("orch.queue.not_skippable", "a " + stateWords(t->state) + " task cannot be skipped");
    const auto deps = unfinishedDependents(v, key);
    if (!deps.empty())
        return fail("orch.queue.hard_prerequisite", "'" + std::string(key) + "' is a prerequisite of unfinished tasks: " + joinKeys(deps) +
                                                        "; skip or finish them first");
    return sessions_->transition(t->record.id, t->state, t->transitionCount(), TaskState::Cancelled, actor, why);
}

}  // namespace mg::orch
