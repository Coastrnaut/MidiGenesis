# Feature Specification: Composer session status matches the real save outcome (MG-1590)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1590 (CAP-0215, AC-1): "Every status message matches the real outcome, so a failed save never
shows saved." Test `backlog.cap_0215.ac01_status_text_matches_outcome` (fail: a failed save shows saved). Scope: the
composer session of the studio (role orchestration): the person approves or rejects a change of a restored session,
cancels a session, or a run ends; each of these saves the session record in the song. Today a failed save of a restored
session's record says nothing, and the cancel status is written after the save, hiding the save's failure.

## Clarifications

### Session 2026-12-18

- Q: Should a decision that could not be saved be undone? → A: No. The decision stays in the open session as made; the status says it is not saved and that it is lost when the song is reopened unless a later save succeeds (retry from the save status). Undoing would hide the person's action (default; reversible).
- Q: Is the exact wording of the saved case fixed? → A: Yes: "The decision is saved in the song." for decisions, and the not-saved note "(session not saved: <code>)" kept for run and cancel statuses, so tests and screen readers can rely on the words.
- Q: Does this cover the approval inbox and role settings panels? → A: No; both already compose their status after a checked save. Only the composer session is in scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A decision that could not be saved says so (Priority: P1)

The musician reopens a song, rejects (or approves) a staged change of the restored composer session, but the song file
cannot be written at that moment (another program holds it). The status line says the decision was made but not saved,
names the reason code, and says what to do; it never says the decision is saved.

**Why this priority**: it is the ledger row: a status must never claim a save that failed.

**Independent Test**: offscreen studio test on a real song folder: restore a session with a staged change, hold the
song file's write lock from a second connection, reject the change; read the status line.

**Acceptance Scenarios**:

1. **Given** a restored session with a staged change and a song file that cannot be written, **When** the musician
   rejects the change, **Then** the status says "Rejected <id>, but the decision could not be saved (<code>)" with what to
   do, and does not say "saved".
2. **Given** the same with a writable song, **When** the musician rejects the change, **Then** the status says
   "Rejected <id>. The decision is saved in the song."
3. **Given** a restored session and a write that fails, **When** the musician approves a change, **Then** the status
   says the composition was updated and that the session record could not be saved (<code>).

### User Story 2 - Cancel and finish statuses keep the save outcome (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a session that is not running and a song that cannot be written, **When** the musician cancels, **Then**
   the status says the session is cancelled and that the session record could not be saved (<code>).
2. **Given** a run that ends while the song cannot be written, **When** the status is shown, **Then** it ends with the
   not-saved note (as today).

### Edge Cases

- A legacy .mgproj or a read-only song: nothing durable is written, and no status claims a save (as today).
- The session belongs to another branch than the active one: nothing is written for it; no "saved" claim is made.
- The save succeeds after a retry: the next status reflects the then-current outcome only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every save of the composer session record (live or restored) MUST report its failure in the session
  status with the failure code; a failed save MUST never be reported as saved.
- **FR-002**: The status after approving or rejecting a change of a restored session MUST be composed after the save and
  state in words whether the decision is saved in the song ("The decision is saved in the song.") or could not be saved
  (with the code, that it is lost when the song is reopened unless a later save succeeds, and the advice to retry the save
  from the save status).
- **FR-003**: The status after cancelling a session that is not running MUST be composed after the save and keep the
  not-saved note when the save failed.
- **FR-004**: Statuses that did not save anything durable (legacy, read-only, another branch) MUST not claim a save.
- **FR-005**: No other behaviour changes: decisions, candidates and the session record keep their content and order.

### Key Entities

- **Session record save outcome**: saved, or not saved with a failure code; "nothing to save" for legacy/read-only.

## Success Criteria *(mandatory)*

- **SC-001**: In the failure test, 0 status texts after a failed save claim a save ("saved in the song" or "is saved"),
  and each names the failure code (FR-001) (test `backlog.cap_0215.ac01_status_text_matches_outcome`).
- **SC-002**: In the success case the status states the decision is saved (1 of 1).

## Assumptions

- The failure is produced with a real lock on the song file (as the studio disk fault test does); no test seam is added.
- Statuses of other studio panels are out of scope (carried rows MG-1698/MG-1700 are a separate studio-window group).
