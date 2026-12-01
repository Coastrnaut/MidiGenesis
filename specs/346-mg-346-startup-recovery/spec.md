# Feature Specification: MG-346 Startup recovery

**Feature Branch**: `worktree-agent-a4960a0418cee0193` (spec directory `346-mg-346-startup-recovery`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-346 Startup recovery: Detect dirty or interrupted sessions and offer recover/open read-only/export. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reopen same score, proposals and next task without provider contact. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 items 4-5 ("resume from committed boundary, no automatic network on reopen";
"recovery browser offers inspect, resume, restore as new workspace, export; no destructive default") and section 6 ("on
project reopen, show pending tasks, provider configuration issues and user Resume action; do not send automatically").
Builds on MG-343 (session-start stage checkpoint and drafts), MG-345 (close checkpoint = normal close; running tasks
interrupted or uncertain), MG-339/MG-341 (journal recovery, pending request decisions) and MG-359 (sessions and tasks).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: When is the scan run relative to the new session-start marker? → A: Before it: opening scans first, and only then
  writes the MG-343 stage checkpoint for the new session, so the previous session's markers are judged unchanged.
- Q: Which task is "the next task"? → A: Among unfinished sessions (active, paused or interrupted), the most recently
  created one; within it the first task in queue order that is running, interrupted, uncertain, ready or queued.
- Q: How is "without provider contact" demonstrated? → A: The scan and recover functions take no provider or transport
  at all; tests also count the requests of a stand-in sender before and after and require them to be equal.
- Q: What does the studio do when nobody answers the prompt (smoke test, no decider)? → A: Recover, which writes only
  recovery marks and never deletes anything (no destructive default).
- Q: Where does Export write? → A: To a path the person chooses; an existing file is refused (ws.recovery.exists), and
  after exporting the song is opened read-only so nothing is written until the person decides.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a crash I get my song back exactly (Priority: P1)

The studio stopped without closing normally (crash, power loss, killed process). When the musician opens the song
again, the studio says the last session did not close normally and offers Recover, Open read-only or Export. Recover
shows the same stored version, the unsaved drafts from the last checkpoint, the proposals still waiting for review and
the next task of the interrupted session - without contacting any AI provider.

**Why this priority**: This is the recovery promise of the whole durability phase.

**Independent Test**: Build a workspace with edits, drafts, a session with a running task (with and without a sent
request) and a pending proposal; stop without the close sequence; scan and recover; compare score, drafts, proposals
and next task with what existed before; count provider requests (stays zero).

**Acceptance Scenarios**:

1. **Given** a session that did not close normally, **When** the song is opened, **Then** the condition is "dirty" with
   plain reasons and the actions Recover, Open read-only, Export are offered (Recover first).
2. **Given** Recover, **When** chosen, **Then** the song shows the last stored version, the drafts of the latest
   checkpoint, the pending proposals and the next task; running tasks are now interrupted (or uncertain when a request
   may have been sent); no request was sent.
3. **Given** requests whose outcome is unknown, **When** recovery runs, **Then** they are listed for an explicit
   decision (MG-341) and nothing is resent.

---

### User Story 2 - A normal close opens silently (Priority: P1)

After a normal close the song opens without any recovery prompt. If tasks were interrupted by that close, the studio
says so and shows the next task with a Resume action, but nothing runs until the musician chooses.

**Why this priority**: Prompts after normal closes would train people to dismiss them.

**Independent Test**: Close normally (with and without interrupted tasks), reopen, check condition "clean" or
"interrupted" and that no prompt is shown for "clean".

**Acceptance Scenarios**:

1. **Given** a normal close with no tasks, **When** reopening, **Then** the condition is clean and no prompt appears.
2. **Given** a normal close that interrupted tasks, **When** reopening, **Then** the condition is interrupted, the next
   task is named and nothing is sent.

---

### User Story 3 - I can look without changing anything, or take a copy out (Priority: P2)

Open read-only shows the song exactly as stored and writes nothing (no recovery marks, no checkpoints). Export writes the
stored version to a new project file the musician chooses (never overwriting an existing file) and changes nothing in
the workspace.

**Why this priority**: Gives a safe path when the musician is unsure, and a way to take the work elsewhere.

**Independent Test**: Choose Open read-only and Export on a dirty workspace; compare the workspace bytes/records before
and after (unchanged); check the exported file equals the stored version and an existing target is refused.

**Acceptance Scenarios**:

1. **Given** Open read-only, **When** chosen, **Then** nothing is written and the song is shown read-only.
2. **Given** Export to a new file, **When** chosen, **Then** the file holds the stored version and the workspace is
   unchanged; an existing file is never overwritten.

### Edge Cases

- A workspace without any checkpoint (created before checkpoints existed): treated as clean, with a note.
- Versions stored after the last normal close (e.g. by the command-line tool): reported as dirty ("versions stored after
  the last normal close").
- A second instance holds the workspace: it opens read-only and does not scan for a writable recovery.
- Corrupt or unreadable records: the scan reports the error; no action deletes or rewrites anything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a writable song workspace MUST classify the previous session as clean, interrupted or dirty from
  durable records only: dirty when tasks were left running, when the last checkpoint is not a close checkpoint, or when
  versions were stored after the last close; interrupted when the last close was normal but tasks were interrupted;
  clean otherwise.
- **FR-002**: The scan MUST be read-only and MUST NOT need or contact any provider, transport or network.
- **FR-003**: When the condition is dirty (or requests await a decision), the studio MUST offer Recover, Open read-only
  and Export, with Recover as the default; none of them deletes anything.
- **FR-004**: Recover MUST mark dispatched requests without a result as uncertain (MG-339), apply the restart rule to
  tasks left running (MG-357), and keep the stored version, drafts, proposals and candidates unchanged; it never sends.
- **FR-005**: The scan MUST report the head (stored version), the latest checkpoint and its drafts, pending proposals,
  active/interrupted tasks, the next task (oldest unfinished task of the most recent unfinished session) and pending
  request decisions.
- **FR-006**: Open read-only MUST write nothing.
- **FR-007**: Export MUST write the stored version to a new project file and refuse an existing path.
- **FR-008**: The recovery logic MUST be in the Qt-free core; the studio only presents it.

### Non-functional Requirements

- **NFR-001**: No network access during scan, recover, read-only open or export.
- **NFR-002**: Plain-language reasons; no file paths or credentials in reasons.
- **NFR-003**: The recovery prompt reuses an accessible, keyboard-operable dialog (standard buttons with mnemonics).
- **NFR-004**: Process-level evidence only (simulated stop without the close sequence); no power-cut claim.

### Key Entities

- **Recovery scan**: condition, reasons, head, latest checkpoint (with drafts), active tasks, interrupted tasks, next
  task, pending proposals, pending request decisions, offered actions.

## Non-goals

- Restoring as a new workspace, backups and archives (MG-347+), the full recovery browser UI (later studio features).
- Automatically resuming any task or resending any request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a simulated stop, recovery shows the same stored version, drafts, pending proposals and next task as
  before the stop in 100% of tested cases.
- **SC-002**: 0 provider requests are made by scan, recover, read-only open and export.
- **SC-003**: A normal close is classified clean (or interrupted when tasks were interrupted) in 100% of tested cases; a
  stop without the close sequence is classified dirty in 100% of tested cases.
- **SC-004**: Open read-only and Export change 0 workspace records.

## Assumptions

- The MG-343 session-start stage checkpoint and the MG-345 close checkpoint are the markers; workspaces without any
  checkpoint are treated as clean.
- Export writes the existing project file format (.mgproj).
