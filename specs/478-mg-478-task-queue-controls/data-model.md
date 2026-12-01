# Data model: MG-478 Task queue controls

| Entity | Fields | Notes |
|---|---|---|
| QueueEntry | task, key, role, region, state, queue, transitions, prerequisites (keys), unfinishedDependents (keys, transitive, queue order), canEarlier/canLater/canRetry/canSkip, reason per control, retryNeedsAck | computed from the session view |
| QueueView | session, status, entries (queue order), version (64 hex) | `version = sha256("mg.queue/1\n" + per entry: id TAB queue TAB state TAB transitions NL)` |
| task.queue_move event | subject = session id; payload {"schema":"mg.queue.move/1","actor","task","key","from","to","swappedTask","swappedKey"} | append-only |
| Skip | person cancel transition, reason "skipped by the person" or "skipped by the person: <text>" (<= 2000 bytes) | lifecycle record |

Pending = queued or ready. Unfinished = not succeeded and not cancelled. Skip-eligible states: queued, ready, failed,
interrupted. Retry: failed (retry), interrupted (resume), uncertain (retry_uncertain, acknowledgement required).
Error codes: orch.queue.actor, orch.queue.closed, orch.queue.stale, orch.queue.unknown, orch.queue.not_pending,
orch.queue.edge, orch.queue.dependency, orch.queue.hard_prerequisite, orch.queue.not_skippable, orch.queue.not_retryable,
orch.queue.ack, ws.store.read_only, plus SessionService errors.
