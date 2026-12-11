# Tasks: Approved "more space" control with note diff, and recorded owner task sessions (MG-1095)

**Input**: `specs/1095-mg-1095-more-space-control-owner-sessions/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required by the spec (FR-002..FR-010, SC-001..SC-005). Edits limited by FR-012.

## Phase 1: Setup

- [ ] T001 Merge current main; confirm MG-1077 is merged (S19 order) and record whether the lane thinning in `src/generators/rhythm_arrangement.cpp` is callable from outside (read only); if not, send the request to expose it to the generator owner and note it in this spec folder's `notes.md`
- [ ] T002 [P] Add test fixtures under `tests/fixtures/more_space/`: a busy 8-bar selection with one locked track and one locked note, a meter change inside the selection, a drum-only selection, a selection already under budget

## Phase 2: Foundational

- [ ] T003 Write `include/midigenesis/generators/more_space.h` and `src/generators/more_space.cpp` (Qt-free): `computeMoreSpace(score, selection, factor)` returning the proposal of `data-model.md` (`base_revision`, `bars`, `lanes` with old and new budget = floor(old x 0.75), minimum 1, `removed` per track with bar, beat, pitch name and length, `counts` before/after); skip locked tracks and notes; budget per beat from the time map; call the existing thinning if callable, else apply the same documented rule (FR-001, FR-003, FR-005, FR-012)
- [ ] T004 Add `tests/core/test_more_space.cpp` registered as `core.more_space`: locked notes never removed, budget floor 1, meter change, nothing-to-thin returns empty, parity with the arrangement thinning on the fixtures, 16-bar selection under 200 ms

## Phase 3: User Story 1 - More space with a visible note diff (P1)

**Independent test**: `gui.more_space_control` shows a diff equal to the oracle diff, accept then undo restores the exact notes, locked notes unchanged.

- [ ] T005 [US1] In `src/gui/studio_shell.cpp` add the "More space" action (Standard and Pro levels, selection context menu and command palette) with accessible name equal to the label and help text stating what changes (density on the selected bars only), what is kept (locks, other bars) and that the result may sound different (FR-001, FR-006, FR-007)
- [ ] T006 [US1] In `src/gui/studio_shell.cpp` show the proposal as a list per track with before/after counts and Accept/Discard; Accept submits the staged proposal through the workspace service as one undoable revision; drum notes shown by drum name; stale revision shows the existing refusal message; empty proposal shows "Nothing to thin in the selection" and stages nothing (FR-002, FR-004, FR-005)
- [ ] T007 [US1] Add `tests/gui/test_more_space_control.cpp` registered as `gui.more_space_control` (offscreen, timeout): export before/after MIDI and compare the removed set with the independent SMF oracle (`tests/oracles/fileformat`); locked notes unchanged; Undo exact; keyboard-only path; accessible name; stale refusal; zero provider sends (FR-002..FR-004, FR-007, FR-011)
- [ ] T008 [US1] Add the action to the existing naming and focus scans and the task-path test list (`tests/gui/test_accessible_naming.cpp`, `tests/gui/test_access_task_paths.cpp`) (FR-007, SC-005)

## Phase 4: User Story 2 - Owner approval before the control ships (P1)

**Independent test**: without the approval file the control is absent everywhere; with it, present with its label.

- [ ] T009 [US2] Read `docs/lab/engineering/owner-tools/approvals/more-space.json` at configure time in the GUI target's CMake; when present and valid (`control`, `label`, `mapping`, `approver`, `date` all required) define `MIDIGENESIS_MORE_SPACE_LABEL`; when absent, register no action (FR-008)
- [ ] T010 [US2] Extend `gui.more_space_control` with a build-without-approval case asserting the action is absent from menus, palette and panels (SC-003); the approval file itself is added only by the owner

## Phase 5: User Story 3 - Recorded owner task sessions (P2)

**Independent test**: `governance.owner_sessions_selftest` refuses planted sessions with a missing field, `recorded_by` other than `person`, or simulated text.

- [ ] T011 [P] [US3] Write `tools/repo_check/checks/owner_sessions.cpp` per `contracts/more-space.md` (findings `field-missing`, `not-person`, `simulated-text`, `readme-missing-path`) with fields `date`, `person`, `recorded_by` (must be `person`), `task` (`first-task` | `develop-idea`), `time_minutes`, `completed` (yes/no), `help_needed`, `files_kept`, `friction`, `next_improvement`; register `governance.owner_sessions` and `governance.owner_sessions_selftest` with fixtures under `tests/repo_check/fixtures/owner_sessions/` (FR-009)
- [ ] T012 [US3] Create `docs/lab/engineering/owner-tools/sessions/README.md` with two sections, "Human sessions" (one line per session file, or "not run" per task path) and "Automated journeys" (test names and results), with no counts, quotas or targets (FR-009, FR-010); agents never add session files

## Phase 6: Polish

- [ ] T013 Confirm the diff touches only FR-012 files; build Release and run `core.more_space`, `gui.more_space_control`, `^governance\.owner_sessions`, the touched GUI suites and `^(governance|docs)\.` through the test token

## Dependencies

T001-T002 before T003-T004; US1 (T005-T008) after T003; US2 (T009-T010) after T005; US3 (T011-T012) independent of US1/US2; T013 last.

## Parallel examples

T002 beside T001; T011 beside T003-T008.

## Implementation strategy

MVP is US1 + US2 together (the control is useless without its gate). US3 can land first, since it needs no product code.
