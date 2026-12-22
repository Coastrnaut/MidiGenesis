# Feature Specification: Stable request and attempt ids across resume (extends MG-1218)

**Feature Branch**: `feat/r7-g027-song` (no own branch; spec folder `specs/2775-mg-2775-extends-mg-1218-cli-checkpoint-and-resume`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2775, a rule-8 addition to the passed MG-1218 (real_validation CLI checkpoint and resume), source R8-502
(research audit b98 part 5, contract point 3). AC-1: the per-request log keeps stable request and attempt ids across
resume; test `backlog.r8_502.ac01`, which must fail with the planted fault "MG-1218 behaviour reverted to its passed
state". Today the per-request log names each request by the run's send number and the clock, so the same request gets
a different name in a resumed run, and a reader cannot join the lines of one request across the processes of one run.

## Clarifications

### Session 2026-12-22

- Q: What are the two new fields called on each log line? → A: `request_key` (the checkpoint key, for example
  `loop:<window>#1`) and `attempt` (the `--attempt` value); the existing per-process `id` stays beside them.
- Q: Which log lines carry them? → A: In the run's wire log: `dispatch` and `result` lines, and the checkpoint notes
  `loop_replayed`, `uncertain_not_resent` and `replay_refused`; a single-turn answer served from the checkpoint gains a
  `replayed` line with the same two fields, so every request appears in every process that handles it.
- Q: Do single-turn requests in a CLI run, and API-backend runs with a checkpoint, get the fields too? → A: Yes, wherever
  a checkpoint is in use: the fields are additive and the API checkpoint keys stay unchanged; a run without a checkpoint
  writes no `request_key` (there is no stable key to name) and is otherwise unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One request keeps one name across a resume (Priority: P1)

An operator's CLI run stops part-way and is resumed from its checkpoint. Later, a reviewer reads the per-request logs of
both processes and must tell, for every request, what happened to it: answered in the first process, served from the
checkpoint in the second, or left uncertain and never resent. Each request carries the same request id and the same
attempt number in every line of every process that mentions it, so the reviewer joins them without guessing.

**Why this priority**: the research contract requires stable ids so that a resumed run's costs and outcomes are counted
once per request, never twice and never lost.

**Independent Test**: `backlog.r8_502.ac01`, a mock CLI tool-loop run with a checkpoint, then a resume with one answer
removed from the checkpoint (as after a crash), using only the fake CLI programs.

**Acceptance Scenarios**:

1. **Given** a completed first run with a checkpoint, **When** its per-request log is read, **Then** every start line
   and every result line carries a request id and an attempt number, and each request id appears on exactly one start
   line.
2. **Given** the resume of that run, **When** its per-request log is read, **Then** every request it serves from the
   checkpoint is named by the same request id and attempt number as in the first run.
3. **Given** a request whose answer was lost before the resume, **When** the resume refuses to resend it, **Then** the
   refusal line names the same request id and attempt number as the first run's start line.
4. **Given** a run without a checkpoint, **When** its wire log is read, **Then** its lines carry no `request_key` and
   nothing else about the run changes.

### Edge Cases

- A rerun with a new attempt number (`--attempt N+1`, new output folder) is a new attempt, not a resume: its lines carry
  the new attempt number; the request ids are the same logical requests.
- A checkpoint written before this feature has no request ids on its lines; a resume still works and names its requests
  by the same rule (the id is derived from the checkpoint's own request key, not stored separately).
- The API backend's checkpoint keys are not changed by this feature; its log lines gain the same two fields when a
  checkpoint is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every wire-log line of a run with a checkpoint that starts (`dispatch`), answers or fails (`result`),
  serves from the checkpoint (`loop_replayed`, `replayed`) or refuses (`uncertain_not_resent`, `replay_refused`) a
  request MUST carry `request_key` and `attempt`.
- **FR-002**: The request id MUST be the request's checkpoint key (the logical request: its window or role key and its
  ordinal), so it is the same in every process of one run and in every rerun of the same cell.
- **FR-003**: The attempt number MUST be the run's `--attempt` value, the same on every line of one attempt.
- **FR-004**: A resumed run MUST name every request served from the checkpoint, and every request refused as uncertain,
  with the request id and attempt number of the first process.
- **FR-005**: The existing per-process send id MUST stay as it is, so older readers of the log keep working.
- **FR-006**: No request may be sent in the test: only the fake CLI programs run, never a real model, provider or
  `claude`, and no spend.
- **FR-007**: The acceptance test MUST fail when the MG-1218 behaviour is restored (no request id on the lines).

### Key Entities

- **Per-request log**: the run's wire log, one line per start, result, served answer or refusal.
- **Request id**: the stable name of one logical request, equal to its checkpoint key.
- **Attempt number**: the cell attempt of the run (1..99), from the command line.
- **Send id**: the existing per-process name (send number and time); kept for compatibility.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of start, result, served and refused lines of both runs carry a request id and an attempt number.
- **SC-002**: 100% of the requests of the first run are found by their request id in the resume, with an equal attempt
  number (served or refused, none missing).
- **SC-003**: 0 requests sent by the resume for served or uncertain requests (unchanged from MG-1218).
- **SC-004**: The planted fault (request ids removed) makes the test fail (1 of 1).

## Assumptions

- The CLI backend's tool-loop path, which MG-1218 checkpoints per loop, is where the per-request log is written; the
  single-turn CLI path uses the existing checkpoint replay and is covered by the same rule where it writes the log.
- The predecessor MG-1218 is passed.
- Only `tests/tools/real_validation.cpp` and a new test change; the CLI of the product is not touched.
