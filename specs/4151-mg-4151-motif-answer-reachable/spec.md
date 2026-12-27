# Feature Specification: Motif answer reachable, relation report readable

**Feature Branch**: `fix/part-edit-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4151 (re-check of MG-2279, G1; report `MidiGenesis-tmp/rechecks/MG-2279.md`). Acceptance: "AC-1: a command
stores a waiting candidate and prints the report with the warning [planted: no caller] | AC-2: the same from the window |
AC-3: an empty source bar or locked bars are refused with the reason". The report's fuller wording: `studio motif answer`
for a chosen track and bars, with the left-key warning for C, F, B in C major five semitones up.

Fault confirmed at fb5dd0b012 (not cured by batch P): the motif answer and its relation report are reached by tests only
(`git grep` finds no caller outside src/generators/motif_develop.cpp and tests).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What happens to notes already in the answer bars? → A: Unlocked notes of the part that start there are replaced by
  the answer (the library's placement); locked ones refuse the answer (FR-004).
- Q: Which exit codes do refusals use? → A: The ones of `studio part alternatives`: bad input and empty bars exit as
  validation (`studio.validation.motif`), locks as `ws.service.locked`; nothing is written in either case.
- Q: Is the warning a refusal? → A: No: a warning only; the proposal is still stored.

### Session 2026-12-23

- Q: Does the window offer scale-step answers as well as semitones? → A: (reader acac, requirements.md #6) no; the window offers the interval in semitones only, and scale-step answers are a command-line option.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Answer a motif from the command line (Priority: P1)

A musician asks for the answer of bars of one part, placed at a later bar, a chosen number of semitones (or scale steps)
away. The answer is stored as a proposal that waits for approval; the song does not change. The relation report is printed,
with a warning naming the notes that the move takes out of the key.

**Why this priority**: the answer exists but nobody can reach it.

**Independent Test**: a song in C major whose lead plays C4 F4 B4 in bar 1; `studio motif answer --track <lead>
--start-bar 0 --end-bar 1 --at-bar 2 --semitones 5` gives exit 0, one proposal listed by `studio proposals`, the head
unchanged, the report text with three pairs and a warning naming the pitches that left C major.

**Acceptance Scenarios**:

1. **Given** the song above, **When** the command runs with a base revision, **Then** one waiting proposal is stored, the
   main head is unchanged, `report` holds `relation: real +5`, one line per note and a `warning:` line, and `warnings`
   holds the same warning.
2. **Given** the same song, **When** `--dry-run` is given, **Then** the same report is printed and nothing is stored.

### User Story 2 - Answer a motif from the window (Priority: P2)

In the studio window, on the Compose page's Develop idea panel, the musician chooses the part (track list), the source bars,
the bar to answer at and the interval, and presses "Answer motif". The panel shows a waiting proposal (Accept / Reject) and
the relation report with the warning; the song does not change until Accept.

**Independent Test**: the same song in the window (offscreen), the panel's controls by keyboard; the proposal is pending,
the report label holds the warning, the song is unchanged; Accept adds the answer notes.

**Acceptance Scenarios**:

1. **Given** the song open in the window, **When** Answer motif is pressed, **Then** the proposal state is `pending`, the
   report names the warning and the revision is unchanged.
2. **Given** that proposal, **When** Accept is pressed, **Then** the answer notes are in bar 3 of the lead.

### User Story 3 - Refusals with the reason (Priority: P1)

**Acceptance Scenarios**:

1. **Given** source bars without notes of the chosen part, **When** the answer is asked, **Then** it is refused naming the
   bars and the part, and nothing is stored (command line and window).
2. **Given** the answer bars hold a locked note, a region lock over the part or a locked section, or the part is locked,
   **When** the answer is asked, **Then** it is refused naming the lock, and nothing is stored (command line and window).

### Edge Cases

- Answer bars overlapping the source bars: refused (the answer would replace its own source).
- A note pushed out of the part's range: the library's range refusal, or whole octaves with `--allow-octave`.
- Diatonic answers (`--steps N`) keep the key; the warning then names only chromatic notes the library names.
- Neither or both of `--semitones` and `--steps`: refused as usage.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio motif answer` MUST take a part, source bars, an answer bar and an interval (semitones or scale steps),
  store the answer as a proposal waiting for approval, and leave the song unchanged.
- **FR-002**: Its output MUST hold the relation report text (one line per note pair, `holds:` and `warning:` lines) and the
  left-key warnings in the command's warnings.
- **FR-003**: The window MUST offer the same answer on the Develop idea panel, as a pending proposal with Accept and Reject,
  showing the same report text. The window offers the interval in semitones only; scale-step answers are a command-line
  option.
- **FR-004**: Source bars without notes of the part MUST be refused naming bars and part; answer bars covered by a lock MUST
  be refused naming the lock; nothing is stored or changed.
- **FR-005**: Every new control MUST have an accessible name and be reachable by keyboard.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted song gives 1 stored proposal, 0 changes to main, 1 warning naming the pitches that left C major.
- **SC-002**: The window gives a pending proposal and the same warning text; 0 changes before Accept.
- **SC-003**: The empty-bar and locked-bar requests give 0 proposals and a reason naming the bars or the lock.

## Assumptions

- "Window" reads as the Compose page's Develop idea panel (the window's place for proposals over bars); a menu entry of
  its own is not added (lead decision, reversible).
- Bars are 0-based on the command line, the end bar not included, as `studio part alternatives`; messages show them
  1-based.
- No provider, no network; the answer library (MG-1070, MG-2279) is reused unchanged.
