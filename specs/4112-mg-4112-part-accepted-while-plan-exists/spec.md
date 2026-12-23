# Feature Specification: A new part can be accepted while the song still has its plan

**Feature Branch**: `fix/recheck-studio-2`
**Feature id**: MG-4112 (dependency MG-4053)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4112: "studio part alternatives makes a part, and studio proposals accept ID --base HEAD then ends with
exit 7, plan_not_merged, although nothing else changed: making the part detaches the plan and selective_merge.cpp:829 takes
that for a plan conflict. It concerns every song that still has its plan. Way round: merge --answers plan:plan=keep_current."
Research note: "studio branch merge asks the plan question too when the target never changed (selective_merge.cpp:829),
same cause."

## Clarifications

### Session 2026-12-22

- Q: When the incoming side only detached the plan it started from, and the current side compiled a different plan after the
  branch was made, is that a plan conflict? → A: No. The incoming side did not change the plan, so the target keeps its own
  plan with no question; the merged version's state then follows MG-4053's rule (detached when the music changed).
- Q: What does the plan question of a real plan conflict offer? → A: The same as today: the target keeps its own plan (the
  answer plan=keep_current); plans are never merged, and no new answer is added.
- Q: Does a dry run of the acceptance follow the same rule? → A: Yes: a dry run reports the same clean result (or the same
  plan conflict) and writes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new part is accepted on a song that still has its plan (Priority: P1)

A person has a song made from a plan. They ask for alternatives of one part, review one and accept it, on the command line
or in the studio window. Today the acceptance is refused as a plan conflict although the plan itself did not change: making
the part only detached the plan from the changed music. After this change the part is accepted, and the song shows its plan
as detached (kept for reference), because the music no longer follows it.

**Why this priority**: every song that still has its plan is affected; the person can accept no part alternative without a
workaround answer that they should not need.

**Independent Test**: import a plan, make one part alternative, accept it on the command line and in the studio window; both
accept it with no question and the plan is shown as detached.

**Acceptance Scenarios**:

1. **Given** a song with its plan attached and one part alternative made from its current version, **When** the person
   accepts that proposal on the command line with the head they reviewed, **Then** it is accepted (no exit 7, no
   plan_not_merged), one new version is stored, and the song's plan is shown as detached with a reason.
2. **Given** the same song in the studio window, **When** the person promotes that candidate into the active branch, **Then**
   it is accepted with no conflict and the window shows the plan as detached.
3. **Given** the same song, **When** the person merges the alternative's branch into main with the branch merge command,
   **Then** no plan question is asked and the merge is written.

---

### User Story 2 - A plan that really changed still asks its question (Priority: P2)

When the incoming side holds a different plan (it compiled another plan), plans are still never merged: the merge reports a
plan conflict with its question, and the target keeps its own plan. This holds when only the incoming side changed its
plan and when both sides changed theirs.

**Why this priority**: the fix must not merge plans or hide a real plan change.

**Independent Test**: compile a different plan on a branch (and, in a second case, on both sides) and stage the merge; a plan
conflict with its question is reported and nothing is written without an answer.

**Acceptance Scenarios**:

1. **Given** a branch whose plan was replaced by a different plan, **When** it is merged into main, **Then** a plan conflict
   (plan_not_merged) is reported with its question, and nothing changes until it is answered.
2. **Given** both main and the branch compiled different plans after the branch was made, **When** they are merged, **Then**
   the same plan conflict and question are reported.

---

### User Story 3 - The proposal is listed as accepted (Priority: P3)

After the acceptance of User Story 1, the list of proposals shows that proposal as accepted, not as still staged.

**Independent Test**: list the proposals after the acceptance; its state is accepted.

**Acceptance Scenarios**:

1. **Given** the proposal accepted in User Story 1, **When** the person lists the proposals, **Then** it is listed as
   accepted and no longer as staged.

### Edge Cases

- The current side detached its plan (edited by hand) and the incoming side kept it attached: no plan conflict (as today).
- Both sides detached the same plan: no plan conflict (as today).
- The incoming side has no plan and the base had one (the plan was removed): this is a plan change and stays a conflict.
- The part alternative touches locked material, or the reviewed head is not the head: refused as today (locked, stale).
- The accepted music is the same as the current music: the plan stays attached (MG-4053's rule).
- The workaround answer plan=keep_current still works where a real plan conflict is reported.
- The current side compiled a different plan after the branch was made, and the incoming side only detached the plan it
  started from: no plan conflict; the target keeps its own plan.
- A dry run of the acceptance reports the same result and writes nothing.
- The window stores the accepted music but cannot write the proposal's accepted record: the person is told that the
  proposal is still listed as staged, and why (round 3, reader K).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge, promotion or proposal acceptance MUST report a plan conflict only when the incoming side's plan
  itself differs from both the base's and the current side's plan (a different plan, or the plan removed or added); a plan
  that is only detached from changed music on one side MUST NOT count as a plan change.
- **FR-002**: Accepting a part alternative of a song that still has its plan MUST succeed on the command line (proposal
  acceptance and branch merge) and in the studio window (promote into the active branch), with no plan question.
- **FR-003**: After that acceptance the song's plan MUST be shown as detached with a reason when the accepted music differs
  from the current music, following MG-4053's rule.
- **FR-004**: Plans MUST still never be merged: a real plan change on the incoming side (with or without a change on the
  current side) MUST stay a plan conflict with its question, whose only answer is that the target keeps its own plan
  (plan=keep_current); nothing is written until it is answered.
- **FR-005**: The accepted proposal MUST be listed as accepted, not as staged. When the studio window cannot write that
  record after storing the music, it MUST say so with the reason (the proposal then stays listed as staged).
- **FR-006**: Locked material and stale bases MUST still be refused as today.
- **FR-007**: The acceptance test MUST go the person's way: the studio command line run in process and the studio window
  offscreen, with no provider and no network; a planted fault (today's comparison, which counts the attached or detached
  state) MUST make it fail.

### Key Entities

- **Plan of a side**: the plan a version holds (or none), independent of whether it is attached to the music or kept as a
  detached reference.
- **Plan conflict**: the merge item "plan" with the reason plan_not_merged and its question (keep the current plan).
- **Proposal**: a staged part alternative with its state (staged, accepted, rejected).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song with its plan, 3 of 3 ways of accepting one part alternative (proposal acceptance, branch merge,
  studio promotion) succeed with 0 plan questions.
- **SC-002**: After the acceptance the plan is shown as detached in 1 of 1 reads, and the proposal is listed as accepted in
  1 of 1 lists.
- **SC-003**: 2 of 2 real plan changes (incoming only, both sides) still give a plan conflict with its question.
- **SC-004**: The planted fault makes at least one acceptance test fail.

## Assumptions

- "Import a plan" means a song whose current version has its plan attached (written in MGL and imported, or compiled in the
  workspace).
- The plan of a side is compared by the plan itself (its content), not by its attached or detached state; the merged
  version's state then follows MG-4053's rule.
- The command-line proposal acceptance and the studio promotion share the same merge comparison; no new command or option is
  added.
- New songs only: stored versions are not rewritten; no migration.
