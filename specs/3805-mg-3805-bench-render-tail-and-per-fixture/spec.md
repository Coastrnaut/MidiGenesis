# Feature Specification: Bench reports render tail, preemption, and edit and export latency for each fixture

**Feature Branch**: `feat/g-perf-bench`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3805. AC-1: "The bench reports render tail and render preemption as separate numbers. Test
backlog.cap_0315.ac06_render_tail_and_preemption [fail: one render time hides both.]" AC-2: "The bench reports edit latency
and export latency as separate numbers for each fixture. Test backlog.cap_0315.ac07_edit_export_latency_per_fixture [fail:
one number over all fixtures.]"

## Background

- **Render tail**: the sound that is still heard after the last note has ended (its release). It is a length of audio.
- **Preemption**: another song claims the preview while one is still rendering. The old song must fall silent and the new
  one must be heard. These are waiting times.
- **Fixture**: a song the bench builds for itself: each size of its grid, and the large project.
- **Edit latency**: one note edit until the song's MIDI bytes are ready to play. **Export latency**: writing the MIDI file and
  the score file of the whole song.

Today the bench has an edit latency for the large project only, export times inside the stages of each grid size, and no
number for tail or preemption.

## Clarifications

### Session 2026-12-21

- Q: Is the tail a time to compute or a length of sound? → A: A length of sound, read from the rendered audio. The time to
  compute it belongs to the render and would hide it again (FR-001, FR-003).
- Q: From where is preemption measured? → A: From the claim, for both of its times, because that is when the person clicks
  (FR-002).
- Q: Which songs are fixtures? → A: Every size of the chosen grid and the large project, as the bench builds them (FR-005).
- Q: Do the numbers have targets? → A: No. The acceptance asks for separate numbers; a target would need a quiet reference
  run first. The existing targets of the large project stay (FR-008, FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The operator sees tail and preemption apart (Priority: P1)

The operator runs the bench and reads how long the release is heard and how long a preview needs to give way.

**Why this priority**: AC-1.

**Independent Test**: run only this part of the bench and read the two numbers.

**Acceptance Scenarios**:

1. **Given** a run, **When** the report is read, **Then** the tail gives the audible length and the rendered length, and
   preemption gives two times of its own, each with p50, p95 and max: until the old song is silent, and until the new one
   can be heard.
2. **Given** two runs, **When** their tails are compared, **Then** they are equal, because the tail is read from the audio.
3. **Given** a claim during a render, **When** the bench reads on from the old song, **Then** it gets no more of its audio.
4. **Given** a report with one render time in place of both, **When** the test reads it, **Then** the test fails.

### User Story 2 - The operator compares edit and export across songs (Priority: P1)

The operator sees for each fixture how long an edit takes and how long an export takes.

**Why this priority**: AC-2.

**Independent Test**: run only this part and count the fixtures and their numbers.

**Acceptance Scenarios**:

1. **Given** a run of the small grid, **When** the report is read, **Then** it has 5 fixtures (four sizes and the large
   project), each with its notes and with its own edit and export times.
2. **Given** a report with one number over all fixtures, or with one number for edit and export together, **When** the test
   reads it, **Then** the test fails.

### Edge Cases

- The render has already finished when the claim comes: counted and shown; there was nothing left to interrupt.
- A stage fails: its number is marked as failed with its reason, and the run says so.
- A song without notes: the tail is marked as failed; no zero is reported as a tail.
- The operator asks for one part only: the other parts are left out of the report, not filled with zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bench MUST report the render tail as the audible length after the last note's end, above a stated level, and
  beside it the length that is rendered.
- **FR-002**: The bench MUST report preemption as two times measured from the claim: old song silent, and new song's first
  audio ready; each with p50, p95 and max over all claims.
- **FR-003**: Tail and preemption MUST be separate numbers, and neither may be the time of a whole render.
- **FR-004**: The bench MUST count the audio frames of the old song given after the claim, and the claims that came after the
  render had finished.
- **FR-005**: For each fixture the bench MUST report edit latency and export latency as separate numbers with median and p95.
- **FR-006**: The report MUST hold no number over all fixtures.
- **FR-007**: The operator MUST be able to run one part alone. Without that choice every part runs. The existing choice of the
  large project alone keeps its meaning.
- **FR-008**: Every measured run counts. No best run is chosen and no time is judged by the tests.
- **FR-009**: The report's published format MUST describe the new parts, and existing parts MUST keep their form.
- **FR-010**: The bench MUST open no sound device, and the report MUST say that a device's buffer is not included.

### Key Entities

- **Tail**: level, audible length, rendered length.
- **Preemption**: old silent, new audible, number of claims, claims after the end, frames after the claim.
- **Fixture row**: name, size, notes, edit, export.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The tail is the same in 2 of 2 runs, and above zero.
- **SC-002**: 0 frames of the old song are given after a claim, in 100% of the claims.
- **SC-003**: 5 of 5 fixtures of the small grid have both numbers.
- **SC-004**: Each planted report fails: one render time for both, one number over all fixtures, edit and export together.

## Assumptions

- "Audible" is above -60 dB of full scale, a common limit for the end of a release.
- The preview is the studio's own streamed preview render. A sound device's buffer comes on top.
- The songs are the bench's own; no user file is read.
