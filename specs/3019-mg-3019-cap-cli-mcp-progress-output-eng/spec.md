# Feature Specification: Each stage of a compose reports its progress and time, and deferred parts are marked

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3019, AC-1 and AC-2 (the same ask from two sources): "each stage reports progress and time; deferred data
marked; oracle: pass when it holds; planted run where it does not (test must reject)" [CX016-0216, CX016-0316]

## Background

`midigenesis_ws compose` writes a whole song in stages: plan, foundation, rhythm, orchestration and review. It is silent
until the end. With `--time-limit` it can stop early and then lists the parts that are left, but no line says how far a
stage came or how long it took.

- **Part**: one track over 8 bars at most; a stage writes many parts.
- **Deferred part**: a part of the plan that was not written because the time limit was reached. It is not lost and not
  failed; a later compose can write it.

## Clarifications

### Session 2026-12-21

- Q: Which command? → A: `compose`; it is the staged command that can leave parts for later (Background).
- Q: Is progress on by default? → A: No; `--progress` asks for it, so recorded outputs stay the same (FR-006).
- Q: Does a deferred part count as a failure? → A: No; it has a count and a word of its own (FR-003).
- Q: Where does the review stage stand after a time stop? → A: Deferred, with the planned rounds as its parts; they are not
  in the list of remaining parts, which holds parts of the song only (FR-003, FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person sees where a compose is (Priority: P1)

A person starts a compose with progress on. Each stage says when it starts, how many of its parts are written, and how long
it took. With a time limit, the stages that were cut short say how many parts are deferred.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: compose with and without a limit, read the lines and the report.

**Acceptance Scenarios**:

1. **Given** no time limit, **When** a compose with progress runs, **Then** every stage reports its place (2 of 5), the parts
   written of the parts planned, and its time, while the compose runs.
2. **Given** a time limit that ends within a stage, **When** the compose stops, **Then** that stage is marked partly deferred
   with the number of deferred parts, later stages are marked deferred with none written, and the counts agree with the list
   of remaining parts.
3. **Given** progress is not asked for, **When** a compose runs, **Then** its output is what it was before.
4. **Given** the report as data, **When** it is asked for together with progress, **Then** the same stages, counts and times
   are in it, and the progress lines do not mix with the data.
5. **Given** a report in which a stage has no time, no part count, or hides its deferred parts, **When** the test reads it,
   **Then** the test fails.

### Edge Cases

- A stage with no parts for this song: 0 of 0, done.
- The review stage is switched off: it is not counted and not listed.
- Parts that were tried and not accepted: counted as not written, apart from deferred ones.
- The compose is refused before it starts: no stage line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On request, a compose MUST report each stage when it starts, after each group of parts, and when it ends.
- **FR-002**: A stage report MUST hold the stage's name, its place and the number of stages, its state, the parts planned,
  written, deferred and not accepted, and the time spent in the stage.
- **FR-003**: A stage that the time limit cut short MUST be marked "partly deferred"; a stage in which nothing was written for
  that reason MUST be marked "deferred". Deferred parts MUST NOT be shown as written or failed.
- **FR-004**: For every ended stage, written + deferred + not accepted MUST equal planned, and deferred parts over all stages
  of the song MUST equal the list of remaining parts. The review counts rounds, planned
  and run; rounds that were not needed are not deferred.
- **FR-005**: Progress lines MUST go to the message output, never into the data output. The data output MUST hold the final
  state of each stage when progress was asked for.
- **FR-006**: Without the request nothing changes: the same output, the same song, no extra reading of the clock.

### Key Entities

- **Stage report**: name, place, stages, state (running, done, partly deferred, deferred), planned, written, deferred, not
  accepted, seconds.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 stages report a start, an end and a time.
- **SC-002**: With a limit that ends in a known part, the deferred counts are exact for every stage.
- **SC-003**: The song composed with progress is the same as without it, and the output without the request is unchanged.
- **SC-004**: 4 of 4 planted reports fail the test: no time, no part count, deferred parts called done, a missing stage.

## Assumptions

- The two criteria have the same words and one oracle; one test holds for both.
- The assistant tool `song.compose_draft` answers once, at its end, and takes no time limit, so it has nothing to defer and
  no line to show in between; it stays as it is.
- Times are wall time. No speed is judged.
