# Feature Specification: Panning a dense chord passage stays within the interaction budget (extends MG-545)

**Feature Branch**: `feat/r7-g006-privacy` (spec folder `specs/2562-mg-2562-extends-mg-545-interaction-latency-privacy-provider-consent`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2562 (extends passed MG-545 Interaction latency; rule-8, source R8-289, codex-wave-009:228).
AC-1: meet pan budget dense chord @ performance-report (backlog.r8_289.ac01)." Started under owner decisions 311 and 323
(group R7-G006).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Does the CTest judge speed, given that the MG-545 smoke judges only structure? → A: Yes: the ledger asks to meet the
  budget, so the check fails above 100 ms at p95; to keep the timing honest it runs alone (no other test at the same time)
  and one untimed warm-up step per direction comes first. The gate's single rerun applies as for every test.
- Q: Which frame size and zoom? → A: The MG-545 view: 1200 x 600, the same zoom and row height, so the numbers compare.
- Q: Where is the report written? → A: `mg2562_pan_dense_chord.json` in the test's working folder (the build tree), never in
  the source tree.

## Context

MG-545 measures how quickly the piano roll answers a person's input (click to select, drag preview, commit, the save
that follows, and how long the screen is blocked while it saves) on the MG-543 stress songs, against a 100 ms budget. It
never measures panning the view, and none of its songs is a dense chord passage, where many notes sound at once across
every visible row: the case where drawing each frame costs most.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Panning a dense passage feels immediate (Priority: P1)

A musician has a passage of thick stacked chords on every sixteenth across all tracks, filling the visible rows. They
scroll sideways (Shift+wheel) and up and down (wheel). Each scroll step moves the view and shows the new picture within
the 100 ms budget, at the 95th percentile, and the measurement is written down as a performance report.

**Why this priority**: AC-1 of the ledger.

**Independent Test**: build the dense chord song, show it in the real piano roll at the studio size, send real scroll
events, time each until the roll has drawn the new frame, and check movement and budget.

**Acceptance Scenarios**:

1. **Given** the dense chord song in the roll at 1200 x 600, **When** 120 horizontal and 60 vertical scroll steps are sent,
   **Then** every step moves the view in the scroll direction and draws one frame, and the 95th percentile of all steps is
   at most 100 ms.
2. **Given** the run, **When** it ends, **Then** a performance report lists the sample count per direction, p50, p95 and
   max per direction and overall, the budget, the song's content fingerprint and note count, and the platform, and a
   one-line summary is printed.
3. **Given** a planted run where the view does not move, or a planted sample set over budget, **When** the oracle judges
   it, **Then** it fails.

### Edge Cases

- The view reaches the song's end or the top row: the scroll direction reverses so every step still moves the view.
- A step that draws no frame counts as a failure, not as a fast sample.
- The report file already exists from an earlier run: it is replaced (the report belongs to the test's own build folder).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The dense chord song MUST be deterministic: a stacked chord on every sixteenth of 16 bars on each of 7 tracks,
  8 notes per chord, all pitches within the visible rows; its content fingerprint is reported.
- **FR-002**: Each pan sample MUST be timed from sending one real scroll event to the end of the roll drawing the resulting
  frame through its own drawing path; no step is simulated and no time is estimated.
- **FR-003**: Every sample MUST move the view in its direction by a non-zero amount and produce exactly one drawn frame.
- **FR-004**: The 95th percentile over all samples MUST be at most 100 ms, the MG-545 interaction budget; one untimed warm-up
  step per direction comes first, and the check runs with no other test at the same time. Percentiles are nearest-rank:
  the sorted samples' value at position ceil(q x n) (counting from 1).
- **FR-005**: The run MUST write a performance report `mg2562_pan_dense_chord.json` in its working folder in the build tree
  (per direction and overall: samples, p50, p95, max; the budget; the fingerprint; note count; notes in view; platform)
  and print a summary line.
- **FR-006**: CTest `backlog.r8_289.ac01` MUST run the check and catch both planted faults (no movement, over budget).
- **FR-007**: No network and no provider; the roll runs offscreen.

### Key Entities

- **Pan sample**: direction (horizontal or vertical), milliseconds, view movement, frames drawn.
- **Performance report**: per-direction and overall statistics, budget, song fingerprint, note count, platform.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 180 of 180 pan steps move the view and draw a frame.
- **SC-002**: 95th percentile at most 100 ms over all 180 steps.
- **SC-003**: Both planted faults caught (2 of 2).

## Assumptions

- "Pan" is scrolling the roll's view with the wheel (sideways with Shift, up and down without), the MG-418 view movement.
- "Dense chord" is defined by FR-001; the number of notes in view is reported so the density can be checked.
- The budget is the MG-545 100 ms target applied to the frame that shows the result; operating system input queueing and
  display presentation are excluded, as in MG-545.
