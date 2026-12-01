# Feature Specification: MG-358 Task DAG

**Feature Branch**: `358-mg-358-task-dag`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-358 Task DAG: Plan dependencies for form, harmony, motif, bass, rhythm, orchestration, expression and review by region. Acceptance: cycle detection, prerequisite and independent task tests. Qt-free model on top of the MG-357 lifecycle: graph of planned tasks keyed by stable plan keys, refusal of cycles with the cycle path, deterministic topological order, ready set from lifecycle states, independence query, and a default song plan builder (kind precedence restricted to overlapping regions) mapping each kind to one of the 20 existing role profiles. Persistence of edges uses the existing workspace task_dependencies table in MG-359."

**Dependency**: MG-357 (task lifecycle) is done on this branch. MG-359 persists the planned tasks and their edges.

## Clarifications

### Session 2026-11-30

Each answer below is a documented, reversible default that I resolved autonomously. None of them is an owner approval.

- Q: Does rhythm wait for harmony? → A: No. Rhythm needs only form. This keeps bass and rhythm of a section independent, so they can run in parallel. The plan still schedules orchestration after both.
- Q: Is the motif song-wide or per section? → A: Song-wide, the "harmonic/motif foundation" of section 6. A caller can add section motif tasks, and the overlap rule keeps their edges correct.
- Q: Can a duplicate edge be added twice? → A: It is idempotent. Adding it again succeeds and stores nothing new, because the stored table has a primary key on (task, depends_on).
- Q: What counts as satisfied for a prerequisite? → A: Only `succeeded`. Waiting approval does not count, because unapproved work must not be built upon. Every other state blocks.
- Q: Can the plan change once tasks exist? → A: Yes. Tasks and edges can be added, as long as no cycle results. Removing tasks and re-planning is out of scope for this feature (MG-360 reassigns, and later features re-plan).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song plan as a dependency graph, not 20 chats (Priority: P1)

A musician starts a song with a form of sections (for example intro, verse, chorus). The app plans the work as one graph (autocreator.md section 6): form first, then harmony, then motif. Per section, it plans bass and rhythm, then orchestration, then expression. A final review comes last. Each task names its kind, its region (the whole song or one section's bars) and the existing role profile that does it.

**Why this priority**: The section 6 pipeline (lead plan, then harmonic and motif foundation, then independent track and section tasks, then orchestration and expression, then critique) is the durable DAG. It replaces "20 independent chats".

**Independent Test**: Build the default plan for a three-section form. Then check the task count, every edge, the kind-to-role mapping, and that the graph has no cycle.

**Acceptance Scenarios**:

1. **Given** three sections, **When** the default plan is built, **Then** it has 3 song-wide foundation tasks (form, harmony, motif), 4 tasks per section (bass, rhythm, orchestration, expression) and 1 song-wide review, which is 16 tasks.
2. **Given** that plan, **When** the bass task of the verse is inspected, **Then** its prerequisites are exactly harmony and motif (song-wide). It does not depend on the verse rhythm task or on any other section.
3. **Given** that plan, **When** the review task is inspected, **Then** it depends on the expression task of every section.

---

### User Story 2 - Cycles are refused (Priority: P1)

A plan must always be executable. Adding a dependency that would close a loop (A needs B, B needs C, C needs A) is refused. The message names the loop, so the plan never deadlocks.

**Why this priority**: A cycle would make tasks wait forever and hide work. Cycle detection is the stated acceptance test.

**Independent Test**: Add A→B and B→C, then try C→A. The last edge is refused with `orch.dag.cycle`, the message lists the loop path, and the graph is unchanged. A self-dependency is refused too.

**Acceptance Scenarios**:

1. **Given** the edges A needs B and B needs C, **When** C needs A is added, **Then** it is refused with the path `A -> B -> C -> A` in the message, and the edge set is unchanged.
2. **Given** a graph loaded from stored edges that contains a cycle, **When** it is validated, **Then** validation fails with `orch.dag.cycle` and a deterministic cycle path.

---

### User Story 3 - What can run now, and what can run side by side (Priority: P1)

Given each task's lifecycle state (MG-357), the app lists the tasks that may become ready: queued tasks whose prerequisites have all succeeded. It can also say whether two tasks are independent, meaning neither depends on the other directly or indirectly, so they may run in parallel on different regions.

**Why this priority**: The prerequisite and independence tests are the acceptance criteria. Readiness feeds the queued→ready move.

**Independent Test**: In the default plan, with form, harmony and motif succeeded, the ready set is exactly bass and rhythm of every section. Bass of the verse and rhythm of the verse are independent. Orchestration of the verse is not independent of bass of the verse.

**Acceptance Scenarios**:

1. **Given** no task has succeeded, **When** the ready set is computed, **Then** it contains only form.
2. **Given** a prerequisite that is failed, waiting approval or uncertain, **When** the ready set is computed, **Then** the dependent task is not included and is reported as blocked by that prerequisite.
3. **Given** two tasks in different sections at the same stage (for example bass of intro and bass of chorus), **When** independence is queried, **Then** they are independent.

### Edge Cases

- A duplicate plan key, an unknown key in a dependency, or a dependency on itself is refused (`orch.dag.duplicate`, `orch.dag.unknown`, `orch.dag.self`).
- Plans are bounded: at most 512 tasks, at most 64 prerequisites per task, at most 64 sections. Bars are 1..100000, and a region's start is at most its end (`orch.dag.limit`, `orch.dag.region`).
- A section with zero bars, or sections that overlap each other, is refused by the plan builder (`orch.dag.region`).
- An empty form (no sections) still plans form, harmony, motif and review, which are song-wide.
- A cancelled prerequisite never makes its dependents ready. It blocks them until the user changes the plan.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST define eight task kinds with stable names: `form`, `harmony`, `motif`, `bass`, `rhythm`, `orchestration`, `expression`, `review`.
- **FR-002**: Each kind MUST map to one of the 20 existing role profiles: form→form_specialist, harmony→harmony_specialist, motif→melody_specialist, bass→bass_specialist, rhythm→rhythm_specialist, orchestration→orchestrator, expression→expression_specialist, review→reviewer.
- **FR-003**: A region MUST be either the whole song or a section (label plus 1-based inclusive start and end bar). Two regions overlap when they share at least one bar. The whole song overlaps everything.
- **FR-004**: A planned task MUST have a stable plan key, matching `[a-z0-9][a-z0-9_.:@-]{0,95}` and unique in the plan, plus a kind, a region and a role.
- **FR-005**: Adding a dependency MUST refuse unknown keys, self-dependencies, duplicates (which are idempotent and not stored twice) and any edge that would create a cycle. Every refusal leaves the graph unchanged. A cycle refusal names the loop path.
- **FR-006**: Validating a graph built from stored data MUST detect any cycle and report one deterministic cycle path.
- **FR-007**: The topological order MUST be deterministic: among tasks that are available, the one added first comes first.
- **FR-008**: The ready computation MUST return, in topological order, the tasks that are queued and whose prerequisites have all succeeded. For each queued task that is not ready, it MUST say which prerequisites block it.
- **FR-009**: The independence query MUST return true only when neither task is reachable from the other.
- **FR-010**: The default plan builder MUST create the tasks of User Story 1. It MUST derive edges from a kind precedence table, restricted to tasks whose regions overlap:
  - harmony needs form
  - motif needs form and harmony
  - bass needs harmony and motif
  - rhythm needs form
  - orchestration needs harmony, motif, bass and rhythm
  - expression needs orchestration
  - review needs expression
- **FR-011**: The graph MUST export deterministically as JSON (tasks in order, with their prerequisites). MG-359 stores those edges in the workspace task-dependency table.
- **FR-012**: The model MUST be pure and deterministic, with no clock, storage, network or provider.

### Key Entities

- **TaskKind**: one of the eight kinds, with its role.
- **Region**: song-wide, or a section (label, start bar, end bar).
- **PlannedTask**: plan key, kind, region, role, prerequisites (plan keys).
- **TaskGraph**: an ordered set of planned tasks plus their edges. It always has no cycles.
- **ReadyReport**: the ready keys, plus the blocked keys with their blocking prerequisites.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In tests, 100% of attempted cycle-closing edges (direct, three-step and long chains) are refused, the loop path is named, and the graph is unchanged.
- **SC-002**: The default plan for N sections has exactly 4 + 4N tasks, and every edge in it is justified by the precedence table and the region overlap, for N = 0, 1, 3 and 8.
- **SC-003**: The ready set matches the expected keys at every step of a full simulated run in which tasks succeed one stage at a time.
- **SC-004**: The independence query agrees with an independent reachability oracle on every pair of tasks in the 3-section plan.
- **SC-005**: The model builds, and its check passes, in the Qt-free core build.

## Assumptions

- Defaults recorded for clarify:
  - rhythm depends only on form, so bass and rhythm of a section can run in parallel.
  - The motif is song-wide.
  - Transition and counterpoint roles are not planned by default. Callers can add tasks of any kind, and the precedence rule still applies to them.
- Section labels are display data. The plan keys of section tasks use a positional index (`bass@s01`), so renaming a section never changes a key.
- The graph is a plan. Task states come from MG-357, and the stored task ids come from MG-359.
