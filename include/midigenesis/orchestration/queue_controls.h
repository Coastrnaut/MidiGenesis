#pragma once
// Task queue controls (MG-478). Contract: specs/478-mg-478-task-queue-controls/contracts/queue-controls.md.
// The person's controls over one durable song session's queue (MG-359): move a pending task (queued or ready) earlier
// or later past tasks it is independent of, retry a failed, interrupted or (with an explicit charge acknowledgement)
// uncertain task, and skip a task only when no unfinished task depends on it. Every MG-358 dependency is a hard
// prerequisite (readiness needs every prerequisite succeeded), so skipping a task that unfinished tasks depend on is
// refused and every such task is named. Changes are the person's only, are checked against the queue version the
// person saw (order, states and transition counts), and are durable: a move rewrites the two tasks' plan records and
// appends a task.queue_move event in one transaction; retry and skip are MG-357 lifecycle transitions (skip = the
// person's cancel with reason "skipped by the person"). Nothing here sends a request, starts a task, changes an
// assignment or writes a song version. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"

namespace mg::orch {

inline constexpr const char* kQueueMoveEvent = "task.queue_move";
inline constexpr const char* kQueueMoveSchema = "mg.queue.move/1";
inline constexpr const char* kSkipReason = "skipped by the person";

struct QueueEntry {
    ws::TaskId task;
    std::string key;
    std::string role;
    TaskRegion region;
    TaskState state = TaskState::Queued;
    int queue = 0;
    std::uint32_t transitions = 0;
    std::vector<std::string> prerequisites;         // plan keys
    std::vector<std::string> unfinishedDependents;  // transitive, queue order; not succeeded and not cancelled
    bool canEarlier = false, canLater = false, canRetry = false, canSkip = false;
    bool retryNeedsAcknowledgement = false;  // uncertain: a request may have been sent and charged
    std::string earlierReason, laterReason, retryReason, skipReason;  // why not, in words ("" when available)
    bool pending() const { return state == TaskState::Queued || state == TaskState::Ready; }
    std::string text() const;  // one readable line: position, key, role, region, state in words, availability
};

struct QueueView {
    ws::SessionId session;
    ws::SessionStatus status = ws::SessionStatus::Active;
    std::vector<QueueEntry> entries;  // queue order
    std::string version;              // 64 hex
    const QueueEntry* entry(std::string_view key) const;
};

// The queue version of a session view (SHA-256 over every task's id, queue, state and transition count, queue order).
std::string queueVersion(const SessionView& v);
// Tasks that depend on `key` directly or indirectly and are neither succeeded nor cancelled, in queue order.
std::vector<std::string> unfinishedDependents(const SessionView& v, std::string_view key);
QueueView queueViewOf(const SessionView& v);
// Errors: orch.session.not_found, orch.session.corrupt, ws.store.*.
Result<QueueView> readQueue(SessionService& sessions, const ws::SessionId& session);

enum class QueueMove { Earlier, Later };

class QueueControls {
public:
    using Clock = std::function<ws::UtcTime()>;
    QueueControls(ws::WorkspaceStore& store, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Swaps `key` with the nearest pending task in that direction. Errors (nothing stored): orch.queue.actor,
    // ws.store.read_only, orch.queue.closed, orch.queue.stale, orch.queue.unknown, orch.queue.not_pending,
    // orch.queue.edge, orch.queue.dependency (names the task on the dependency path), ws.store.*.
    Result<QueueView> move(const ws::SessionId& session, std::string_view key, QueueMove direction, std::string_view expectedVersion,
                           const TaskActor& actor);
    // failed -> queued, interrupted -> queued, uncertain -> queued (only with acknowledgeCharge). Errors: the common
    // ones above, orch.queue.not_retryable, orch.queue.ack, SessionService::transition errors.
    Result<TaskTransition> retry(const ws::SessionId& session, std::string_view key, std::string_view expectedVersion, const TaskActor& actor,
                                 bool acknowledgeCharge, std::string reason = {});
    // The person's cancel with reason "skipped by the person[: reason]". Errors: the common ones above,
    // orch.queue.not_skippable (state), orch.queue.hard_prerequisite (names every unfinished dependent), orch.task.reason.
    Result<TaskTransition> skip(const ws::SessionId& session, std::string_view key, std::string_view expectedVersion, const TaskActor& actor,
                                std::string reason = {});

private:
    ws::UtcTime now() const;
    ws::WorkspaceStore* store_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
