# Feature Specification: Bench measures input to shown frame directly, apart from paint and audio

**Feature Branch**: `feat/g-perf-bench`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3803 (the rest of MG-1814, its AC-2, AC-3 and AC-5), AC-1: "The bench measures the time from an input event to
the shown frame directly, also during a render and after a zoom, reports it apart from paint duration and from audio latency,
and reports the spread of drag delay. Test backlog.cap_0315.ac02_input_to_frame_latency [fail: paint duration is reported as
frame latency.]"

## Background

MG-545 times single handlers of the piano roll by drawing the roll into a picture. What a person waits for is longer: the
event waits in the window's queue, is handled, the window schedules its update, paints and hands the frame over. No bench
measures that whole way, so a slow way with a fast paint looks fast.

- **input to frame**: from the moment an input event enters the window's queue until the frame that shows its effect is shown.
- **shown**: handed to the desktop compositor and composed; without a screen, handed to the window system. The report says which.
- **paint**: the piano roll's own drawing inside that time.
- **audio start**: from play until the first preview audio is ready.

## Clarifications

### Session 2026-12-21

- Q: Does the studio get a new command for this? → A: No; it needs a window, and the frame and latency benches of MG-544 and
  MG-545 are operator's programs beside the studio. This is a third one (Assumptions).
- Q: Which input is the first after a zoom? → A: The press that follows the zoom's own shown frame; the drag moves of the
  same gesture are counted in the same condition (FR-002).
- Q: What is "during a render"? → A: The preview audio of the same song, rendered in the background as the studio does it
  for long songs. A sample counts only if the render ran before and after it (FR-002, FR-006).
- Q: Is the time taken by the system before the event reaches the window included? → A: No; the bench does not move the
  person's mouse. The report names what is left out (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The operator sees how long input takes to reach the screen (Priority: P1)

The operator runs the bench. For a press and for a drag the report gives input to frame, with paint beside it as its own
number: with nothing else running, while the preview audio renders, and right after a zoom.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: run the bench twice, the second time with a known wait of 40 ms before each input is handled; input to
frame holds that wait in every sample, paint does not.

**Acceptance Scenarios**:

1. **Given** a run, **When** the report is read, **Then** it has six rows: press and drag for each of the three conditions,
   each with its number of samples, input to frame (p50, p95, max) and paint (p50, p95, max).
2. **Given** a known wait before the input is handled, **When** the bench runs, **Then** input to frame is longer than paint
   by at least that wait in every sample.
3. **Given** a report where paint was written in place of input to frame, **When** the test reads it, **Then** the test fails.
4. **Given** the drag rows, **When** they are read, **Then** each gives the spread of the delay: least, most, p95 minus p50
   and standard deviation.
5. **Given** the report, **When** audio start is read, **Then** it is a number of its own outside the rows, and it says that
   device latency is not measured here.
6. **Given** a target missed on this machine, **When** the bench ends, **Then** the row says so and the run still succeeds.

### Edge Cases

- The render ends inside a sample: the sample is dropped, counted as dropped, and the render starts again.
- An input shows no frame within 30 s: the bench fails and names the input; it reports no number for it.
- A busy machine: the numbers grow. The host's load before and after is in the report. No run is repeated or chosen.
- No screen (automated runs): the report says that the frame went to the window system and was not on a screen.
- The report file exists: refused, nothing is measured.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Input to frame MUST be one measured time per sample, from putting the event into the window's queue to the shown
  frame. It MUST NOT be computed from paint or other parts.
- **FR-002**: The bench MUST measure press and drag under three conditions: idle, during a render (the song's preview audio is
  rendering from before the event until after the frame), and after a zoom (the press is the first input after the zoom's own
  frame).
- **FR-003**: Paint MUST be reported in each row beside input to frame, and the least time of a sample that is not paint.
- **FR-004**: Drag rows MUST report the spread of the delay: least, most, p95 minus p50 and standard deviation.
- **FR-005**: Audio start MUST be reported outside the rows with its own samples, and the report MUST say that no audio device
  was measured.
- **FR-006**: Every sample taken MUST count, except those whose render ended (dropped and counted). No best run, no retry.
- **FR-007**: Each row MUST be read against the stated target of 100 ms at p95 as met or missed. A miss MUST be shown and
  MUST NOT fail the run or the test.
- **FR-008**: The report MUST say where the measurement starts and ends, on which window system, whether a screen was involved
  and what is not included.
- **FR-009**: The bench MUST be able to add a known wait before each timed input is handled, so that a test can prove FR-001.
- **FR-010**: The test MUST NOT judge any speed, only structure and relations that hold on any load.
- **FR-011**: The song MUST be unchanged after the run. The bench MUST open no audio device and no network connection.

### Key Entities

- **Row**: condition, input, samples, dropped samples, input to frame, paint, least time outside paint, spread (drag), target,
  within target.
- **Audio start**: samples, p50, p95, max.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 rows are present with at least one counted sample each, in 100% of runs that succeed.
- **SC-002**: With a known wait of 40 ms, 100% of the samples are at least 40 ms longer than their paint.
- **SC-003**: A report with paint in place of input to frame fails the test (1 of 1 planted reports), and so does a build of
  the bench that does the same.

## Assumptions

- The bench is an operator's tool like those of MG-544 and MG-545, not a studio feature. It sends its own events; a person's
  hand, the mouse, the system's input queue and the panel's own delay are not included.
- The 100 ms target is the interaction target of MG-545.
- Round-trip latency of an audio or MIDI device is MG-3804.
