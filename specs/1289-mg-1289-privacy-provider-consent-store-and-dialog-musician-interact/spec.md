# Feature Specification: Hand off from the failure notice to offline work

**Feature Branch**: `feat/w1-g001-provider` (group branch; spec folder `1289-mg-1289-privacy-provider-consent-store-and-dialog-musician-interact`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1289 Privacy/provider: consent store and dialog, musician: interact. Fail middle role in
guided three-task session; open handoff from notice, choose Offline; observe unfinished task ids moved, completed role
receives no dispatch, song finishes. Plant unreachable dialog with functioning service."

## Context

The handoff service (MG-461) moves the unfinished tasks of a song session to another provider or to offline work, and
its dialog shows what moves before the person decides. Today nothing in the studio opens that dialog: the failure
notice (the offline fallback panel, MG-462) only offers "Continue offline" for one task at a time. The service works
but the person cannot reach it from where they learn that a role failed.

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Does the handoff opened from the notice cover only the failed role or every role? → A: Every role of the offer's
  session (the role menu stays changeable), so the not-started task of a later role moves too (FR-002).
- Q: Which targets does the notice path offer? → A: Offline only, preselected; provider targets stay in the dialog's
  existing paths with their consent and budget checks (no new provider path, no silent switch) (FR-004).
- Q: How does the failed task restart offline? → A: The person (or the session's normal run) moves it out of failed
  through the existing task moves; the handoff itself restarts nothing (MG-461 rule kept).
- Q: Where does "unreachable" get caught? → A: In the studio: the notice's handoff action must be wired by the studio
  shell; an unwired panel disables the action and says "The handoff is not available here." (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hand the rest of the song to offline work from the failure notice (Priority: P1)

A musician runs a guided session with three tasks (one per role) on a provider. The first role finishes, the middle
role fails at its provider. The failure notice lists the failed task. From the notice the musician opens the handoff
for that session, with every role and Offline already chosen, sees what moves and what stays, and hands off. The
failed task and the task not yet started move to offline work; the finished task stays as it is and is never sent
again. The song then finishes offline.

**Why this priority**: it is the acceptance item, and without it the working service is unreachable.

**Independent Test**: a scripted three-task guided session in a memory workspace, no provider; then the same flow from
the notice panel offscreen.

**Acceptance Scenarios**:

1. **Given** a guided three-task session on a provider profile with task 1 done and task 2 (the middle role) failed,
   **When** the notice is read, **Then** it lists task 2 with "the task failed at its provider" and the session.
2. **Given** that notice, **When** the musician opens the handoff from it, **Then** the handoff opens for that session,
   every role, with Offline chosen, and its preview marks task 2 and task 3 "switch" and task 1 "keep done".
3. **When** the musician hands off, **Then** exactly the ids of task 2 and task 3 are moved to offline, task 1 keeps its
   profile and state, no consent is asked (offline), and nothing is sent.
4. **When** the session runs on, **Then** the remaining tasks run offline, the finished role receives no dispatch, no
   provider receives a dispatch, and every task ends succeeded (the song finishes).

### User Story 2 - A notice that cannot reach the handoff is caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the studio's failure notice, **Then** its "Hand off..." action is wired to open the handoff dialog.
2. **Given** a planted notice whose handoff action is not wired (service working, dialog unreachable), **Then** the
   reachability check fails, the action is disabled and the notice says the handoff is not available here.

### Edge Cases

- An offer without a session (a paused request only): "Hand off..." is disabled for it; "Continue offline" still works.
- No row selected: "Hand off..." is disabled.
- The project is read-only: the dialog opens read-only (its existing rule) and nothing moves.
- A task with a request of unknown outcome stays (existing MG-461 rule) and the dialog says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The failure notice MUST offer "Hand off..." for a selected offer that names a song session.
- **FR-002**: Opening it MUST open the handoff for that session with every role selected and Offline chosen first.
- **FR-003**: The handoff MUST move only unfinished tasks (switchable states) and MUST keep finished tasks untouched.
- **FR-004**: Handing off to offline MUST ask no consent and send nothing.
- **FR-005**: After the handoff, the finished role MUST receive no dispatch and the remaining tasks MUST finish offline.
- **FR-006**: The studio MUST wire the notice to the dialog; an unwired notice MUST disable the action and say so.
- **FR-007**: The action MUST have a keyboard mnemonic ("Han&d off..." (Alt+D; Alt+H is the Help menu)), an accessible name and description, and sit in
  the panel's tab order after "Continue offline"; its state is told in text, never colour alone.

### Key Entities

- **Offline fallback offer**: task, session, role, provider profile, what happened.
- **Handoff scope**: session, role ("" = every role), tasks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the three-task scenario, the moved ids equal the ids of the failed and the not-started task (2 of 3).
- **SC-002**: 0 dispatches reach the finished role and 0 reach any provider after the handoff.
- **SC-003**: 3 of 3 tasks end succeeded.
- **SC-004**: The planted unwired notice fails the reachability check.

## Assumptions

- "Dispatch" means a role task started on its assigned route; the test's scripted runner starts each unfinished task
  on its route (offline = native algorithms, scripted; provider = a counting mock that must stay at 0).
- Consent for provider targets stays the dialog's existing MG-486 gate; this item adds no provider target to the
  notice path (Offline only, so no consent and no budget is needed).
- Carried rows merged into this item (MG-1290, MG-1291, MG-1311, MG-1317, MG-1320) are not part of this acceptance.
