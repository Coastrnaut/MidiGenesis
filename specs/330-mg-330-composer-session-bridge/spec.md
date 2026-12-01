# Feature Specification: MG-330 Composer session bridge

**Feature Branch**: `worktree-agent-adf6eb756eeebc91e` (spec directory `330-mg-330-composer-session-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-330 Composer session bridge: Replace panel-owned authoritative state with durable session service. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Switch workspaces or close/reopen panel without losing task or proposal. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 ownership table ("Composer session panel: coordinator reads snapshots; candidates and
decisions are persisted by the service; approval is a commit request validated against the current revision").
autocreator.md section 2 audit item (panel owns state and coordinator separately; approval copies the score). Builds on
MG-327 (document approve with base token), MG-329 (candidates persisted on draft branches) and the MG-322 checkpoint
draft (`mg.studio.drafts/1`, MG-328).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What owns the session after this feature? → A: A `ComposerSessionService` owned by the studio window (not by the
  panel): it holds the coordinator, the staging state, the run, the provider choice and the status. Panels are views;
  any number may be created and destroyed, and each shows the same session.
- Q: What is "switch workspaces"? → A: Switching studio workspace views or docks (Compose/Edit/... tabs) and closing and
  reopening the composer panel; the panel is destroyed and recreated in the test. Reopening the song workspace after the
  studio closed restores the durable session record (next question).
- Q: What survives closing the studio? → A: A session record (`mg.composer.session/1`: start parameters, plan/brief
  origin, task list with role and status, each staged proposal with id, role, status, base token and its persisted
  candidate revision) stored in the workspace checkpoint draft bundle under `composer.session`, and every staged
  proposal's candidate score persisted as a candidate version (agent_patch on a draft branch, like MG-329). Coordinator
  internals are not serialized: after reopen, tasks that were running are shown as "interrupted", and persisted
  proposals can still be approved or rejected. Nothing is sent to a provider on reopen.
- Q: How is approval after reopen validated? → A: Exactly like MG-327: the recorded base token must equal the current
  head token (else stale), locks are checked by the workspace, and the candidate's hash must match the recorded hash.
- Q: Legacy mode? → A: Without a workspace the service still owns the session (panel recreation keeps it), but nothing
  is persisted across studio restarts (as before).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Closing the panel loses nothing (Priority: P1)

The musician starts a composer session, closes the composer panel (or switches to another workspace view) and opens it
again: the plan, the task list, staged proposals, findings, log and status are all still there and approval still works.

**Independent Test**: start a session, destroy the panel, create a new panel on the same service, approve a staged
proposal.

**Acceptance Scenarios**:

1. **Given** a finished session with staged proposals, **When** the panel is destroyed and a new one created, **Then**
   the new panel lists the same proposals with the same statuses.
2. **Given** a running session, **When** the panel is destroyed, **Then** the run continues and its result appears in a
   later panel.
3. **Given** a recreated panel, **When** the person approves a staged proposal, **Then** the song changes through the
   document approval path (one version / undo step).

### User Story 2 - Reopening the song keeps my session (Priority: P1)

The musician closes the studio and reopens the workspace days later. The composer session shows its tasks and the
proposals that were staged, with the actual statuses (interrupted for runs that did not finish); proposals can be
approved or rejected; nothing contacts a provider automatically.

**Acceptance Scenarios**:

1. **Given** staged proposals saved in a workspace, **When** the workspace is reopened in a new studio document and
   session service, **Then** the proposals and tasks are listed with statuses and base tokens.
2. **Given** a restored proposal whose base is still the head, **When** approved, **Then** one approval version is
   committed whose score equals the persisted candidate.
3. **Given** the song changed after the session, **When** a restored proposal is approved, **Then** it is refused as stale.

### User Story 3 - Existing session behaviour unchanged (Priority: P2)

Starting from a brief or plan, consent handling, cancellation, rejection and offline mode behave as before.

### Edge Cases

- Session record damaged or of an unknown schema: ignored with a visible note; workspace still opens.
- Candidate revision of a restored proposal missing: proposal shown as unavailable; approval refused.
- Read-only workspace: restored session is viewable; approvals and new sessions that would persist are refused.
- Starting a new session replaces the current session record only after the person confirms (the previous proposals
  stay persisted as candidate versions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Session state (coordinator, staging state, run, provider choice, status, log) MUST be owned by a session
  service outliving any panel; panels MUST only read it and forward actions.
- **FR-002**: Destroying and recreating panels MUST NOT cancel runs or lose proposals, findings or status.
- **FR-003**: In workspace mode, each staged proposal's candidate MUST be persisted as a candidate version before it is
  listed as approvable after a run, and the session record MUST be written to the workspace checkpoint after each run,
  approval, rejection and cancellation.
- **FR-004**: Reopening MUST restore the session record without network access; unfinished tasks are shown as
  interrupted.
- **FR-005**: Approval (live or restored) MUST use the document approval path with the recorded base token.
- **FR-006**: Existing composer session tests MUST pass unchanged.
- **FR-008**: The session record MUST hold no credentials, file paths, account data or provider transcripts (provider
  mode is a label only); existing accessible names and keyboard behaviour of the session controls stay unchanged.
- **FR-007**: The session record format and its validation MUST be Qt-free with core tests.

### Key Entities

- **Session record** (`mg.composer.session/1`): origin, parameters, tasks [role, status], proposals [id, role, title,
  status, base token, candidate revision, hash], note.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of proposals survive panel destruction/recreation in the automated test.
- **SC-002**: 100% of staged proposals are listed after a workspace reopen with their base tokens and hashes.
- **SC-003**: 0 provider calls on reopen (offline test with a counting mock).

## Assumptions

- Serializing the full coordinator (role DAG execution state) is the orchestration phase (MG-357+); this feature
  persists the outcomes and statuses needed to continue reviewing.

## Non-goals

- Resuming partially executed roles; multi-session management UI.
