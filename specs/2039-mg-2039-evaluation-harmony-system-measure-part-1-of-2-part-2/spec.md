# Feature Specification: Duration-aware chord fit against the heard harmony (MG-2039)

**Feature Branch**: `feat/g018-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-2039 (evaluation: harmony, system: measure, part 2: chord fit). Acceptance AC-2: "Judge each note
over its whole sounding span against every chord sounding under it, as a time-weighted share. Report the share without
a pass line until research calibrates one. The frozen E29 record (onset chord, 0.5 line) is not changed; its limits
stay disclosed".

## Background

The chord fit shown per track in the adherence instrument (`chord_tone_time`) judges each note by the one chord sounding
at the moment the note starts, and counts the note's whole length on that one verdict. A note held from a C chord into
an F chord counts as fully "on the chord" if it fits C, even when it clashes for half its length. That onset rule is
the one the frozen E29 experiment used, with its 0.5 line; it stays as it is. This feature adds a second, descriptive
reading that follows the note through every chord it sounds under.

## Clarifications

### Session 2026-12-19

- Q: Which surfaces show the span share? → A: The adherence instrument (`studio adherence --plan` and `evaluate.adherence`
  with a plan), in its chord fit block; no new command, tool or metric id.
- Q: How precise is the shown share? → A: Rounded to 6 decimals like the onset share; uncovered time is an integer tick
  count.
- Q: When a song has no chord map, what do the span fields show? → A: span share null and uncovered ticks null, with the
  existing "no chord map" reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A held note is judged under every chord it sounds over (Priority: P1)

A person (or AI role) reads the adherence report of a song. For each pitched track they see, beside the existing onset
share, a span share: of the time the track's notes sound under a chord, the share where the note is a chord tone of the
chord sounding at that moment.

**Why this priority**: it is the capability the acceptance asks for.

**Independent Test**: one track with a single E held over a bar of C then a bar of F; read both shares.

**Acceptance Scenarios**:

1. **Given** a note E held two bars over C (bar 1) then F (bar 2), **When** the span share is read, **Then** it is 0.5,
   while the unchanged onset share is 1.0.
2. **Given** a note C held over C then F, **When** the span share is read, **Then** it is 1.0 (C is a tone of both).
3. **Given** a track where no note crosses a chord change and every note starts under a chord, **When** both shares are
   read, **Then** the span share equals the onset share.

---

### User Story 2 - Time with no chord is reported, not judged (Priority: P2)

Where a note sounds while no chord sounds (a gap in the chord map, or after the last chord), that time is not counted as
on or off the chord; it is reported separately as uncovered time.

**Why this priority**: otherwise gaps in the chord map would read as clashes.

**Independent Test**: a note held one bar over C and one bar with no chord.

**Acceptance Scenarios**:

1. **Given** a C held over a bar of C and a bar with no chord, **When** the span share is read, **Then** it is 1.0 and
   the uncovered time equals one bar.
2. **Given** a track whose notes never sound under a chord, **When** the span share is read, **Then** it is empty
   (null), not 0, and the uncovered time is the track's whole sounding time.

---

### User Story 3 - No pass line yet, and the old rule's limits stay visible (Priority: P3)

The span share is shown without any pass or fail line; the report says that no line exists until research calibrates
one. The onset share keeps its 0.5 line, its pass and margin, marked uncalibrated as before.

**Acceptance Scenarios**:

1. **Given** any report, **When** the chord fit block is read, **Then** it carries a span pass line that is empty and a
   text saying no pass line is set until research calibrates one.

### Edge Cases

- A song with no chord map: the span share is empty with the reason "no chord map", like the onset share.
- Overlapping chord events: at each moment the chord sounding is the one the onset rule would pick at that moment (the
  last chord, by start, that has begun and not ended), so both readings use the same harmony.
- Planned tensions (style settings) count as chord tones in both readings.
- Drum tracks and empty tracks are skipped, as for the onset share.
- Notes of zero length add nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each pitched, non-drum track with notes, the system MUST compute a span share: the sum over its notes
  of the time each note sounds while a chord sounds and the note's pitch is a chord tone of that chord, divided by the
  sum of the time its notes sound while any chord sounds.
- **FR-002**: The chord sounding at a moment and the chord-tone rule (chord pitch classes plus planned tensions) MUST be
  the same as the onset reading uses.
- **FR-003**: Time during which a note sounds with no chord sounding MUST be excluded from the share and reported as
  uncovered time (in ticks) per track.
- **FR-004**: When a track has no covered time, the span share MUST be empty (null), not 0.
- **FR-005**: The adherence instrument's chord fit block MUST show, per track, the span share and the uncovered time
  beside the unchanged onset share, onset pass and onset margin; and once for the block an empty span pass line and the
  text "no pass line until research calibrates one".
- **FR-006**: The span share MUST NOT enter the instrument's outcome or any pass/fail decision.
- **FR-008**: The span share MUST be rounded to 6 decimals and the uncovered time given as whole ticks; with no chord
  map both MUST be null and the existing "no chord map" reason kept.
- **FR-007**: The onset share, its 0.5 line, the autonomy loop that uses it (E29), the CHART, the metric registry (no
  new metric id) and the song metric values MUST NOT change.

### Key Entities

- **Span chord fit (per track)**: track, role, notes, covered ticks, chord-tone ticks, uncovered ticks, span share.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted held-note case reads 0.5 (span) against 1.0 (onset); the test `evaluation.chord_fit_span`
  checks it.
- **SC-002**: On a song with no note crossing a chord change, the span share equals the onset share for every track
  (within 1e-12).
- **SC-003**: The uncovered-time case reports exactly the planted gap length.
- **SC-004**: The existing adherence instrument, autonomy-loop and song-metric tests pass unchanged.

## Assumptions

- Research has not calibrated a span line; the report shows none (ledger acceptance).
- The share is descriptive, not a quality judgement, like the onset share.
- No metric registry id is added, so research's evidence captures are not affected.
