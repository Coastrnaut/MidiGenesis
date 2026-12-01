# Feature Specification: MG-473 Agent handoff view

**Feature Branch**: `473-mg-473-agent-handoff-view`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-473 Agent handoff view: Display input revision, outputs and dependency edges. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Trace actual graph and stale tasks; no hidden chain of thought. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-472. A durable song session (MG-359) already stores its task graph
(tasks and dependency rows), each task's assignment history (role, provider profile, scope and base version, MG-360),
lifecycle transitions (MG-357), stored candidates (MG-363), result outcomes (MG-362 task.result), stale labels (MG-364)
and the person's decisions (MG-367..369). Section 6 of the AutoCreator requires that a provider handoff reads durable
structured musical state, not a prior conversation. This feature adds a read-only view of those handoffs: for every
task, the version it started from, what it produced, which tasks it waited for and which wait for it, and whether its
inputs went stale. It reads stored records only, writes nothing and never shows model reasoning or transcripts.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: What counts as a "handoff"? → A: Every assignment version of a task (version 1 at plan creation, later reassignments by the person or system) plus the structured inputs it reads: its base version and the approved results of its prerequisites. Nothing conversational is handed over or shown.
- Q: Where do edges come from? → A: The stored dependency rows of the session (MG-359), reported as stored; traces use the same stored graph, never a re-planned one.
- Q: When is a task "stale"? → A: When a recorded stale label (MG-364 task.stale) exists for it or for one of its candidates; separately, a task whose base version is not the current head of the session's branch is flagged "behind the branch" (a fact of stored records, not a label). Final tasks are never labelled stale (MG-364 rule) but can be behind.
- Q: How is a candidate's decision determined? → A: The newest mode.decision (subject patch) of the session naming the candidate record: approve, reject or revise; none = undecided. An approval carries its result version.
- Q: May summaries be shown? → A: Only the MG-455 recorded summary of a candidate, under the "Summary supplied with the result" heading with its disclaimer; no transcript, raw response or reasoning text is read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what each task received and produced (Priority: P1)

The musician opens the handoff view of a session and, for each task, sees the song version it was given (its base
version, and whether that is still the current version of the session's branch), its role and provider profile, and
what it produced: stored candidates (with their candidate versions and whether the person approved, rejected or has
not decided), result outcomes that changed nothing or were refused at validation, and the approved version it led to.

**Why this priority**: Core scope - input revision and outputs.

**Independent Test**: On a fixture session with a candidate approved for one task and a candidate pending for another,
every listed field equals the stored records (oracle), and building the view writes nothing.

### User Story 2 - Follow the real dependency graph (Priority: P1)

The musician sees every dependency edge of the session as stored (task waits for task), can trace everything a task
depends on (directly and indirectly) and everything that depends on it, and sees which prerequisites had produced an
approved result when the task started.

**Why this priority**: Acceptance - trace the actual graph.

**Independent Test**: Edges equal the stored dependency rows; upstream and downstream traces equal the oracle computed
from the plan graph; an unknown task key is refused.

### User Story 3 - Spot stale work and see only structured hand-offs (Priority: P1)

Tasks and candidates labelled stale (their inputs changed after they were prepared) are marked with the recorded cause
(changing version and reasons); tasks whose base version is behind the branch are flagged as such. What one task hands
to the next is shown as structured records only (versions, candidate records, summaries supplied with results
labelled as such), never as a model's reasoning or a conversation.

**Why this priority**: Acceptance - stale tasks; no hidden chain of thought.

**Independent Test**: After a manual edit moves the branch and stale labels are recorded, the view lists exactly those
labels and the "behind" flags; no text of the view claims reasoning, thinking or chain of thought, and no transcript
is read.

### Edge Cases

- A session without candidates or outcomes: every task is listed with "nothing produced yet".
- A reassigned task (provider or scope changed): every assignment version is listed with actor, reason and time.
- A damaged record (unreadable candidate, malformed event): reported as a note; the rest of the view is shown.
- Unknown session: error, no partial view.
- Read-only workspace: the view works.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each task the view MUST show key, kind, role, region, lifecycle state, current provider profile and assignment version, and the base version with its sequence number and whether it is the current head of the session's branch.
- **FR-002**: For each task the view MUST list every assignment version (role, provider profile, base version, actor, reason, time) as the hand-off history.
- **FR-003**: For each task the view MUST list its outputs: stored candidates (record, candidate version, draft branch, provider profile, model label, mock flag, decision: approved / rejected / revise requested / undecided, and the approved result version), and result outcomes (accepted / summarized / quarantined with issue codes).
- **FR-004**: The view MUST list every stored dependency edge and, per task, its prerequisites (with their state and approved result versions) and dependents.
- **FR-005**: The view MUST trace upstream (all direct and indirect prerequisites) and downstream (all direct and indirect dependents) of a task, in plan order.
- **FR-006**: The view MUST list recorded stale labels of tasks and candidates (causing version and reasons) and flag tasks whose base version is not the current branch head.
- **FR-007**: Summaries supplied with results MAY be shown, labelled as the result's own statement; no text may present them as reasoning; transcripts and raw responses are never read.
- **FR-008**: Damaged records MUST be reported as notes without stopping the view.
- **FR-009**: A panel MUST show the tasks, the selected task's inputs, outputs, edges and stale labels, keyboard reachable with spoken names and non-colour stale markers, and the full view as text.

### Non-functional Requirements

- **NFR-001**: Building the view stores nothing and contacts no provider; the core part has no Qt and no network.
- **NFR-002**: A 64-task session builds its view in under 2 seconds on the reference host (Release).

### Non-goals

- Changing assignments (MG-360 already does), resolving conflicts (MG-474), graphical node-link drawing (the shell may
  draw the same records later), filtering (MG-477).

### Key Entities

- **Task hand-off**: task identity, base version, assignment history, outputs, prerequisites, dependents, stale labels.
- **Output**: candidate with decision, or result outcome.
- **Edge**: task waits for task (stored row).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of shown fields equal the stored records for the fixture session.
- **SC-002**: Edges equal the stored dependency rows; traces equal the oracle for every task.
- **SC-003**: Every recorded stale label is listed; 0 texts contain reasoning or chain-of-thought claims.
- **SC-004**: Building the view creates 0 records.

## Assumptions

- "Current head" is the head of the session's target branch at the time the view is built.
- A candidate's decision is the newest patch decision of the session that names its record.
- The panel is standalone; the Studio 2.0 shell hosts it later.
