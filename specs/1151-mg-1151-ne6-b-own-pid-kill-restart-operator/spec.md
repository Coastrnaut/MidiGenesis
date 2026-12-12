# Feature Specification: NE6' b, own-PID kill and restart keeping the hold, operator log without Q

**Feature Branch**: `round8/specs` (spec folder `specs/1151-mg-1151-ne6-b-own-pid-kill-restart-operator`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1151 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "NE6'", slices
N3 and N4; research table row B4; priority P1; batch S2). Scope as drafted: "N3 own PID tracking, kill and restart keep
the hold (no release, no resend); N4 operator log without Q values." Acceptance as drafted: `ne6.kill_restart_hold`:
killed child keeps its reservation, restart resumes the same cell without a send; log scan finds 0 Q fields.
Predecessor: MG-1150 (NE6' a: sealed order, fresh workspace, block reservation through the MG-1079 journal API).
Research inputs (research/paper, input files, not ledger edges): design v6.9
(`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md`) §11 (Q sealed until the last end record;
operators and the custodian see stop classes only), §12 m14 (operator sees pooled cost and status only; no Q field in
any operator input, logged), §13 (journal lock on process death: stale lock taken over only after replay; held requests
stay held at w_ue); RP-202 fixture review rows 3 (crashes) and 7 (killed child); F0 receipt row 7 (pair reservation
survives crashes). Project lesson (CLAUDE.md, 2026-12-07): processes are stopped only by their own recorded PIDs, never
by command-line matching. Steer §9: NE6' stays blocked for any send until B2 closes; this feature is zero-send only.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: After a restart, may a cell that has a held (uncertain) request keep sending later requests? → A: No (the
  conservative choice under the no-resend and no-retry rules). A cell with a held request resumes only to close as
  "stopped: held request" with no further send; a cell killed with nothing held (before dispatch or after settlement)
  continues from its last checkpoint.
- Q: What exactly does the operator-output scan look for, and where? → A: A pinned list file of Q field names (Q1..Q11,
  the composite Q and the per-arm Q count fields), matched as whole names in JSON keys and in `name=value` or
  `name: value` text, over every file in the run's operator folder and the captured console output.
- Lead decision 2026-12-10 (reversible): the quiet window the test checks first is the one machine-wide convention
  (shared with MG-1145, MG-1150 and MG-1152): the marker file `.claude/worktrees/build-tokens/quiet-window` in the main
  checkout; protected roots are listed in that file or the sibling `protected-roots.txt` (enforced by the MG-1150
  driver). `MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS` are test overrides only.
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table. Driver: 0 run ended normally, 7 refused
  to stop, start or resume (`ne6.halt.unknown_children`, `ne6.lock_held`), 5 study-level halt on a failed journal
  replay (`ne6.halt.journal_replay`). Operator scan: 0 no hits, 5 hits found, 2 usage, 7 a missing or unreadable
  input (refused). 1 is only an internal error. This replaces the earlier driver exits 3 and 4 and the scan's rc 1 and rc 2.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who must be able to stop and restart the pair driver safely during a run, the ST/RT
money reviewers, who need proof that a kill never frees or resends money, and the study custodian, who must keep Q
sealed from operators.

### User Story 1 - The driver stops only its own child processes (Priority: P1)

The driver records the process id (and start time) of every child it launches in the cell log and in a run-owned PID
file. Stopping a cell or the run stops only those recorded processes; nothing is found or killed by name or command
line.

**Why this priority**: N3; the 2026-12-07 cross-slot kill lesson; a stop that hits another lane's process could cut a
paid request in flight.

**Independent Test**: with a decoy process of the same program name started outside the driver, a driver stop ends only
the driver's recorded children; the decoy keeps running.

**Acceptance Scenarios**:

1. **Given** a running cell, **Then** its child's PID and start time are in the cell log and the run's PID file.
2. **Given** a decoy process with the same name, **When** the driver stops the run, **Then** the decoy is untouched and
   every recorded child is gone.
3. **Given** a recorded PID that now belongs to a different process (start time differs), **Then** the driver does not
   stop it and logs "PID reused".

---

### User Story 2 - A kill or crash keeps the hold; a restart never resends (Priority: P1)

If a child is killed or the driver crashes mid-request, the reservation and any dispatched, unsettled request stay held
in the MG-1079 journal at their worst case; nothing is released. On restart, the driver takes over the journal lock only
after confirming the recorded holder is dead and replaying the journal, then resumes the same cell (same cell id, same
order position) without resending any held request.

**Why this priority**: N3; F0 row 7 and RP-202 rows 3 and 7; design v6.9 §13 lock on process death.

**Independent Test**: `ne6.kill_restart_hold`: on the mock adapter (transport spy 0 sends), kill the child at each of
the four crash points (before reserve, after reserve, after dispatch, after settlement) and kill the driver while it
holds the journal lock; after each restart the journal hold is unchanged, the same cell resumes, and no request is sent
again.

**Acceptance Scenarios**:

1. **Given** a child killed after dispatch and before settlement, **When** the driver restarts, **Then** the request
   stays held at its worst case, the block reservation is not released, and the request is not resent.
2. **Given** the driver killed while holding the journal lock, **Then** the next driver treats the lock as stale only
   after logging that the recorded PID is not alive, replays the journal, and only then checks or dispatches.
3. **Given** a journal that cannot be replayed consistently, **Then** the driver halts with no send (study-level halt).
4. **Given** any restart, **Then** the resumed cell has the same cell id and order position as before the kill.

---

### User Story 3 - The operator log never shows Q values (Priority: P1)

Everything the operator sees (console output, operator log, status file) carries pooled cost and status and stop
classes only: no Q field, no Q value and no per-arm Q count. A log scan proves it.

**Why this priority**: N4; design v6.9 §11 (Q sealed until the last end record) and §12 m14.

**Independent Test**: after a mock run that writes Q fields into the sealed records, a scan of every operator-facing
output finds 0 Q fields; a planted operator line with a Q field makes the scan fail.

**Acceptance Scenarios**:

1. **Given** a mock run, **When** the operator outputs are scanned for the field names of the Q list (Q1..Q11 and the
   composite Q and the per-arm Q count fields), **Then** 0 hits are found.
2. **Given** a planted operator line carrying a Q value, **Then** the scan fails naming the file and line.
3. **Given** the operator status, **Then** it shows pooled cost, block and cell progress and stop classes only.

### Edge Cases

- A kill during workspace creation (before any reservation): no journal change; the cell restarts in a new empty
  workspace (MG-1150 rules).
- Two restarts in a row: the second replays the same journal and changes nothing.
- A restart while the recorded lock holder is still alive: the new driver refuses to start (no send, lock untouched).
- The PID file is missing or unreadable on restart: the driver refuses to stop anything and halts with "unknown
  children", with no send.
- A quiet window is active: driver runs and tests do not start; the frozen bin-root, freeze worktree, reserve-build
  binaries and MidiGenesis-out run folders are never read or written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The driver MUST record the PID and start time of every child it launches in the cell log and the run's
  PID file before the child does any work.
- **FR-002**: The driver MUST stop only processes whose PID and start time match its own records; it MUST NOT find or
  stop processes by name or command line, and MUST log and skip a reused PID.
- **FR-003**: A killed child or crashed driver MUST leave every reservation and every dispatched, unsettled request
  held in the MG-1079 journal at its worst case (the request's w_ue); nothing is released by a kill. A hold is
  released only through the MG-1079 journal API, by settlement of the request or by the end of its block.
- **FR-004**: On restart the driver MUST confirm and log that the recorded lock holder is dead (its recorded PID is not
  alive, or is alive with a different start time), replay the journal from its last flushed entry, and only then check,
  dispatch or start a block; an inconsistent replay MUST halt with no send (study-level halt). When the recorded holder
  is still alive, the new driver MUST refuse to start with no send and leave the lock alone.
- **FR-005**: A restart MUST resume the same cell (same cell id and order position) and MUST NOT resend any held or
  uncertain request; a cell with a held request MUST close as "stopped: held request" with no further send, and a cell
  with nothing held MUST continue from its last checkpoint.
- **FR-006**: Operator-facing outputs (console, operator log, status file) MUST NOT contain any Q field, Q value or
  per-arm Q count; they MUST show pooled cost, progress and stop classes only.
- **FR-007**: A scan of every file in the run's operator folder and the captured console output, for the whole field
  names in a pinned Q field list (Q1..Q11, composite Q, per-arm Q counts) as JSON keys or `name=value` / `name: value`
  text, MUST be part of `ne6.kill_restart_hold` and MUST
  fail on a planted Q line, naming the file and line. The list file's sha256 is pinned in the test, so a changed list
  fails until the pin is updated in the same change.
- **FR-008**: All tests MUST use the mock adapter and the transport spy (0 sends), read no key file, and MUST NOT start
  during a quiet window or touch the frozen bin-root, freeze worktree, reserve-build binaries or MidiGenesis-out run
  folders.
- **FR-009**: A child whose start cannot be confirmed (a read error or an incomplete start record) MUST count as a failed
  start with an unknown reason, be ended and be reaped; it MUST NOT count as started.
  Known limit: a child whose exec fails and that cannot write any part of its start record ends with exit code 126 and
  without a record, so it counts as started and the run reports exit code 126.

### Key Entities

- **Run PID file**: the run's list of its own children (PID, start time, cell id, role, start time stamp); it holds
  no Q value, key, credential or per-arm fact.
- **Hold**: a reservation or a dispatched, unsettled request kept at its worst case in the journal.
- **Operator output**: console, operator log and status file shown to the operator.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At each of the 4 crash points and the lock-holder kill (5 of 5), the journal hold is unchanged after
  restart and 0 requests are resent.
- **SC-002**: The decoy process survives the driver stop in 100% of runs; a reused PID is never stopped.
- **SC-003**: The operator-output scan finds 0 Q fields on the mock run and fails on the planted Q line.
- **SC-004**: Every restart resumes the same cell id and order position.
- **SC-005**: MG-1150 and MG-1079 tests pass unchanged.

## Assumptions

- The journal, its lock, replay and the four crash points come from MG-1079; sealed order, workspaces and block
  reservation from MG-1150; child launching and bounds from MG-1027; the mock adapter and spy from MG-1127.
- The Q field names come from the study design (Q1..Q11 and the composite Q); the list is a pinned input of the scan.
- A resumed cell with a held request ends as stopped (Clarifications); the cell-level stop accounting follows the study
  design and MG-1134's records.
