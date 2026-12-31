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

### Session 2026-12-23

- Q: Which plan and which locks does the merged version carry when bars, tracks, chords or sections are locked? → A: Always
  those of the target (the current side). The plan question compares plans by their content only; whether a plan is attached
  or detached, and which locks a side has, does not count. A lock that only the incoming side has is not taken over; the
  merge report names it (`region_lock:<id>` for bars, `lock:<kind>:<id>` for a track, section, chord or note; `lock_not_merged`).
- Q: What is the plan of a song opened from a project file, where the plan is only text inside the song? → A: That text. It
  counts as the same plan as the stored one it becomes with the first change of the music, so such a song is asked a plan
  question only when the plans really differ. Text that cannot be read as a plan is compared as text.
- Q: Does locking bars take a song off its plan? → A: No (MG-3933). A changed plan can be applied afterwards without
  `--replace` when it leaves the locked bars as they are, the song's plan is attached, no note was edited by hand and no words are
  fitted to the melody; a plan that would change them is refused with the lock named.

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

---

### User Story 4 - Drafts and plans still arrive after bars were locked (Priority: P1)

A person has a song with a plan, locks some bars, and has two drafts that change different places outside these bars. Both
drafts merge, one after the other, without a plan question. Both changes are in the song, the plan is still there, and the
locked bars are still locked. The same holds for a song opened from a project file, and with no lock at all. A changed plan
that leaves the locked bars alone can be applied.

**Why this priority**: otherwise a person who protects a few bars, or opens a project file, can no longer bring a draft or a
new plan into the song.

**Independent Test**: on the command line, once for a song imported from a plan and once for a song opened from a project
file: lock bars, make two edits in two drafts from the same version, merge both; then, for the song imported from a plan, apply a changed plan.

**Acceptance Scenarios**:

1. **Given** a song with a plan and locked bars, **When** two drafts made from the same version, each with a note outside
   the locked bars, are merged one after the other, **Then** both merges are written without a plan question, and both notes,
   the lock and the plan are in the song.
2. **Given** the drafts were made before the bars were locked, or no bars are locked at all, **When** both are merged,
   **Then** the result is the same.
3. **Given** a song opened from a project file that carries its plan as text, **When** scenarios 1 and 2 are done with it,
   **Then** the result is the same.
4. **Given** main with locked bars and a draft that compiled another plan, **When** it is merged, **Then** the plan question
   is asked, and after the answer the song has its own plan and its lock.
5. **Given** a draft that changes a locked bar, **When** it is merged, **Then** it is refused because of the lock.
6. **Given** a song with a plan and locked bars, no note edited by hand, **When** the person applies a plan that changes only
   other bars, **Then** it is applied without `--replace`, and the notes in the locked bars (with their numbers) and the lock
   are as before.
7. **Given** the same song, **When** the person applies a plan that changes the locked bars, **Then** it is refused, the
   refusal names the lock and nothing is written.

### Edge Cases

- One side has its plan only as text (opened from a project file) and the other side has the same plan stored, because its
  music changed: no plan conflict. When the texts are different plans: a plan conflict.
- The plan text inside a song cannot be read as a plan: two sides with the same text have the same plan.
- A draft locks bars that main does not have locked: the lock is not taken over; the merge report names it.
- A note was edited by hand after bars were locked: applying a plan asks for `--replace` as before.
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
  record is missing, and why (round 3, reader K). The proposal is listed as accepted all the same, because the version names it (MG-2901).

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
  record after storing the music, it MUST say so with the reason; the proposal is listed as accepted all the same, because the version names it (MG-2901).
  This holds for every way of promoting a proposal: the studio window, `studio branch promote`, `midigenesis_ws promote`
  and an assistant's song.promote.
- **FR-006**: Locked material and stale bases MUST still be refused as today.
- **FR-007**: The acceptance test MUST go the person's way: the studio command line run in process and the studio window
  offscreen, with no provider and no network; a planted fault (today's comparison, which counts the attached or detached
  state) MUST make it fail.

- **FR-008**: Which locks a side has MUST NOT count for the plan question. The merged version MUST carry the target's plan and
  the target's locks; a lock that only the incoming side has MUST be named in the merge report. Changes to locked material
  MUST be refused as today.
- **FR-009**: For a song that has its plan only as text (opened from a project file), that text MUST count as its plan in the
  plan question.
- **FR-010**: Locking bars MUST leave the plan attached. Applying a changed plan that leaves the locked bars as they are MUST
  succeed without `--replace` when the song's plan is attached, no note was edited by hand and no words are fitted to the melody (MG-4123); one that would
  change them MUST be refused with the lock named and nothing written.
- **FR-011**: When an assistant's song.merge or song.promote is refused because of conflicts, the refusal itself MUST name
  each cause once, in the words the merge window uses (for the plan: "Plans are never merged; the target keeps its plan.").

### Key Entities

- **Plan of a side**: the plan a version holds, stored or as text inside the song (or none), independent of whether it is attached to the music or kept as a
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
- **SC-005**: Two drafts merge with 0 plan questions in 6 of 6 cases: a song from a plan and one from a project file, each with
  bars locked never, before and after the drafts were made.
- **SC-006**: With locked bars, a plan that changes other bars is applied in 1 of 1 tries with 0 changed notes in the locked
  bars; one that changes them is refused in 1 of 1 tries.

## Assumptions

- "Import a plan" means a song whose current version has its plan attached (written in MGL and imported, or compiled in the
  workspace).
- The plan of a side is compared by the plan itself (its content), not by its attached or detached state; the merged
  version's state then follows MG-4053's rule.
- The command-line proposal acceptance and the studio promotion share the same merge comparison; no new command or option is
  added.
- New songs only: stored versions are not rewritten; no migration.
