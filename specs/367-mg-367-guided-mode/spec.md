# Feature Specification: MG-367 Guided mode

**Feature Branch**: `367-mg-367-guided-mode`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-367 Guided mode: Require explicit approval of the major plan and each proposed musical patch. Acceptance: No canonical change without user approval; save decisions. Builds on the MG-359 durable session service (mode guided), MG-357 lifecycle (waiting_approval, approve/reject/revise are the user's), MG-358 DAG plan, MG-338 decisions, MG-339 request journal proposals, MG-362..366 ingestion/candidate store/invalidation/conflict resolution/manual-edit sync. Owner amendment 2026-12-01: tool-produced changes are staged proposals only."

**Dependency**: MG-366 (manual edit synchronization) and the session foundation MG-357..MG-361 and MG-362..MG-366 (result ingestion, candidate storage, dependency invalidation, conflict resolution, manual edit synchronization).

## Clarifications

### Session 2026-12-01

Each answer is a reversible default resolved without input (Round 3 agent rule); none is an owner approval.

- Q: Which task moves count as "starting work" that must wait for the plan approval? → A: queued → ready (prerequisites met) and ready → running (start). Cancel and requeue stay allowed, because they never produce work.
- Q: Does a plan approval survive a changed plan? → A: No. Approval is bound to the plan digest (SHA-256 of the canonical task-graph JSON). A different digest is unapproved until a new approval.
- Q: How is a patch decision made atomic with the version it produces? → A: Three ordered steps: the person's compare-and-commit (its own atomic write), the task's lifecycle move, then the decision record and event in one write. A repeated approval after a crash between steps is idempotent: when the target head already holds the candidate's content it records the decision without writing a second version (edge case below).
- Q: May a guided session complete a task that produced no musical change? → A: Yes. Only tasks with a stored candidate need a patch decision; a summarized result (findings only) changes nothing canonical.
- Q: Where are decisions stored? → A: An MG-338 decision record (approve, reject or revise) and one `mode.decision` event per decision, subject = session id, in one store write; listing reads the session's events in order. No new migration.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing starts before I approve the plan (Priority: P1)

A musician starts a guided session for a song. The session proposes its plan: the tasks (form, harmony, motif, per-section parts, orchestration, expression, review), their roles and their order. Before any task may start, the musician sees the plan and approves it, rejects it, or asks for a revision. Until the plan is approved, no task becomes ready or running, so no work is handed to any provider. The decision is saved with the plan it applied to.

**Why this priority**: autocreator.md section 6 says "Guided: every plan and proposed change requires explicit approval". The plan is the first decision of every guided session.

**Independent Test**: Create a guided session with a planned DAG. Try to move any task from queued to ready or from ready to running: refused with `orch.guided.plan_pending`. Record a user approval of the plan. The same move is then accepted. Reload the session: the approval is still there, with the plan digest it applied to.

**Acceptance Scenarios**:

1. **Given** a guided session whose plan is not approved, **When** the system tries to start a task, **Then** it is refused and nothing is stored.
2. **Given** the same session, **When** an agent or the system tries to approve the plan, **Then** it is refused with `orch.guided.not_permitted`.
3. **Given** a plan approval, **When** the workspace is closed and reopened, **Then** the session reports the plan as approved, with the same decision id, actor, rationale and plan digest.
4. **Given** a plan the musician rejected or sent back for revision, **When** a task start is attempted, **Then** it is still refused.

---

### User Story 2 - Every musical patch waits for my approval (Priority: P1)

A task produces a validated musical result, stored as a candidate (MG-363) on its own candidate draft branch. In guided mode the result never lands on the session's target branch by itself: the task waits for approval. The musician approves, rejects or asks for a revision of each patch. Only an approval changes the target branch, as the musician's own compare-and-commit against the candidate's base version. Every decision is saved.

**Why this priority**: This is the acceptance criterion: no canonical change without user approval.

**Independent Test**: Run a guided session with a mock role result for three tasks. After each result the target branch head is unchanged and each task is waiting approval. Approve one, reject one, send one back for revision. The target branch gains exactly one version, whose content is the approved candidate. The rejected task is failed and the revised task is queued again. Three decisions are stored and survive a reopen.

**Acceptance Scenarios**:

1. **Given** a task with a stored candidate, **When** the system or an agent tries to complete the task without approval, **Then** it is refused with `orch.guided.approval_required`.
2. **Given** a waiting task and its candidate, **When** an agent or the system tries to decide it, **Then** it is refused and the target branch is unchanged.
3. **Given** the musician approves a candidate prepared against an older version of the target branch, **Then** the commit is refused as stale (the person's edit is never overwritten) and no decision is stored.
4. **Given** a rejected patch, **Then** the target branch is unchanged and the candidate stays stored for inspection.

---

### User Story 3 - A complete, honest decision log (Priority: P2)

Every decision (plan or patch; approve, reject or revise) is stored durably with its id, the actor (always the person), the rationale the person typed, the base version, the resulting version for an approval, the task and candidate it concerned, and the time. The log is append-only and can be listed in order after a reopen.

**Why this priority**: autocreator.md section 6 asks for "accept/reject/revise ... saved status"; MG-338 keeps decisions with the version they produced.

**Independent Test**: Make five decisions, reopen the workspace, list the session's decisions: five entries, same order and fields; each approval names the version it produced, which exists on the target branch.

**Acceptance Scenarios**:

1. **Given** decisions recorded on the SQLite workspace, **When** it is reopened, **Then** the decision list is identical.
2. **Given** a failed store commit while recording a decision, **Then** nothing of that decision is visible.

### Edge Cases

- A session that is not in guided mode is refused by the guided controls (`orch.guided.mode`); its own mode rules apply (MG-368, MG-369).
- A plan changed after approval (a different plan digest) is no longer approved: the next start is refused until the new plan is approved.
- Decisions are allowed while the session is active, paused or interrupted (deciding sends nothing); they are refused on a cancelled or completed session (`orch.session.closed`).
- A candidate of another session, or of a task that is not waiting approval, is refused (`orch.guided.candidate`).
- A candidate whose integrity check fails (MG-363 `cand.integrity`) is refused and nothing is committed.
- A summarized result (findings, no musical change) may complete its task without a patch decision, because it changes nothing.
- If the process stops after the person's commit but before the decision is recorded, the version exists and is the person's own commit. Repeating the approval finds the candidate content already at the head and records the decision without a second version.
- Rationale is limited to 2000 bytes without control characters other than tab.
- A read-only workspace refuses every decision.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a guided session, the system MUST refuse to make any task ready or running until the person has approved the session's current plan. The plan is identified by a digest of its canonical task graph.
- **FR-002**: Plan decisions MUST be approve, reject or revise; only the person may make them. Only the newest decision for the current plan digest counts.
- **FR-003**: In a guided session, a task with a stored musical candidate MUST NOT be completed without the person's approval of that candidate; it waits for approval.
- **FR-004**: The person's patch decision MUST be approve, reject or revise:
  - approve: the candidate becomes a new version of the target branch through the person's compare-and-commit against the candidate's base version (stale bases are refused), and the task becomes succeeded;
  - reject: no version is written, the task becomes failed;
  - revise: no version is written, the task is queued again.
- **FR-005**: No agent or system actor MAY make a plan or patch decision; the guided controls MUST refuse them before anything is written.
- **FR-006**: Every decision MUST be stored durably and atomically (one store write per decision record) with id, subject (plan or patch), choice, actor, rationale, plan digest, task, candidate, base version, resulting version (approval only) and time, and MUST be listable in order after reopen.
- **FR-007**: The target branch MUST change only through an approved patch decision during a guided session; ingesting, storing and listing candidates MUST leave it unchanged.
- **FR-008**: The guided controls MUST work on the in-memory reference store and the SQLite store, with no Qt, no network and no provider in the controlling component.
- **FR-009**: The guided controls MUST never send, queue or retry provider work; they only decide and record.

### Key Entities

- **PlanDigest**: SHA-256 of the canonical JSON of the session's task graph.
- **GuidedDecision**: id, subject (plan | patch), choice (approve | reject | revise), actor, rationale, plan digest, task (patch), candidate record hash (patch), base revision, result revision (approval), time.
- **GuidedStatus**: the session's current plan digest, whether it is approved, the decision log, and the tasks waiting for a patch decision with their candidates.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the guided scenario with three candidates, the target branch gains exactly 1 version (the 1 approval) and 0 versions from ingestion, storage, rejection or revision.
- **SC-002**: 100% of agent and system attempts to decide a plan or a patch, or to start work before plan approval, are refused with nothing stored.
- **SC-003**: After a reopen of the SQLite workspace, 100% of the recorded decisions are listed identically.
- **SC-004**: 0 provider calls are made by the guided controls in every scenario.

## Assumptions

- Decisions are stored as MG-338 decision records plus one append-only `mode.decision` event per decision whose subject is the session; no new schema migration.
- The person's approval uses the MG-363 candidate approval (MG-329 compare-and-commit) on a document bridge attached to the session's target branch.
- The plan is the MG-358 task graph stored by the MG-359 session; a revise decision on the plan asks the lead to propose a new plan, which is out of scope here.
- GUI approval dialogs come with the composer workspace phase; this feature provides the durable, tested core controls.
