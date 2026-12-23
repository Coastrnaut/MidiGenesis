# Feature Specification: MG-2501 Piano roll edits are announced to the screen reader (extends MG-431)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-431 (source R8-228, unit CX015-0106). AC-1: announce a piano roll edit to the screen reader on the piano roll screen [test-addition]; test backlog.r8_228.ac01; a planted run with the MG-431 behaviour reverted must fail.

## Clarifications

### Session 2026-12-22

- Q: Which piano rolls announce? → A: Every layered roll with a roll editor: the studio window's roll and the extra roll window; the old single-track roll is out of scope.
- Q: Which undo and redo are announced? → A: The passage and track undo started from the roll (Ctrl+Alt+Z); window-level undo and redo keep today's behaviour.
- Q: What does a refusal announcement say? → A: The same refusal text the roll already shows in its status line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A committed roll edit is spoken (Priority: P1)

A screen-reader user edits notes in the layered piano roll with the keyboard (nudge, move, resize, velocity, paste, create, delete). After each committed step, the screen reader hears what changed, in the same words as the undo entry (for example "Move: 3 in track 1 Lead"), without focus moving.

**Why this priority**: The roll is one custom-drawn surface; without an announcement a blind user cannot tell whether an edit happened.

**Independent Test**: In the MG-431 gate song, with an accessibility client active, nudge one note with the keyboard: one polite announcement with the edit's description is raised on the roll; focus stays on the roll.

**Acceptance Scenarios**:

1. **Given** an accessibility client is active, **When** a keyboard edit commits, **Then** one polite announcement with the edit description is raised on the roll, and keyboard focus does not move.
2. **Given** an edit is refused (locked track, locked note, scope changed), **When** the refusal is shown, **Then** it is also announced, assertively, with the refusal reason.
3. **Given** two identical edits in a row (nudge, nudge), **When** both commit, **Then** both are announced (a repeat is not dropped).
4. **Given** no accessibility client is active, **When** an edit commits, **Then** no announcement event is raised (status text only), as today for other alerts.
5. **Given** a mouse drag edit, **When** it commits, **Then** it is announced the same way.

### Edge Cases

- A passage or track undo from the roll (Ctrl+Alt+Z): announced with its status text; a refusal (no active track) is announced too.
- A gesture that changes nothing (zero-distance drag): no edit, no announcement.
- An edit committed in a song workspace and in a classic .mgproj song: both announce; the announcement is not a lock and changes no song bytes.
- Rapid key repeat: each committed step is announced; the screen reader may queue them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every committed edit in a layered piano roll (the studio window's roll and the extra roll window; keyboard or pointer; note edits, expression edits such as velocity, and edits made while every track is briefly editable) MUST raise one polite announcement whose text is the edit's undo label, when an accessibility client is active.
- **FR-002**: Every refused roll edit MUST raise one assertive announcement with the refusal text the roll shows in its status line, for every refusal source: a track or note lock, a changed scope, an unconfirmed multi-track scope, a changed active track, and editing not connected.
- **FR-003**: Roll announcements MUST NOT be dropped as repeats, MUST NOT move focus, and MUST also appear as status text.
- **FR-004**: The passage and track undo started from the roll (Ctrl+Alt+Z) MUST be announced with the text it shows today (the result, or the reason nothing was undone). The roll has no redo of its own; window-level undo and redo keep today's behaviour.
- **FR-005**: The announcement MUST NOT change the song, its revision or its undo history; both song kinds (song workspace and classic .mgproj) are covered.
- **FR-006**: A planted build that does not announce (MG-431 behaviour as passed) MUST fail backlog.r8_228.ac01.
- **FR-007**: No provider calls in tests.

## Success Criteria *(mandatory)*

- **SC-001**: In the gate song, 5 of 5 keyboard edit kinds (nudge, resize, velocity, paste, delete) each raise exactly one announcement with the edit's undo label.
- **SC-002**: 1 of 1 refused edit on the locked track raises one assertive announcement; 0 announcements without an accessibility client.
- **SC-003**: Song bytes and revision are identical with and without the announcement path.

## Assumptions

- "Announce" uses the studio's existing accessible-alert route (status text plus an announcement for assistive technology), with a new alert kind for roll edits.
- The undo label already describes the edit in words; no new wording is invented.
- Song kinds: edits reach StudioDocument::apply in both kinds (a song workspace commits a revision; a classic .mgproj song uses the undo stack only). This feature adds no lock or guard; note that hand edits in a classic .mgproj skip region locks until MG-3928, unchanged here.
- No metric registry rows and nothing the CHART reads.
- GUI part, studio window slot. About 1.5 h; no split.
