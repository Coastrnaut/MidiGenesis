# Feature Specification: MG-369 Autonomous mode

**Feature Branch**: `369-mg-369-autonomous-mode`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-369 Autonomous mode: Generate a full song into an isolated draft branch with bounded calls/time/cost and saved progress. Acceptance: no main overwrite; locks apply; explicit start and acceptance policy; explicit promotion. Builds on MG-367/368 (decisions, staging, promotion), MG-340/341 request journal (attempt counts and counted cost), MG-359 sessions."

**Dependency**: MG-368 (safe staging onto a draft and the person's explicit merge into main).

## Clarifications

### Session 2026-12-01

Each answer is a reversible default resolved without input (Round 3 agent rule); none is an owner approval.

- Q: What counts as one "call" against the limit? → A: Every request-journal attempt (MG-340) of the session, whatever its outcome (completed, failed, uncertain, cancelled after the intent). Admission is checked before the intent is recorded, so the count never exceeds the limit.
- Q: Which cost is compared with the limit? → A: The MG-340 journal's counted amount for the session (known costs plus open and uncertain reservations), plus the reservation of the request being admitted. Unknown cost is never treated as zero.
- Q: Does a limit stop pause the session? → A: No status change: the session stays active (the MG-359 pause is the person's action), but the admission check and the task-start gate both refuse while a stop is recorded for the current start version. A new start with higher limits clears it.
- Q: Is the time limit wall-clock or active time? → A: Elapsed time on the injected clock since the first start, persisted; pausing does not stop the clock (conservative: the person can raise the limit).
- Q: What happens to a task whose request was refused? → A: The dispatcher leaves it running and does not send; this feature only refuses and records. MG-370/MG-371 decide what happens to running tasks on pause or cancel.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I start it explicitly with limits I choose (Priority: P1)

A musician wants a full draft of a song without approving every step. The musician starts an autonomous session on a draft branch with explicit limits: the maximum number of provider requests, the maximum elapsed time and the maximum cost, plus an acceptance policy (stage every valid result on the draft, or hold every result for later review). Nothing runs before this explicit start. The start is saved with the plan it covers.

**Why this priority**: autocreator.md section 6: "Autonomous: explicit instruction/limits to generate full-song draft branch".

**Independent Test**: Before the start, starting any task is refused. An agent or the system cannot start the session. After the person's start, tasks can run. The limits, policy, plan digest and start time are listed identically after a reopen.

**Acceptance Scenarios**:

1. **Given** an autonomous session without a start, **When** a task is started, **Then** it is refused.
2. **Given** a start with invalid limits (negative, zero time, beyond the bounds), **Then** it is refused.
3. **Given** an agent, **When** it starts the session, **Then** it is refused.

---

### User Story 2 - It stops at my limits and keeps everything it made (Priority: P1)

While running, the session checks its limits before every provider request. When the request count, the elapsed time since the start or the counted cost (including conservative reservations for requests whose outcome is unknown) would exceed the limit, the request is refused, the stop is recorded with its reason, and no further task starts. Every staged result and every stored candidate stays saved; a restart does not reset the counters or the clock.

**Why this priority**: bounded calls/time/cost and saved progress are the acceptance criteria.

**Independent Test**: Start with a limit of 3 requests. Admit three requests (recorded in the request journal), the fourth is refused with the reason `calls`, the stop is recorded once, and task starts are refused. Reopen: the counters are unchanged and the fourth request is still refused. Separate tests reach the time and cost limits.

**Acceptance Scenarios**:

1. **Given** the call limit is reached, **When** another request is asked for, **Then** it is refused and the reason is `calls`.
2. **Given** a cost limit, **When** the counted cost plus the next reservation would exceed it, **Then** the request is refused with reason `cost`.
3. **Given** a limit was reached, **When** the person starts again with higher limits, **Then** work may continue and the earlier progress is kept.

---

### User Story 3 - It drafts the whole song without touching main (Priority: P1)

With the "stage valid results" policy, every safe result is staged on the draft (as in collaborative mode), a checkpoint of the draft is saved after each staged result, and unsafe results (draft moved, locked material) are held for the person. With the "hold all" policy every result waits for the person. Main never changes until the person promotes the draft explicitly.

**Why this priority**: "no main overwrite; locks apply; explicit promotion".

**Independent Test**: Run the full plan with scripted results. The draft gains one version per staged result and one checkpoint each; main's token is identical throughout. A result touching material the person locked on the draft is held, not staged. Promotion by an agent is refused; the person's promotion produces exactly one merge version on main.

**Acceptance Scenarios**:

1. **Given** policy "stage valid", **When** every task produces a safe result, **Then** every result is staged and main is unchanged.
2. **Given** the person locked a region on the draft after a candidate was made, **When** staging is attempted, **Then** it is held and the draft keeps the lock.
3. **Given** policy "hold all", **When** results arrive, **Then** none is staged; each waits for the person.
4. **Given** a finished draft, **When** the person promotes it, **Then** main gains exactly one version equal to the draft content.

### Edge Cases

- Limits: requests 0..10,000 (0 = offline only: no provider request admitted); time 1..604,800 seconds; cost 0..1,000,000,000 micro-units (0 = no paid request admitted). Unknown provider costs count by their conservative reservation (MG-340), never as zero.
- Elapsed time is measured from the first start with the injected clock and is persisted; a restart never resets it. A later start with new limits keeps the original start time unless the person asks to restart the clock.
- Requests are counted from the session's request-journal attempts, whatever their outcome, so a refused or uncertain request still counts.
- Admission is refused while the session is paused, interrupted, cancelled or completed.
- An autonomous session is always on a draft (MG-359 refuses main targets for this mode).
- A stop is recorded once per reason per start version (repeated refusals do not add records).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An autonomous session MUST NOT start any task before the person's explicit start, which records the limits, the acceptance policy, the plan digest and the start time durably.
- **FR-002**: Only the person MAY start (or restart with new limits) an autonomous session.
- **FR-003**: Before every provider request, the system MUST check the request count, elapsed time and counted cost against the limits and refuse the request when any would be exceeded; a refusal MUST be recorded with its reason and MUST stop further task starts.
- **FR-004**: Progress MUST be saved: staged results are draft versions, each followed by a checkpoint of the draft; stored candidates and decisions persist; counters and elapsed time survive restart.
- **FR-005**: With the "stage valid" policy, safe results MUST be staged on the draft and unsafe ones held for the person; with "hold all" every result MUST wait for the person.
- **FR-006**: Locks MUST apply: a result touching locked material MUST NOT be staged.
- **FR-007**: Main MUST change only through the person's explicit promotion of the draft.
- **FR-008**: The autonomous controls MUST NOT send provider requests themselves, MUST have no Qt or network dependency and MUST behave identically on the in-memory and SQLite stores.

### Key Entities

- **AutonomyLimits**: maximum requests, maximum seconds, maximum cost (micro-units).
- **AcceptancePolicy**: stage_valid | hold_all.
- **AutonomyStart**: version, limits, policy, plan digest, start time, actor.
- **AutonomyUsage**: requests counted, counted cost, elapsed seconds, stop reason (none | calls | time | cost).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each limit test, exactly the configured number of requests (or the cost/time bound) is admitted and 100% of later requests are refused.
- **SC-002**: Main's token is identical before and after an entire autonomous session until the person's promotion.
- **SC-003**: 100% of results touching locked material are held, never staged.
- **SC-004**: After reopen, the start, usage and stop records are identical, and a refused request is still refused.

## Assumptions

- The provider call itself is out of scope (MG-370/MG-371 and the provider layer); this feature provides the admission check the dispatcher calls before recording a request intent (MG-340).
- Staging, held-candidate decisions and promotion reuse the MG-368 rules on the session's draft.
- The explicit start counts as the person's approval of the plan (recorded as an MG-367 plan decision).
