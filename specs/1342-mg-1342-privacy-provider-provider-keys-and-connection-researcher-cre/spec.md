# Feature Specification: MG-1342 Accept on check in the song window tool arm (arm D planner route held for a research ruling)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1342-mg-1342-privacy-provider-provider-keys-and-connection-researcher-cre`)

**Created**: 2026-12-22

**Status**: Draft. AC-1 needs a research ruling (see "Held part"); AC-2 is specified in full.

**Input**: User description: "MG-1342 (CAP-0056, researcher). AC-1 add arm D context-aware planner route (test
backlog.cap_0056.ac01_add_arm_d_context_aware_planner_rout; fail: arm D ignores the context payload and answers from the
brief only). AC-2 accept on check: the harness takes the checked draft byte for byte as the answer (test
backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch; fail: the accept-on-check step is skipped)."

**Context**: In the song experiments the model writes a window of a song (a draft) and may check it with a check tool
before answering. Today, when the check accepts a draft, the model must still send a final answer, which can differ from
the draft it checked, and costs one more request. "Accept on check" ends the attempt at the accepted check and takes the
checked draft, byte for byte, as the window's answer. The plan loop for MGL plans already does this (MG-1953, test
`ai.plan_loop_stops_on_valid`); the song window tool arm does not.

**Held part (AC-1)**: The arm D planner route (the paid request carrying the declared context of the native arm, design in
docs/lab/research-review-audit/design-gap-routes.md section 3) is recorded in the engineering register as "held, no id
until A5" (docs/lab/engineering/backlog.md, 400 USD study hand-off table). MG-1342 AC-1 asks for that route. This needs a
research or owner ruling (has the A5 pilot shown the need, and is MG-1342 the id for it?) before it is specified further.
Until then AC-1 is not planned; its acceptance is recorded here so nothing is lost.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: What counts as an accepted check? → A: A call of the window check tool whose result reports the draft accepted
  (the same acceptance the harness's own validation gives); a check reported as an error or rejected never counts.
- Q: Which bytes are "the checked draft"? → A: The exact draft text the model passed to the accepted check call, with no
  trimming, re-encoding or re-formatting (FR-003).
- Q: How does a researcher turn the setting on? → A: A run option of the song experiment runner, `--accept-on-check yes|no`,
  default `no`; it applies to the tool arm only where the check tool is offered (`--rich-tools yes`), and every other
  use of `yes` is refused with a usage error rather than ignored.
- Q: How is the setting recorded without changing today's records? → A: The run record and each affected window record
  carry `accept_on_check: true` only when it is on; absent means off, so a run without it keeps its bytes (FR-007, SC-002).
- Q: Does the arm D question block the AC-2 work? → A: No. AC-2 is planned and built on its own; AC-1 waits for the
  research or owner ruling and is reported as "needs research ruling".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The checked draft is the answer (Priority: P1)

A researcher runs the song window tool arm with accept on check turned on. When the check tool accepts a draft, the
attempt ends after that tool turn: no further request is sent, and the window's answer is exactly the bytes the check
accepted.

**Why this priority**: The answer the study scores must be the one that passed the check, and an extra request after an
accepted check spends budget and can change the answer.

**Independent Test**: A scripted mock provider (no real model) whose first turn calls the check tool with a draft that is
rejected, whose second turn calls it with a draft that is accepted, and whose third turn (never reached) would answer
with different text. The test reads the window record.

**Acceptance Scenarios**:

1. **Given** accept on check is on, **When** a check accepts a draft, **Then** no further request is sent in that attempt
   and the window's answer equals the accepted draft byte for byte.
2. **Given** accept on check is on, **When** the accepted draft is taken, **Then** the harness's own validation runs once
   on those bytes and accepts them, and the record notes that the answer came from the check.
3. **Given** accept on check is off (the default), **When** a check accepts a draft, **Then** behaviour is exactly as
   today: the model's final answer is taken and checked.
4. **Given** accept on check is on, **When** no check ever accepts a draft, **Then** the attempt ends as today (final
   answer or the limit), with no answer invented from a rejected draft.

---

### User Story 2 - Arm D planner route (Priority: P2, held)

A researcher runs arm D: the paid request carries the declared context that the native arm used, and a reply that
ignores it is detected.

**Why this priority**: Held by the register until a research ruling; recorded so the acceptance is kept.

**Independent Test**: Not specified until the ruling (design-gap-routes.md section 3.4 lists twelve candidate tests).

**Acceptance Scenarios**:

1. **Given** a ruling that releases arm D under this id, **When** the route is specified, **Then** a D request whose
   declared context is missing or differs from the native arm's context bytes fails the run's checks
   (backlog.cap_0056.ac01).

### Edge Cases

- Several checks in one tool turn, more than one accepted: the first accepted check in turn order is taken.
- A check accepts a draft in the same turn as another tool call: the turn's calls all run, then the attempt ends.
- An accepted draft over the output limit or not readable as text: cannot happen (the check rejects it); if the harness
  validation disagrees with the check, the window is quarantined as today, never silently accepted.
- A replayed run from before this feature: replays unchanged (accept on check absent = off).
- The check tool offered without its metric part: accept on check still applies (acceptance is the check's outcome).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song window tool arm MUST offer an accept-on-check setting, off by default; a run, record or replay
  without the setting behaves exactly as today.
- **FR-002**: With the setting on, the attempt MUST end after the tool turn in which a check accepted a draft; no further
  provider request is sent in that attempt.
- **FR-003**: The window's answer MUST then be the exact draft text passed to the accepted check, byte for byte (no
  trimming, re-encoding or re-formatting).
- **FR-004**: The harness's own validation MUST run exactly once on that answer (the same one validation per received
  answer as every arm), and its outcome MUST be recorded; a disagreement quarantines the window.
- **FR-005**: The window record MUST say that the answer came from an accepted check and which call (the order number of that tool call within
  the attempt).
- **FR-006**: With the setting on and no accepted check, the attempt MUST end as today; a rejected draft is never taken.
- **FR-007**: The run record MUST carry `accept_on_check: true` when the setting is on (absent = off, so older and off
  records keep their bytes), so runs with and without it are never pooled unnoticed. The setting applies to the tool arm
  only where the check tool is offered and the run can stop between tool turns; asking for it on another arm, without the
  check tool, or with the backend that runs
  the whole tool loop as one Claude Code process, is refused with a usage error before anything is sent.
- **FR-008**: No provider calls or spend in tests: scripted mocks only, and mocks never count as real models.
- **FR-009** (held, AC-1): The arm D planner route is not built under this specification until a research or owner
  ruling releases it.

### Key Entities

- **Accept-on-check setting**: on or off per run; default off; recorded in the run record.
- **Window answer origin**: final answer or accepted check (with the check's order number).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted run, 0 requests follow an accepted check, and the answer equals the accepted draft in 100% of
  bytes.
- **SC-002**: With the setting off, the window records of the planted run are identical to today's.
- **SC-003**: Every window answer taken from a check is validated exactly once by the harness.
- **SC-004**: 0 provider calls and 0 outbound connections in the tests.

## Assumptions

- "The harness" is the song experiment runner that offers the window check tool (`window_check_draft`).
- The setting is an experiment choice; using it in a registered study arm is a protocol change owned by research.
- Proposed split: MG-1342 = AC-2 (about 3 h); MG-1342-d = AC-1, held (the register estimates the paid routes at about
  16.5 h, MG-1109 territory) until the ruling.
