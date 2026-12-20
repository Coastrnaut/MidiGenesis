# Feature Specification: Factory status shows a live send as sending (live)

**Feature Branch**: `feat/g-factory-followups`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3772. While `factory run` is sending, `factory status --run DIR` read from another process shows the cell
as "uncertain ... interrupted ... factory rerun --cell N" although the runner and its Claude Code child are alive. A
person who follows that advice sends the same cell twice.

## Clarifications

### Session 2026-12-20

- Q: Does a live send that hangs still raise `factory watch`'s stall alarm? → A: Yes; a sending (live) cell counts as in flight for the stall rule, which is unchanged.
- Q: What does the next action of a sending (live) cell say? → A: "the live runner is sending this cell; wait for its outcome (do not rerun)".
- Q: Which clock decides that a heartbeat is fresh for `factory status`? → A: The reader's current time, the same as the attention list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person checking a running batch sees the send is in progress (Priority: P1)

A person runs `factory status`, `factory status --attention` or `factory watch` on a run folder while its runner is
sending. The cell being sent reads "sending (live)", with no advice to rerun it, and is not listed as needing a person.

**Why this priority**: the rerun advice on a live send is a double-send risk on a paid or subscription route.

**Independent Test**: plant a run folder whose cell's latest attempt record says sending and whose run lock is held by a
live runner; read the status.

**Acceptance Scenarios**:

1. **Given** a planted run folder with a held run lock (a live runner) and a cell left sending, **When** the person runs
   `factory status`, **Then** the cell reads "sending (live)" and no line advises `factory rerun` (AC-1).
2. **Given** the same folder, **When** the person asks for the needs-a-person list, **Then** the cell is not listed.
3. **Given** the same folder with the lock released and no runner, **When** the person runs `factory status`, **Then**
   the cell reads uncertain with the rerun advice, exactly as before (AC-2).

---

### User Story 2 - A rerun of a cell on a live run is refused (Priority: P1)

A person runs `factory rerun --cell N` on a run whose runner is alive. The rerun is refused and nothing is sent (AC-3).

**Why this priority**: the refusal is the last guard against a double send.

**Independent Test**: plant a run folder with a held run lock and a sending cell; ask for a rerun of that cell through a
planted route that counts sends.

**Acceptance Scenarios**:

1. **Given** a live run, **When** `factory rerun --cell N` runs, **Then** it is refused with `factory.runner_busy` and
   the planted route counts zero sends.

### Edge Cases

- A run lock that cannot be read counts as held by a live runner (never silently freed); the cell reads sending (live).
- A run lock held on another host counts as live while its heartbeat is fresh (120 seconds), as the runner lock rule says.
- A run lock whose holder has ended or whose heartbeat is old: the cell is uncertain with the rerun advice.
- A cell whose attempt already has a recovery record keeps the recovered state, live runner or not.
- The runner's own status table, written while it runs, shows its in-flight cells as sending (live).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the run lock is held by a live runner, a cell whose latest attempt is still sending (with no recovery
  record) MUST be shown as "sending (live)" in `factory status` text, with state `sending` and class `live` in its JSON,
  and with a next action that does not advise a rerun.
- **FR-002**: With no run lock, or a lock whose runner is not alive, such a cell MUST read as before: uncertain, class
  uncertain, with the rerun advice.
- **FR-003**: The needs-a-person list MUST NOT list a sending (live) cell; `factory watch` MUST count it as in flight
  (not needing a person) for its stall alarm.
- **FR-004**: `factory status --json` MUST say whether a live runner holds the run (`runner_live` true or false).
- **FR-005**: `factory rerun --cell N` on a run whose lock is held by a live runner MUST be refused with
  `factory.runner_busy` before any send.
- **FR-006**: The runner's own decisions (which cells are open, the run's end state, the envelope) MUST NOT change.
- **FR-007**: Tests MUST use planted run folders and planted routes only; nothing is sent (AC-4).

### Key Entities

- **Run lock**: the run folder's runner.lock (holder process, host, start time, heartbeat). Live means the same rule the
  runner uses to refuse a second runner.
- **Cell state**: pending, sending (live), uncertain, replied, held, refused, failed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a live runner, 0 status lines for a sending cell advise a rerun (AC-1).
- **SC-002**: Without a live runner, the status of a sending cell is the same as before this change (AC-2).
- **SC-003**: A rerun on a live run makes 0 sends (AC-3).
- **SC-004**: No test sends anything (AC-4).

## Assumptions

- "Live" reuses the runner-lock liveness rule of MG-3669 (same host: the holder process with its start time and a fresh
  heartbeat; another host: a fresh heartbeat); no new rule is invented.
- The existing one-runner-per-folder lock already makes a rerun refuse while a runner is alive; this feature confirms
  it with a test and names it in the documentation.
- The studio's run page and interleaved runs keep their own logic; they are outside this change.
