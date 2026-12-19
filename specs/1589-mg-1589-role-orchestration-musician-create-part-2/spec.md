# Feature Specification: Every role profile can be chosen and act in the AI song flow (MG-1589)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1589 (CAP-0214 part 2, AC-2): "Every one of the 20 role profiles can be chosen and act in the AI
song flow." Test `backlog.cap_0214.ac02_all_20_roles_in_song_flow`; it fails when the flow hard-codes five roles. Today
the session coordinator runs 14 of the 20 documented roles: `harmony_specialist`, `percussion_specialist`,
`counterpoint_specialist`, `expression_specialist`, `genre_specialist` and `coordinator` cannot be listed for a session,
and the AI song flow always runs one fixed role list (the default session roles plus the five generation specialists).

## Clarifications

### Session 2026-12-18

- Q: Where do the five newly runnable roles run in a session? → A: In the proposal stage, right after `music_theorist` and before the generation specialists, in profile order (harmony, percussion, counterpoint, expression, genre); the stage sort keeps every other role where it was (default; reversible).
- Q: Is the musician's role choice remembered for the next song? → A: No. Each plan review starts from the default list; the chosen list is kept with the run (the existing resume record already stores the session's roles), so a resumed run uses it.
- Q: What does the panel do with a choice that needs a companion role? → A: It allows the choice and refuses the approval with the coordinator's own reason (for example "revision_specialist needs the independent_critic earlier in the session"); nothing is started.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The musician chooses which roles work on the song (Priority: P1)

In the "Compose with AI" step panel, before approving the plan, the musician sees all 20 roles with a choice for each,
the current default choice already set. They switch roles on or off; approving the plan runs exactly the chosen roles.

**Why this priority**: it is the whole ledger row: the flow must stop hard-coding its role list.

**Independent Test**: offscreen studio window with the AI song flow at plan review; choose a role list, approve, and
read the session's role order and run log.

**Acceptance Scenarios**:

1. **Given** the flow at plan review, **When** the panel is shown, **Then** it lists 20 role choices, one per role
   profile, each with the role's title, and the default choices equal the flow's default role list.
2. **Given** the musician switches on `percussion_specialist` and switches off `melody_specialist`, **When** they
   approve the plan, **Then** the generation session's role order contains `percussion_specialist` and not
   `melody_specialist`.
3. **Given** the musician changes nothing, **When** they approve, **Then** the session runs the same roles in the same
   order as before this feature.

---

### User Story 2 - Every role acts when chosen (Priority: P1)

Each of the 20 roles, when chosen, does its job in the session: it gets a run log entry of its own (findings, a proposal,
a note, or for the coordinator its coordination note), so nobody believes a chosen role worked when it did not.

**Why this priority**: a role that can be ticked but never runs would be a false promise.

**Independent Test**: Qt-free check: for each of the 20 roles, a session with that role chosen (with the companions a
role needs: a brief for `lead_composer`, the critic for `revision_specialist`) is valid, runs offline on a fixture
song, and its run log holds at least one entry by that role.

**Acceptance Scenarios**:

1. **Given** a session listing `harmony_specialist`, `percussion_specialist`, `counterpoint_specialist`,
   `expression_specialist` or `genre_specialist`, **When** it runs offline, **Then** the role runs its review of the
   song and its findings (or "no finding") appear in the run log under the role's id.
2. **Given** a session listing `coordinator`, **When** it runs, **Then** the run log records the coordinator's note
   naming the roles it sequences and the budgets it applies.
3. **Given** a session listing `lead_composer` in the AI song flow, **When** the plan is approved, **Then** the session
   is started with a brief taken from the song brief the plan came from so the lead composer can run.

### Edge Cases

- A role needs a companion (`revision_specialist` needs `independent_critic`): the flow refuses the approval with the
  coordinator's reason instead of starting a broken session.
- `reviewer` always runs (it merges proposals) and `coordinator` always coordinates: the panel shows them as always on.
- Choosing no role other than the always-on ones: approval is refused with "choose at least one role".
- A stored resume record lists a role list: resume uses the same list (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The session coordinator MUST accept every one of the 20 role profile ids in a session's role list.
- **FR-002**: `harmony_specialist`, `percussion_specialist`, `counterpoint_specialist`, `expression_specialist` and
  `genre_specialist` MUST run in the proposal stage when listed and record their review findings (or that there are
  none) in the run log under their own id.
- **FR-003**: `coordinator` MUST be accepted in the role list; it is not a step of its own, and when listed the run log
  MUST hold its coordination note (the role order and the step, call and proposal budgets).
- **FR-004**: The five newly runnable roles MUST be opt-in: the default session role list and the AI song flow's default
  role list MUST stay exactly as before (same roles, same order), so no existing result changes.
- **FR-005**: The AI song flow panel MUST show one choice per role profile (20), defaulting to the flow's default list,
  with `reviewer` and `coordinator` shown always on; each choice MUST carry an accessible name with the role's title and
  state in words (not colour alone); approval MUST run exactly the chosen roles.
- **FR-006**: When `lead_composer` is chosen in the AI song flow, the session MUST get a brief built from the approved
  plan's song brief (its genre, and its target duration or 60 seconds when it has none) so the role runs; otherwise no brief is given (as today).
- **FR-007**: An invalid choice (missing companion; no working role, meaning no chosen role other than `reviewer` and
  `coordinator`) MUST be refused at approval with the reason; nothing
  is started and the plan stays unapproved.
- **FR-008**: The role catalog view MUST show the coordinator stage `proposal` for the five roles, so
  `percussion_specialist`, `counterpoint_specialist` and `genre_specialist` become runnable instead of "contract only"
  (`harmony_specialist` and `expression_specialist` were already runnable through their durable task kinds).
- **FR-009**: Nothing in this feature contacts a provider by itself; provider use follows the existing consent and
  budget rules, with no automatic resend and no silent switch of provider. The Qt-free core stays free of Qt.

### Key Entities

- **Role choice**: the set of role ids the musician chose for one AI song generation; default the flow's default list.
- **Run log entry**: one line of the session log with the role id, stage, kind and message.

## Success Criteria *(mandatory)*

- **SC-001**: 20 of 20 role profiles can be chosen in the AI song flow panel, and each chosen role has at least one run
  log entry of its own after an offline run (test `backlog.cap_0214.ac02_all_20_roles_in_song_flow`).
- **SC-002**: With unchanged choices, the session role order equals the pre-feature list exactly (0 differences).
- **SC-003**: Existing session and AI song flow tests pass without changed expected results, except the role catalog's
  runnable count, which changes from 16 to 19 runnable roles by design (`coordinator` and `reviewer` keep
  their present catalog status).

## Assumptions

- "Act" means the role runs its documented review (findings) when chosen; turning the five reviews into proposals is
  not required by the row and stays a later step.
- The coordinator is the session's own sequencer; choosing it records its coordination note, it adds no step.
- The run is offline in tests (no provider); the provider path is unchanged.
