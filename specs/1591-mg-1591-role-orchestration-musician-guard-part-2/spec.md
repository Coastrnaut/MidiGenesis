# Feature Specification: Optional tasks with a planned fallback in the song task graph (MG-1591)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1591 (CAP-0215, AC-2): "Skipping an optional task lets the dependent task run through its planned
fallback, and a move that is blocked names the missing prerequisite." Test `backlog.cap_0215.ac02_optional_task_fallback`
(fail: the dependent task stays blocked, or the block gives no reason). Scope: the song session task graph, the plan of
role tasks with prerequisites (lead plan, harmony and motif foundation, per-section tasks, review).

## Clarifications

### Session 2026-12-18

- Q: Does a skipped optional task carry its skip through a chain (a task whose only route is another skipped optional task)? → A: Yes, each edge is judged alone: a dependent waits only for its direct prerequisites, so a skipped optional prerequisite is satisfied wherever it appears (default; matches the existing direct-prerequisite readiness).
- Q: Does a failed optional task use its fallback? → A: No. Only the musician's explicit skip (cancelled state) uses the fallback; a failure keeps the dependent blocked so it is not hidden.
- Q: Where is the fallback text shown? → A: In the readiness report's fallback uses and in the start check's allowed message; wording is the plan author's text, never invented.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Skipping an optional task does not stall the plan (Priority: P1)

A plan marks a task optional and states its fallback (for example "motif is optional; without it the melody follows the
chord tones"). The musician skips that task. Every task that waited for it becomes ready and is reported as running
through the planned fallback, naming the skipped task and the fallback text.

**Independent Test**: build a plan where `motif@song` is optional with a fallback and `orchestration@s01` waits for it;
mark `motif@song` skipped and the other prerequisites succeeded; the ready list contains the dependent task, with one
fallback use naming `motif@song` and its fallback text.

**Acceptance Scenarios**:

1. **Given** an optional task with a fallback and a dependent task, **When** the optional task is skipped and every other
   prerequisite succeeded, **Then** the dependent task is ready and the report lists the fallback used.
2. **Given** a required (not optional) task that is skipped, **When** readiness is computed, **Then** the dependent stays
   blocked and the reason names the skipped task and says it is required.
3. **Given** a plan saved with optional tasks, **When** it is saved and loaded again, **Then** the optional flag and fallback
   are kept; a plan without optional tasks saves exactly as before.

### User Story 2 - A blocked move names what is missing (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a task whose prerequisite has not succeeded, **When** the musician tries to start it, **Then** the move is
   refused with code `orch.dag.blocked` and a message naming each missing prerequisite and its state (for example
   "orchestration@s01 waits for harmony@song (queued)").
2. **Given** every prerequisite succeeded or skipped-optional, **When** the musician starts the task, **Then** the move is
   allowed.
3. Each blocked entry of the readiness report carries the same reason text.

### Edge Cases

- An optional task without a fallback text is refused when added (`orch.dag.fallback`); fallback text is 1..200 bytes.
- A fallback text on a required task is refused (`orch.dag.fallback`).
- A failed (not skipped) optional task still blocks: only an explicit skip uses the fallback.
- Unknown task key when starting: `orch.dag.unknown`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A planned task MAY be marked optional with a fallback text (1..200 bytes); a required task has no fallback.
- **FR-002**: Readiness MUST treat a skipped optional prerequisite as satisfied and list each such use as (task, skipped
  prerequisite, fallback text), in plan order.
- **FR-003**: A skipped required prerequisite, or any prerequisite not succeeded, MUST keep the task blocked; each blocked
  entry MUST carry a reason naming every missing prerequisite with its state ("waits for <key> (<state>)", joined by
  "; "), and "<key> was skipped but is required" for a skipped required one.
- **FR-004**: A start check for one task MUST refuse with `orch.dag.blocked` and the same reason, or allow the move.
- **FR-005**: The saved plan MUST keep the optional flag and fallback text; plans without optional tasks are saved byte
  for byte as before.
- **FR-006**: "Skipped" is the cancelled task state set by the musician; no new task state is added.

### Key Entities

- **Planned task**: key, kind, role, region, prerequisites, optional flag, fallback text.
- **Fallback use**: dependent task, skipped prerequisite, fallback text.

## Success Criteria *(mandatory)*

- **SC-001**: In the test plan, the dependent of a skipped optional task is ready (1 of 1) with one fallback use reported.
- **SC-002**: 100% of blocked entries and refused starts name each missing prerequisite and its state.
- **SC-003**: A plan without optional tasks saves identically to before (saved text equal).

## Assumptions

- The default song plan has no optional tasks; plans that use them come from callers that set them.
- Carried rows MG-1592 AC-1, MG-1594 AC-1, MG-1595 AC-2, MG-1598 AC-5 are reported, not implemented here.
