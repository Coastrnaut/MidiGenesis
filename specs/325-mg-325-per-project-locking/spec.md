# Feature Specification: MG-325 Per-project locking

**Feature Branch**: `worktree-agent-a96623e3bc1ab1894` (spec directory `325-mg-325-per-project-locking`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-325 Per-project locking: Prevent simultaneous incompatible writers from two app instances. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Second opener read-only or explicit safe handoff; stale locks safely diagnosed. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 "Commit path": a project lock admits one writer instance; a second instance opens
read-only. Builds on MG-323 (read-only store) and MG-324 (single writer within one instance).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Should a second instance ever force-take a lock held by a live process? → A: No. Only the read-only open and an
  explicit takeover that succeeds when the lock is free; there is no force option (a forced takeover would create two
  writers).
- Q: How is "stale" decided? → A: Solely by the operating-system lock: if it can be acquired, no live holder exists;
  the description's "held" state then means the previous session crashed. Process-number liveness checks are not
  used (process numbers are reused).
- Q: Does the lock description identify the machine or user? → A: No: process number, application name, app
  version, UTC start time, random session token and state only.
- Q: What happens if the operating system has not yet released a killed holder's lock? → A: The open is read-only
  with the holder described; the caller may retry or request takeover; tests retry for up to 5 seconds.
- Q: Does the database need a separate guard beyond the lock? → A: No new guard; the read-only store (MG-323) refuses
  writes and SQLite's own locking still protects the file if a non-MidiGenesis tool writes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A second window cannot fight the first (Priority: P1)

The musician double-clicks the same song while it is already open in another MidiGenesis window. The second window
opens it read-only and says which other session holds it (process number, app version, when it started). Every
attempt to change the song in the second window is refused clearly; nothing in the first window's work is touched.

**Why this priority**: Two writers on one song would produce conflicting histories outside the compare-and-commit path.

**Independent Test**: Start a helper process that holds the workspace; open it from the test process: read-only,
holder described, edits refused, reads work.

**Acceptance Scenarios**:

1. **Given** a workspace held by another running instance, **When** it is opened, **Then** it opens read-only and
   reports the holder's process number, app version and start time.
2. **Given** that read-only workspace, **When** a change is attempted, **Then** it is refused as read-only and the
   holder's data is unchanged.

---

### User Story 2 - Explicit handoff when the first window closes (Priority: P1)

When the first window closes the song, the second window can take over writing on the musician's request, without
reopening the app. If the first window is still open, the takeover is refused.

**Acceptance Scenarios**:

1. **Given** a read-only window and a holder that still runs, **When** takeover is requested, **Then** it is refused
   and the window stays read-only.
2. **Given** the holder has closed the song cleanly, **When** takeover is requested, **Then** the window becomes the
   writer and changes are accepted; the diagnosis says the previous session closed normally.

---

### User Story 3 - A crashed session never leaves the song locked forever (Priority: P1)

If the app holding the song crashes, opening the song afterwards succeeds as writer. The leftover description of the
crashed session is reported ("previous session ended without closing: process N, started T") so the musician knows
recovery may be needed. A lock held by a live session is never taken away or deleted.

**Acceptance Scenarios**:

1. **Given** the holder process was killed, **When** the workspace is opened, **Then** it opens as writer and reports
   that the previous session ended without closing, naming its process number and start time.
2. **Given** a live holder, **When** any other instance opens the workspace, **Then** the holder keeps its lock.

### Edge Cases

- The lock description is unreadable or corrupt: acquisition still depends only on the operating-system lock; the
  diagnosis says the previous description was unreadable.
- Two opens inside the same process: the second is treated like another holder (read-only).
- The operating system may release a killed process's lock after a short delay: callers may retry; the diagnosis
  never claims a live holder that is gone, and never steals a live one.
- The workspace directory does not exist or is not writable: typed error.
- The lock file never contains host names, user names or file-system paths.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each workspace directory MUST have one project lock held by at most one app instance (writer); the lock
  MUST be an operating-system lock that ends automatically when the holding process ends.
- **FR-002**: Opening a workspace whose lock is held elsewhere MUST open it read-only with a diagnosis naming the
  holder (process number, application, app version, start time, session token).
- **FR-003**: The lock MUST record a description of the holder for diagnosis only; the description never decides
  ownership.
- **FR-004**: A clean close MUST mark the description as released and release the lock.
- **FR-005**: Acquiring a lock whose description still says "held" (no live holder) MUST succeed and report that the
  previous session ended without closing.
- **FR-006**: An explicit handoff (`tryUpgrade`) MUST turn a read-only open into a writer only when the lock is free;
  otherwise it reports the current holder and stays read-only.
- **FR-007**: No operation may delete or overwrite a lock description while a live holder owns the lock.
- **FR-008**: The description MUST NOT contain host names, user names or paths.
- **FR-009**: Behaviour MUST be demonstrated with two real processes, including a killed holder.

### Non-Goals

- Network shares and cloud-sync folders (ADR R3-0001: local filesystem only; warnings are a later feature).
- Automatic takeover without a user request; crash recovery of unsaved drafts (later recovery features).
- Studio wording, banners and keyboard access for the read-only notice (studio features from MG-327 on); this
  feature supplies the diagnosis data and message only.

### Key Entities

- **Project lock**: operating-system lock on `workspace.lock` inside the workspace directory.
- **Holder description**: schema, process number, application, app version, start time, session token, state
  (held or released).
- **Lock diagnosis**: acquired or held-by-other, holder or previous holder, previous-session-crashed flag, message.
- **Opened workspace**: lock (when writer), store (writer or read-only), diagnosis.

## Success Criteria *(mandatory)*

- **SC-001**: In two-process tests the second opener is read-only 100% of the time while the first holds the lock.
- **SC-002**: After a killed holder, the next open becomes writer within 5 seconds and reports the crashed session.
- **SC-003**: 0 edits accepted from a read-only open; 0 lock descriptions overwritten while their holder is alive.

## Assumptions

- Windows x64 only (constitution I); the lock uses Win32 byte-range locking.
- Workspace directory layout: `<dir>/workspace.sqlite` and `<dir>/workspace.lock` (the `.mgworkspace` naming is a
  later compatibility ADR).
