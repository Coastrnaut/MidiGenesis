# Feature Specification: Score dynamics marks (MG-3917)

**Feature Branch**: `feat/r7-g093-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3917 (split part b of MG-2118, CAP-0501 AC-2). The score export writes dynamics and expression
text: hairpins from expression-controller swells (CC 11 and CC 7), pedal marks from sustain (CC 64, not on drum parts), and
"rit."/"accel." words for two or more successive falling/rising tempo points (first part only). The controllers drop item then
counts only the events not turned into marks. Songs without controllers or tempo runs keep their score bytes."

**Parent**: this is part b of MG-2118. The parent spec, plan and clarifications are in
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/`: User Story 2, FR-002, SC-002 and plan section "b. Score
dynamics". The parts already written there are carried over here, and the parent folder is left unchanged.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What exactly is a tempo run of "two or more successive falling tempo points"? → A: two or more successive tempo changes, each
  slower than the tempo before it; the word goes at the first of those changes. 120, 110, 100 gives "rit." at 110; 120 then 110
  (one change) gives no word.
- Q: Are hairpins written on the drum part too? → A: yes, hairpins go on every part, the drum part included; only pedal marks
  are left off the drum part.
- Q: Does a controller 7 run and a controller 11 run that overlap give one hairpin or two? → A: two, each run its own hairpin,
  each with its own start and stop mark.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Swells, pedalling and tempo runs reach the score (Priority: P1)

A person who exports a song to MusicXML for a player or an engraver gets the part's swells, pedalling and slowing or quickening of
the tempo as the usual written marks. Today the score lists those controller events as dropped and shows nothing.

**Why this priority**: it is the whole of CAP-0501 AC-2. Without it the score loses the expression the song has.

**Independent Test**: export a part that has a rising expression swell, sustain pedal presses at bar starts and a ritardando. The
score has one crescendo hairpin, a pedal start and stop for each press, and one "rit.". The `controllers` drop item names only the
events that were not written.

**Acceptance Scenarios**:

1. **Given** a rising run of controller 11 values (from 40 to 100 over two beats), **When** the song is exported to MusicXML,
   **Then** a crescendo hairpin starts where the run starts and stops where it ends.
   Hairpins are written on every part, the drum part included.
2. **Given** a falling run of controller 7 values that changes by at least 16 over at least one beat, **When** exported, **Then** a
   diminuendo hairpin spans it.
3. **Given** sustain (controller 64) pressed (value 64 or more) and released (below 64) on a melodic part, **When** exported,
   **Then** a pedal start mark is written at each press and a pedal stop mark at each release.
4. **Given** the same sustain events on a drum part, **When** exported, **Then** no pedal mark is written and the events stay in the
   `controllers` item.
5. **Given** tempo points 120 (the start), 110 and 100, **When** exported, **Then** "rit." is written once, at the change to 110,
   in the first part only. Rising points give "accel." in the same way.
6. **Given** a part whose controller events all became marks, **When** exported, **Then** it has no `controllers` drop item.
   **Given** a part where some did not (for example a pitch bend), **Then** its item reads "<n> of <m> controller events not
   written".

---

### User Story 2 - Songs without such events keep their score (Priority: P1)

A person who exports a song without controller swells, sustain or tempo runs gets the same score bytes as before this change.

**Why this priority**: stored songs and committed score pins must not move without reason.

**Independent Test**: export a song with no controllers and one tempo, and a song whose controllers are only program changes. Both
scores are byte-identical to their bytes before this change.

**Acceptance Scenarios**:

1. **Given** a song without controller events and with a single tempo, **When** exported, **Then** the score is byte-identical to
   before.
2. **Given** a song whose controller runs are all shorter than one beat or change by less than 16, **When** exported, **Then** no
   hairpin is written and the score is byte-identical to before.

### Edge Cases

- A swell that rises and then falls inside one bar: one hairpin per direction run. The shortest run written is one beat.
- A run that crosses a bar line: the hairpin starts in the first bar and stops in the later bar, each placed at its own position.
- A sustain press with no release before the end of the song: the pedal stop is written at the end of the part's last note.
- Two sustain events at the same tick: they are read in their stored order. A press directly after a release at the same tick gives
  a stop and then a start.
- A press while the pedal is already down (two values of 64 or more in a row): no second start mark; the event still counts as
  written.
- A single falling tempo change (120 then 110): metronome marks only, as today. Two successive falling changes (120, 110, 100):
  "rit." at the first change (110).
- Tempo points that fall and then rise: "rit." at the first falling point and "accel." at the first rising point.
- Controllers 11 and 7 both swell in the same part: each run gives its own hairpin.
- Controller events at or after the end of the score (after the last measure): not written as marks and still counted as not
  written in the `controllers` item.
- Several marks at one tick: stop marks come before start marks (a hairpin stop and a pedal stop before a hairpin start and a pedal
  start), so a rise then a fall reads as one hairpin ending where the next begins.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The score export MUST write a crescendo (rising) or diminuendo (falling) hairpin for each run of controller 11 or
  controller 7 values on a part that keeps one direction, changes by at least 16 in total and lasts at least one beat (one quarter
  note). The hairpin starts at the first event of the run and stops at its last event.
- **FR-002**: The score export MUST write a pedal start mark at each sustain press (controller 64, value 64 or more, while the pedal
  is up) and a pedal stop mark at each release (value below 64, while the pedal is down) on every part except the drum part. A press
  left open at the end is closed at the end of the part's last note.
- **FR-003**: The score export MUST write "rit." at the first of two or more successive tempo changes that are each slower than
  the tempo before, and "accel." at the first of two or more that are each faster, in the first part only, next to the metronome
  marks already written.
- **FR-004**: A controller event counts as written when it belongs to a run that became a hairpin, or it is a sustain event on a
  melodic part. The part's `controllers` drop item MUST read "<n> of <m> controller events not written", where m is the part's
  controller events and n the ones not written. When n is 0 the item MUST be left out. When no event was written, the text stays
  "<m> controller events not written", as today.
- **FR-005**: Every new mark MUST be placed at its own position in the measure, by the same rule as the tempo marks today (inside
  a note, with an offset from the note's start). At one tick, stop marks MUST come before start marks. The score MUST still pass the
  existing structure check and read back without errors.
- **FR-006**: A song without hairpin runs, melodic sustain events or tempo runs MUST export a score that is byte-identical to its
  score before this change. Stored songs replay unchanged, and the MIDI export does not change.

### Key Entities

- **Score dynamics mark**: a hairpin (crescendo, diminuendo, stop), a pedal mark (start, stop) or a tempo word ("rit.", "accel."),
  with its part, tick and kind.
- **Controller run**: successive controller 11 (or 7) events of one part in one direction, with its first and last tick and its
  total change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the dynamics fixture (one swell, sustain pressed at two bar starts, a ritardando of three points), the score holds
  exactly 1 crescendo, 2 pedal starts, 2 pedal stops and 1 "rit.". The `controllers` item is left out, or counts only the events of
  the fixture that are not hairpin runs or sustain.
- **SC-002**: The fixture's score passes the structure check, and the read-back reports no error.
- **SC-003**: A song without controllers or tempo runs exports a score whose bytes equal those before the change (100%), and the
  score SHA pins in the existing fidelity check stay unchanged.
- **SC-004**: The planted fault `marks-missing` (the fixture's score with the hairpins removed) is refused by the test.

## Assumptions

- The thresholds (change of at least 16, at least one beat) come from the parent's clarification of 2026-12-21 and are not tuned
  here.
- A run is broken by a value equal to the one before it, or by a change of direction. Equal values at the end of a run are not
  part of it.
- The drum part is the part the score export already writes as a percussion part (a drum role).
- MG-3918 (controller round trip) and MG-3919 are separate parts of MG-2118 and are not in this scope; this part changes only the
  score.
- The marks change only the score text. The export report keeps its other items as they are.
