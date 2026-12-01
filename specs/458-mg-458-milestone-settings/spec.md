# Feature Specification: MG-458 Milestone settings

**Feature Branch**: `worktree-agent-a7f7444ad5f4fe8bf` (spec directory `458-mg-458-milestone-settings`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-458 Milestone settings: Set guided/collaborative/autonomous policy and milestones before
run. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data
ownership and acceptance: Explicit permission boundaries; change applies to future tasks only. Preserve existing
functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 6 ("Guided: every plan and proposed change requires explicit approval.
Collaborative: approve plan and milestones; safe work on isolated draft branch within policy; review major decisions and
merge explicitly. Autonomous: explicit instruction/limits to generate full-song draft branch; no changes to accepted main
until user promotes, locks and exclusions always enforced") and section 1 (three composition modes, owner selected).
Builds on MG-359 sessions (mode, target branch; main accepts only guided), MG-367 guided mode, MG-368 collaborative
milestones (defined only before any task moved; plan approval first) and MG-369 autonomy limits and acceptance policy.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where are policy versions stored? → A: As append-only `run.policy` records on the session in the workspace (no new
  tables); the mode itself stays the MG-359 session mode and milestones stay the MG-368 milestone records, so existing
  mode rules keep working; the policy record adds version, limits, acceptance policy, statements and kept tasks.
- Q: Which tasks keep their earlier policy at a change? → A: Tasks running, waiting for review or uncertain at the
  change (they have started producing an outcome); queued, ready, failed, interrupted and final tasks do not. A kept task
  that later moves to ready again (a new start) uses the policy current at that start.
- Q: Which existing decision follows the effective policy? → A: Staging a validated result: a task whose effective
  policy is guided (or autonomous with "hold all") is held for review; otherwise the current mode's staging applies.
  Approvals and promotions stay person-only in every mode, so they need no per-task policy.
- Q: What is the policy of a session that never had a policy applied? → A: Version 0, derived from the session's mode,
  with no limits; it is shown as "not set by you yet" and statements are still produced.
- Q: What happens to milestones that are already defined when the policy changes to another mode? → A: They stay stored
  unchanged (the record keeps them) and are shown read-only; they only govern collaborative sessions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose how much the AI may do before the run (Priority: P1)

Before starting a song session the musician chooses one of three policies - guided, collaborative or autonomous - and
sees, in plain sentences, exactly what agents may and may not do under it: which changes need their approval, where
agents may write (never the accepted main version; only the session's draft), which limits apply (requests, time,
cost), and that locks and exclusions always apply. Applying the policy stores it as a numbered policy version with the
permission statements the musician saw.

**Why this priority**: The acceptance criterion "explicit permission boundaries".

**Independent Test**: For each policy the boundary statements are produced, the policy is applied to a session on a
draft branch, and the stored policy version holds the mode, limits and the same statements.

**Acceptance Scenarios**:

1. **Given** a session on a draft branch, **When** the musician selects autonomous with 20 requests, 1 hour and a cost
   limit, **Then** the boundary statements name the draft, the three limits, "main changes only when you promote the
   draft" and "locked tracks and notes are never changed", before anything is applied.
2. **Given** a session on the main branch, **When** the musician selects collaborative or autonomous, **Then** the
   choice is refused with the reason that main accepts only guided work, and nothing is stored.
3. **Given** an applied policy, **When** the project is reopened, **Then** the current policy version, its mode, limits,
   milestones and boundary statements are shown exactly as stored.

---

### User Story 2 - Define milestones before the run (Priority: P1)

In collaborative mode the musician defines ordered milestones that split the planned tasks (or accepts a suggested split
by stage: foundation, parts, arrangement, review). Milestones can be defined only after the plan is approved and before
any task has started; afterwards the panel shows them read-only with the reason.

**Why this priority**: "Set ... milestones before run".

**Independent Test**: Apply the suggested stage milestones after plan approval: they are stored; after one task moves,
changing them is refused with the "before the run" reason and the stored milestones stay unchanged.

**Acceptance Scenarios**:

1. **Given** an approved plan and no task started, **When** the musician applies the suggested stage milestones,
   **Then** every planned task belongs to exactly one milestone and the milestones are stored in order.
2. **Given** an unapproved plan, **When** milestones are applied, **Then** the change is refused ("approve the plan
   first") and the mode and policy are unchanged.
3. **Given** a task has started, **When** different milestones are applied, **Then** the change is refused and the
   earlier milestones stay.

---

### User Story 3 - Changing the policy affects only future tasks (Priority: P1)

During a session the musician may change the policy (for example from guided to collaborative). Tasks already running
or waiting for review keep the policy they started under; only tasks that start after the change use the new policy.
The panel states how many tasks the change applies to and which tasks keep their earlier policy.

**Why this priority**: The acceptance criterion "change applies to future tasks only".

**Independent Test**: On a draft session in guided mode, start one task, change to collaborative, then produce a result
for the started task and for a task started after the change: the first is held for the musician's review (guided
rule), the second is staged on the draft (collaborative rule).

**Acceptance Scenarios**:

1. **Given** a task running under policy version 1 (guided), **When** the musician applies version 2 (collaborative),
   **Then** the stored version 2 lists that task as keeping version 1 and the result of that task is held for review.
2. **Given** a task that starts after version 2, **When** its validated result arrives, **Then** it is handled under
   version 2.
3. **Given** a kept task that is later sent back to the queue and started again, **When** it starts again, **Then** it
   uses the policy current at its new start.

---

### User Story 4 - Keyboard and screen reader (Priority: P2)

All choices (mode, milestones, limits, acceptance policy, apply) are keyboard reachable with accessible names and
descriptions; the boundary statements and the status are text, never color only.

### Edge Cases

- Agents and the system cannot change the policy (person only).
- Closed (completed or cancelled) sessions refuse policy changes.
- Read-only projects show the current policy; changes are disabled with the reason.
- Autonomy limits outside the existing ranges (requests 0..10,000, seconds 1..604,800, cost 0..10^9 micro-units) are
  refused before anything is stored.
- Applying an identical policy stores nothing new and says so.
- A milestone failure after the mode was changed returns the session to its previous mode (both changes stay in the
  session history) and stores no policy version.
- Requests limit 0 in autonomous mode means "no provider request" and is stated as such.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to choose guided, collaborative or autonomous for a session, with milestones
  (collaborative), limits and acceptance policy (autonomous).
- **FR-002**: The system MUST produce explicit permission statements for the chosen policy (what needs approval, where
  agents may write, limits, locks, main protection, consent and no silent fallback) before applying it, and store the
  same statements with the applied policy version.
- **FR-003**: Collaborative and autonomous MUST be refused for sessions on the main branch.
- **FR-004**: Milestones MUST be definable only after plan approval and before any task has moved, MUST partition the
  planned tasks, and a suggested split by stage MUST be offered.
- **FR-005**: Every applied change MUST be stored as a numbered policy version (mode, milestones, limits, acceptance
  policy, statements, actor, time) and the tasks that keep an earlier version.
- **FR-006**: Tasks running, waiting for review or uncertain at a change MUST keep the policy version they started
  under until they start again; tasks starting later MUST use the current version.
- **FR-007**: The handling of a validated result (stage on the draft or hold for review) MUST follow the task's
  effective policy version.
- **FR-008**: Only the person may change the policy; closed sessions and read-only projects refuse changes.
- **FR-009**: Applying a policy MUST NOT send any provider request, start any task or change any music.
- **FR-010**: Every control MUST be keyboard reachable with accessible names and descriptions.

### Key Entities

- **Policy version**: session, version number, mode, milestones (name and plan keys), autonomy limits, acceptance policy,
  permission statements, kept tasks (task, version, transition count at the change), actor, time.
- **Permission statement**: one sentence, with a flag saying whether it grants or withholds a permission.
- **Effective policy of a task**: the version a task works under (kept version, or the current one).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the three policies yields at least four permission statements, including main protection and
  locks; the stored version holds exactly the statements that were shown.
- **SC-002**: In the change scenario, 1 of 1 kept tasks is held for review and 1 of 1 later tasks is staged.
- **SC-003**: 0 provider requests, 0 task moves and 0 new song versions result from applying any policy.
- **SC-004**: After reopening, the current policy version and its statements are identical to the stored ones.

## Assumptions

- Autonomous start (the explicit "go" that records limits in MG-369) belongs to the session controls (MG-459); this
  feature stores the limits that start will use.
- Cost limits are entered in the existing micro-units of the budget currency.
- The suggested stage split is: foundation (form, harmony, motif), parts (bass, rhythm), arrangement (orchestration,
  expression), review (review).
- The panel is a standalone widget; shell placement belongs to MG-466.

## Non-goals

- Plan approval itself (MG-451 plan card) and approval inbox (MG-454).
- Starting, pausing or cancelling the run (MG-459).
- Changing the existing mode gates for sessions that do not use policy versions.
