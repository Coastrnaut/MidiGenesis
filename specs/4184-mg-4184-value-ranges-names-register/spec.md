# Feature Specification: The value-range command tries REGISTER or says that it does not

**Feature Branch**: `fix/sheet-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4184: REGISTER moved by one semitone gave the same notes somewhere in 20 of 27 songs; mgl validate --value-ranges does not try it and does not say so (value_ranges.cpp:55-79). AC-1: REGISTER is tried like the other settings, and a value that changes nothing is named [planted: left out] | AC-2: every setting the command does not try is named in its output, checked against the grammar's list | AC-3: notes do not change."

## Confirmed fault (read on ddf6e82066)

`midigenesis mgl validate PLAN --value-ranges` puts other values in place of section ENERGY and TENSION, track and IN
DENSITY and VARIATION, and engine PARAM values, compiles each, and lists the values that keep the same notes. It never tries
REGISTER, and its output does not say which settings it left out, so a person reads "no range" for REGISTER as "REGISTER
matters".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - REGISTER is tried (Priority: P1)

A person runs `midigenesis mgl validate PLAN --value-ranges` on a plan whose tracks give a REGISTER. For each such track the
command moves the whole register up and down by whole semitones and names the moves that keep every note.

**Why this priority**: the fault; research found same-note register moves in 20 of 27 songs.

**Independent Test**: a plan whose BASS has `REGISTER A1..A2`; the output has a line for `track BASS REGISTER A1..A2`
giving the moves (in semitones) that keep the same notes, when there are any.

**Acceptance Scenarios**:

1. **Given** a plan whose track register can move by one semitone without changing a note, **When** the command runs,
   **Then** its output has one line `track T REGISTER L..H moved by semitones 0: the same notes from A to B (N values tried)`
   with A < 0 or B > 0.
2. **Given** a track without REGISTER (both ends), **When** the command runs, **Then** no REGISTER line is printed for it.
3. **Given** the planted command that leaves REGISTER out, **When** the test runs, **Then** it fails.

### User Story 2 - The settings not tried are named (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any plan that compiles, **When** the command runs, **Then** its output ends with a line `not tried: ...` naming
   every setting of the grammar that the command does not try, in alphabetical order.
2. **Given** the grammar's keyword table (docs/mgl/grammar.md), **When** the test reads it, **Then** every keyword used as a
   TRACK item, a SECTION item or an IN override, and the song settings KEY, METER, PICKUP, PPQ and TEMPO, is either tried
   (DENSITY, ENERGY, PARAM, REGISTER, TENSION, VARIATION) or named in the `not tried` line, and no other word is named there.

### User Story 3 - Notes do not change (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any plan, **When** the command runs, **Then** the plan and its compiled notes are as before; the command only
   reads and prints.

### Edge Cases

- A register moved past MIDI 0 or 127 is not tried (that value does not compile and counts as "other notes").
- A track with only one end of REGISTER keeps its instrument range; it is not tried.
- More numbers than the limit (40): REGISTER counts as one number per track and is left over like the others, with the count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each track with both REGISTER ends, the command MUST try moving both ends by -6..+6 semitones (11 values
  over the range, the own value 0 included, each a whole semitone) and report the range of moves with the same notes.
- **FR-002**: The REGISTER line MUST read `track T REGISTER L..H moved by semitones 0: the same notes from A to B (N values
  tried)`.
- **FR-003**: The output MUST end with one line `not tried: ` and the settings it does not try, comma-separated, in
  alphabetical order: every keyword the grammar's table lists as a TRACK item, a SECTION item or an IN override, plus KEY,
  METER, PICKUP, PPQ and TEMPO, less the settings tried.
- **FR-004**: The plan, its notes and its exit codes MUST stay as today; the command still writes nothing.

### Key Entities

- **Setting**: a keyword of the grammar's table used as a TRACK item, a SECTION item or an IN override, or a song setting
  (KEY, METER, PICKUP, PPQ, TEMPO).

## Success Criteria *(mandatory)*

- **SC-001**: For the test plan, the REGISTER of every track with both ends is tried and the same-note moves are named; the
  planted command without REGISTER fails.
- **SC-002**: 100% of the grammar's settings are either tried or named in `not tried`, and the line names nothing else.
- **SC-003**: 0 changed notes or bytes of the test plan.

## Assumptions

- Command output only; the song sheet and the AI's prompt are not changed (the lead's limit for this batch).
- The `not tried` line is the same for every plan: it describes the command, not the plan.
- No grammar change.
