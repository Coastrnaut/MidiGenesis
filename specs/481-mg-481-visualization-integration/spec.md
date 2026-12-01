# Feature Specification: MG-481 Visualization integration

**Feature Branch**: `481-mg-481-visualization-integration`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-481 Visualization integration: Run seeded session with multiple roles, conflicts and restart. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: GUI accurately maps all tasks and preserves history; no fabricated contributions. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-480. This is the integration gate of the agent contribution
visualization phase (MG-467..MG-480). The views read the durable song workspace only: sessions, tasks, assignments,
transitions, stored candidates, conflict records, critique rounds and decisions. This feature runs one seeded, scripted
song session (offline algorithms and scripted mock results only; no real provider) on a real on-disk workspace, with
several roles producing stored candidates, a conflict recorded by the existing rebase check, a failed task and a
retried one, a reordered and a skipped task, a role configuration applied, then drops every in-memory object and
reopens the workspace (the restart rule turns running work into interrupted or uncertain), and checks that every view
maps every durable task exactly once with its true state and provider, that history is identical before and after
reopening, and that no view shows a contribution that has no durable record behind it. Views of MG-467..MG-476 that are
not merged on main at integration time are recorded as divergence notes, not simulated.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which store backs the GUI integration? → A: A real SQLite workspace file in a temporary folder (the studio's store); the Qt-free core check runs the same scenario on the memory store with new service instances as the "restart".
- Q: How is "restart" simulated without killing a process? → A: Every service, panel and store object is destroyed, the file is reopened by a new store instance, and the existing session recovery (restart rule) is applied; a killed-process matrix already exists (MG-356) and is not repeated.
- Q: What counts as history? → A: Per task: transitions, assignment versions, candidate records, conflict records, critique rounds; per session: queue moves, decisions, applied role configurations; per song: role configuration versions.
- Q: Which views are checked? → A: Every merged visualization view at integration time; MG-477..480 here, plus any MG-467..476 view merged on main (otherwise a divergence note).
- Q: What is a contribution? → A: A stored candidate, a conflict record, a measured finding or a task result shown in a view; each must map to a durable record id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every task, exactly once, truthfully (Priority: P1)

After a working session the musician opens the agent views: the filters list every task of the session once with its
real state and provider, the queue shows the same tasks in the stored order, the role settings show the stored
configuration, and the reviewer dashboard shows coverage from the real review tasks.

**Why this priority**: Acceptance - GUI accurately maps all tasks.

**Independent Test**: For the seeded session, the set of (task, state, provider) in each view equals the set read
directly from durable records (0 missing, 0 duplicates, 0 mismatches).

---

### User Story 2 - Close, reopen, same history (Priority: P1)

The musician closes the studio while two tasks are running (one may have sent a request) and reopens the song days
later: the running tasks show as interrupted and uncertain (nothing restarted, nothing sent), and the history of every
task (transitions, candidates, conflict records, decisions, queue moves, role configurations) is the same as before,
plus only the recorded restart transitions.

**Why this priority**: Acceptance - preserves history.

**Independent Test**: A fingerprint of the durable history taken before closing equals the one taken after reopening
except for the restart transitions, which are listed exactly; the views after reopening match the new durable state.

---

### User Story 3 - No fabricated contributions (Priority: P1)

Tasks that produced nothing show no result; only stored candidates, conflict records and measured findings appear;
scripted mock results are labelled as mock; nothing shows progress percentages or invented results.

**Why this priority**: Acceptance - no fabricated contributions.

**Independent Test**: Every contribution shown by a view maps to a durable record id; tasks without candidates have no
contribution shown; mock provenance is labelled.

### Edge Cases

- A view of an unmerged MG-467..476 feature: recorded as a divergence note in the evidence, never simulated.
- Reopening read-only (second instance): views show the same mapping; nothing is written.
- A task with a conflict record: shown as staged for review, never as approved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The integration MUST seed one session with at least four roles producing scripted stored candidates, one
  conflict recorded by the existing rebase check, one failed task retried by the person, one queue move, one skipped
  task, one role configuration saved and applied, and two running tasks at close (one with a recorded dispatch intent).
- **FR-002**: Every merged visualization view MUST list each durable task of the session exactly once with its durable
  state and provider profile.
- **FR-003**: After reopening, the durable history (per-task transitions, candidates, conflict records, decisions,
  queue moves, role configurations) MUST equal the history before closing plus the restart transitions only.
- **FR-004**: No view MUST show a contribution (candidate, result, finding, progress) without a durable record; mock
  results MUST be labelled; no progress percentage.
- **FR-005**: The run MUST make no provider request and leave no provider attempt.
- **FR-006**: Views of features not merged at integration time MUST be listed as divergence notes.

### Non-functional Requirements

- **NFR-001**: The core mapping check runs in the Qt-free core; the GUI check uses a real on-disk workspace.

### Non-goals

- New visualization features; real provider runs; human walkthrough.

### Key Entities

- **History fingerprint**: ordered durable records per task and session.
- **View mapping**: (task, state, provider) rows read from a view.

## Success Criteria *(mandatory)*

- **SC-001**: 0 missing, 0 duplicated and 0 mismatched tasks in every merged view, before and after reopening.
- **SC-002**: History before and after reopening differs by exactly the restart transitions (2 in the fixture).
- **SC-003**: 0 contributions shown without a durable record; 0 provider attempts.

## Assumptions

- The integration runs on mocks and scripted results; it says nothing about real model quality.
- "Restart" means dropping every in-memory object and reopening the workspace file in a new store instance, applying
  the existing restart rule, with no network.
