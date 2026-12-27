# Feature Specification: Walk and accept a proposal's changes one by one (MG-2498)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-427 Proposal overlay (passed). Ledger AC-1: "walk accept change one one @ review-screen" (test
`backlog.r8_225.ac01`). AC-2 is marked covered (CX014-0077); AC-3 belongs to MG-293.

## Input terms

- **Proposal**: a stored candidate (MG-363) prepared against one version of the song; its change is a list of note
  operations (add, remove, change).
- **Step**: one note operation of the proposal, shown with the MG-498 label and the non-colour cue (+ added, x removed,
  ~ changed).
- **Walk**: the person's pass through the steps in musical order, deciding accept or reject for each.
- **Approval path**: the person's compare-and-commit of a version (MG-329 for the exact candidate).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: On which branch is the walk applied? → A: The person's active branch, which must be the branch the proposal was prepared for (main when the record names none); another branch is refused with `ws.bridge.branch`, as in MG-382.
- Q: How does the applied version name the proposal and the accepted steps? → A: In its version label: "Walk of proposal <first 12 characters of the record hash>: accepted steps 1, 3, 4 of 5" (the person's label, when given, is put first and the walk text follows after " - "); the full approval keeps the MG-329 record unchanged, with the same label.
- Q: When is the branch "moved"? → A: When the head of the target branch is no longer the version the proposal was prepared on (its base token); checked before anything is written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Go through the changes and keep only some (Priority: P1)

The person opens a proposal with five note changes. They step through them in order of the music: accept the first,
reject the second, accept the rest. Applying the walk makes one new version on their branch that has exactly the
accepted changes. The proposal itself is unchanged.

**Why this priority**: this is AC-1.

**Independent Test**: a proposal with 5 operations (adds, a removal, changes) in different bars; decisions in a fixed
pattern; the applied version compared note by note with the base plus only the accepted operations.

**Acceptance Scenarios**:

1. **Given** a proposal, **When** the walk starts, **Then** it has one step per operation in order of bar, beat and track,
   each with its label and cue, all undecided, and the current step is the first.
2. **Given** a walk, **When** the person accepts or rejects the current step, **Then** the current step moves to the next
   undecided one; "previous" moves back to the step before; the counts (accepted, rejected, undecided) are shown.
3. **Given** every step decided with at least one accepted, **When** the person applies the walk, **Then** one version is
   committed on their branch with exactly the accepted operations, and its label names the proposal and the accepted
   steps.
4. **Given** every step accepted, **When** applied, **Then** it is the MG-329 approval of the exact candidate.
5. **Given** the branch moved after the proposal was prepared, **When** applied, **Then** it is refused with
   `ws.service.stale` and nothing is written.

---

### User Story 2 - Nothing is applied by mistake (Priority: P1)

Applying with undecided steps, with nothing accepted, or by an assistant is refused and writes nothing.

**Why this priority**: the person stays in control of every change.

**Independent Test**: the same proposal with an undecided step, with all steps rejected, and an agent caller.

**Acceptance Scenarios**:

1. **Given** an undecided step, **When** applied, **Then** refused with `review.walk.undecided`; nothing is written.
2. **Given** every step rejected, **When** applied, **Then** refused with `review.walk.empty`; nothing is written.
3. **Given** an agent's bridge, **When** it applies, **Then** refused with `review.walk.not_permitted`; nothing is written.
4. **Given** a decision on a step number outside the walk, **When** made, **Then** refused with `review.walk.step`.

---

### Edge Cases

- A proposal with one step: accepting it equals the full approval.
- Two operations on the same bar and beat are ordered by track name, then by operation (remove, change, add).
- A changed note is one step even when several of its fields change.
- Accepted operations that together break a rule of the base (for example a lock) are refused by the same checks as the
  proposal itself, and nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A walk MUST list one step per note operation of the proposal, ordered by bar, beat, track and operation,
  with its label and non-colour cue.
- **FR-002**: The person MUST be able to accept or reject any step, and move to the next undecided or the previous step.
- **FR-003**: The walk MUST show the counts of accepted, rejected and undecided steps.
- **FR-004**: Applying MUST commit exactly the accepted operations in one version on the person's branch, through the
  approval path, with a version label that names the proposal and the accepted step numbers (wording in Clarifications).
- **FR-005**: When every step is accepted, applying MUST be the approval of the exact candidate.
- **FR-006**: Applying MUST be refused, writing nothing, when steps are undecided (`review.walk.undecided`), when nothing
  is accepted (`review.walk.empty`), when the caller is not the person (`review.walk.not_permitted`), when the branch
  moved (`ws.service.stale`), when the person's branch is not the proposal's branch (`ws.bridge.branch`) or when the accepted part fails the proposal checks (`review.walk.revalidate`).
- **FR-007**: The proposal and its stored records MUST never change; the walk itself is not stored.
- **FR-008**: No provider call, no metric, no network.

### Key Entities

- **Walk**: proposal, base version, steps, decisions, current step.
- **Step**: number, operation kind, note, bar, beat, track, label, cue, decision.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture, the applied version equals the base plus exactly the 3 accepted of 5 operations (note for
  note).
- **SC-002**: Every refusal (undecided, empty, agent, stale, revalidate) leaves the store unchanged (5 of 5).
- **SC-003**: Accepting all 5 gives the same version content as the MG-329 approval of the candidate.
- **SC-004**: A planted walk that applies a rejected step is caught.

## Assumptions

- The review screen, keyboard keys and drawing of the current step on the roll are studio window work (another slot);
  they are proposed as a split. The monochrome cues come from MG-498 and are carried on each step.
- Workbench compare and audition (AC-3) belong to MG-293 and are not built here.
- No command-line or musical-tool surface is added (proposed split).
