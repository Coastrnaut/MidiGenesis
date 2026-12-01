# Feature Specification: MG-368 Collaborative mode

**Feature Branch**: `368-mg-368-collaborative-mode`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-368 Collaborative mode: Approve user-defined milestones; auto-stage safe candidates within the session's draft branch. Acceptance: main version remains unchanged until an approved merge; milestones persisted. Builds on MG-367 guided controls (plan digest, mode.decision records), MG-359 sessions (collaborative sessions target a draft, never main), MG-363 candidate store, MG-365 conflict resolution."

**Dependency**: MG-367 (guided mode: plan digest and the person's decision records).

## Clarifications

### Session 2026-12-01

Each answer is a reversible default resolved without input (Round 3 agent rule); none is an owner approval.

- Q: What makes a candidate "safe" to stage without the person? → A: All of: its MG-362 ingestion was accepted (scope, lock invariant, footprint inside the task scope); its base revision equals the current head of the session's draft branch; the workspace commit as `agent:<role>` with kind agent_patch succeeds (the service re-checks locks and refuses main). Anything else is held for the person.
- Q: Is the plan approval of MG-367 also required in collaborative mode? → A: Yes. autocreator.md section 6 says "approve plan and milestones"; milestones are defined after the plan is approved and are bound to its digest.
- Q: What does rejecting a milestone do? → A: It records the decision and keeps the next milestone locked; the person may then retry or revise individual tasks (MG-357 user moves) and decide again. Revise is the same with a different recorded intent. Nothing is undone automatically.
- Q: How is the merge into main recorded? → A: One person's merge version on main (first parent = main head the person saw, second parent = draft head, content = draft head) carrying an MG-338 promote decision in the same transaction, plus a `mode.decision` event of subject `promotion`.
- Q: Can staging happen while the session is paused? → A: No. The MG-359 rule already refuses agent and system task moves on a paused session; staging is refused with `orch.session.paused` before any write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I set the milestones and approve each one (Priority: P1)

A musician starts a collaborative session on a draft branch. After approving the plan, the musician divides the planned tasks into ordered milestones, for example "Foundation" (form, harmony, motif), "Parts" (bass and rhythm for every section) and "Polish" (orchestration, expression, review). Work on a milestone may start only after every earlier milestone has been approved by the musician. When all tasks of a milestone are finished, the milestone waits for the musician's approval, rejection or request for revision. Milestones and every decision are saved and come back after a reopen.

**Why this priority**: autocreator.md section 6: "Collaborative: approve plan and milestones".

**Independent Test**: Define three milestones covering every planned task. Starting a task of milestone 2 is refused until milestone 1 is approved. Milestone 1 cannot be approved while one of its tasks is unfinished. After approval, milestone 2 opens. After a reopen the milestones, their order, their tasks and the decisions are identical.

**Acceptance Scenarios**:

1. **Given** milestones defined by the person, **When** a task of the second milestone is started before the first is approved, **Then** it is refused.
2. **Given** a milestone with an unfinished task, **When** the person approves it, **Then** it is refused.
3. **Given** an agent or the system, **When** it defines milestones or decides a milestone, **Then** it is refused.
4. **Given** milestones that leave a planned task out or list it twice, **When** they are defined, **Then** they are refused.

---

### User Story 2 - Safe results land on the draft by themselves; main never moves (Priority: P1)

Inside an open milestone, every validated result whose base is still the head of the session's draft branch is staged onto that draft automatically as the agent's version, and the task completes. A result that is no longer safe (the draft moved since the task started, or the change touches a locked region) is not staged: the task waits for the musician's decision. Main does not change at any time during the session.

**Why this priority**: the acceptance criterion and the "safe work on isolated draft branch" rule.

**Independent Test**: Run the session through all milestones with scripted results. The draft gains one version per staged result. Main's version token is identical before and after the whole session. A result prepared against an older draft head is held for review instead of being staged.

**Acceptance Scenarios**:

1. **Given** a safe candidate, **When** it is auto-staged, **Then** the draft gains exactly one version with the candidate's content, attributed to the task's role, and main is unchanged.
2. **Given** a candidate whose base is no longer the draft head, **When** auto-staging is attempted, **Then** nothing is written and the task waits for approval.
3. **Given** a held candidate, **When** the person approves it, **Then** it is committed to the draft by the person against its own base (stale bases are refused, the person's work is never overwritten).

---

### User Story 3 - Merge into main only when I approve it (Priority: P1)

When all milestones are approved, the musician merges the draft into main explicitly. The merge is the person's own compare-and-commit against the main version the person saw; it records a promotion decision. Before that, any attempt to merge is refused.

**Why this priority**: "main remains protected"; "merge explicitly".

**Independent Test**: Try to merge with an unapproved milestone: refused, main unchanged. Approve all, merge: main's content equals the draft head, one decision recorded. A merge prepared against an outdated main is refused.

**Acceptance Scenarios**:

1. **Given** an unapproved milestone, **When** the person merges, **Then** it is refused and main is unchanged.
2. **Given** every milestone approved, **When** an agent or the system merges, **Then** it is refused.
3. **Given** every milestone approved, **When** the person merges against the current main, **Then** main gains exactly one version equal to the draft content.

### Edge Cases

- Milestone names are 1..64 characters without control characters, unique, at most 32 milestones; every planned task in exactly one milestone.
- Milestones can be redefined only while no task has started (every task queued); later redefinition is refused (`orch.collab.milestones_locked`).
- A collaborative session must have its plan approved (as in guided mode) before milestones can be defined and before any task starts.
- A summarized result (no musical change) completes its task without staging.
- A failed store write leaves neither a staged version nor a task move visible (the stage and the move are separate atomic steps; a repeat after a stop between them finds the content already on the draft and only records the move).
- Sessions in another mode are refused by the collaborative controls (`orch.collab.mode`).
- A cancelled or completed session refuses milestone decisions and merges.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to define ordered, named milestones that partition the session's planned tasks; definitions MUST be stored durably and survive reopen.
- **FR-002**: A task MUST NOT become ready or running unless the plan is approved and every milestone before the task's milestone is approved.
- **FR-003**: A milestone decision (approve, reject, revise) MUST be the person's; approval MUST require every task of the milestone to be final (succeeded or cancelled).
- **FR-004**: The system MUST stage a validated candidate onto the session's draft branch automatically only when it is safe: the candidate's base is the current draft head and the commit passes the workspace's lock and validation checks. The task then completes.
- **FR-005**: An unsafe candidate MUST NOT be staged; its task MUST wait for the person's decision (approve, reject, revise), with approval committed by the person against the candidate's base.
- **FR-006**: Nothing in collaborative mode MAY write main except the person's explicit merge, which MUST require every milestone approved and MUST be a compare-and-commit against the main version the person saw.
- **FR-007**: Every milestone definition, milestone decision, staging and merge MUST be recorded durably with actor, time and the versions involved.
- **FR-008**: The collaborative controls MUST never send, queue or retry provider work, MUST have no Qt or network dependency, and MUST behave identically on the in-memory and SQLite stores.

### Key Entities

- **Milestone**: name, ordinal, task keys.
- **MilestonePlan**: the ordered milestones, the plan digest they cover, version number, actor, time.
- **MilestoneStatus**: open (earlier milestones approved), locked (an earlier one is not approved), ready for review (all tasks final), approved, rejected, revise requested.
- **StagingRecord**: task, candidate, draft version produced, author role, time.
- **Promotion**: draft head merged, main version produced, the person's decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across a full collaborative session, main's version is identical before and after every step until the approved merge (100% of checks).
- **SC-002**: Every safe candidate (100%) is staged exactly once; every unsafe candidate (100%) is held with no write.
- **SC-003**: After reopen, 100% of the milestone definitions and decisions are identical.
- **SC-004**: 100% of agent and system attempts to define or decide milestones or to merge are refused with nothing stored.

## Assumptions

- Milestones partition plan tasks by key; they do not change the plan itself.
- Staged versions are made by the task's role (`agent:<role>`) on the draft; the workspace already refuses agent writes to main.
- The merge is a person's merge version on main whose second parent is the draft head.
- Decisions use the MG-367 `mode.decision` records with new subjects `milestone` and `promotion`.
