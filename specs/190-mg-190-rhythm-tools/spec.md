# Feature Specification: MG-190 Rhythm tools

**Feature Branch**: `worktree-agent-aff244ded4e2b1d4b` (spec directory `190-mg-190-rhythm-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-190 Rhythm tools: Expose drum, groove, accent, polyrhythm and fill operations. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Meter and duration preserved. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: Read-only (`catalog.read`): `rhythm.drums`, `rhythm.groove`,
  `rhythm.accent`, `rhythm.polyrhythm`, `rhythm.fill`. Candidate write (`candidate.write`, `score.read`): `rhythm.apply`
  (MGL `adjust_track {engine}` + `regenerate_phrase {seed}`, strategies restricted to those serving drums or percussion in the live
  catalog).
- Q: How is the passage defined and how is "meter and duration preserved" shown? → A: Passage = ticks [start of `start_bar`,
  start of `start_bar + bars`) at PPQ 480 in the stated meter (`start_bar` 1-based, `bars` 1..64; meter n/d with n 1..32, d a power
  of two). Every result returns `passage` {`meter`, `start_tick`, `end_tick`, `bars`, `ticks_per_bar`} and `preservation`
  {`meter_unchanged`, `span_ticks`, `notes_in`, `notes_out`, `dropped`, `shortened`, `added`, `max_onset_shift`, `bar_changes`};
  `end_tick - start_tick == bars × ticks_per_bar` always. Generator output starting outside the passage is dropped and output
  running past its end shortened (counted); tests recompute the window independently from the request.
- Q: What do groove and accent change? → A: `rhythm.groove` takes `notes` 1..1024 (inside the passage, else `mcp.rhythm.span`)
  and exactly one of `template` (groove template names of the live library) or `feel` (seeded feel transformations, ids of the
  live catalog with prefix `gv_`), `amount` 0..1. Templates keep note count, pitch and bar (may shorten a note at its bar line,
  counted); feels keep input pitch and duration, keep notes in the passage, may move a note across a bar line (counted in
  `bar_changes`) and may add ghost notes (counted in `added`). `rhythm.accent` (`pattern` metric|backbeat|euclidean, `pulses`,
  `steps`, `rotation`, `strong`/`medium`/`weak` velocities, `amount`) changes velocities only.
- Q: How do polyrhythm and fill work? → A: `rhythm.polyrhythm`: `ratios` 2..4 integers 1..16, `cycle_bars` 1..4 (default 1,
  `bars` must be a multiple of it, else `mcp.rhythm.cycle`), `pitches` per layer (default GM percussion keys), `gate` 0.05..1 of the
  inter-onset interval; layers that do not divide the cycle exactly are refused (`gen.inexact_poly`). `rhythm.fill`: `window_beats`
  1..16 (must fit in the passage, else `mcp.rhythm.window`), drum fill of sixteenth steps ending exactly at the passage end;
  velocities clamped to 1..127.
- Q: What does `rhythm.apply` verify? → A: After the transaction the tool compares candidate and base: plan meters, section
  names and bars, total bars, and the compiled time map meters; result `preservation` {`meters_unchanged`, `sections_unchanged`,
  `bars_before`, `bars_after`}; if any differs the candidate is discarded and `mcp.rhythm.meter_changed` returned (defensive; the
  transaction vocabulary cannot change meters).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rhythmic material that keeps the meter and the length it was asked for (Priority: P1)

Claude asks for a drum part in a stated style, a polyrhythm (for example three against two) or a drum fill leading into a
boundary, over a stated meter, tempo and bar span. Every returned event lies inside the requested bars, the reported meter is
the requested meter, and the total length of the passage is exactly the requested number of bars. The same request with the
same seed always gives the same events.

**Why this priority**: "Meter and duration preserved" is the acceptance; rhythmic material that drifts across bar lines or
changes the length of a passage cannot be placed safely in a song.

**Independent Test**: For each tool, several seeds and meters (4/4, 3/4, 6/8, 5/4) and start bars, recompute the tick window
from the request and check every event against it; check the reported meter and span length; repeat requests and compare.

**Acceptance Scenarios**:

1. **Given** a meter n/d, a start bar and a number of bars, **When** a drum, polyrhythm or fill request runs, **Then** every
   event starts at or after the first bar's start and ends at or before the last bar's end, and the result reports the same meter
   and a span of exactly that many bars.
2. **Given** the same request and seed twice, **Then** the results are identical.
3. **Given** a polyrhythm whose layers cannot divide the cycle exactly, **Then** the request is refused with a typed reason, never
   approximated silently.
4. **Given** a fill of w beats, **Then** every fill event lies inside the last w beats before the end of the span.

---

### User Story 2 - Change the feel or accents of an existing line without moving it out of its bars (Priority: P1)

Claude applies a groove (swing, shuffle, pushed, laid back, or a seeded feel transformation) or an accent pattern (metric,
backbeat, euclidean) to a given list of notes. Accents change only loudness; grooves may move onsets slightly but never out of
the passage, and every note keeps its pitch. The result reports what changed.

**Why this priority**: same acceptance; feel and accent are the most common edits to existing rhythm.

**Independent Test**: Apply each accent pattern and each groove to fixed lines in several meters; check onsets, durations and
pitches against the input (identical for accents; same bar and passage for template grooves; passage bounds for feel
transformations) and that the reported counts match.

**Acceptance Scenarios**:

1. **Given** a line and an accent pattern, **Then** every note keeps its start, duration and pitch; only velocities change.
2. **Given** a line and a groove template, **Then** the note count and pitches are unchanged and every note stays inside the
   bar where it started; shortenings at a bar line are counted.
3. **Given** a line and a seeded feel transformation, **Then** every input note keeps pitch and duration and stays inside the
   passage; added ghost notes are counted.
4. **Given** a line with notes outside the stated passage, **Then** the request is refused.

---

### User Story 3 - Regenerate a drum region of a project as a candidate (Priority: P2)

Claude regenerates a section or bar range of a project's drum track with a drum or percussion strategy and a seed. The change is
a temporary candidate made by the transactional change mechanism; locks and the base revision are respected, nothing is
written to disk, and the candidate keeps the project's meters, sections and total length.

**Independent Test**: Regenerate a drum region (candidate created; meters, sections and bar count identical to the project;
project unchanged); repeat with the track locked and a stale revision (refused, no candidate).

**Acceptance Scenarios**:

1. **Given** an opened project with a drum track, **Then** a candidate is created whose meters, section list and total bars
   equal the project's, and the result reports this.
2. **Given** a locked track, a stale revision or a non-rhythm strategy, **Then** the request is refused with a typed reason and
   no candidate is stored.

### Edge Cases

- A polyrhythm cycle that a layer cannot divide into whole ticks: typed refusal, never a silent rounding.
- `bars` not a multiple of `cycle_bars`: refused (`mcp.rhythm.cycle`).
- A fill window longer than the passage: refused.
- A groove transformation that needs at least two bars or a register of two octaves: typed refusal from the feel library.
- Generator output outside the passage (defensive): dropped and counted; never silently moved.
- Velocity targets outside 1..127 are clamped to the MIDI range (velocity is not timing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST offer drum-part generation in a named style with energy, ghost-note amount and an optional fill in
  the last bar.
- **FR-002**: The server MUST offer groove application to a given line, by groove template with an amount or by a seeded feel
  transformation with an amount.
- **FR-003**: The server MUST offer accent patterns (metric hierarchy, backbeat, euclidean with pulses/steps/rotation) that
  change only velocities of a given line.
- **FR-004**: The server MUST offer polyrhythms of 2..4 layers over a cycle of whole bars, each layer with its own pitch.
- **FR-005**: The server MUST offer a fill ending exactly at the end of the passage, over a stated number of beats.
- **FR-006**: Every result MUST report the meter and the passage (start tick, end tick, bars, ticks per bar) it was built for and a
  preservation record; every event MUST lie inside the passage.
- **FR-007**: All randomness MUST come from the explicit seed; identical requests MUST give identical results.
- **FR-008**: A drum-region regeneration tool MUST create a workspace candidate only through the transactional change mechanism
  (locks, base revision), restricted to strategies serving drums or percussion, and MUST report that meters, sections and total
  bars are unchanged.
- **FR-009**: Rhythm tools are read-only except the regeneration tool (candidate write); no shell, file, network or process
  capability; results are bounded.

### Key Entities

- **Passage**: meter, tempo, start bar, bars; derived tick window and ticks per bar.
- **Rhythm result**: notes, passage, preservation record (counts of input/output notes, shortened, dropped, added, maximum onset
  shift, bar changes), provenance (tool, seed, parameters, context).
- **Polyrhythm layer**: ratio, pitch, onsets per cycle.
- **Region regeneration**: track, strategy, seed, section or bar range; candidate with preservation record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across every read-only rhythm tool × at least 3 seeds × 4 meters, 100% of events lie inside the passage and 100% of
  results report the requested meter and bar count.
- **SC-002**: 100% of repeated requests are identical.
- **SC-003**: Accent results keep 100% of starts, durations and pitches; template grooves keep 100% of notes in their bar and
  pitch; feel transformations keep 100% of input pitches and durations.
- **SC-004**: Region regeneration produces candidates with identical meters, sections and bar count in 100% of runs; locked and
  stale requests are refused 100% of the time; existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No new rhythm algorithms, no audio, no tempo or meter changes, no writing candidates to disk (MG-194), no exact-note patch
  insertion into tracks (not in the transaction vocabulary).

## Assumptions

- MG-183..MG-189 exist; drum styles, groove templates, feel transformations, polyrhythm and transition generators and the MGL
  `adjust_track` + `regenerate_phrase` transaction are reused unchanged.
- Timing is in ticks at 480 per quarter note, as in the other musical tools.
