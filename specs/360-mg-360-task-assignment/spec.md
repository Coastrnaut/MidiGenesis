# Feature Specification: MG-360 Task assignment

**Feature Branch**: `360-mg-360-task-assignment`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-360 Task assignment: Persist role ID, provider profile ID, scope, base revision, constraints and seed. Acceptance: each task is attributable and reassignable without changing approved score."

**Dependency**: MG-359 (durable sessions) is complete on this branch. MG-484 (provider profiles and role routing) is on main.

## Clarifications

### Session 2026-11-30

I resolved these questions autonomously. Each answer is a documented default that can be reversed; none of them is an owner approval.

- Q: Which task states can be reassigned? → A: Queued, ready, failed, interrupted and cancelled. Reassigning a ready task keeps it ready, because its prerequisites are unchanged. A cancelled task stays cancelled. Running, waiting-approval, succeeded and uncertain tasks are never re-attributed: their outcome belongs to the assignment that produced it.
- Q: How far back may the base revision go? → A: The base must be the target branch head, or an ancestor reached by following first parents back at most 1000 steps (the same bound as `history`). Revisions on other branches are refused.
- Q: Are task constraints the same as song constraints? → A: No. Task constraints are intent constraints that apply only to this task, such as a range or an exclusion. They are stored in the task's assignment and never written to the song's envelope. Song constraints remain part of each revision (MG-320).
- Q: Does a seed change count as a reassignment? → A: Yes. Any field change creates a new version. Changing the seed lets the user ask for a different take reproducibly.
- Q: Where does the history live? → A: In append-only `task.assignment` events that have the task as their subject. Each event carries the full assignment, the version, the actor and the reason. The current values are mirrored into the task record in the same write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every task says who does what, on what, and why (Priority: P1)

For each task in a song session, the musician can see the following:

- the role that performs it (one of the 20 role profiles)
- whether it runs offline or on a configured provider profile, such as Claude or a local Qwen server
- the exact musical scope (bars and tracks)
- the version of the song it starts from (base revision)
- the task-level constraints, for example "bass stays below C3"
- the seed

The session also records who set each value, when they set it, and why (autocreator.md section 6: "Each task has role, scope, base revision, read/write footprints, user intent, locks, seed, provider profile, ...").

**Why this priority**: Provenance and reproducibility depend on it, and the per-task provider choice is an approved Round 3 decision.

**Independent Test**: Create a session, then read every task's assignment. Each field is present and valid. Assignment version 1 is recorded with its actor and reason.

**Acceptance Scenarios**:

1. **Given** a new session, **When** its tasks are read, **Then** each task has assignment version 1 with these values: role equal to the kind's default role, provider `offline`, scope equal to the task region, base revision equal to the target branch head, no constraints, and the session seed plus the queue position. The actor and time of the assignment are recorded.
2. **Given** a task, **When** its assignment history is read, **Then** every version shows the actor (user or system), the reason, the time and the full assignment.

---

### User Story 2 - Reassign without touching the music (Priority: P1)

The musician moves the bass task of the chorus from offline to the local Qwen profile. They narrow its bars and add a constraint. The task keeps its identity and history, and nothing in the song changes: no revision is created and no branch head moves. Accepted (approved) work is never altered.

**Why this priority**: This is the acceptance criterion. Changing an assignment must never be a hidden edit of the score.

**Independent Test**: Record the heads of every branch and the stored revision count. Reassign several tasks. The heads and the count are identical, and each reassigned task has version 2 with its actor and reason.

**Acceptance Scenarios**:

1. **Given** a queued or ready task, **When** the user reassigns its provider, scope and constraints, **Then** the task row and the assignment history show version 2. The task state is unchanged. Branch heads and revisions are unchanged.
2. **Given** a running, waiting-approval, succeeded or uncertain task, **When** a reassignment is requested, **Then** it is refused with `orch.assign.state`. Work in flight and approved results are never re-attributed.
3. **Given** a failed or interrupted task, **When** it is reassigned, **Then** the change is accepted. The user can then retry it on the new provider (MG-357 retry).

---

### User Story 3 - Invalid or stale assignments are refused (Priority: P2)

Assignments are validated:

- The role must be one of the 20 built-in profiles.
- The provider must be `offline` or a well-formed opaque profile id (MG-483). A role that never consults a provider must stay offline.
- Bars must be inside 1..100000, with at most 64 tracks named.
- Constraints must be valid intent constraints (at most 32).
- The base revision must exist on the session's target branch history.
- An assignment prepared against an outdated version is refused.
- Agents cannot reassign.

**Why this priority**: Without these checks, a bad assignment could reach a provider or a lock-protected region.

**Independent Test**: Try each invalid case and confirm the typed error. Nothing is stored.

**Acceptance Scenarios**:

1. **Given** the reviewer role (offline only), **When** a provider profile is assigned, **Then** the assignment is refused with `orch.assign.role_offline_only`.
2. **Given** an expected version of 1 while the stored version is 2, **When** an assignment is requested, **Then** it is refused with `orch.assign.stale`.
3. **Given** an agent actor, **When** it reassigns a task, **Then** the request is refused with `orch.assign.actor`.

### Edge Cases

- A provider id that looks like a secret, for example a key-shaped string, does not match the opaque `pp_` + 16-hex format and is refused. Credentials are never stored.
- If the base revision belongs to another branch's history, the assignment is refused with `orch.assign.base`.
- A scope wider than the task's planned region is allowed only when the user widens it explicitly. Scope bars must stay within 1..100000.
- A reassignment that changes nothing is a no-op. No new version is recorded.
- The assignment history survives a close and reopen of the workspace (MG-359 persistence).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every task MUST have exactly one current assignment with these fields:
  - role id
  - provider profile id (`offline` or an opaque `pp_` id)
  - scope (from bar, to bar, optional track names)
  - base revision id
  - task constraints
  - seed
  - version
  - actor, reason and time of the change
- **FR-002**: Session creation (MG-359) MUST record assignment version 1 for every task. The actor is the session creator and the reason is "initial plan".
- **FR-003**: Reassignment MUST be refused for tasks that are running, waiting approval, succeeded or uncertain (`orch.assign.state`). It MUST also be refused when the session is completed or cancelled (`orch.session.closed`).
- **FR-004**: Only the user or the system may assign. Agents MUST be refused (`orch.assign.actor`).
- **FR-005**: The role MUST be a built-in role profile (`orch.assign.role`). A provider MUST be `offline` or match `pp_` + 16 lowercase hex characters (`orch.assign.profile`). A role whose contract never consults a provider MUST be offline (`orch.assign.role_offline_only`).
- **FR-006**: The scope MUST satisfy 1 ≤ from ≤ to ≤ 100000 bars, with at most 64 track names, each 1..64 bytes without control characters (`orch.assign.scope`). Constraints MUST be valid intent constraints with unique ids, at most 32 of them (`orch.assign.constraints`).
- **FR-007**: The base revision MUST exist and MUST be the target branch head or one of its first-parent ancestors (`orch.assign.base`).
- **FR-008**: Each change MUST be checked against the expected current version (`orch.assign.stale`). It MUST be persisted atomically with the task record and an append-only history entry. A change identical to the current assignment MUST store nothing.
- **FR-009**: Assignment changes MUST NOT create revisions, move branch heads or alter any envelope, plan, locks or score.
- **FR-010**: The model MUST be Qt-free and offline, with no provider or network access, and MUST behave identically on the memory and SQLite stores.

### Key Entities

- **TaskAssignment**: role, provider profile, scope (from bar, to bar, tracks), base revision, constraints, seed.
- **AssignmentRecord**: task, version, assignment, actor, reason, time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the tasks in a new 16-task session have assignment version 1, with valid fields and an attributed actor.
- **SC-002**: After 5 reassignments, the branch heads, the revision count and the score of every branch are identical to their values before.
- **SC-003**: Every invalid case listed in User Story 3 and the edge cases is refused with its typed error, and nothing is stored.
- **SC-004**: The assignment history is identical after the SQLite workspace is closed and reopened.

## Assumptions

- Defaults recorded for clarify: tasks that are queued, ready, failed, interrupted or cancelled may be reassigned. Reassigning a cancelled task does not revive it.
- The history is stored as append-only `task.assignment` events, and the current values are stored in the task record. No new table is added (same rationale as MG-359).
- Choosing a provider through the routing table (MG-484) is a caller decision: the resolved profile id is passed in. Consent and availability are checked at dispatch (MG-486+), not when the assignment is made.
