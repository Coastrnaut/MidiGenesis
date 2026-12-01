# Feature Specification: MG-373 Parallel role execution

**Feature Branch**: `worktree-agent-a92e01ab83dc5c509` (spec directory `373-mg-373-parallel-role-execution`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-373 Parallel role execution (AMENDED): Run independent analysis or generation tasks
concurrently over immutable snapshots, single writer merges; tool loops share the task's call, token and time budget.
Acceptance: deterministic ordering and overlap/conflict tests; budgets shared not per worker multiplied; tool-loop
turns counted against the shared budget."

**Design basis**: autocreator.md section 5 ("Single serialized writer per local workspace ... immutable published read
models"; "Revalidate disjoint rebase; conflict preview when overlapping") and section 6 (durable task DAG with
independent track/section tasks; per-role providers; budgets persisted; owner amendment 2026-12-01: tool calls share
the task's consent, budget, privacy, audit and lock checks; tool-produced changes are staged proposals only). Builds on
MG-358 (DAG independence), MG-362 (result ingestion), MG-363 (candidate storage), MG-365 (conflicts), MG-174 tool loop,
MG-361 role tool sets and MG-485 durable budgets.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Is the merged draft stored durably, and where? → A: Yes. Each accepted generation result is stored by the single
  writer as an MG-363 candidate (own draft branch) in plan order; the merged draft of all disjoint results is stored as
  one further candidate version on a draft branch named after the batch. Main is never written.
- Q: When a result conflicts with an earlier merged result, is it still stored? → A: Yes, as its own candidate (so the
  work is not lost), labelled conflict in the report with the overlapping cells; it is not part of the merged draft.
- Q: Does a budget refusal inside one worker stop the other workers? → A: No; each later reservation is checked
  against the shared budget on its own, so other workers stop when they next need a call. Tasks without any successful
  call are reported "budget exhausted".
- Q: How is the time budget measured? → A: Wall-clock milliseconds from the batch start with an injected clock;
  a reservation after the deadline is refused; calls already in flight are not interrupted (cancellation does that).
- Q: Which tasks count as independent? → A: Pairwise MG-358 `independent()` (neither depends on the other, directly or
  transitively); overlap of their write scopes is handled by the merge, not by refusing the batch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Independent roles work at the same time without stepping on each other (Priority: P1)

The musician starts a session in which the bass, drums and pads roles each have their own section or track to work on,
and the critic analyses the song. Because none of these tasks depends on another, MidiGenesis runs them at the same
time. Every role reads the same frozen picture of the song (the version the session started from), so nothing one role
does can change what another sees. When they finish, one writer records the results one by one in a fixed order (the
plan order), never in the order they happened to finish. Results that touch the same bars of the same track as an
earlier result in that order are not merged; they are kept as separate candidates and reported as conflicts with the
exact overlapping cells. The accepted song is never changed.

**Why this priority**: Parallel work saves time only if the outcome is the same as running the tasks one after another.

**Independent Test**: Run the same set of four mock role tasks with 1, 2 and 8 workers and with random delays: the
recorded candidates, their order, the merged draft and the reported conflicts are identical in every run.

**Acceptance Scenarios**:

1. **Given** three generation tasks on disjoint cells and one analysis task, **When** they run in parallel, **Then** all
   three candidates are stored in plan order and one merged draft containing all three changes is produced; the
   analysis task's findings are recorded without any score change.
2. **Given** two generation tasks writing the same bar of the same track, **When** they run in parallel, **Then** the
   first in plan order is merged and the second is stored as its own candidate and reported as a conflict naming the
   overlapping cells.
3. **Given** a task that depends on another task in the plan, **When** a parallel batch is requested with both, **Then**
   the batch is refused (only independent tasks may run together).
4. **Given** any batch, **When** it finishes, **Then** the accepted main version is unchanged.

---

### User Story 2 - The budget is shared, not multiplied by the number of workers (Priority: P1)

The session has a budget of calls, tokens and time. Running four roles in parallel does not give each one its own
budget: all of them draw from the same budget, and once it is used up no further request is sent by any worker. Tasks
that could not run because the budget ran out are reported as such, not as failures of the model.

**Independent Test**: A shared budget of five calls and four workers whose tasks would each make three calls: exactly
five calls reach the mock providers in total, whatever the scheduling.

**Acceptance Scenarios**:

1. **Given** a call limit of 5 and four tasks that each want 3 calls, **When** they run, **Then** exactly 5 calls are
   made and the tasks that were refused are marked "budget exhausted".
2. **Given** a token limit, **When** concurrent tasks reserve their worst-case tokens, **Then** the sum of reserved and
   used tokens never exceeds the limit at any time.
3. **Given** a time limit that has passed, **When** a worker would start another call, **Then** it does not.
4. **Given** the durable workspace budget (MG-485), **When** several workers reserve concurrently, **Then** the durable
   limit holds as well.

---

### User Story 3 - Tool-using roles pay for every turn (Priority: P1)

A role that uses MidiGenesis tools (read, analyze, propose) talks to the model in several turns. Each turn is a model
call and counts against the same shared budget; when the budget runs out in the middle of a tool conversation, the
conversation stops and nothing further is sent. Tool-produced changes are staged proposals, never writes to the
accepted song.

**Independent Test**: A scripted tool-using mock needing three turns uses 3 calls of the shared budget; with only 2
calls left it stops after 2 and reports the budget.

**Acceptance Scenarios**:

1. **Given** a role whose model asks for two tool calls before answering, **When** it runs, **Then** three calls are
   charged to the shared budget and the tokens of all three turns are counted.
2. **Given** two such roles in parallel and a limit of 4 calls, **When** they run, **Then** at most 4 calls are made in
   total.

### Edge Cases

- A worker's task throws or fails: its result is recorded as failed; the other tasks still complete and merge.
- An empty batch does nothing; a batch larger than the worker count queues the remainder.
- Two tasks with the same plan key are refused.
- A result that fails ingestion is quarantined and never merged.
- Cancellation stops new calls in every worker; finished results are still recorded in plan order.
- The base version changes while the batch runs (a manual edit): the merge refuses to publish a draft for an old base
  and every candidate keeps its own base (MG-365 decides later).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A batch MUST contain only tasks that are pairwise independent in the plan; otherwise it MUST be refused
  before anything runs.
- **FR-002**: Every task in a batch MUST read the same immutable snapshot of the base version; no task can observe
  another's result.
- **FR-003**: Tasks MUST run concurrently on a bounded number of workers (1..16, default 4).
- **FR-004**: Results MUST be recorded by a single writer, one at a time, in plan order regardless of completion order.
- **FR-005**: A generation result whose change overlaps (same track and bar, same track property, same chord bar, same
  plan path) any earlier merged result in plan order MUST NOT be merged; it MUST be stored as its own candidate and
  reported as a conflict listing the overlapping cells.
- **FR-006**: Disjoint accepted results MUST be combined into one merged draft on a draft branch; analysis results
  contribute findings only. The accepted main version MUST NOT change.
- **FR-007**: All workers MUST draw on one shared budget of calls, tokens and wall time; a call MUST be reserved
  (worst-case tokens) before it is sent and settled with reported usage afterwards; when a reservation is refused, the
  call MUST NOT be sent.
- **FR-008**: Each turn of a tool loop MUST be charged as one call against the shared budget.
- **FR-009**: The run report MUST list, in plan order, each task's outcome (merged, conflict, analysis, quarantined,
  failed, budget exhausted, cancelled), its candidate identifier when stored, and the budget used.
- **FR-010**: Identical inputs MUST give identical reports, candidates and merged draft for any worker count and
  scheduling.
- **FR-011**: Cancellation MUST stop new calls in all workers without discarding finished results.

### Non-functional Requirements

- **NFR-001**: The executor is part of the Qt-free core and opens no network connection itself.
- **NFR-002**: The shared budget is safe under concurrent use (no over-reservation under contention).

### Key Entities

- **Parallel batch**: plan keys, role, scope, kind (analysis or generation) and the work for each task.
- **Shared budget**: limits and usage (calls, tokens, wall time), reservations.
- **Run report**: per-task outcome in plan order, merged draft identifier, conflicts with cells, budget totals.

### Non-goals

- No GUI. No scheduling across batches (the session decides which ready tasks form a batch). No automatic resolution
  of conflicts (MG-365 and the person decide). No real provider calls in tests.

## Success Criteria *(mandatory)*

- **SC-001**: For the reference batch, the report content (outcomes, result hashes, conflicts and merged content hash; generated identifiers and times excluded) from 1, 2 and 8 workers with random delays is identical (10 runs).
- **SC-002**: With a shared limit of N calls, at most N calls reach providers in total, for N in {1, 2, 5} (0 means unlimited).
- **SC-003**: Every tool-loop turn appears once in the budget's call count.
- **SC-004**: 100% of overlapping pairs in the test matrix are reported as conflicts; 0 overlapping changes are merged.

## Assumptions

- Plan order = the order of tasks in the batch as given by the session (its topological order of the DAG).
- Default 4 workers (reversible). Token reservation uses the request's maximum output tokens plus a caller-given
  input estimate.
- The durable MG-485 ledger remains the persistent budget; the shared budget is the in-process guard that keeps
  concurrent workers within the same limits during a run.
