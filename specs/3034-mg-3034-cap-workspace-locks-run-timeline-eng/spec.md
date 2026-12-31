# Feature Specification: Run timeline with the earliest cascading failure (MG-3034)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3034: "New capability workspace-locks: run-timeline. Rejected and stopped windows shown with earliest cascading failure; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row codex-wave-009:4).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is a part marked rejected or stopped? → A: By its existing window class only: rejected = conflict, rejected_answer, truncated, refused, loop_limit; stopped = not_sent, paused, uncertain, empty_timeout, provider_error. Budget and cancel stops are already the class not_sent (FR-001).
- Q: Does "no later part was accepted" count parts of later stages? → A: Yes: the chain runs across stages in run order to the end of the run (FR-003).
- Q: Which text line is shown? → A: One line "timeline: R rejected, S stopped; cascade from <stage> <track> bars A-B (<kind>, <code>), N parts after it" or "...; no cascading failure" (FR-004).

### Session 2026-12-31 (checked against today's code before the take-over)

- Q: Which order is the run order? → A: The workflow's own: its stages, and inside a stage its batches (the harmony of a batch is
  written before its lead, MG-1237). The timeline asks the workflow for it and keeps no order of its own (FR-002).
- Q: Is a part listed that the offline engine had nothing to write for? → A: No. It is no part of the run (FR-001).
- Q: Is a part listed whose turn never came, after a stop or a failed stage? → A: Yes, as stopped, kind not_sent (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which parts were rejected or stopped, in the order they ran (Priority: P1)

After composing a whole song, some parts (windows: one track over a few bars) did not make it into the draft. The musician sees a
timeline, in the order the parts ran, of every part that was rejected (an answer came back but was not accepted) or stopped (it
never ran or never sent: budget, cancel, pause, a failure before sending), each with its stage, section, track, bars, kind and
error code.

**Why this priority**: "rejected and stopped windows shown" of the acceptance sentence.

**Independent Test**: A planted run of 12 parts in run order where part 3 is rejected (rejected answer), parts 1, 2 and 4 to 6 are accepted, and parts 7 to 12 are stopped (not sent, from a spend refusal): the timeline lists
exactly parts 3 and 7 to 12 in run order with the right kinds. A planted timeline that leaves out part 3 or marks part 7 rejected
is rejected by the oracle.

**Acceptance Scenarios**:

1. **Given** a finished run with rejected and stopped parts, **When** the timeline is read, **Then** every part not accepted appears once, in run order, marked rejected or stopped, with stage, section, track, bars, kind and error code; accepted parts do not appear.
2. **Given** a run in which every part was accepted, **When** the compose output is read, **Then** it carries no timeline and is byte-identical to today's output.

---

### User Story 2 - See the failure that started the chain (Priority: P1)

When many parts fail in a row, the musician wants the one that started it. The timeline names the earliest cascading failure:
the first part in run order after which no part was accepted, provided the chain holds at least two parts, with its kind, error
code and how many parts followed it.

**Why this priority**: "with earliest cascading failure" of the acceptance sentence.

**Independent Test**: In the planted run, part 7 is the earliest cascading failure (6 parts in the chain, 5 after it); part 3 is
not, because part 4 was accepted. A planted timeline naming part 3, or part 8, is rejected.

**Acceptance Scenarios**:

1. **Given** a run whose last parts all failed from some part on, **When** the timeline is read, **Then** it names that first part, its kind and error code, and the count of parts after it.
2. **Given** a run whose last part was accepted, or whose chain is a single part, **When** the timeline is read, **Then** it says there is no cascading failure.

### Edge Cases

- Rejected and stopped parts mixed in one chain: the chain still starts at its first part, whatever its kind.
- A run with all parts stopped from the first: the first part is the earliest cascading failure.
- A run with no parts (an empty plan): the timeline is empty, there is no cascading failure and the output is unchanged.
- Parts that ran at the same time (several workers): run order is the planned order (stage, then the even batch, then the odd batch, then plan order), not wall-clock time.
- More than 200 timeline entries: all are kept in the data; the text line names only the counts and the cascading failure.
- The timeline reads the run's own report only: it sends nothing and changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The timeline MUST list every part of the run that was not accepted, in run order, each marked by its kind as rejected (an answer arrived and was not accepted: conflict, rejected answer, truncated, refused, loop limit) or stopped (no usable answer: not sent, which includes budget and cancel stops, paused, uncertain, empty timeout, provider error), with stage, section, track, first and last bar, kind and error code.
- **FR-002** (AC-1): Run order MUST be: the order in which the workflow starts the parts: its stages, its batches in a stage, then plan order. The timeline MUST take it from the workflow.
- **FR-003** (AC-1): The timeline MUST name the earliest cascading failure: the first part in run order such that no later part was accepted and the chain from it holds at least two parts, with its kind, error code and the number of parts after it; or say that there is none.
- **FR-004**: The compose output MUST carry the timeline (data and one text line) only when at least one part was not accepted; otherwise it MUST stay byte-identical.
- **FR-005**: The timeline MUST be computed from the run's report only, send nothing and change nothing.

### Key Entities

- **Timeline entry**: run position, stage, section, track, bars, rejected or stopped, kind, error code.
- **Cascading failure**: the entry that starts the chain, the chain length, the number of parts after it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted 12-part run, the timeline holds exactly the 7 not-accepted parts in run order with the right marks (test `backlog.mg_3034.ac01_rejected_and_stopped_listed`).
- **SC-002**: For the planted run, part 7 is named as the earliest cascading failure with 5 parts after it; for a run ending in an accepted part, none is named (test `backlog.mg_3034.ac01_earliest_cascading_failure`).
- **SC-004**: In a compose with one worker whose every answer is rejected, the timeline has the order in which the parts were really checked, which isn't plan order (test `backlog.mg_3034.ac01_real_run_order`); a compose stopped by its time limit lists the parts left (test `cli.compose_progress`).
- **SC-003**: Planted false timelines (a missing entry, a wrong mark, part 3 or part 8 named as the cascade start) are rejected in 4 of 4 (test `backlog.mg_3034.ac01_planted_timeline_rejected`), and an all-accepted compose output carries no timeline while the existing compose tests pass unchanged (test `backlog.mg_3034.ac01_all_accepted_output_unchanged`).

## Assumptions

- A part's kind is the existing window class of the run records; "accepted" is the existing accepted rule.
- The review stage is not part of the timeline (it is not a window).
