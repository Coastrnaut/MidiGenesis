# Feature Specification: Motif identity - hook answer, rhythmic variation and phrase ending

**Feature Branch**: `round8/mg-1059-1071-regen` (group G16; spec folder
`specs/1070-mg-1070-motif-identity-hook-answer-rhythmic`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1070 (Round 8, handle F16-a, group G16, wave 3). Plan entry "MG-1070 — F16-a" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F16 ("explicit source events and permitted
relation, transpose/rhythm/answer/augmentation/sequence where useful and supported. Preserve source and scope, range
and phrase constraints; actual event relationship not labels. No new DSL or Musical DNA visualization") and §6
R8F16-AC01 (literal hook), AC02 (rhythmic variation), AC03 (phrase ending). Scope text: "motif identity: literal hook
answer, rhythmic variation, phrase ending; `figureFromNotes`". Files: a new motif-development unit and the MG-223 motif
transform library (F16 is its single writer). Predecessors MG-1054 (finding record and location format, used for the
landing finding) and MG-1059 (scope, protected notes and the proposal/acceptance path through which developed material
is written into the song).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: In a diatonic answer, which scale degree does a chromatic source note follow? → A: The scale degree below it (the
  rule the MGL theme development already uses), keeping its chromatic offset; the pair is reported `chromatic_source`.
- Q: What does dotted pairing do with an odd note or an unequal pair? → A: Only adjacent notes of equal duration
  starting a pair are changed (3:1 of their sum); an unpaired last note or an unequal pair is kept as is; when no pair
  qualifies the relation is refused with `motif.invalid` ("no equal pair").
- Q: How are the notes of a new phrase ending chosen? → A: Deterministically and without a seed: the final N beats keep
  the source rhythm, and their pitches step by scale steps from the last retained note towards the landing degree, the
  last note being the landing degree nearest to the note before it; with an `open` landing the source pitches of the
  final beats are moved by one scale step (a varied but unlanded ending).
- Q: What is the span of a figure taken from notes? → A: The selected tick range's length, not the last note's end, so
  trailing rests count and duration-plus-rest sums are exact.
- Q: How does developed material reach the song? → A: As an MG-1059 proposal whose result is the song with the
  developed notes in the target range and whose declared scope is that target tick range on the target track; the
  same lock and outside-scope post-check and the compare-and-commit acceptance apply. The target range need not be
  whole bars.

## User Scenarios & Testing *(mandatory)*

The users are a person who has a hook and wants an answer phrase, a rhythmic variant or a different ending that is
recognisably the same idea, and the AI roles that call the same operations.

### User Story 1 - A transposed answer that keeps the hook's intervals and rhythm (Priority: P1)

A four-bar hook in bars 1-4 is locked. The person asks for an answer a fourth higher in the unlocked bars 5-8
(R8F16-AC01).

**Why this priority**: answering a hook is the most common motif development and the clearest test that development is
measured on actual notes.

**Independent Test**: a hand-written table of note pairs (source note, answer note) with expected onset offset,
duration and pitch; compare with the result; check the hook is exact.

**Acceptance Scenarios**:

1. **Given** the locked hook and a real (chromatic) answer +5 semitones placed at bar 5, **When** the answer is created,
   **Then** every answer note equals its source note shifted by exactly 4 bars in time and +5 semitones in pitch, with
   equal duration and velocity, and every hook note is unchanged.
2. **Given** a diatonic answer (+3 scale steps in C major), **When** it is created, **Then** each answer note is the
   source note's scale degree +3, the interval relationship is reported per note pair, and a source note outside the
   scale is reported as `chromatic_source` and follows the scale degree below it, keeping its chromatic offset.
3. **Given** an answer that would put a note outside the track's range (negative), **When** it is created without an
   octave permission, **Then** it is refused with `motif.range` naming the first note; **When** the person allows the
   octave alternative, **Then** the whole answer is moved by one octave towards the range and the report says so.

---

### User Story 2 - A rhythmic variation that keeps the contour and the length (Priority: P1)

A phrase with a fixed contour on a known tick grid is varied in rhythm (R8F16-AC02).

**Independent Test**: a worked tick table (expected onset and duration per note, the duration sum) for each permitted
rhythm relation.

**Acceptance Scenarios**:

1. **Given** a one-bar phrase (480 PPQ, 4/4: four notes of 480 ticks), **When** a rhythmic variation with a permitted
   relation (displacement, dotted pairing, augmentation/diminution by a ratio inside the span, or rotation) is
   applied, **Then** the pitch sequence (contour) is unchanged, the total of note durations plus rests equals the span
   (1920 ticks), and every onset and duration equals the worked table.
2. **Given** protected notes in the phrase (note-locked), **When** a time transform would change them, **Then** it is
   refused with `motif.locked` and the phrase is unchanged.
3. **Given** a variation whose notes would overrun the span or get a duration that is not positive or is below the 30-tick figure minimum (negative), **When** it is
   applied, **Then** it is refused with `motif.overrun` or `motif.invalid` and nothing is written.

---

### User Story 3 - A new phrase ending whose landing is judged from the notes (Priority: P2)

A repeated two-bar motif gets an alternate final two beats, requested to land on the tonic (R8F16-AC03).

**Independent Test**: paired boundary records (the retained first portion, the new final two beats, the landing note)
and the landing finding.

**Acceptance Scenarios**:

1. **Given** the repeated motif and a request "alternate ending, land on degree 1", **When** the variation is generated,
   **Then** every note starting before the final two beats is identical to the source, the notes in the final two
   beats are new, and a landing finding with status `met` names the last note (location in the MG-1054 format).
2. **Given** a planted wrong ending (the last note on degree 2 when degree 1 was requested, negative), **When** the
   landing is evaluated, **Then** the finding is hard with status `violated`, actual "degree 2" from the notes.
3. **Given** an ending request marked as intentionally ambiguous (landing "open"), **When** it is evaluated, **Then** the
   finding is advisory and never `violated`.

### Edge Cases

- A source with overlapping notes (chords) or several voices: only the selected voice's notes (highest note per onset
  unless the person selects a track and pitch range) form the figure; the selection is reported.
- A source with rests: rests keep their length in every relation.
- An answer whose target bars hold locked notes or lie partly outside the song: refused by the MG-1059 scope rules
  (`regen.locked`, `regen.bad_region`), nothing written.
- A source of one note: transposition works; rhythm relations that need two notes are refused with `motif.invalid`.
- Key changes inside the source: degrees are taken in the key sounding at each note's onset.
- Notes shorter than the 30-tick figure minimum: a transform that would create them is refused (`motif.invalid`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (figure from notes)**: The system MUST build a motif figure from actual song notes: a selected track and tick
  range (and optional pitch range), giving each note's onset relative to the range start, duration, velocity, lock
  state, pitch and scale degree in the sounding key, plus the span (the selected range's length, so trailing rests count). The figure keeps exact pitches so real
  transposition never rounds through scale degrees.
- **FR-002 (answer)**: A literal answer MUST copy the figure to a target position with either a real offset in semitones
  or a diatonic offset in scale steps, keeping onsets (shifted by the target offset), durations and velocities. A note
  leaving the track range MUST refuse with `motif.range`, unless the octave alternative was allowed, in which case the
  whole answer moves by whole octaves towards the range and the report states the octave shift.
- **FR-003 (rhythmic variation)**: The permitted rhythm relations MUST be: displacement (cyclic within the span), dotted
  pairing (each pair of equal adjacent notes becomes 3:1 of their sum; unpaired or unequal notes are kept; no
  qualifying pair refuses with `motif.invalid`), rational augmentation/diminution (the MG-223 ratios, only
  when the result fits the span), and rotation of durations. Each MUST keep the pitch sequence (each source note keeps its pitch;
  in onset order the sequence is unchanged, except displacement, where it is the same sequence rotated cyclically) and
  the span; a result
  with a note past the span refuses with `motif.overrun`; a non-positive or below-minimum duration with
  `motif.invalid`; a change to a locked note with `motif.locked`.
- **FR-004 (phrase ending)**: An ending variation MUST keep every note that starts before the final N beats (default 2)
  and rewrite only the final N beats deterministically: the source rhythm is kept and pitches step by scale steps from
  the last retained note towards the landing degree (the last note is the landing degree nearest the note before it);
  with an `open` landing the final beats' source pitches move by one scale step; the landing MUST be evaluated from the notes as an MG-1054 finding (code `motif.landing`): hard `met` or
  `violated` when a degree was requested, advisory when the request is `open`.
- **FR-005 (relationship report)**: Every development MUST return a relation report built from the actual notes: per
  note pair the source and result onset, duration and pitch, the measured interval and time offset, and whether the
  declared relation holds. A label alone never counts as the relation holding.
- **FR-006 (writing into the song)**: Developed material MUST be written only through the MG-1059 scope and proposal
  path as a proposal whose declared scope is the target tick range on the target track (not necessarily whole
  bars): the target range is the scope, the source and every protected note stay exact, and acceptance uses
  compare-and-commit.
- **FR-007 (existing transforms unchanged)**: The twelve MG-223 transforms and their catalog strategies MUST give
  byte-identical results on their existing tests and catalog fixtures.
- **FR-008 (offline core)**: All of it MUST run in the Qt-free core, deterministic, with no provider, network or file
  access.

### Key Entities

- **Source selection**: track, tick range, optional pitch range.
- **Figure (from notes)**: notes with relative onset, duration, velocity, lock, exact pitch and degree; span.
- **Relation**: real answer (semitones), diatonic answer (steps), rhythm relation (kind and parameter), ending (beats,
  landing degree or open).
- **Relation report**: per-note pairs and a holds/does-not-hold verdict per pair, plus the landing finding when present.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the AC01 fixture, 100% of answer note pairs match the hand table (offset, duration, pitch) and 100% of
  hook notes are unchanged; the out-of-range case is refused in 1 of 1, and the octave alternative is reported.
- **SC-002**: For each permitted rhythm relation, 100% of onsets and durations match the worked tick table, the pitch
  sequence is unchanged and the duration-plus-rest sum equals the span; the overrun and negative-duration cases are
  refused in 2 of 2.
- **SC-003**: In the ending fixture, 100% of notes before the final two beats are unchanged; the requested landing is
  `met`, the planted wrong ending is `violated` and the open ending is advisory (3 of 3 as expected).
- **SC-004**: 100% of the existing MG-223 motif transform tests and catalog fixtures give the same results.

### Evidence

- `core.motif_develop_standalone` output (`motif_develop_check: OK`, one line per hand table compared) and the rerun
  MG-223 tests (`unit.motif_transforms`, catalog fixtures), saved by the implement step as
  `evidence/motif-develop-ctest.log` in this feature folder; the hand tables live in
  `tests/core_standalone/motif_develop/`.

## Assumptions

- Diatonic steps use the song's key at each note's onset; the default answer relation is real (exact semitones).
- "Range" is the track's role instrument range from the existing instrument table.
- Sequence and inversion are not added in this feature; the master plan allows "where useful and supported".
- Audition, imported motifs, the MGL fold diagnostic and the `relation` field of the melody tool are MG-1071.
