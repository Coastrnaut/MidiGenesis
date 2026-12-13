# Feature Specification: Expression strategies shape the notes of an existing part

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1536-mg-1536-generation-engines-musician-create-part-1-of-2-part-2`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1536 (generation engines, musician: create, part 2: expression strategies (ex_*); source CAP-0180).
AC-2: the ex_* strategies can shape the expression of existing notes (velocity, timing, tempo map, sustain pedal and
controllers) without changing any pitch. Test `backlog.cap_0180.ac02_expression_shapes_existing_notes` [fail: a
strategy rewrites pitches, or generates its own line instead of shaping the given notes].
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests. Tests are written and compiled, never run ("written, not run").

## Amendment 2026-12-12 (lead 19:43 EST: done means reachable; tempo map, sustain pedal, controllers)

- **Tempo map, sustain pedal and controllers** (AC-2's remaining kinds of expression) are produced, opt-in, by
  `ex::expressionControls`, which reads the shaped notes and the context and never reads or changes a pitch:
  - tempo map: only the two strategies that shape time give one. `ex_cadence_ritardando` slows the window's last bar
    beat by beat (factor 1 - 0.2 x ritardando map); `ex_rubato_compensation` takes each bar's first half at factor
    1 / 1.1 and its second half at 1 / 0.9, so a bar at a steady tempo keeps its length in seconds. The factor
    multiplies the song's own tempo sounding at each point (lead second read 2026-12-12: never the bar-1 tempo for the
    whole song); a change is also written at each of the song's own tempo changes inside the shaped region, also in the
    middle of a bar, and the window end gets back the tempo sounding there. The other four give no tempo change.
  - no double timing: with the tempo map the notes keep their given timing (the tempo carries the strategy's timing);
    velocity and articulation are still shaped.
  - a second run: `midigenesis shape` records each run in the project (`shape.<track>`) and refuses a run with
    controls after any earlier run, or any run after one with controls (`shape.already_shaped`, exit 5, nothing
    written); new pedal and CC11 replace the track's existing ones. A MIDI file keeps no record, so this needs a
    project.
  - sustain pedal (CC64): a legato pedal change at every chord onset (up at the onset, down a 32nd later), up at the
    window end; one change per bar line when the part has no chords.
  - expression (CC11): per beat with an onset, the mean velocity of the notes starting in it (1..127), written only
    when it changes.
- **Reachable:** `midigenesis shape FILE --track NAME --strategy ex_ID [--seed N] [--tempo-map] [--pedal]
  [--expression] --out FILE` (project or MIDI), and MCP `generator.run` with `shape_notes` (an ex_* strategy shapes
  the given notes; any other strategy is refused with `mcp.generator.not_expression_strategy`) and `controls`
  (`tempo_map`, `pedal`, `expression`; refused without `shape_notes`), returning `tempo_map` and `control_changes`.
  Everything is off unless asked for; no existing output changes.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: Which expression dimensions does shaping change? → A: Those the six MG-248 strategies already shape: velocity, onset timing, duration and articulation. None of them produces tempo-map, sustain-pedal or controller events today, so shaping produces none either; adding those kinds is new expression content and is listed as a follow-up, not invented here (Assumptions).
- Q: Does `ex_ensemble_timing` still add its second voice when shaping a given part? → A: No; shaping never adds or removes a note. Only the shared timing deviations are applied to the given notes (FR-003).
- Q: What happens to notes outside the strategy's bars? → A: Refused with `expr.outside_window`; shaping a part means giving the bars it lies in (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Shape my part, keep my notes (Priority: P1)

A musician has written or played a part. They want a phrase crescendo, a cadence ritardando, an articulation
contrast, accent shaping, rubato or ensemble timing applied to that part, not a new line from the strategy. Every
pitch they wrote must stay; only the expression changes.

**Why this priority**: the whole acceptance criterion.

**Independent Test**: each of the six strategies shapes a fixed four-bar part (a melody with one two-note chord).

**Acceptance Scenarios**:

1. **Given** the fixed part, **When** any of the six strategies shapes it, **Then** the result has the same number of
   notes and note i of the result has the pitch of note i of the part.
2. **Given** the fixed part, **When** each strategy shapes it, **Then** at least one note's velocity, start, duration or
   articulation differs from the part (the strategy did shape it).
3. **Given** the planted failure (the generating strategy run instead of shaping), **When** its notes are compared with
   the part, **Then** the pitches or the note count differ and the test rejects it.
4. **Given** the same part, bars and stream seed, **When** shaping runs twice, **Then** the results are identical.
5. **Given** a part with a note outside the given bars, **When** it is shaped, **Then** `expr.outside_window` is
   returned and nothing is shaped.
6. **Given** the registered generating strategies, **When** they run as before, **Then** their output is unchanged
   (the shaping entry point is separate).

### Edge Cases

- Two notes starting together (a chord) are shaped independently; none gets a zero or negative duration.
- A note ending exactly at a bar line keeps that end when the bar after it is not reshaped.
- An empty part gives an empty result (nothing to shape).
- An unknown strategy id gives `expr.unknown_strategy`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be a shaping entry point that takes one of the six ex_* ids, a list of notes, the strategy
  input (bars, context) and a random stream, and returns the shaped notes in the order given.
- **FR-002**: Shaping MUST NOT change any pitch, MUST NOT add or remove notes, and every shaped note MUST have a
  positive duration.
- **FR-003**: Each strategy MUST apply its existing rule to the given notes: phrase crescendo (velocity by position in
  its two-bar phrase), accent shaping (velocity by metric weight and melodic peak), articulation contrast (legato or
  staccato by bar, staccato halving the duration), cadence ritardando and rubato compensation (onsets and ends moved
  by the existing maps), ensemble timing (the shared beat deviations, no added voice).
- **FR-004**: Shaping MUST be deterministic for the same notes, input and stream.
- **FR-005**: Shaping MUST refuse with `expr.outside_window` a note starting outside the given bars, with
  `expr.infeasible` fewer than one bar or fewer than two beats per bar, and with `expr.unknown_strategy` an unknown id.
- **FR-006**: The registered ex_* generating strategies MUST keep their output byte-identical.
- **FR-007**: Qt-free core, offline.

### Key Entities

- **Given part**: the notes to shape (any pitches, possibly chords), inside the strategy bars.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all six strategies, 0 pitch changes and 0 notes added or removed on the fixed part.
- **SC-002**: For all six strategies, at least one expression attribute changed on the fixed part.
- **SC-003**: The existing MG-248 expression test and catalogue outputs stay unchanged.

## Assumptions

- "Tempo map, sustain pedal and controllers" are named by AC-2 as kinds of expression; no ex_* strategy shapes them
  today, so this feature changes none of them. Producing them is a follow-up (posted to the lead).
- Exposing shaping in the studio commands or MCP tools is outside this lane and is requested.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- MG-248 expression strategies (`src/generators/textures/expression_generation.cpp`).
- CLI/MCP lanes: a command or tool to shape a track with an ex_* strategy; lead: audit rows.
