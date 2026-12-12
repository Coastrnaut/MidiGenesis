# Feature Specification: Plan cell edit recompiles other cells byte-identically

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3436 (research ask RP-334). AC-1: a test edits one plan cell and recompiles; the SMF
outside the edited cell is byte-identical to the unedited compile, and a planted change outside the cell fails the test."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Which bar numbers does `TRACK:BARS` use when the song has a pickup? → A: File bars, counted from 1 at tick 0 (a pickup
  is bar 1); the compiler converts plan cells, because a MIDI file does not say that its first bar is a pickup.
- Q: What belongs to the cell? → A: Only note events whose note starts inside the cell; controllers, program changes and
  meta events stay outside, so any change to them is reported.
- Q: How can a later event in the edited track be byte-identical when MIDI stores time differences? → A: The edited
  track is compared as exact event bytes with absolute ticks; every other track and the header are compared raw.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Change one cell, keep the rest of the song (Priority: P1)

A musician changes what one track plays in one section of an MGL plan and compiles again with the same seed. Everything
outside that track and section stays the same in the MIDI file, byte for byte.

**Why this priority**: a small edit that silently rewrites other bars cannot be trusted or compared.

**Independent Test**: compile a plan, change one cell, compile again, take the edited cell's notes out of both files and
compare the rest as bytes.

**Acceptance Scenarios**:

1. **Given** a plan compiled with a fixed seed, **When** one track's settings in one section change and the plan is
   compiled again, **Then** the notes of that cell differ and the bytes outside the cell are identical.
2. **Given** the same two files, **When** one note, one controller, one tempo or one track name outside the cell is
   changed in the second file, **Then** the comparison of the outside bytes reports a difference.
3. **Given** a plan with a pickup bar and a metre change, **When** one cell is edited, **Then** the cell is located on
   the same bars in the file and scenario 1 holds.

### User Story 2 - One way to name a cell (Priority: P1)

A person names the edited bars of a song file as `TRACK:BARS`. The compiler and the file comparison (MG-3437) read that
name the same way.

**Independent Test**: take a plan cell's name from the compiler and locate it in the compiled file; the ticks equal the
section's ticks in the plan.

**Acceptance Scenarios**:

1. **Given** the text `LEAD:5-8`, **When** it is read, **Then** it means track `LEAD`, bars 5 to 8, both included.
2. **Given** a malformed text, an unknown track or a track name used twice in the file, **When** it is read or located,
   **Then** it is refused with a named code.

### Edge Cases

- The file counts bars from 1 at tick 0, so a pickup bar is bar 1 of the file although MGL calls it bar 0.
- A track name may contain `:`; the last `:` separates the bars.
- A note that starts before the cell and sounds into it belongs to the outside; a note that starts in the cell belongs
  to the cell with its end, even when the end lies on the next bar line.
- Controllers, program changes and text of the edited track are never part of the cell, so a change there is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A cell of a song file MUST be named by one track name and an inclusive bar range, written `TRACK:N` or
  `TRACK:N-M`, with bars counted from 1 at the start of the file.
- **FR-002**: Bars MUST be located from the file's own time signatures (4/4 before the first one); a time signature
  starts a new bar. A bar length that is not a whole number of ticks is refused.
- **FR-003**: The compiler MUST give the file coordinates of any track and section of a plan (pickup included).
- **FR-004**: The outside of a cell MUST be comparable as bytes: every other track chunk and the header unchanged and
  byte for byte, and in the cell's track every event except the cell's notes with its exact tick and bytes.
- **FR-005**: With the same seed, editing one cell of a plan MUST leave the outside bytes of FR-004 identical.
- **FR-006**: The outside-bytes check says nothing about which notes changed inside the cell; counting changed notes is
  a separate check (MG-3437). Neither result may be reported as proof of the other.
- **FR-007**: Refusals carry one of the codes `smf.scope.syntax`, `smf.scope.unknown_track`, `smf.scope.ambiguous_track`,
  `smf.scope.metre` or, for a track or section the plan does not have, `smf.scope.unknown_cell`. Existing compile and export bytes do not change.

### Key Entities

- **Cell scope**: track name, first bar, last bar (file coordinates).

## Success Criteria *(mandatory)*

- **SC-001**: For every cell of the test plans, a one-cell edit gives identical outside bytes.
- **SC-002**: Each planted outside change (note, controller, tempo, track name, held-over note) is detected: 5 of 5.
- **SC-003**: The located ticks of every plan cell equal the plan's own section ticks, with and without a pickup and
  with a metre change.

## Assumptions

- A plan cell is one track in one section; an edit is a change to that track's `IN <section>` block.
- The compiler already draws each cell from its own random stream, so FR-005 needs a guard, not a compiler change.
- The `smf diff --target` command is MG-3437, built by another agent on the coordinates of this feature.
- Per the owner's direction of 2026-12-12 the tests are written and compiled now and run in the final test run.
