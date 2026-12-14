# Feature Specification: Extension and Regenerate selection write only their selection

**Feature Branch**: `feat/mg-3575-3579-protect-writes`

**Created**: 2026-12-13

**Status**: Draft

**Input**: Codex steer d40c4f92a, STEER.md "Combined decision for PM and engineering", section 1, and the path table at STEER.md:1206-1211. Owner, 23:30 EST: AI-written notes are authoritative; engines work on copies and make proposals; only an approved, scoped change reaches the active take; direct human editing stays available.

## The two paths today

Read from the code at integ/build-1000 1ca4de95a.

| Command | What it does today | This feature |
|---|---|---|
| Generate into selected track (extension) | deletes every unlocked note that starts in the selection, then writes the extension's notes, straight into the song | adds the extension's notes beside the existing ones on a copy; a proposal, nothing written until accepted |
| Regenerate selection (Ctrl+R) | rounds the selection out to whole bars and regenerates those bars of the active track, straight into the song | regenerates on a copy; only changes that start inside the selected ticks are kept; a proposal, nothing written until accepted |

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (BUILD-1000 run, no owner questions).

- Q: Does the extension still replace the old notes in the selection? → A: No. Its notes are added beside them. A new note that would overlap a kept note of the same pitch is shortened or left out by the existing collision rule (at least 30 ticks kept). A person who wants the old notes gone deletes them by hand, which stays available.
- Q: Ctrl+R needs whole bars to run the engine. What is written? → A: The engine reads and writes the whole bars on a copy. From that copy only notes that start inside the exact selection are kept, clipped to the selection end; everything else is as before. The proposal shows both ranges: the selection (what may change) and the bars the engine read.
- Q: What if a result still changes something outside the selection? → A: It is refused with `regen.outside_scope` and the location, and nothing is proposed.
- Q: How does the person accept or discard? → A: Two buttons that appear in the status bar while a proposal waits: "Accept proposal" and "Discard proposal" (buttons, not menu commands, so the shared command catalogues need no new rows; the lead may promote them later). A new proposal replaces a pending one (the old one is discarded).
- Q: What if the song changed after the proposal was made? → A: Accept refuses with `selection.stale` ("the song changed after this proposal was made; nothing was changed. Make a new proposal."), and the proposal is dropped.
- Q: What does undo after an accept restore? → A: Exactly the song the proposal was made on; accept is one undo step.
- Q: Locks? → A: Locked tracks are refused before anything is made (`ui.locked`), as today. Locked notes, region locks and locked sections are kept by the scope check; accept rechecks them through the song's approval path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Regenerate part of a bar without touching the rest (Priority: P1)

A musician selects beats 3-4 of bar 5 on the lead track and presses Ctrl+R.

**Why this priority**: today the whole of bar 5 is rewritten, beyond what the person chose.

**Independent Test**: a song with notes on every beat; select half a bar; make the proposal; compare the proposal with the song.

**Acceptance Scenarios**:

1. **Given** a selection of half a bar, **When** the person presses Ctrl+R, **Then** the song is unchanged and a proposal is shown that names the selected range and the bars the engine read.
2. **Given** that proposal, **When** it is accepted, **Then** only notes that start inside the selection differ from before, every new note ends by the selection end, and it is one undo step.
3. **Given** that proposal, **When** it is discarded, **Then** the song is exactly as before.

### User Story 2 - An extension adds, it does not erase (Priority: P1)

A musician runs an enabled extension into a selected range that already has notes.

**Why this priority**: today every unlocked note in the range is deleted without a word.

**Independent Test**: a range with existing notes; run the extension; accept.

**Acceptance Scenarios**:

1. **Given** existing notes in the selection, **When** the extension runs, **Then** the song is unchanged and a proposal waits.
2. **Given** that proposal, **When** it is accepted, **Then** every note that was in the song is still there unchanged and the extension's notes are added inside the selection.
3. **Given** an extension note that starts outside the selection, **When** the proposal is made, **Then** that note is left out.

### User Story 3 - A stale proposal is refused (Priority: P1)

**Why this priority**: accepting a proposal made on an older song would undo the person's later edit.

**Independent Test**: make a proposal, edit one note by hand, accept.

**Acceptance Scenarios**:

1. **Given** a pending proposal, **When** the person edits the song and then accepts, **Then** the accept is refused with `selection.stale`, the hand edit stays and the proposal is dropped.

### Edge Cases

- Empty selection or no active track: refused as today (`ui.no_selection`, `ui.no_track`).
- The extension returns no notes inside the selection: refused (`extension.empty`).
- A selection that starts on a bar line and ends on a bar line: the proposal is the same as a whole-bar regeneration.
- A note that starts before the selection and sounds into it is kept unchanged.
- Locked notes inside the selection stay; new notes never sound inside a locked range.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Regenerate selection MUST NOT change the song; it MUST make a proposal on a copy.
- **FR-002**: In that proposal only notes of the active track with an onset in the selected ticks [start, end) MAY differ from the song; new notes MUST end by the selection end.
- **FR-003**: The proposal MUST name the track, the selected range (bar.beat.tick, bar and beat counted from 1), the bar range the engine read, and how many notes it adds, removes and left out because of locks.
- **FR-004**: Generate with extension MUST NOT change the song; it MUST make a proposal on a copy that keeps every existing note and adds the extension's notes that start in the selection, clipped to its end and passed through the collision rule.
- **FR-005**: Any proposed change outside the selection, or of protected material, MUST be refused with `regen.outside_scope` or `regen.lock_violation`, and nothing proposed.
- **FR-006**: Accepting MUST write the proposal as one step through the song's approval path with the base it was made on; a changed song MUST be refused with `selection.stale` and the song left unchanged. Undo after an accept MUST restore exactly the song the proposal was made on.
- **FR-007**: Discarding MUST leave the song unchanged; a new proposal MUST replace a pending one.
- **FR-008**: Direct note editing by the person MUST be unchanged.
- **FR-009**: The helpers that build the proposals MUST be free of the user-interface library, so the command line and tests can use them.

### Key Entities

- **Selection proposal**: the song copy with the change, the base it was made on, the selected range, the bar range read and the counts of notes added and removed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the written tests, a proposal changes no note that starts outside the selection.
- **SC-002**: In 100% of the written tests, making or discarding a proposal leaves the song identical to before.
- **SC-003**: Every accept on a changed song is refused, and the song is unchanged.
- **SC-004**: An extension run keeps 100% of the notes that were in the song.

## Assumptions

- Tests are written and compiled, not run, until the 1,000-feature test run (BUILD-1000 rules).
- The existing studio test that expected Ctrl+R and the extension to write at once is changed to accept the proposal first.
- Notes from chart imports marked as AI-written (MG-3573, another lane) are protected through the same scope check once that marking lands; this feature adds no second marking.
