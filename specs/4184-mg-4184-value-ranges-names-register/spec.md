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

## Clarifications

### Session 2026-12-22

- Q: Which register moves are tried: the even steps the other settings use, or every semitone? → A: Every whole semitone
  from -6 to +6 (13 values, 0 being the plan's own REGISTER). The even steps over -6..6 would skip -3 and +3, so a range
  "from -4 to 4" would claim moves that were never compiled.
- Q: What counts as one REGISTER move? → A: Both ends move together by the same number of semitones (the span stays); a
  move that puts an end below MIDI 0 or above 127 is not compiled and counts as "other notes", so the range stops there.
- Q: Does a track's REGISTER count against the limit of 40 numbers? → A: Yes, as one number, listed after that track's
  DENSITY, VARIATION and PARAM numbers and before its IN overrides; numbers beyond the limit are counted as today.
- Q: Which words does the `not tried` line hold? → A: A fixed list that describes the command: every keyword the grammar's
  keyword table (docs/mgl/grammar.md) marks as a TRACK item, a SECTION item or an IN override, plus KEY, METER, PICKUP, PPQ
  and TEMPO, less DENSITY, ENERGY, PARAM, REGISTER, TENSION and VARIATION; the test derives the expected list from the
  table, so a keyword added to the grammar later fails the test until it is tried or named.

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
2. **Given** a track without REGISTER, **When** the command runs, **Then** no REGISTER line is printed for it.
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

- A register moved past MIDI 0 or 127 is not compiled; it counts as "other notes", so the range stops before it.
- A plan that does not compile: nothing is tried, the command prints its error as today and no `not tried` line.
- REGISTER inside an IN override: the grammar has none (REGISTER is a TRACK item only), so there is nothing more to try.
- A track without REGISTER keeps its instrument's range; it has no REGISTER line (the grammar gives REGISTER only with both
  ends).
- More numbers than the limit (40): REGISTER counts as one number per track, after the track's other numbers and before its
  IN overrides, and is left over like the others, with the count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each track with a REGISTER, the command MUST try moving both ends together by every whole semitone from
  -6 to +6 (13 values, the own value 0 included) and report the range of moves around 0 with the same notes; a move that
  puts an end outside MIDI 0..127 is not compiled and ends the range.
- **FR-002**: The REGISTER line MUST read `track T REGISTER L..H moved by semitones 0: the same notes from A to B (N values
  tried)`, where L..H is the plan's own REGISTER and A..B the moves in semitones (A <= 0 <= B) that keep the same notes; it is
  printed only when A < B, so a move that changes nothing is named by it.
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
- **SC-003**: 0 changed bytes of the test plan file and of its compiled MIDI file between before and after the command runs.

## Assumptions

- Command output only; the song sheet and the AI's prompt are not changed (the lead's limit for this batch).
- The `not tried` line is the same for every plan: it describes the command, not the plan.
- "The same notes" is the comparison the command already uses for the other settings: every track's notes, compiled with
  the same seed.
- No grammar change.
