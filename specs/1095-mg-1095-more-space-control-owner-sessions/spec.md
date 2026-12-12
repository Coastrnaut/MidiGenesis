# Feature Specification: Approved "more space" control with note diff, and recorded owner task sessions

**Feature Branch**: `specs/r8-next` (spec folder `specs/1095-mg-1095-more-space-control-owner-sessions`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1095 (Round 8, handle F23-5; acceptance R8F23-AC06, the human parts of R8F23-AC01 and AC02, and
R8F12-AC06). Allocation row: "approved 'more space' control with note diff (owner approval first), recorded owner task
sessions". Predecessors MG-1077 and the owner's approval of the control. Files: `src/gui/studio_shell.cpp`, `tests/gui/`;
shared-file order S19 (MG-1077 -> MG-1095). Start WIN. Planning note
`docs/lab/engineering/rounds/round8/planning/F23-progressive-controls-accessibility.md` §2, §3.4, §6, §9 Q2.

Measured on `2aff5be49` (read-only): no "more space" or similar plain-language control exists; the arrangement already
has a per-lane density budget (notes per beat) that thins notes above the budget
(`src/generators/rhythm_arrangement.cpp`); `arrangement.density` reports notes per beat per section; the
keyboard task-path tests exist (`tests/gui/test_access_task_paths.cpp`).

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is "one step" of the density budget? → A: The selected lanes' notes-per-beat budget is multiplied by 0.75
  and rounded down, never below 1 note per beat; the factor is one constant shown in the help text.
- Q: Where is the owner approval kept? → A: A committed file `docs/lab/engineering/owner-tools/approvals/more-space.json`
  (`control`, `label`, `mapping`, `approver`, `date`) read at build time into a compiled-in flag; no runtime file read.
- Q: Where are the owner task sessions recorded? → A: `docs/lab/engineering/owner-tools/sessions/<yyyymmdd>-<task>.md`
  with a fixed field list, checked by `mg_repo_check owner-sessions` registered as `governance.owner_sessions` (+
  `_selftest`); the summary report is `docs/lab/engineering/owner-tools/sessions/README.md`.
- Q: Which shell gets the control? → A: Studio 2.0 (`studio_shell.cpp`) at the Standard and Pro levels, in the
  selection context menu and the command palette; the classic window is unchanged (planning note §9 Q1).
- Q: How is "an agent must not write a human session" enforced? → A: Each session file carries `recorded_by: person`
  and the commit that adds it names the owner as author in its message; the check refuses `recorded_by` values other
  than `person` and any file whose text says it was simulated or generated.

## User Scenarios & Testing *(mandatory)*

Users: a musician who wants a busy passage to breathe without learning the density settings, and the owner, who runs
the real task sessions whose results are recorded honestly.

### User Story 1 - "More space" on the selected bars with a visible note diff (Priority: P1)

The musician selects bars, chooses "More space", sees which notes would be removed (before/after list and counts per
track), and accepts or discards the change; locked tracks and notes never change.

**Why this priority**: R8F23-AC06; a plain control is useful only if its effect is visible and safe.

**Independent Test**: on a fixture with a busy selection and one locked track, the proposal removes only unlocked notes
inside the selection, the shown diff equals the diff computed by the independent SMF oracle, and Undo restores the
exact notes.

**Acceptance Scenarios**:

1. **Given** a selection of bars with more notes per beat than the lowered budget, **When** "More space" runs,
   **Then** a staged proposal lists the notes to remove per track, with before/after counts, and nothing changes until
   accepted.
2. **Given** a locked track or locked notes in the selection, **When** the proposal is made, **Then** they are absent
   from the removal list and unchanged after accept.
3. **Given** a selection already at or below the budget, **When** "More space" runs, **Then** it says there is nothing
   to thin and makes no proposal.
4. **Given** an accepted change, **When** the user chooses Undo, **Then** the notes are exactly as before.
5. **Given** the control's meaning is not obvious, **When** the user hovers or reads its help, **Then** it states what
   it changes (density on the selected bars only), what it keeps (locks, other bars) and that results may sound
   different from the expectation (ambiguity disclosed).

---

### User Story 2 - Owner approval before the control ships (Priority: P1)

The control is enabled only after the owner approves its name and mapping; until then it is absent from menus.

**Why this priority**: the allocation row names "owner approval first".

**Independent Test**: with no approval record the control is not shown; with the approval record it is.

**Acceptance Scenarios**:

1. **Given** no approval record, **When** the Studio opens, **Then** "More space" is not in any menu, palette or panel.
2. **Given** an approval record naming the control, its label and mapping, **When** the feature is built, **Then** the
   control appears with that label.

---

### User Story 3 - Recorded owner task sessions (Priority: P2)

The owner (and any volunteer who chooses to) runs the first-task and develop-idea paths with real files; each session
is recorded with time, help needed, kept material, friction and next improvement, or the path is recorded "not run".

**Why this priority**: the human parts of R8F23-AC01/AC02 and R8F12-AC06; never simulated.

**Independent Test**: the session record validates against its schema; a session with a missing field or a session
marked as performed by an agent is refused.

**Acceptance Scenarios**:

1. **Given** the owner ran the first-task path, **When** the record is written, **Then** it holds date, person
   (owner or volunteer label), task, time taken, completed yes/no, help needed, files kept and friction notes.
2. **Given** no person ran a path, **When** the report is produced, **Then** the path says "not run" and no result is
   claimed.
3. **Given** automated journey results, **When** the report is produced, **Then** they are in a separate section from
   human results.

### Edge Cases

- Selection spans a meter change: the budget uses beats per bar from the time map.
- Selection includes only locked tracks: nothing to thin, no proposal.
- The workspace revision changed while the proposal was shown: accept is refused as stale (existing rule) and the
  proposal is recomputed on request.
- Drums: the budget applies per lane as today; the diff shows drum notes by name.
- No owner approval by the end of the round: the control stays absent; the task sessions are still recorded.
- No participant counts, quotas or success targets are set (owner rule: no participant study).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A "More space" control (Studio 2.0, Standard and Pro levels, selection context menu and command palette)
  MUST lower the per-lane density budget one step (budget x 0.75 rounded down, minimum 1 note per beat) for the
  selected bars only and
  produce a staged proposal through the workspace service; it never edits notes directly.
- **FR-002**: The proposal MUST show, per track, the notes to remove (bar, beat, pitch name, length) and before/after
  note counts; the shown list MUST equal the difference computed from the before and after scores by the independent
  SMF oracle in the tests.
- **FR-003**: Locked tracks and locked notes MUST NOT appear in the removal list and MUST be unchanged after accept.
- **FR-004**: Accept MUST be one undoable revision; Undo MUST restore the exact notes; a stale revision MUST be refused.
- **FR-005**: When nothing is above the lowered budget, the control MUST say so and make no proposal.
- **FR-006**: The control's help text MUST state what changes, what is kept and that the musical result may differ from
  expectation.
- **FR-007**: The control MUST be reachable by keyboard, have an accessible name and keep focus order; the existing
  naming, focus and task-path tests MUST cover it.
- **FR-008**: The control MUST be present only when the owner approval record
  `docs/lab/engineering/owner-tools/approvals/more-space.json` exists at build time naming its label and mapping.
- **FR-009**: Owner task sessions MUST be recorded with date, person label, task, time, completed, help needed, files
  kept, friction and next improvement; paths nobody ran MUST say "not run"; an agent MUST NOT write a human session. Session files live in
  `docs/lab/engineering/owner-tools/sessions/` and are checked by `governance.owner_sessions`.
- **FR-010**: Automated and human results MUST be reported in separate sections; no counts, quotas or success targets
  for people.
- **FR-011**: The feature MUST make no provider call and no network connection.
- **FR-012**: The feature MUST edit only its own files (`src/gui/studio_shell.cpp` in the S19 order, the new
  `more_space` core files and their CMake registration, the GUI target's CMake for the approval define, `tests/gui/`,
  `tests/core/`, `tests/fixtures/more_space/`, its check and its records); it MUST NOT edit
  `src/generators/rhythm_arrangement.cpp`, `regenerateSelection` or the export functions. If the existing thinning is
  not callable as is, making it callable is a request to its owner, and until then `more_space` applies the same
  documented rule (notes above the per-beat budget removed, shortest and weakest first) with a parity test against
  the arrangement output on the fixtures.

### Key Entities

- **Approval record**: control id, label, mapping, approver, date.
- **More-space proposal**: selection bars, lowered budget per lane, removed notes per track, before/after counts,
  base revision.
- **Task session**: date, person label, task, time, completed, help needed, files kept, friction, next improvement.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixtures, 100% of shown removal lists equal the oracle diff; 0 locked notes changed.
- **SC-002**: Undo restores 100% of notes exactly on the fixtures.
- **SC-003**: Without an approval record, the control appears in 0 places.
- **SC-004**: Every task path has a session record or "not run"; 0 agent-written human sessions.
- **SC-005**: The control passes the existing keyboard, naming and focus tests.

## Assumptions

- MG-1077 (recovery messages) and the earlier F23 items have landed in the S19 order.
- The owner approves the default from the planning note (§9 Q2): "More space" on the selected bars, mapped to the
  density budget; a different approved mapping changes FR-001 through an amendment.
- Sessions happen on Windows with the release candidate build.
