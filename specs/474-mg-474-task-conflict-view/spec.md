# Feature Specification: MG-474 Task conflict view

**Feature Branch**: `474-mg-474-task-conflict-view`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-474 Task conflict view: Show overlapping scopes and pending conflicting proposals. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Choose compare, rebase or reject; no forced merge. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-473. Tasks of a durable song session (MG-359) carry a scope (region
and tracks, MG-360); stored candidates (MG-363) carry their exact note patch and footprint; conflict resolution
(MG-365) already rebases a candidate onto a newer version when nothing overlaps and records a conflict otherwise; the
approval inbox (MG-454) compares candidates; guided, collaborative and autonomous decisions (MG-367..369) record the
person's rejection. This feature adds one view of where specialist work can collide - independent tasks whose scopes
overlap, and undecided candidates of different tasks that change the same notes or bars - and lets the person choose
compare, rebase or reject for each. It never merges conflicting music automatically and never writes the accepted song
except through the existing person-only decisions.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which task pairs count as overlapping scopes? → A: Pairs that are independent in the stored dependency graph (neither waits for the other, directly or indirectly), whose regions share a bar (whole song overlaps everything) and whose track scopes share a track (empty scope = every track). Dependent pairs run in order and are not listed.
- Q: How is the overlap of two candidates determined? → A: From stored records only: the footprints recorded with each candidate (cells "TRACK@bar", "track:TRACK", "chord@bar", "*") plus stable note ids removed or modified by their stored patches. Any shared item is a conflict; the overlap list names each item.
- Q: What does rebase do in this view? → A: Exactly MG-365 `rebaseCandidate` against the head of the session's branch with the task's read set and scope: unchanged, rebased (new successor candidate, original kept) or a recorded conflict; it never merges two candidates.
- Q: How is reject carried out? → A: Through the session's own mode decision via the approval inbox action (MG-454) for that candidate, so only the person can reject and a decision record is written; agents and the system are refused. A candidate whose task is not waiting approval cannot be rejected here (reported).
- Q: Is "merge both" ever offered? → A: No. The action set is exactly compare, rebase and reject; the person resolves a conflict by rejecting one, rebasing, or editing manually elsewhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where specialists can collide (Priority: P1)

The musician opens the conflict view of a session and sees pairs of tasks that can run independently (neither waits
for the other) but whose scopes overlap - which bars and which tracks they share.

**Why this priority**: Core scope - overlapping scopes.

**Independent Test**: On the mode fixture plan, the listed overlapping pairs equal an oracle computed from the stored
tasks (independent in the stored graph, overlapping region and tracks), each with its shared bars and tracks.

### User Story 2 - See proposals that conflict (Priority: P1)

The musician sees undecided candidates of different tasks that would collide - they change the same note, or touch the
same track and bar, or a whole-song change - with the exact overlap, plus every conflict already recorded when a
candidate could not be carried forward onto a newer version.

**Why this priority**: Core scope - pending conflicting proposals.

**Independent Test**: Two fixture candidates of different tasks that both change bar 5 of the Bass track are listed as
one conflicting pair with "Bass@5"; a third candidate elsewhere is not; a recorded conflict appears with its reasons.

### User Story 3 - Decide each conflict without a forced merge (Priority: P1)

For each conflicting pair the musician can compare the two candidates (exact differences, stores nothing), rebase one
onto the current version of the session's branch (only carried forward when nothing overlaps; otherwise the conflict is
recorded and nothing changes) or reject one (the person's recorded decision). There is no merge action: two conflicting
changes are never combined automatically.

**Why this priority**: Acceptance - choose compare, rebase or reject; no forced merge.

**Independent Test**: Compare stores nothing; rebasing a candidate whose base moved without overlap creates a successor
candidate and leaves the original; rebasing an overlapping one records a conflict and changes nothing else; rejecting
records a decision and removes the pair from the view; agents and the system are refused; the action list has exactly
compare, rebase and reject.

### Edge Cases

- No overlaps and no conflicts: the view says so.
- A candidate already decided or superseded is not listed as pending.
- Rebase when the candidate is already on the current version: reported as unchanged.
- A damaged candidate record: reported as a note; the rest is listed.
- Read-only workspace: viewing and compare work; rebase and reject are refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The view MUST list every pair of tasks of the session that are independent in the stored graph and whose regions share at least one bar and whose track scopes share a track (an empty track scope means every track), with the shared bars and tracks.
- **FR-002**: The view MUST list every pair of undecided, not superseded candidates of different tasks whose changes overlap: a shared stable note id, a shared (track, bar) cell, a shared chord bar, a whole-track change on a track the other touches, or a whole-song change; each with the exact overlap.
- **FR-003**: The view MUST list the conflicts recorded by MG-365 for the session's tasks with their reasons.
- **FR-004**: Compare MUST show the exact differences between two candidates (MG-454 comparison) and store nothing.
- **FR-005**: Rebase MUST use MG-365 against the head of the session's branch: unchanged, rebased (new candidate, original kept) or conflict recorded (nothing else changes).
- **FR-006**: Reject MUST record the person's patch decision through the session's mode decision; only the person may reject.
- **FR-007**: The offered actions MUST be exactly compare, rebase and reject; no action combines two conflicting candidates.
- **FR-008**: Damaged records MUST be reported as notes without stopping the view.
- **FR-009**: A panel MUST list overlapping scopes and conflicting proposals, offer the three actions for the selected pair by keyboard, show results as text, with spoken names and non-colour cues.

### Non-functional Requirements

- **NFR-001**: Viewing and compare store nothing and contact no provider; the core part has no Qt and no network.
- **NFR-002**: A 64-task session with 64 undecided candidates builds its view in under 2 seconds on the reference host (Release).

### Non-goals

- Automatic merging of any kind; selective merge of versions (MG-384) and version conflicts (MG-385) stay separate;
  audio comparison (MG-497..).

### Key Entities

- **Scope overlap**: two task keys, shared bars, shared tracks.
- **Proposal conflict**: two candidate records (with task keys), overlap items.
- **Recorded conflict**: candidate record, checked version, reasons.
- **Action result**: compare text, rebase outcome, recorded decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Listed scope overlaps and proposal conflicts equal the oracle for the fixture (no missing, no extra pairs).
- **SC-002**: Compare creates 0 records; rebase and reject create only the records MG-365 and the mode decisions define.
- **SC-003**: 0 merge actions exist; conflicting candidates are never combined.
- **SC-004**: Every control is keyboard reachable with a spoken name.

## Assumptions

- "Undecided" = no patch decision of the session names the candidate; "superseded" = MG-365 rebased it onto a later version.
- Rejection uses the session's own mode rules (guided, collaborative or autonomous decision of a candidate of a task waiting approval).
- The panel is standalone; the Studio 2.0 shell hosts it later.
