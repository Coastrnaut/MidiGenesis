# Feature Specification: v4 edit gates match onsets by lane and count notes in the parent's sections

**Feature Branch**: `feat/mg-3716-3718-v4-gates`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3716. Fix the MG-3715 edit gates found by Music's v4 pilot (2026-12-18, 0 of 6
titles passed on gate false positives): onset_shift pairs notes by lane and onset, so a re-pitched note at an unchanged
onset is not a moved onset; the note-count guard applies the plus-or-minus 15 percent band per lane and section with
slack 0 meaning no extra allowance; the section map is taken from the parent so adding or removing notes cannot shift it.
AC-1: a re-pitched note with unchanged onset passes onset_shift even when the same pitch sits 1-2 steps away in the
parent. AC-2: adding or removing notes within 15 percent of a lane-section count passes note_count; beyond 15 percent
fails. AC-3: the section map of the child is the parent's. Test analysis.fault_gate_matching."

## Background

MG-3715 added `midigenesis target check V1 V4 --rules R --genre G` and its parent-relative edit gates. In Music's v4
pilot (logs in `MidiGenesis-tmp/funk/music-work/v4-pilot/log/<id>/`, read only) every title stayed open because two
gates refused ordinary edits:

- **onset_shift**: notes left over after the exact match were paired by pitch. When a melody line was re-pitched in
  place (114 c02: Bb4 Ab4 became Ab4 Gb4; 169 c04), the parent's Ab4 paired with the child's Ab4 one step earlier and
  read as a moved note.
- **note_count**: any added or removed note failed (084 c02 and c06, 166 c02 and c03). The first-version chart builder
  humanizes attacks and velocities from one seeded random stream, so one added or removed note moves every later attack
  by a few ticks. Attacks written on a section's first beat then sound 1-3 ticks before the bar line in one version and
  after it in the other, so a one-note cymbal or hi-hat lane-section went from 1 to 0 and from 0 to 1, far beyond 15
  percent. The same jitter, with velocities changed, also made the old tolerated-move step (which required equal pitch,
  length and velocity) fail, so removed notes paired with same-pitch notes a beat away and read as shifts.

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Should the 15 percent band be rounded up to a whole note, so a lane-section of 1-6 notes may always change by one? → A: No; the band is applied literally (change greater than 0.15 times the parent count plus slack fails), as the ledger acceptance states; the pilot failures came from jitter and matching, not from the band.
- Q: How far before a section's bar line may an attack sound and still count in that section? → A: Up to half the onset tolerance (a sixty-fourth note in the locked files); a sixteenth-note pickup stays in the previous section.
- Q: Should the onset pairing ignore duration and velocity changes as well as pitch? → A: Yes; position is the onset only, so a humanizer velocity change or a lengthened note at the same onset is not a move (velocity_only is judged separately and is unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A re-pitched note is not a moved note (Priority: P1)

Music re-pitches notes of a melody line in place (a fall, a hook answer) and runs the target check. The onset_shift
gate passes because every note still starts where it started in the parent, even when the parent has the same pitch a
step or two away.

**Why this priority**: two of the six pilot titles lost their edits to this false positive alone.

**Independent Test**: a parent chart and a child with the talk call's Bb4 Ab4 re-pitched to Ab4 Gb4 at the same
onsets; the edit gates report onset_shift pass.

**Acceptance Scenarios**:

1. **Given** a parent whose lane plays Bb4 then Ab4, **When** the child plays Ab4 then Gb4 at the same onsets, **Then**
   onset_shift passes (AC-1).
2. **Given** a parent note, **When** the child moves it by an eighth with nothing else at its old onset, **Then**
   onset_shift still fails and names the lane, bar, pitch and both onsets.
3. **Given** a child whose builder moved every later attack by a few ticks (within the onset tolerance) after an edit
   elsewhere, **When** the gates run, **Then** onset_shift passes.

---

### User Story 2 - Adding or removing a few notes passes the note-count guard (Priority: P1)

Music adds a passing note per bar to a bass line, or drops a cluttering comp note, and the note-count guard compares
each lane's count in each of the parent's sections with the band: within 15 percent of the parent's count passes,
beyond it fails.

**Why this priority**: four pilot steps were reverted because any addition or removal failed.

**Independent Test**: a parent chart and a child with one added bass note per bar in section A (28 to 32 notes); the
note-count guard passes even though the builder moved section B's crash across its bar line. A child with two of seven
bass notes per bar removed in section A (28 to 20) fails on that lane-section only.

**Acceptance Scenarios**:

1. **Given** a lane-section of 16 notes and slack 0, **When** the child removes 2 or adds 2, **Then** note_count passes;
   **When** it removes 3, **Then** note_count fails (AC-2).
2. **Given** an attack written on a section's first beat, **When** it sounds up to half the onset tolerance before the
   bar line, **Then** it counts in that section in both songs.
3. **Given** an attack a sixteenth before a section's bar line, **When** it is counted, **Then** it belongs to the
   previous section.

---

### User Story 3 - The parent's section map decides (Priority: P1)

The guard counts both songs against the parent's section map, in the parent's ticks; whatever sections the child's
own file declares are ignored.

**Why this priority**: an edit must never move the boundaries the counts are taken against.

**Independent Test**: a child that declares a different section map but has the parent's notes passes; the same
removal is judged against the parent's sections when the parent's map changes.

**Acceptance Scenarios**:

1. **Given** a child declaring sections that differ from the parent's, **When** its notes equal the parent's, **Then**
   note_count passes (AC-3).
2. **Given** the same child notes, **When** the parent's sections are 2 and 6 bars instead of 4 and 4, **Then** the
   counts are taken in the 2- and 6-bar sections.

### Edge Cases

- A lane-section with no notes in the parent allows no added note (15 percent of 0 is 0, slack 0).
- A note before the first section or after the last is not counted (as before).
- Several child notes within the tolerance of one parent note: the same pitch is paired first, then the nearest onset,
  then the nearest pitch; the rest are additions.
- A chord with one note removed and the others jittered: the removed note is an unpaired parent note, not a shift.
- The graded score and the song-level reasons (range, parse, gate terms reported for one song) do not change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The onset_shift gate MUST pair the notes of each lane that are not exact matches by onset: a parent note
  and a child note whose onsets differ by at most the onset tolerance are the same position, whatever their pitch,
  length or velocity. Pairing takes the same pitch first, then any pitch; among candidates the nearer onset and then the
  nearer pitch win.
- **FR-002**: After FR-001, an unpaired parent note and the nearest unpaired child note of the same pitch within one bar
  (one bar = the parent's bar length at the parent note's onset; the pair further apart than the tolerance) MUST still be reported as a shift with lane, bar, pitch, from and to; every
  other unpaired note is an addition or removal, which only the note-count guard judges.
- **FR-003**: The note-count guard MUST fail a lane-section exactly when the absolute change of its note count is
  greater than the rules file's share (0.15 in the locked files) times the parent's count plus the slack; slack 0 adds
  nothing.
- **FR-004**: Both songs MUST be counted against the parent's sections, with the section boundaries in the parent's
  ticks; the child's own section map is not read.
- **FR-005**: A note whose onset is at most half the onset tolerance before a section's first tick MUST count in that
  section (a humanized attack nudged across the bar line); any earlier note counts in the section it sounds in.
- **FR-006**: The velocity_only gate, the other gate reasons, the graded score, the reports' shape and the rules
  file format MUST be unchanged.
- **FR-007**: The change MUST stay in the Qt-free core.

### Key Entities

- **Lane-section**: one lane (track name) inside one of the parent's sections; the unit of the note-count band.
- **Onset tolerance**: the rules file's `onset_tolerance_quarters` (a thirty-second note in the locked files), in the
  parent's ticks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The fixture pair reproducing pilot 114 c02 (re-pitch next to the same pitch) gives onset_shift pass; the
  old matching gave fail.
- **SC-002**: The fixture pair reproducing pilot 084 c02 (one added bass note per bar, a crash crossing its bar line)
  gives note_count and onset_shift pass; the old guard gave fail.
- **SC-003**: Removing 29 percent of a lane-section fails note_count on that lane-section only; a planted eighth-note
  move still fails onset_shift.
- **SC-004**: Rescoring the 165 v1 parents with the locked RnB rules gives the same CHART and graded values as before.
- **SC-005**: Re-running the pilot's gate cases (the c*.json V1/V4 pairs) shows no note_count or onset_shift failure
  caused by humanizer jitter or in-place re-pitching.
- **SC-006**: SC-004 and SC-005 are evidenced outside the repository, in `MidiGenesis-tmp/chart2/lock-fix-<sha>/`
  (the copied binary with sha256 sums, the v1 rescoring comparison and the pilot gate re-run), and summarized in the
  agent report; SC-001..SC-003 by CTest `analysis.fault_gate_matching`.

## Assumptions

- The child is an edit of the parent written at the same resolution (ticks per quarter), as every chart export is.
- Half the onset tolerance (a sixty-fourth note in the locked files) is wider than the builder's humanizer jitter
  (observed up to about 5 ticks at 480 per quarter) and narrower than any written pickup on the sixteenth grid.
- "Slack 0 means no extra allowance" (ledger scope) is read literally: the band is 15 percent of the parent's count, so a
  one-note lane-section cannot change; the pilot failures came from the jitter and the matching, not from the band.
