# Feature Specification: MG-376 Session integration gate

**Feature Branch**: `worktree-agent-a92e01ab83dc5c509` (spec directory `376-mg-376-session-integration-gate`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-376 Session integration gate: Resume the task graph after crash, provider switch and
manual edits across all three modes (guided, collaborative, autonomous). Acceptance: exact committed score and task
IDs; no unapproved network or stale overwrite."

**Design basis**: autocreator.md section 5 (resume from the committed boundary, no automatic network on reopen, no
stale overwrite) and section 6 (three modes; pause/cancel, continue offline or switch provider for unfinished tasks;
progress shows actual task states). Integration gate of the persistent AI orchestration phase (MG-357..375): task
lifecycle, DAG, sessions, assignments, candidates, modes, pause/resume, cancellation, request journal and retry policy.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What is the recovery order on reopen? → A: The session's restart rule first (running tasks with a recorded
  dispatch intent become uncertain, the others interrupted; the session becomes interrupted), then request journal
  recovery (dispatched requests without a result become unknown) - the order MG-370 uses, so the session-owned task
  status and the journal agree. Neither step sends anything; both are idempotent.
- Q: How is the dispatched request represented in the gate? → A: A real MG-340 intent, dispatch mark and MG-359
  dispatch intent with a no-op sender (nothing leaves the process); in autonomous mode the request is admitted by the
  MG-369 limit check first.
- Q: Which provider switch is exercised? → A: The interrupted task is reassigned by the person from "offline" to an
  opaque local-model profile id (version 2), then resumed (interrupted -> queued); no provider object is created.
- Q: How is the uncertain request settled in the gate? → A: The person abandons it through the MG-341 decision with
  the session-owned task status kept (MG-370), then moves the task uncertain -> queued (retry_uncertain) with nothing
  sent; the abandoned dispatched request keeps counting its reservation.
- Q: Which manual edit and which stale result? → A: A result for a section task stored before the crash, then the
  person's edit of the session target after reopen; guided approval is refused as stale, collaborative/autonomous
  staging holds it. The committed target equals the person's edit by content hash.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a crash the session resumes exactly where it was (Priority: P1)

The musician works in a session (guided, collaborative or autonomous). Some tasks have finished, one result waits
for review, one task is running with a request that was already sent, another is running without one. The program
dies. On reopen, every task keeps its identity; finished work and stored results are unchanged; the running task with
a sent request is shown as uncertain (the person decides), the other running task as interrupted; the song versions
are exactly what was committed before the crash; and nothing is sent until the person resumes.

**Independent Test**: For each mode, crash in that state, reopen, and compare: the same task identifiers and plan
keys, the expected states, the identical committed song (main and target branch content identities), no new or
re-dispatched request.

**Acceptance Scenarios**:

1. **Given** the crash state, **When** reopened, **Then** the task identifiers equal the ones before the crash and the
   committed versions are byte-identical by content hash.
2. **Given** the reopened session, **When** recovery runs, **Then** the task with a sent request is uncertain, the
   other running task interrupted, the request is listed for the person's decision, and no request is sent.
3. **Given** a second reopen without any action, **Then** everything is unchanged (recovery is idempotent).

---

### User Story 2 - Unfinished work can move to another provider (Priority: P1)

After the crash the musician switches the interrupted task to another provider profile (for example a local model)
and resumes it. The switch is recorded as a new assignment version by the person; nothing is sent by the switch
itself; the uncertain request stays a decision for the person (abandon or retry with acknowledgement).

**Acceptance Scenarios**:

1. **Given** an interrupted task, **When** the person switches its provider and resumes it, **Then** the task keeps
   its identity, its assignment version increases, the new profile is recorded, and no request exists for it yet.
2. **Given** the uncertain request, **When** the person abandons it, **Then** the task can be queued again and the
   abandoned request keeps counting against the budget (it may have been charged).

---

### User Story 3 - Manual edits are never overwritten by stale results (Priority: P1)

Before the crash a role produced a result for the session's target; afterwards the person edited the target by hand.
Approving or staging the old result must not overwrite the edit: it is refused as stale (guided) or held for review
(collaborative/autonomous). The committed song equals the person's edit. Main never changes in collaborative and
autonomous mode without the person's promotion.

**Acceptance Scenarios**:

1. **Given** a result made before a manual edit, **When** the person approves it (guided), **Then** it is refused and
   the target stays the edited version.
2. **Given** collaborative or autonomous mode, **When** the old result is staged, **Then** it is held and the draft
   stays the edited version; main is unchanged.

### Edge Cases

- Recovery on a read-only (second) instance computes but stores nothing.
- A switch to an invalid profile id or of a task in a non-reassignable state is refused without change.
- An agent cannot resume, switch providers or approve.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST exercise, for each of the three modes, a crash with finished, waiting, dispatched-running
  and running tasks, followed by reopen, recovery, provider switch, resume and a manual edit.
- **FR-002**: Task identifiers, plan keys and finished work MUST be identical across crash and reopen.
- **FR-003**: The committed song (main and the session target branch) MUST be identical by content identity across
  crash and reopen, and after the stale attempt it MUST equal the person's manual edit.
- **FR-004**: No request MUST be created or dispatched by reopen, recovery, provider switch or resume; requests whose
  outcome is unknown MUST stay the person's decision.
- **FR-005**: A provider switch MUST be a person's new assignment version of an unfinished task; invalid switches are
  refused without change.
- **FR-006**: Stale results MUST never overwrite manual edits; in collaborative and autonomous mode main MUST stay
  unchanged without promotion.
- **FR-007**: A session fingerprint (task ids, keys, states, transition counts, assignment versions and profiles,
  decision count, branch content identities) MUST be computable so equality can be checked; a request census (attempts
  by state, dispatched count) MUST be computable so "no new network" can be checked.

### Key Entities

- **Session fingerprint**: canonical record of the session's tasks and committed versions.
- **Request census**: counts of journal attempts by state and of provider-ledger attempts.

### Non-goals

- No new runtime behaviour beyond the fingerprint and census helpers; no GUI; no real provider.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 modes pass the crash/resume scenario with identical task identifiers (100%).
- **SC-002**: 0 requests created or dispatched by reopen, recovery, switch or resume.
- **SC-003**: 0 stale overwrites: the committed song equals the person's edit in every mode.
- **SC-004**: The scenario passes on a real database file with real close and reopen, and on the in-memory store.

## Assumptions

- A "crash" is the process dropping every service without any shutdown step (the file is reopened); a process-kill
  matrix already exists (MG-339/MG-346) and is not repeated here.
- The provider profile used for the switch is an opaque profile id; no provider is constructed.
