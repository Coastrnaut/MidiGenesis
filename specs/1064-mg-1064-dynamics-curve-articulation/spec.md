# Feature Specification: Dynamics curve and articulation

**Feature Branch**: `round8/mg-1063-1067-rhythm` (group G15; spec folder
`specs/1064-mg-1064-dynamics-curve-articulation`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1064 (Round 8, handle F18-b slice 2, group G15, wave 3). Plan entry "MG-1064 — F18-b (slice 2)" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §R8F18 ("reuse existing
expression/humanize ... deterministic accents/durations/velocity") and §6 "F18 acceptance references" (R8F18-AC03
dynamics, AC04 articulation). Predecessor MG-1063 (same files: rhythm_guide.*). Start: PRE for code; the pop
listening part (WIN, owner session) is not evaluated here.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default; recorded as lead-reviewable decisions in the commit.

- Q: Do the operations edit the song in place or return a new one? → A: Copy-on-success: each returns a new
  composition and a report; on refusal the caller's composition is untouched (the existing transactional rule).
- Q: For legato in a track with chords, what is "the next onset"? → A: The next distinct start tick strictly after the
  note's start in the same track; notes of one chord share that next onset.
- Q: Are zero-velocity notes outside the target tracks refused? → A: No; only target tracks are checked, because only
  they are rewritten. The refusal names the first such note (track, id, tick) and the count.
- Q: Does the curve change articulation marks or durations? → A: No; it changes velocities only.
- Q: Is the oracle a product function or a test helper? → A: A product function in the analysis layer
  (`articulation oracle`) so later features (MG-1066/1067) can run it; it is written without calling the transforms.

## User Scenarios & Testing *(mandatory)*

The users are a person shaping a phrase (crescendo into a chorus, staccato stabs on repeated chords) who has locked
the lead, and the later loop-to-song composer (MG-1066) that applies section dynamics. Independent music QA checks the
actual event diff.

### User Story 1 - Velocity curve over editable accompaniment, locked lead exact (Priority: P1)

A person applies a crescendo across four bars to the chords and bass while the lead stays exactly as it is.

**Why this priority**: R8F18-AC03; dynamics are the cheapest audible expression and must never touch locked material.

**Independent Test**: a hand composition (lead locked, chords and bass editable), a curve from 0.6 to 1.4 over 4 bars;
compare the event diff: lead byte-identical, every edited velocity in 1..127, the per-bar mean velocity of the edited
tracks rises bar by bar.

**Acceptance Scenarios**:

1. **Given** a locked lead and editable chords/bass with velocity 80 everywhere, **When** a linear curve 0.6 -> 1.4 is
   applied over bars 1-4 to the chords and bass, **Then** the lead notes are unchanged, each edited velocity equals
   clamp(round(80 x factor(start)), 1, 127) for the factor at the note start, and the per-bar mean of the edited
   tracks strictly increases (R8F18-AC03).
2. **Given** the lead track is named as a target, **When** the curve is applied, **Then** it is refused
   (`dynamics.locked_track`) and nothing changes.
3. **Given** an editable track holding a note with velocity 0 (a note-on that MIDI would read as a note-off),
   **When** the curve is applied, **Then** it is refused (`dynamics.zero_velocity`) naming the track and note id, and
   nothing changes (R8F18-AC03 negative).
4. **Given** a curve whose factor would push a velocity above 127 or below 1, **When** applied, **Then** the result is
   clamped to 1..127 and the number of clamped notes is reported.

---

### User Story 2 - Staccato and legato on repeated pitches with a documented overlap policy (Priority: P1)

A person turns repeated chord stabs staccato, or ties a repeated-note bass line legato, without hanging notes.

**Why this priority**: R8F18-AC04.

**Independent Test**: a repeated-pitch fixture (four quarter-note C2s, then a two-pitch line); apply staccato 0.5 and
legato with overlap 0 and 20; run an independent oracle over before/after.

**Acceptance Scenarios**:

1. **Given** four C2 quarter notes (480 ticks each, 480 PPQ), **When** staccato ratio 0.5 is applied, **Then** each
   lasts 240 ticks, starts are unchanged, articulation is marked staccato, and the oracle reports no violation.
2. **Given** the same notes shortened to 200 ticks, **When** legato is applied with overlap 20, **Then** each note
   ends exactly at the next same-pitch onset (overlap is never allowed between equal pitches), the last note ends at
   the span end or its next onset, and the oracle reports no violation (R8F18-AC04).
3. **Given** a line C2 then E2 then C2 with gaps, **When** legato with overlap 20 is applied, **Then** C2 overlaps the
   next E2 by 20 ticks, E2 overlaps the next C2 by 20 ticks, and no C2 overlaps the following C2.
4. **Given** planted outputs (one same-pitch overlap, one moved start, one note extended past the span end, one zero
   duration), **When** the oracle runs, **Then** it reports `articulation.hanging_note`,
   `articulation.boundary_drift` (twice) and `articulation.nonpositive_duration` (R8F18-AC04 negative).
5. **Given** a locked target track, a ratio outside (0, 1] or an overlap outside 0..60 ticks, **When** articulation is
   applied, **Then** it is refused (`articulation.locked_track`, `articulation.bad_ratio`, `articulation.bad_overlap`).

### Edge Cases

- Locked notes inside an editable track: unchanged by both operations; counted in the report.
- A curve with one breakpoint: a constant factor. Notes outside the curve span: unchanged.
- Notes before the span that end inside it, and notes after it: unchanged by articulation (only notes starting in the
  span are edited).
- Legato with no later onset in the span: the note ends at the span end (never beyond it).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST apply a velocity curve, given as breakpoints (tick, factor) sorted by strictly increasing
  tick with factors in 0.25..2.0, linearly interpolated between breakpoints and held constant before the first and
  after the last, to every unlocked note of the named target tracks that starts in the half-open span
  [first breakpoint, span end).
- **FR-002**: New velocity = clamp(round(old x factor(start)), 1, 127); the report counts edited, clamped and locked
  (skipped) notes.
- **FR-003**: The curve MUST refuse: no breakpoint, unsorted or duplicate ticks, a factor outside 0.25..2.0, a span
  end not after the first breakpoint (`dynamics.bad_curve`); a target track that is locked or missing
  (`dynamics.locked_track`, `dynamics.bad_track`); any note with velocity 0 in a target track (`dynamics.zero_velocity`).
  A refusal changes nothing (copy-on-success: the operation returns a new composition).
- **FR-004**: Tracks not named as targets, the tempo map, the meter and all note starts, pitches and durations MUST be
  unchanged by the curve.
- **FR-005**: The system MUST apply articulation to the notes of one target track starting in [spanStart, spanEnd):
  staccato with ratio r in (0, 1]: duration = max(1, round(duration x r)); legato with overlap o in 0..60 ticks:
  duration = (next onset of the track: the next distinct start tick strictly after the note's start) - start + o, cut so that the note ends at or before
  the next onset of the same pitch and at or before spanEnd; the articulation mark is set to staccato or legato.
- **FR-006**: Articulation MUST never change a start or a pitch, and never touch locked notes, notes outside the span or
  other tracks. Refusals change nothing: a missing track (`articulation.bad_track`), a locked track
  (`articulation.locked_track`), spanEnd not after spanStart or spanStart < 0 (`articulation.bad_span`), a staccato
  ratio outside (0, 1] (`articulation.bad_ratio`), a legato overlap outside 0..60 ticks (`articulation.bad_overlap`).
- **FR-007**: An independent oracle MUST compare before/after notes of a track over a span and report
  `articulation.hanging_note` (two notes of the same pitch overlapping in the after state), `articulation.boundary_drift`
  (a start or pitch changed, a note outside the span changed, or an in-span note ending after spanEnd that did not
  before) and `articulation.nonpositive_duration`; it does not call the transform code.

### Key Entities

- **Velocity curve**: breakpoints (tick, factor), span end, target tracks.
- **Articulation request**: kind (staccato, legato), ratio, overlap, track, span.
- **Oracle report**: list of violations (code, note id, tick).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the crescendo fixture the lead is byte-identical, 100% of edited velocities equal the hand values, and
  the per-bar mean rises in all 3 bar transitions (evidence: `core.dynamics_articulation` ctest log).
- **SC-002**: The zero-velocity fixture and the locked-lead request are refused with 0 notes changed.
- **SC-003**: All articulation fixtures pass the oracle with 0 violations, and all 4 planted faults are each reported
  with the expected code (evidence: `core.dynamics_articulation`).

## Assumptions

- Factor range 0.25..2.0 and overlap 0..60 ticks are documented defaults (about an eighth of a beat at 480 PPQ).
- Listening to the pop slice (POP-06) is an owner-session task; this feature makes no audible-quality claim.
- No provider, network or holdout input; Qt-free core.
