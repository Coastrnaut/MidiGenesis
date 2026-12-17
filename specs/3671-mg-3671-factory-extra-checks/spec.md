# Feature Specification: Factory extra checks: unisons, answers, bend reset (MG-3671)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3671-mg-3671-factory-extra-checks`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (full parity with the funk and industrial harness); ledger MG-3671 AC-1 unisons.py, answers.py
and the pitch-bend reset check become product checks with named codes and recorded results; AC-2 planted fixtures. Parity
rows 123-125 (G-9).

## Background

The harness measured three things outside its judge: whether the kick and bass meet where the writer meant them to meet
(unisons.py), which phrases the writer marked as call and answer (answers.py), and whether pitch bends were reset late or
left set so that notes sounded bent (bendcheck.py; the cause of the silent fix_bends rebuild of 92 MIDIs). The factory needs
the same results as product facts and one guard, recorded with each attempt.

## Clarifications

### Session 2026-12-17

- Q: Does the bend guard apply under both judge rule sets? → A: yes; it is not a judge.py rule and has no 400 variant.
- Q: Which lanes count for unisons in the industrial dialect? → A: the harness measured funk only (KICK with BASS or SYNB);
  the same lanes are used for both dialects, so an industrial song (no SYNB, bass on BASS) is measured on KICK and BASS.
- Q: What if the written-grid build fails? → A: the unisons fact is left out; nothing holds.
- Q: Are bend examples capped? → A: at five per song, late resets and left-bent notes in file order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song with a late bend reset is held (Priority: P1)

A song whose delivered MIDI starts a note under a bend that is only reset shortly after the note began, or leaves notes
bent, is held with `factory.bend_reset`, naming the counts and the first examples.

**Why this priority**: A late reset is audible as a wrong pitch; it once caused 92 silent rebuilds.

**Independent Test**: A planted MIDI with a bend set 30 ticks before a note and reset 20 ticks after its start is held; the
same with the reset before the note passes.

**Acceptance Scenarios**:

1. **Given** a delivered MIDI with no bends, **When** checked, **Then** the guard passes with zero counts.
2. **Given** a bent note whose next bend event resets to 0 within 45 ticks after the note starts, the bend having been set
   before the note, **When** checked, **Then** it counts as a late reset and the song is held.
3. **Given** a bent note with no later reset, or the reset more than 45 ticks later and the bend set more than 60 ticks
   before the note, **When** checked, **Then** it counts as a note left bent and the song is held.
4. **Given** any other bent note (a gesture), **When** checked, **Then** it counts as bent on purpose and does not hold.

---

### User Story 2 - Intended unisons are measured (Priority: P2)

The record lists, per section, up to two places where the writer put the kick and the bass (or synth bass) on the same
written step, with the delivered offset in milliseconds and whether it is within 15 ms.

**Why this priority**: The harness wrote these facts into the song notes; they show whether the groove's meeting points
survive swing and looseness.

**Independent Test**: A planted chart with the kick and bass written on the same step and the bass pattern delayed by a
`late=` value reports that unison with an offset equal to the delay and "matched" when it is 15 ms or less.

**Acceptance Scenarios**:

1. **Given** a chart whose written kick and bass meet on a step in a section, **When** posted, **Then** that unison is
   listed with section, bar:step, lane, offset and matched, and the summary reads "matched N of M".
2. **Given** two builds with different note counts, **When** measured, **Then** notes are paired by nearest tick and the
   result says so.
3. **Given** a section with no written meeting, **When** measured, **Then** it adds no rows.

---

### User Story 3 - Call and answer phrases are listed (Priority: P3)

The record lists the phrases whose pattern names mark them as call or answer, with lane, start bar, end bar and the chart
line that placed them.

**Why this priority**: Facts for the song notes; never a hold.

**Independent Test**: A chart with patterns named `callA` and `horn_answer` placed in sections lists both with their bars;
a drum pattern named `echoKit` is not listed; a section named "Call" whose patterns have plain names adds nothing.

**Acceptance Scenarios**:

1. **Given** pattern names containing call, answer, ans at a word end, repl, resp, question, echo or reply (any case),
   **When** posted, **Then** each placement is a row.

### Edge Cases

- A chart that cannot be built produces no extra checks (the attempt is already held).
- A song without kick, bass or synth bass notes lists no unisons and "matched 0 of 0".
- The written-grid build is used only for pairing; delivered bytes never change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The chart can be expanded on the written grid (no swing, no pattern `late=`, no lane looseness) with the same
  seed; this mode is off by default and never used for delivered bytes.
- **FR-002** `factory.unisons` (fact, never holds): where the written grid puts a kick and a bass or synth bass attack on the
  same tick, that is an intended unison; per section up to two, earliest first, bass before synth bass, one per tick; the
  delivered offset is bass minus kick in milliseconds; matched when its size is at most 15 ms; rows (section, bar:step,
  lane, offset, matched) and a summary "matched N of M"; when the two builds' note counts differ, notes pair by nearest
  tick and `paired_by_nearest` is true.
- **FR-003** `factory.answers` (fact, never holds): each placement of a non-drum pattern whose name matches call, answer,
  ans (not followed by a letter), repl, resp, question, echo or reply, case-insensitive; rows (lane, start bar, end bar,
  source line). Section names alone never count.
- **FR-004** `factory.bend_reset` (guard): read from the delivered MIDI bytes, per track; counts late resets, notes left
  bent and notes bent on purpose per US1; holds when late resets plus notes left bent is above zero; names up to five
  examples (track, tick, bend in semitones, ticks set before, reset offset).
- **FR-005** The three results are recorded in the attempt's post record under `extras`, each naming the MIDI sha256 it was
  measured on; a `factory.bend_reset` hold is a hold reason like any other and can be waived only by an override event.
- **FR-006** Tests: planted pass and fail for the bend guard (late reset, left bent, on purpose, none), a unison with a
  planted delay, answers with included and excluded names. Offline, Qt-free core, no Python.

### Key Entities

- **Unison row**: section, bar:step, lane, offset ms, matched.
- **Answer row**: lane, start bar, end bar, source line.
- **Bend result**: late resets, left bent, on purpose, bends, notes, examples.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** Every planted late reset and left-bent note is held; no planted gesture or clean song is held.
- **SC-002** A planted unison delayed by a known amount reports that amount within 1 ms.
- **SC-003** Delivered MIDI bytes are identical with and without the extra checks.

## Assumptions

- Thresholds (45 ticks, 60 ticks, 15 ms, two per section) are the harness's, unchanged, at 480 ticks per quarter note.
- Bend examples use the harness unit (semitones at 4096 per semitone).
