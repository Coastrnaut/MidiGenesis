# Feature Specification: MG-324 Single writer queue

**Feature Branch**: `worktree-agent-a96623e3bc1ab1894` (spec directory `324-mg-324-single-writer-queue`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-324 Single writer queue: Serialize workspace mutations with explicit transaction ownership and thread-affinity rules. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Concurrent readers and writers produce valid ordered revisions; no UI blocking. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 "Commit path": single serialized writer per workspace on a thread-owned connection;
readers use their own connections and immutable snapshots. Builds on MG-322 (service) and MG-323 (SQLite store).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Does the queue retry a stale commit itself? → A: No. Stale is returned to the submitter, who re-reads and
  re-prepares (never a silent rebase); tests show retry loops in the clients.
- Q: How does a caller wait without blocking the interface? → A: The caller receives a standard future; GUI code
  polls or continues on a worker (studio wiring is MG-327). The queue never calls back into the caller's thread.
- Q: Where does a reader thread get a storage handle? → A: From the same storage factory, called on the reader's own
  thread (`openReader`); with the in-memory store the factory may return a shared thread-safe store.
- Q: What happens to queued jobs when the queue is destroyed? → A: They complete (drain), then the thread exits; no
  job is silently dropped.
- Q: How is "no UI blocking" measured? → A: Submission latency while a 300 ms job runs (< 20 ms per submission) and
  a 5 ms heartbeat loop's worst gap (< 100 ms), as generous test bounds, not performance claims.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Many editors, one ordered history (Priority: P1)

While the musician edits notes, an assistant proposes changes on a draft branch and a background task checkpoints
the draft. All of these changes reach the song through one ordered lane: every accepted change gets the next
sequence number, no two changes interleave inside one save, and a change prepared against an outdated version is
refused as stale rather than overwriting newer work.

**Why this priority**: Concurrent mutation is the main risk to the song's integrity.

**Independent Test**: Several client threads submit many compare-and-commit changes concurrently (retrying when
stale) while reader threads read snapshots; the final history is complete, gap-free and correctly linked.

**Acceptance Scenarios**:

1. **Given** N clients each committing M changes concurrently, **When** all finish, **Then** the history holds exactly
   N x M new versions with sequences 2..N x M + 1 in order, each linked to its predecessor.
2. **Given** readers running during those commits, **When** they read repeatedly, **Then** every snapshot they see is
   complete and verified, and the sequence they observe never goes backwards.

---

### User Story 2 - The interface never waits for a save (Priority: P1)

Saving happens off the interface thread. Submitting a change returns immediately with a handle to its future result,
even while a slow save is running; the interface keeps responding.

**Acceptance Scenarios**:

1. **Given** a save that takes 300 ms, **When** further changes are submitted from the interface thread, **Then** each
   submission returns in under 20 ms.
2. **Given** heavy concurrent saving, **When** an interface heartbeat ticks every 5 ms, **Then** no tick is delayed by
   more than 100 ms by the queue.

---

### User Story 3 - Clear ownership and safe shutdown (Priority: P2)

Exactly one thread owns the workspace's write connection; all mutations run on it, in submission order. Use of a
thread-owned connection from another thread is refused. When the app closes, queued saves finish, new submissions
are refused clearly, and a failing job never stops the queue.

**Acceptance Scenarios**:

1. **Given** jobs submitted to the queue, **When** they run, **Then** each runs on the writer thread, in submission
   order.
2. **Given** a stopped queue, **When** a job is submitted, **Then** it is refused with a typed error; jobs queued
   before the stop still complete.
3. **Given** a job that throws, **When** it runs, **Then** its result is a typed error and the next job still runs.
4. **Given** a full queue (bounded), **When** another job is submitted, **Then** it is refused immediately with a
   typed error instead of blocking.

### Edge Cases

- The storage cannot be opened on the writer thread: starting the queue reports that error; no thread is left running.
- Destroying the queue while jobs are queued: queued jobs complete before the thread exits.
- A reader on another thread opens its own storage handle; it never shares the writer's connection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The queue MUST own one writer thread that opens the workspace storage and service on that thread and
  runs every submitted job there, one at a time, in submission order.
- **FR-002**: Submitting a job MUST NOT block on the job's execution; it returns a future result.
- **FR-003**: Each job runs with exclusive access to the writer service; transaction ownership is the job's: a job
  opens and finishes its own transaction(s) through the service before the next job starts.
- **FR-004**: The queue MUST be bounded (default 1024 pending jobs); a submission beyond the bound is refused at once
  with `ws.queue.full`.
- **FR-005**: After stop (explicit or on destruction) new submissions are refused with `ws.queue.stopped`; jobs
  already queued complete; the thread is joined.
- **FR-006**: An exception thrown by a job becomes the job's typed error `ws.queue.exception`; the queue continues.
- **FR-007**: Convenience submissions MUST exist for commit, restore, branch creation, checkpoint and snapshot.
- **FR-008**: Reader threads MUST use their own storage handles (one per thread) and the compare-and-commit tokens
  they read; they never touch the writer's handle. A helper opens a reader service on the calling thread.
- **FR-009**: The queue MUST report its writer thread identity, pending count and completed count.
- **FR-011**: The queue MUST NOT retry or rebase stale commits; `ws.service.stale` is returned to the submitter.
- **FR-010**: The queue and its rules MUST be part of the Qt-free core; the SQLite store (MG-323) is used through the
  same storage factory on the writer thread.

### Non-Goals

- Cross-process locking (MG-325), read-model publication (MG-326), studio wiring (MG-327).
- Priorities or cancellation of queued jobs (later, if needed).
- Persisting queued jobs: a job is durable only once its own commit returns; queued jobs are lost if the process dies
  (callers have not been told they were saved).
- UI and accessibility (no UI in this feature).

### Key Entities

- **Writer queue**: thread, bounded job list, state (running, stopping, stopped), counters.
- **Job**: function over the writer service producing a typed result.
- **Storage factory**: creates the storage handle on the calling thread (writer or reader).

## Success Criteria *(mandatory)*

- **SC-001**: In concurrency tests, 100% of committed versions form one gap-free ordered chain; 0 lost or duplicated
  sequences.
- **SC-002**: Submission latency stays under 20 ms while a 300 ms job runs; interface heartbeat delay stays under
  100 ms.
- **SC-003**: 100% of jobs run on the writer thread, in submission order.
- **SC-004**: The same concurrency test passes on the in-memory store and on the SQLite store.

## Assumptions

- Latency thresholds are generous test bounds on the development host, not performance claims.
- Readers poll snapshots in this feature; change notification arrives with read models (MG-326).
