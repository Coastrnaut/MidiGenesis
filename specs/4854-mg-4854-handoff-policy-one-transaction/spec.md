# Feature Specification: A handoff and a run policy change are stored whole or not at all (MG-4854)

**Feature Branch**: `feat/mg-4854-one-transaction`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4854, from sweep X-3 and X-4: provider handoff and run policy apply in one transaction. A failure between the steps leaves
neither applied.

## Clarifications

### Session 2026-12-26 (autonomous run, careful defaults)

- Q: Is a handoff that fails at the third task undone, or does the message name the two that moved? → A: Undone. The person decided once, for all
  of them.
- Q: What counts when the store reports a failure but the change was stored? → A: What is stored. It is read back; if the decision is there, it is
  done.
- Q: Does a refused milestone change still show in the session's history as two mode changes? → A: No. The mode was never changed, so nothing is
  recorded.

## User Scenarios & Testing *(mandatory)*

A person decides who works on the open tasks of a song (a handoff) and how freely the agents may work (the run policy). Both decisions are
stored in several steps today. When a step fails, the first steps stay stored, and the window says that nothing happened.

### User Story 1 - A handoff that fails changes nothing (Priority: P1)

A person hands three open tasks to another provider, or back to offline work. While it is being stored, the disk refuses a write. No task has
moved, there is no approval record, and the window says why and keeps saying it.

**Why this priority**: today tasks can go to a provider with no record of the person's approval, under the words "Nothing was handed off".

**Independent Test**: a song with three open tasks and a planted failure at each step of storing; look at the tasks and the approval record
after opening the song again.

**Acceptance Scenarios**:

1. **Given** three tasks that would move, **When** storing fails at the second task, **Then** all three keep their provider and no approval is
   recorded, also after the song is opened again.
2. **Given** the same tasks, **When** storing the approval record fails, **Then** all three keep their provider and no approval is recorded,
   also after the song is opened again.
3. **Given** either failure, **When** the window has shown its table again, **Then** it still says "Nothing was handed off" with the reason,
   and the table shows every task with its old provider.
4. **Given** no failure, **When** the person hands the tasks off, **Then** all three have moved and one approval names all three, as before.
5. **Given** a failure that has passed, **When** the person presses Hand off again, **Then** the handoff is stored whole.

### User Story 2 - A policy change that fails changes nothing (Priority: P1)

A person switches a session from guided to autonomous or collaborative work. Storing fails on the way. The session keeps its old mode,
milestones and policy, and what waited for the person's approval still waits.

**Why this priority**: today the session can stay in the new mode under the words "Not applied"; in autonomous mode the plan then no longer
waits for the person's approval.

**Independent Test**: a guided session with a plan that isn't approved, and a planted failure at each step of storing; look at the mode, the
policy and the approval inbox after opening the song again.

**Acceptance Scenarios**:

1. **Given** a guided session whose plan waits for approval, **When** the change to autonomous fails while the policy is being stored, **Then**
   the session is guided after the song is opened again, no policy is stored, and the plan still waits in the approval inbox.
2. **Given** a guided session with an approved plan, **When** the change to collaborative with milestones fails at the milestones, **Then** the
   session is guided, with no milestones and no new policy, after the song is opened again.
3. **Given** either failure, **When** the panel has shown the current policy again, **Then** it still says "Not applied" with the reason.
4. **Given** milestones that don't fit the plan, **When** the person applies them, **Then** they are refused as before, and the session's history
   has no entry of a mode change.
5. **Given** no failure, **When** the person applies a policy, **Then** mode, milestones and policy are stored, as before.

### Edge Cases

- The store reports a failure, but the change was stored all the same: the change counts as done, and the window doesn't say that nothing
  happened. When it can't be read whether it was stored, the failure is reported.
- A task changed between the check and the storing: the handoff is refused whole, and the message names the task.
- Another program holds the song: nothing is stored, and the message says so.
- The same policy again: nothing is stored, as before.
- A song from before this feature with a handoff stored in part: it opens and is shown as before; nothing is repaired by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A handoff MUST store every moved task and the approval record together, or none of them.
- **FR-002**: A policy change MUST store the mode, the milestones and the policy together, or none of them.
- **FR-003**: After a failed handoff or policy change the window MUST show the reason after it has refreshed what it shows, and the words MUST stay
  until the person does something else in that window or closes it.
- **FR-004**: The words "Nothing was handed off" and "Not applied" MUST be shown only when nothing was stored, or when it can't be read whether
  something was stored.
- **FR-005**: A failure that concerns one task MUST name that task.
- **FR-006**: Every check, refusal, record and success message of a handoff and of a policy change that isn't named here MUST stay as it is.
- **FR-007**: Neither a handoff nor a policy change, stored or failed, sends anything to a provider.

### Key Entities

- **Handoff approval**: the record of the person's decision; it names every task that moved.
- **Run policy version**: the mode, the milestones and the limits under which later tasks work.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a planted failure at each step of storing, 0 tasks have moved without an approval that names them.
- **SC-002**: With a planted failure at each step of storing, the mode after opening the song again is the old one in every case.
- **SC-003**: In every such case the reason can be read in the window after it has refreshed.
- **SC-004**: One successful handoff, and one successful policy change, is one stored step.

## Assumptions

- This replaces one rule of MG-461 (a task that moved before a failure stays moved) and one of MG-2518 (a handoff stored in part records what
  moved). Those spec folders aren't edited.
- A refused milestone change no longer leaves two mode changes in the session's history, because the mode was never changed. The existing check
  "a refused milestone change keeps the mode" expected those two entries; it now expects none, and still expects the mode, the milestones and
  the policy to be as before.
- The words are the ones of today; no consent or privacy text changes.
- Starting tasks, sending requests and the offline fallback of a single task are not part of this.
