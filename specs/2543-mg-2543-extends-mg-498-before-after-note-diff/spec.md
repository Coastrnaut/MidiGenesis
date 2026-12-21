# Feature Specification: Pipeline report names dropped additions outside the applied region (MG-2543)

**Feature Branch**: `feat/g-transport` (group branch; no per-feature branch)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2543: rule-8 extension of the passed MG-498 (before/after note diff). Source R8-270,
unit CX016-0095: a stage can show increased note count while every added repetition falls outside the applied region.
Compare layer, clipped write and exported phrase lengths and surface dropped additions. AC-1: show dropped addition
outside applied region @ pipeline-report; test backlog.r8_270.ac01."

**Predecessor**: MG-498 (before/after note diff, passed). MG-498 labels every added, removed and changed note between
two versions of a song; a note that a pipeline made but never wrote is in neither version, so the diff cannot show it.
The MG-254 pipeline apply step already counts such notes (`dropped=N`) but never names them.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: In what order are dropped additions listed? → A: In the layer's note order (onset, then pitch), the order the
  apply step visits them, so the report is deterministic.
- Q: How is a position written in the report? → A: As the song's bar.beat.tick (1-based bar and beat, tick within the
  beat), the same form the studio's playhead uses, e.g. `5.1.0`.
- Q: How is a pitch written? → A: Sharp spelling with octave, middle C = C4 (MIDI 60), followed by the MIDI number in
  brackets, e.g. `E4 (64)`, so the line is exact for scripts and readable for people.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which additions were dropped (Priority: P1)

A musician runs a generator pipeline over bars 1-4 of a song. One stage repeats a phrase (a sequence transform), and the
stage's note count doubles, yet the song sounds unchanged after the second phrase: every repetition landed after the
region and was dropped. The pipeline report now lists each dropped addition (layer, bar and beat, pitch, and whether it
fell before or after the region), states the layer's length, the written length and the region, and warns when every
added note of an output was dropped.

**Why this priority**: it is the whole acceptance (AC-1): a bare count hides which musical material was lost.

**Independent Test**: run a pipeline whose sequence stage places every repetition after the region; the report names
each dropped note with its bar and pitch and carries the length comparison.

**Acceptance Scenarios**:

1. **Given** a pipeline over bars 1-4 whose layer has 8 notes in the region and 8 repetitions in bars 5-8, **When** it
   is applied, **Then** the report lists 8 dropped additions, each with layer, bar 5-8, beat, pitch name and "after the
   region", and the output line still reads `added=8 dropped=8`.
2. **Given** an output whose layer notes all fall outside the region, **When** it is applied, **Then** the report has a
   warning line saying no note of that layer was written.
3. **Given** a layer note that runs past the region end, **When** it is applied, **Then** the report's written length
   ends at the region end while the layer length ends later, and the clipped count is unchanged.

### User Story 2 - Unchanged results and lines (Priority: P2)

A script that reads the existing `stage ...`, `pipeline ...` and `output ...` lines keeps working: those lines and the
written song are byte-identical; the new lines follow each output line.

**Independent Test**: compare the old and new output lines and the written song for a pipeline with nothing dropped.

**Acceptance Scenarios**:

1. **Given** a pipeline with nothing dropped, **When** applied, **Then** the song and the existing lines are identical
   to before, and the only new line per output is the length line.

### Edge Cases

- A dropped note before the region (a negative shift): marked "before the region".
- A layer with no notes: lengths read "empty"; no warning (nothing was added).
- More than 32 dropped additions in one output: the first 32 are listed, then "... and N more" (bounded report).
- Bars and beats are counted with the song's meter map, so a meter change inside or after the region is honoured.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Applying a pipeline MUST record, per output, every layer note that was not written because its onset lies
  outside the applied region (the region holds onsets from the first tick of its first bar up to, not including, the
  first tick after its last bar, the rule the apply step already uses): its onset, pitch, and side (before or after).
- **FR-002**: The apply report MUST state, per output, the layer length (end of its last note), the written length (end
  of the last written note after clipping) and the region (first and last bar, 1-based); ends are positions in the
  bar.beat.tick form of the Clarifications, counted with the song's meter map.
- **FR-003**: A readable report MUST give, per output, one length line, one line per dropped addition in layer note
  order (layer, position as bar.beat.tick, pitch as name with octave and MIDI number, side), at most 32 such lines plus a remainder line, and one warning line when the layer had
  notes and none of them was written.
- **FR-004**: The `midigenesis pipeline` command MUST print that report after each existing `output ...` line; the
  existing `stage`, `pipeline`, `output` and `wrote` lines MUST stay byte-identical.
- **FR-005**: What is written to the song MUST NOT change (reporting only); counts `removed`, `added`, `dropped`,
  `clipped` keep their meaning.
- **FR-006**: The report is computed offline from the song alone: no provider, no network, and the computing code
  stays free of the GUI toolkit.

### Key Entities

- **Dropped addition**: layer id, onset tick, pitch, side (before or after the applied region).
- **Output lengths**: layer end tick, written end tick, region start and end ticks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted sequence fixture, 100% of dropped notes are named in the report with the right bar and
  pitch (8 of 8), and the warning appears exactly when 0 notes were written.
- **SC-002**: For a pipeline with nothing dropped, the written song and the pre-existing report lines are identical to
  before (0 differing bytes).
- **SC-003**: Test backlog.r8_270.ac01 fails when the report is reduced to the bare dropped count (planted revert).

## Assumptions

- The "pipeline report" is the report of applying a pipeline (`midigenesis pipeline` with or without `--project`).
- The exported phrase length named by the source is the written length: export writes exactly the written notes.
- Listing is capped at 32 dropped lines per output to keep the report short; the total is always given.
- The JSON result (`--json`) describes the run, not the apply step, and is unchanged.
