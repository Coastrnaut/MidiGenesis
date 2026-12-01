# Feature Specification: MG-501 Loop region audition

**Feature Branch**: `501-mg-501-loop-region-audition`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-501 Loop region audition: Listen to selected bars with contextual lead-in/out and loop. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact tick/time map, no unrelated audio changes. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-500 (A/B playback). The single transport (MG-512) already supports a
loop range in seconds and exact tick/time conversion through the song's tempo and meter map (MG-513); the A/B audition
(MG-500) plays original and candidate through it. What is missing is choosing bars (with a little context before and
after) and looping exactly those bars, also while switching A/B. This feature owns only the loop window (session view
state); it never changes the song, the candidate, the mixer or the rendered material.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Does the loop repeat only the selected bars or the whole window with lead-in and lead-out? → A: The whole window (lead-in + selected bars + lead-out), so the passage is always heard in context; the selected bars' own bounds are reported too.
- Q: How many bars of context are allowed? → A: 0 to 8 bars each side, default 1; requests outside are refused, never silently shortened (only clamping at the song's start and end is automatic and is shown in the window bars).
- Q: Which time conversion defines the seconds? → A: The same tick-to-seconds conversion the transport and the bar-step commands use (MG-525), so loop bounds land exactly on the playhead's bar lines; the test checks them against hand-written values within 1 microsecond and ticks exactly.
- Q: What counts as an "unrelated audio change"? → A: Any reload or re-render, a different PCM fingerprint, a change to the song, the candidate or the mix, or a changed loop after a refused request; all are checked to be absent.
- Q: Is the loop saved with the project? → A: No; it is playback session state only (persistent loop markers are out of scope).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Loop the selected bars with context (Priority: P1)

The musician chooses bars 9-10 with one bar of lead-in and one of lead-out; playback starts at bar 8 and loops bars
8-11, including across a tempo change and up to a meter change, with the loop bounds exactly on those bar lines.

**Why this priority**: The acceptance - exact tick/time map.

**Independent Test**: A song with 120 BPM, 90 BPM from bar 9 and 3/4 from bar 11; the window's ticks and seconds must
equal values computed by hand in the test.

**Acceptance Scenarios**:

1. **Given** that song, **When** looping bars 9-10 with one bar either side, **Then** the window is ticks
   13440-20640 and seconds 14.000-23.333..., the play position starts at 14.000 s.
2. **Given** bars near the start or end, **When** the lead-in or lead-out would leave the song, **Then** the window is
   clamped to the first or last bar.

---

### User Story 2 - Nothing else changes (Priority: P1)

Setting, keeping or clearing the loop does not re-render or reload audio, does not change the song, the candidate or
the mixer, and clearing removes exactly the loop. A refused request (bars outside the song) keeps the previous loop.

### User Story 3 - Loop survives A/B switching (Priority: P1)

While looping, switching between original and candidate keeps the loop on the same bars (ticks).

### User Story 4 - Keyboard and words (Priority: P2)

From bar, to bar, lead-in and lead-out are spin boxes; "Loop these bars" and "Clear loop" are buttons; the loop is
stated in words ("Loop bars 9-10 with 1 bar(s) before and 1 after: bars 8-11, 14.000-23.333 s").

### Edge Cases

- From bar after to bar, bar 0 or a bar beyond the song: refused (`transport.loop_bars`).
- Negative or more than 8 bars of lead-in/out: refused (`transport.loop_context`).
- Loop requested before anything is loaded or when the A/B audition is stale: refused.
- External MIDI output: looping is refused there (the device path has no loop); the in-app transport loops.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A loop region MUST be defined by 1-based inclusive bars and lead-in/lead-out bar counts, clamped to the
  song's first and last bar.
- **FR-002**: The window's start and end ticks MUST come from the song's meter map (bar lines) and their seconds from
  its tempo map, using the same conversion as the transport.
- **FR-003**: Applying the region MUST set the transport loop to the window and move the play position to the window
  start; it MUST NOT reload or re-render material.
- **FR-004**: Clearing MUST remove the loop and nothing else; a refused request MUST leave the previous loop unchanged.
- **FR-005**: An A/B switch MUST keep the loop on the same ticks (MG-500).
- **FR-006**: The loop text MUST state the selected bars, lead-in, lead-out, window bars and seconds.
- **FR-007**: Nothing MUST change in the song, candidate or mixer.

### Non-functional Requirements

- **NFR-001**: Loop planning is Qt-free and deterministic.
- **NFR-002**: No listening claim; tests use logical playback and rendered fingerprints.

### Key Entities

- **Loop region**: selected bars, window bars, four tick bounds (window start, region start, region end, window end)
  and their seconds.

### Non-goals

- Punch-in recording, count-in clicks, loop crossfades; persisting loop choices in the project.

## Success Criteria *(mandatory)*

- **SC-001**: For every bar of the 14-bar fixture and the tested windows, ticks equal the hand values exactly and
  seconds within 1 microsecond.
- **SC-002**: Setting and clearing loops cause 0 renders and 0 loads; the PCM fingerprint and the input songs are
  unchanged.
- **SC-003**: After an A/B switch the loop bounds equal the plan (same tempo map: same seconds).

## Assumptions

- The lead-in and lead-out default to 1 bar each.
- The window bars are those of the side being heard (A and B share the musical grid in practice).
