# Feature Specification: See what an interrupted run left, and trace a failed run to its step and role

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2538 (additions to MG-494): "AC-1: first-copy finalize retry; compose info interrupted true with incomplete branches; step/role
trace of a failed run | AC-2: documented distinction between the older backoff proposal and the later no-resend policy | AC-3: a chain that
separately labels dispatch, response, candidate, applied revision, duplicates and unknowns | AC-4: typed uncertainty plus unchanged
revision count and no duplicate edit | AC-5: loop success is insufficient evidence of multi-stage recovery"

## Background

MG-494 lists every request, pause and tool loop that waits for a decision after a restart. It does not show how a run got there.

What works already and only needs a named check:

- **First copy kept.** When the end of a run is written a second time, the earlier result file is renamed, never replaced (MG-1134).
- **Typed uncertainty.** A request that was sent and not answered is "unknown"; it changes no version and is not sent again (MG-341).

What is missing:

- `info` says nothing when the last session ended without closing the song, nor which drafts that session left (only the library list
  has a sentence about it).
- No place shows, per role and step, what was sent, answered, turned into a candidate and applied. "The loop finished" can be mistaken for
  "the work is in the song".
- Two retry rules exist, an older one inside one call and a later one for stored requests. Their difference is not written down in one
  place, and nothing compares the text with the behaviour.

## Clarifications

### Session 2026-12-21

- Q: Which drafts are "incomplete"? → A: The active drafts written since the interrupted session started; older work is not suspect
  (FR-002).
- Q: Is the trace part of the default answer? → A: No, it is asked for by an option; the interrupted state is always shown (FR-001,
  FR-003).
- Q: When is a run recovered? → A: Only when every task that was not ended by a person has a version in the song (FR-006).
- Q: Does the trace start the work again? → A: No; it names the place, the person decides (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that a run was interrupted (Priority: P1)

A person starts a compose, the computer stops, and the person asks for information about the song.

**Why this priority**: without it the half-made drafts look like finished proposals.

**Independent Test**: compose, mark the session as not closed, ask for information; then the same with a closed session.

**Acceptance Scenarios**:

1. **Given** a compose whose session was not closed, **When** information is asked for, **Then** the answer says interrupted, why, and
   names the drafts that this session wrote.
2. **Given** a compose that ended normally, **When** information is asked for, **Then** it is not interrupted and no draft is named.
3. **Given** a session that is running now, **When** information is asked for, **Then** the song is in use, not interrupted.

### User Story 2 - Trace a failed run (Priority: P1)

After a failed or interrupted run a person asks which role was at which step, and where to go on.

**Why this priority**: three of the five criteria are answered by this trace.

**Independent Test**: stored runs with a known history, compared with a table written by hand.

**Acceptance Scenarios**:

1. **Given** a run with an applied, a failed and an unanswered request, **When** the trace is asked for, **Then** every request is one
   step with role, sent or not, answer, candidate, applied version, duplicate and unknown, each as its own field.
2. **Given** an unanswered request that was sent again on the person's order, **When** the trace is asked for, **Then** the second step is
   marked as a possible duplicate of the first, and the first stays unknown.
3. **Given** a tool loop that finished without a version in the song, **When** the trace is asked for, **Then** the run is not
   recovered and the place to go on is that step.
4. **Given** several unfinished steps, **When** the trace is asked for, **Then** the place to go on is the earliest one.

### User Story 3 - Know the two retry rules (Priority: P2)

A person reads which failures are repeated without asking.

**Why this priority**: it is documentation, but a wrong table could cost money.

**Independent Test**: compare every row of the table with the behaviour of both rules.

**Acceptance Scenarios**:

1. **Given** the guide, **When** each kind of failure is looked up, **Then** both rules are stated and match the behaviour.

### Edge Cases

- No session was ever recorded for the song: not interrupted.
- A draft older than the interrupted session, or an archived one, is not named.
- A role with no request yet: listed as a step that was not sent.
- The person abandoned the unanswered request: it stays unknown in the trace, and is not the place to go on.
- A request that provably never left the computer is "not sent" and a repeat of it is no duplicate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Information about a song MUST say whether the last session ended without closing it or left unfinished tasks, and the reason.
- **FR-002**: When the last session ended without closing the song, information MUST name every active draft that was written since that
  session started; otherwise the list MUST be empty.
- **FR-003**: On request, information MUST add a trace: one step per request or tool-loop turn, in order of tasks and then of time, with
  session, role, task state, sent, answer (none, incomplete, complete), candidate, applied version, duplicate of which step, unknown, and
  the recorded state.
- **FR-004**: A step MUST be marked as a duplicate only when an earlier step of the same task with the same content was sent too.
- **FR-005**: The trace MUST name the earliest unfinished step: the last step of the first task that has no applied version and was not
  approved, cancelled, rejected, skipped or abandoned.
- **FR-006**: A run MUST count as recovered only when no such step exists. A finished tool loop alone MUST NOT make it recovered.
- **FR-007**: Asking MUST NOT write, send, retry or decide anything, and MUST NOT show request or answer text.
- **FR-008**: The guide MUST hold one table of the failure kinds with both retry rules, and a check MUST compare it with the behaviour.
- **FR-009**: Named checks MUST prove the existing behaviour: the first result file is kept when the end of a run is written again; an
  unanswered request leaves the number of versions as it was; applying one answer twice makes one version.

### Key Entities

- **Trace step**: see FR-003.
- **Trace**: steps, place to go on or none, recovered or not.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the checked histories 100% of the steps match the table written by hand, and 100% of planted wrong tables (unknown shown
  as answered, applied version missing, duplicate not marked, loop success taken as recovery) are found.
- **SC-002**: The three sessions of story 1 give the three written answers.
- **SC-003**: All rows of the retry table match; a planted wrong row is found.
- **SC-004**: The number of versions is the same before and after an unanswered request, and one higher after its answer is applied twice.

## Assumptions

- "Compose info" is the `info` command of the song project; there is no separate one.
- An interrupted session is recognised by its own record in the project (MG-331); a check may write that record instead of stopping a
  process, because the record is all that a stopped process leaves.
- Continuing is still the person's decision through the existing choices (MG-494); this feature shows the place only.
