# Tasks: Corrupt switcher preference with a pending project (MG-2483)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-contract.md

**Test regex**: `^backlog\.r8_210\.` (new) plus the rerun `^core\.shell_switcher$`

**Split**: MG-2483-gui (studio window slot, src/gui/studio_shell.cpp ~2086-2096): FR-005 notice and save-at-apply, tested offscreen. Not done here.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/shell/switcher.h, src/shell/switcher.cpp, include/midigenesis/shell/commands.h and src/shell/commands.cpp (~43 no_song rule), tests/core_standalone/shell_switcher_check.cpp (~25-70) and src/gui/studio_shell.cpp (~1625 workspace command registration, ~2086-2096 startup restore)

## Phase 2: Foundational

- [ ] T002 Create tests/core_standalone/shell_switcher_pending_check.cpp (Qt-free) with a `PresentationModel`, a `CommandDispatcher`, the five workspace commands registered as `{workspaceActionId(w), label + " workspace", false, false}` with handlers calling `m.setWorkspace(w)`, and `{"actionUndo", "Undo", true, true}` with a counting handler; nothing published

## Phase 3: User Story 1 - Damaged setting with no open song (P1)

- [ ] T003 [US1] For each damaged kind ("mixer", "Arrange", "3", 300 x "a", "arrange\n") x {workspace only (level "professional"), level only (workspace "arrange"), both}: `restoreLevel`, `restoreWorkspace`, `m.setLevel`, dispatch the restored workspace's command from CommandSource::Script; assert ok, `m.workspace()`/`m.level()` equal the fallback or the valid saved value, and `invalid` is true exactly for the damaged values; empty values stay not flagged (FR-001)
- [ ] T004 [US1] With nothing published, from each of the five CommandSource values every workspace command is accepted and changes `m.workspace()`; `actionUndo` is refused with shell.command.no_song and its handler count stays 0 (FR-002)
- [ ] T005 [US1] Publish `m.publish("w1-7-abc", &song)`: `m.workspace()` unchanged; the published song view (read through an attached view, as shell_switcher_check.cpp does) has revision "w1-7-abc", a non-zero serial and read-only false, and these are unchanged by every later workspace dispatch; then each workspace command changes the workspace in one dispatch; the edge case "song fails to open" is the no-publish path already covered by T003-T004 (FR-003, FR-004); print "shell_switcher_pending_check: OK"
- [ ] T006 [US1] Register in tests/shell.cmake after core.shell_switcher: `mg_test_program(mg_core_tests shell_switcher_pending_check core_standalone/shell_switcher_pending_check.cpp)`, link mg_core only, `add_test(NAME backlog.r8_210.ac01_corrupt_preference_pending_project COMMAND mg_core_tests shell_switcher_pending_check)` with PASS_REGULAR_EXPRESSION "shell_switcher_pending_check: OK"

## Phase 4: Polish

- [ ] T007 Re-configure; build through the build token; run `^backlog\.r8_210\.` and `^core\.shell_switcher$`; a failing case is a finding fixed in src/shell and noted here

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 (one source file, sequential).
