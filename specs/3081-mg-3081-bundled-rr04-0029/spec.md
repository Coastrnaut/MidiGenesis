# Feature Specification: Zooming a very large song stays smooth

**Feature Branch**: `feat/g-pianoroll-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: ledger MG-3081. Entry studio window, piano roll; start the notes100k fixture. AC-1: "zoom frame time p95 at most
33 ms"; oracle: planted: the zoom step is skipped, so the statement does not hold.

## Background

MG-544 measured the roll alone, not the window. Its record (docs/lab/engineering/rounds/round3/performance/measured-results.md)
gives 33.82 ms for zooming the 100,000-note song: the target was **missed**. The slow frames are the widest ones, where the
whole song is in view and every note is drawn. No test holds the target.

## Clarifications

### Session 2026-12-21 (autonomous defaults, recorded as reversible lead decisions)

- Q: What is one frame? → A: from the zoom input (Ctrl and one wheel notch over the roll) until the studio window has
  finished painting its reaction, including the parts that follow the roll. The display itself is not part of it.
- Q: Which zoom range? → A: every zoom level between the closest used by MG-544 (4 ticks per pixel) and the first
  level that shows the whole song, out and back, several times per run.
- Q: How does the check stay fair on a busy machine without hiding a miss? → A: it always measures five runs and
  prints each one, with MISSED beside every run over the target, and the number of missed runs. It holds when the least
  disturbed run is within the target, because other work on the machine can only add time. It fails when all five miss.
- Q: Is one lucky run enough, then? → A: each run's p95 covers more than 100 frames, so one run within the target means at least
  95 in 100 of its frames were fast enough; that is evidence of what the program needs, not of every moment on a busy machine.
- Q: What about unoptimised builds? → A: they print the same table and say that the target is not judged there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Zoom out over a very large song (Priority: P1)

The musician opens a song of 100,000 notes, zooms out to see all of it and back in, and the picture follows without stutter.

**Why this priority**: it is the whole feature.

**Independent Test**: `gui.zoom_frame_budget`.

**Acceptance Scenarios**:

1. **Given** the 100,000-note song in the studio window, **When** the musician zooms step by step out to the whole song and back,
   **Then** the 95th percentile of the frame times is at most 33 ms.
2. **Given** the same gesture, **When** a zoom step changes nothing or a frame is not painted, **Then** the check fails and
   says which step.
3. **Given** any song, **When** it is drawn after this change, **Then** the picture is the same, pixel by pixel (exception in
   FR-004), and a click finds the same note as before.

### Edge Cases

- The machine is busy: runs over the target are printed as missed; the verdict line names how many.
- A one-million-note song: not covered; MG-544's record of a miss there stays as it is.
- An accelerated (OpenGL) surface: not used by default and not judged here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Zooming the 100,000-note song in the studio window MUST have a 95th-percentile frame time of at most 33 ms in an
  optimised build.
- **FR-002**: The check MUST use the real window and the real zoom input, and MUST fail when a step does not change the zoom level,
  when a frame is not painted, or when the widest frame does not hold the whole song.
- **FR-003**: The check MUST print every run with median, 95th percentile and maximum, mark each run over the target as MISSED
  and state how many runs missed, also when it passes.
- **FR-004**: The drawn picture, the drawing order and the note found by a click MUST be unchanged. One exception: where
  the roll's edge cuts a dashed or thick outline inside the window, single pixels at that edge may differ, because Qt draws an
  outline cut by a clip differently from one cut by the edge of a picture.

## Success Criteria *(mandatory)*

- **SC-001**: `gui.zoom_frame_budget` passes with at least one run of five at or under 33 ms at the 95th percentile.
- **SC-002**: The check fails when a zoom step is skipped, and fails when each frame is made slower than the target.
- **SC-003**: The existing picture, draw-list and click checks pass without a changed expected value.

## Assumptions

- Software drawing, the default. The song is the generated notes100k case of MG-543; no corpus is involved.

## Out of Scope

- One million notes, scrolling, hardware drawing, smoothness as judged by a person.
