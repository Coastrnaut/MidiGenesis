# Feature Specification: MG-2478 Hear each conflict on its own before merging (extends MG-385)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-385 three-way conflict contract (source R8-205; units R-IDEA-41643, R-IDEA-42209). AC-1: the conflict UI covers the options, but not isolation throughout the actual audition. AC-2: the conflict-set test is not an end-user, note-by-note audition and merge.

## What already exists on main

- The merge dialog (MG-385) lists every conflict as one row, with base, current and incoming text and the choices allowed for the row. Each conflicting note is its own row. The person chooses per row and then merges; only the person's merge writes the song.
- The studio can play two versions against each other and switch between them at the same place (A/B audition, MG-500/501/1073). The finding audition (MG-3779/3794) uses it.
- Nothing in the merge dialog can be heard.

## Smallest testable reading

- **AC-1, isolation throughout the audition**: for the chosen conflict row, the person hears only the music of that row (the one note, or the notes of the one part), never the rest of the song. This holds for the whole audition: while playing, after switching sides, and when the loop repeats.
- **AC-2, note by note**: the person goes through the note rows one at a time, hears each side, chooses, and merges. The merged song holds exactly those choices. The test drives this through the dialog, as a person would.

## Clarifications

### Session 2026-12-22

- Q: Which bars does the audition play and loop? → A: From the first bar any side's material of the row starts in, to the end of the last bar it sounds in (all sides together, so both sides loop the same bars), with no lead-in or lead-out bars.
- Q: What does "Compare with base" replace? → A: The "current" side; "incoming" stays. Choosing it again goes back to current and incoming.
- Q: Does the audition start playing by itself? → A: No. It loads paused at the first of those bars; the person plays, switches and stops with the dialog's own controls (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear one conflicting note in isolation (Priority: P1)

A musician merges an alternative line into the main line. Two notes conflict. They select the first row and choose "Hear this conflict". Only that note sounds, first as the current version has it, and then, after switching, as the incoming version has it. Nothing else in the song plays.

**Why this priority**: AC-1.

**Independent Test**: With a two-note conflict, auditioning row 1 loads exactly that one note for each side. After play, switch and one loop repeat, the material heard is still that note only.

**Acceptance Scenarios**:

1. **Given** a prepared merge with note conflicts, **When** a row is selected and "Hear this conflict" is chosen, **Then** the audition holds only that row's note, on its own part's sound: "current" on one side and "incoming" on the other.
2. **Given** that audition, **When** the person switches sides, plays and the loop repeats, **Then** every side ever loaded holds that one note and nothing else.
3. **Given** the audition, **When** the person chooses "Compare with base", **Then** the sides are "base" and "incoming", still that note only (Clarifications Q2).
4. **Given** a side where the note does not exist (it was deleted there), **When** that side is heard, **Then** that side is silent and says "(absent in <side>)". The other side still plays.
5. **Given** a row with no notes to hear (chord symbol, section, constraint or plan row), **When** "Hear this conflict" is chosen, **Then** the dialog says "This conflict has no notes to hear." and nothing is loaded.

### User Story 2 - Decide and merge note by note (Priority: P1)

The musician hears row 1 and takes incoming. They then hear row 2 and keep current, and merge. The song now holds the incoming note 1 and the current note 2. Nothing else changes compared with the MG-385 merge of those choices.

**Why this priority**: AC-2.

**Independent Test**: The dialog-driven flow (select, hear, choose, next row, hear, choose, merge) gives the same song as `resolveConflicts` with the same choices. Each audition writes nothing.

**Acceptance Scenarios**:

1. **Given** two note rows, **When** the person hears and chooses each in turn and merges, **Then** the committed song equals the MG-385 resolution of those two choices.
2. **Given** any audition, **When** it ends or the dialog closes, **Then** the song, its versions and the staged merge are unchanged, and the audition is released (nothing keeps sounding).
3. **Given** MG-385 as passed (no audition), **When** the test runs, **Then** it fails.

### Edge Cases

- A locked note row can be heard like any note row; its choices stay "keep current" only (MG-385).
- A part (track) row: the audition holds that part's notes on that side, and only those.
- Choosing another row while one is playing stops the audition. Nothing of the old row sounds once the new row is chosen.
- A note whose part does not exist on one side: that side is silent, as in scenario 4.
- Another audition in the studio (the Compare dock or the finding audition) is stopped before the merge audition loads, so only one sound source plays.
- An external MIDI output is chosen: the same isolated material goes to it, starting at the first bar of Clarifications Q1 with no loop (the external output cannot loop). Stop sends the safe reset, as in MG-1073.
- Song kinds: merging needs a song workspace, as today. A classic `.mgproj` cannot open the merge dialog, so nothing changes there.
- Edit path: auditions write nothing. The merge still writes only through the person's merge commit, which goes through the workspace service.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The merge dialog MUST offer, for the selected row, "Hear this conflict" (Alt+H), "Play / pause" (Alt+Y), "Switch sides" (Alt+W), "Stop" (Alt+O) and "Compare with base" (Alt+A), each with an accessible name. No access letter may be used twice in the dialog (its existing letters are F, S, B, T, P and M).
- **FR-002**: For a note row, each side of the audition MUST hold only that row's note on that side. For a part row, each side MUST hold only that part's notes on that side. The song's timing and the part's sound are kept.
- **FR-003**: The audition MUST load paused and loop the bars of Clarifications Q1. Isolation MUST hold for the whole audition: playing, switching sides, repeating the loop, choosing "Compare with base", and stopping.
- **FR-004**: The sides MUST be labelled in words ("current", "incoming", "base"). A side where the material is absent MUST say so in words.
- **FR-005**: Rows with no notes MUST give the message from scenario 5 and load nothing.
- **FR-006**: Auditions MUST write nothing: not the song, not its versions, not the staged merge, not the row choices.
- **FR-007**: Choosing another row, merging, or closing the dialog MUST stop and release the audition.
- **FR-008**: The note-by-note flow MUST give the same merged song as the MG-385 merge committed from the same choices without any audition.
- **FR-009**: The test MUST fail on each planted fault: no audition, MG-385 as passed (FR-001); a side that keeps the whole song (FR-002); a side that loses isolation after a switch (FR-003); an audition that changes a row choice (FR-006); an audition left sounding after the dialog closes (FR-007); and a merge that differs from the MG-385 result of the same choices (FR-008).

### Key Entities

- **Conflict audition**: the material of one conflict row on two sides (current and incoming, or base and incoming). It is made for listening only and is never stored.

## Success Criteria *(mandatory)*

- **SC-001**: For every note and part row in the fixture, every loaded side holds exactly the row's notes on that side: 0 other notes, after play, after a switch and after one loop repeat.
- **SC-002**: The flow of two note rows, heard and chosen one by one, gives a merged song byte for byte equal to the MG-385 resolution with the same choices.
- **SC-003**: The song, its version count and the staged merge are unchanged after every audition, and nothing is loaded after the dialog closes.
- **SC-004**: Each planted fault fails the test.

## Assumptions

- The studio's existing A/B audition is used. No new sound engine is added, and no provider is involved, so there is no spend. Tests use the offscreen transport with no output device.
- Stored songs replay unchanged: no stored format changes. A conflict side without a note takes the absent route (scenario 4).
- There are no metric registry rows, and nothing the CHART reads changes.
- GUI parts belong to the studio window slot. Estimate: about 3 h.
